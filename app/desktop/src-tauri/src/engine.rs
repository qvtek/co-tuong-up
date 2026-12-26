// Pikafish for dark chess as a separate process. One thread owns the process and writes to it, so lines keep their order;
// each process has a thread that reads it and one that hands its lines to the page in batches.
// If the app is killed, the pipe to the engine closes and Pikafish quits by itself.
use std::io::{BufRead, BufReader, Write};
use std::path::{Path, PathBuf};
use std::process::{Child, Command, Stdio};
use std::sync::atomic::{AtomicU32, Ordering::SeqCst};
use std::sync::mpsc::{channel, Receiver, Sender};
use std::sync::{Arc, Mutex};
use std::thread;
use std::time::{Duration, Instant};

const BATCH: Duration = Duration::from_millis(60);

enum Op {
    Start(u32),
    Line(String),
    Close(Sender<()>),
}

pub struct Engine {
    io: Mutex<Sender<Op>>,
    gen: Arc<AtomicU32>, // number of the current process; output of older ones is dropped
}

type Out = Arc<dyn Fn(String) + Send + Sync>;

impl Engine {
    pub fn new(dir: PathBuf, eval: impl Fn(String) + Send + Sync + 'static) -> Self {
        let (tx, rx) = channel();
        let gen = Arc::new(AtomicU32::new(0));
        let (g, out): (_, Out) = (gen.clone(), Arc::new(eval));
        thread::spawn(move || io_loop(rx, plain_path(dir), g, out));
        Engine { io: Mutex::new(tx), gen }
    }

    fn post(&self, op: Op) {
        let _ = self.io.lock().unwrap().send(op);
    }

    pub fn start(&self) {
        let g = self.gen.fetch_add(1, SeqCst) + 1;
        self.post(Op::Start(g));
    }

    pub fn send(&self, line: String) {
        self.post(Op::Line(line));
    }

    // the app is closing: wait until the engine is gone
    pub fn close(&self) {
        self.gen.fetch_add(1, SeqCst);
        let (tx, rx) = channel();
        self.post(Op::Close(tx));
        let _ = rx.recv_timeout(Duration::from_secs(2));
    }
}

// Windows gives the folder as \\?\C:\..., which can't be a working directory
fn plain_path(p: PathBuf) -> PathBuf {
    match p.to_str().and_then(|s| s.strip_prefix(r"\\?\")) {
        Some(s) if !s.starts_with("UNC") => PathBuf::from(s),
        _ => p,
    }
}

fn io_loop(rx: Receiver<Op>, dir: PathBuf, gen: Arc<AtomicU32>, out: Out) {
    let mut proc: Option<Child> = None;
    for op in rx {
        match op {
            Op::Start(g) => {
                kill(&mut proc);
                if g != gen.load(SeqCst) {
                    continue;
                }
                match open(&dir, g, &gen, &out) {
                    Ok(p) => proc = Some(p),
                    Err(e) => {
                        eprintln!("engine failed to start: {e}");
                        out("window.__uciExit&&window.__uciExit()".into());
                    }
                }
            }
            Op::Line(s) => {
                // a failed write means it died: the reader reports that
                if let Some(i) = proc.as_mut().and_then(|p| p.stdin.as_mut()) {
                    let _ = i.write_all(format!("{s}\n").as_bytes()).and_then(|_| i.flush());
                }
            }
            Op::Close(done) => {
                kill(&mut proc);
                let _ = done.send(());
                return;
            }
        }
    }
}

fn kill(proc: &mut Option<Child>) {
    if let Some(mut p) = proc.take() {
        let _ = p.kill();
        let _ = p.wait();
    }
}

fn program() -> &'static str {
    #[cfg(target_arch = "x86_64")]
    if is_x86_feature_detected!("avx2") && is_x86_feature_detected!("bmi1") {
        return "cotuongup-pikafish-avx2.exe";
    }
    "cotuongup-pikafish-sse41.exe"
}

fn open(dir: &Path, g: u32, gen: &Arc<AtomicU32>, out: &Out) -> std::io::Result<Child> {
    let mut c = Command::new(dir.join(program()));
    c.current_dir(dir).stdin(Stdio::piped()).stdout(Stdio::piped()).stderr(Stdio::null());
    #[cfg(windows)]
    {
        use std::os::windows::process::CommandExt;
        // CREATE_NO_WINDOW, BELOW_NORMAL_PRIORITY_CLASS so the page stays smooth while the engine uses the cores
        c.creation_flags(0x0800_0000 | 0x4000);
    }
    let mut p = c.spawn()?;
    let stdout = p.stdout.take().expect("piped");
    let (tx, rx) = channel();
    thread::spawn(move || {
        let mut r = BufReader::new(stdout);
        let mut b = Vec::new();
        while matches!(r.read_until(b'\n', &mut b), Ok(n) if n > 0) {
            if tx.send(String::from_utf8_lossy(&b).trim_end().to_string()).is_err() {
                return;
            }
            b.clear();
        }
    });
    let (gen, out) = (gen.clone(), out.clone());
    thread::spawn(move || {
        batches(rx, |lines| {
            if g == gen.load(SeqCst) {
                out(format!("window.__uci&&window.__uci({})", serde_json::json!(lines)));
            }
        });
        if g == gen.load(SeqCst) {
            out("window.__uciExit&&window.__uciExit()".into());
        }
    });
    Ok(p)
}

// Collect lines for up to BATCH; readyok and bestmove go out at once.
fn batches(rx: Receiver<String>, mut emit: impl FnMut(Vec<String>)) {
    let now = |s: &str| s == "readyok" || s.starts_with("bestmove");
    while let Ok(first) = rx.recv() {
        let end = Instant::now() + BATCH;
        let mut urgent = now(&first);
        let mut buf = vec![first];
        while !urgent {
            match rx.recv_timeout(end.saturating_duration_since(Instant::now())) {
                Ok(s) => {
                    urgent = now(&s);
                    buf.push(s);
                }
                Err(_) => break, // time is up, or the engine is gone and recv() above ends the loop
            }
        }
        emit(buf);
    }
}
