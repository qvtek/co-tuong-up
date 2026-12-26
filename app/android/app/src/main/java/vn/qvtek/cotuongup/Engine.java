package vn.qvtek.cotuongup;

import android.content.Context;
import android.util.Log;

import org.json.JSONArray;

import java.io.BufferedReader;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.util.concurrent.Executors;
import java.util.concurrent.ScheduledExecutorService;
import java.util.concurrent.TimeUnit;

// Pikafish for dark chess (branch jieqi_old, needs no network file) as a separate process, talked to over UCI. Everything written goes through one thread (io), so lines
// keep the order the page sent them in; each process has its own reader thread.
class Engine {
    interface Listener {
        void lines(String jsonArray);
        void exit();
    }

    private static final String TAG = "CoTuongUp", NICE = "/system/bin/nice";
    private static final long BATCH_MS = 60;

    private final Context ctx;
    private final Listener out;
    private final ScheduledExecutorService io = Executors.newSingleThreadScheduledExecutor();
    private volatile int gen = 0;          // number of the current process; output of older ones is dropped
    private static volatile boolean niceOk = true; // false once an engine started through nice never said a word
    private volatile boolean paused = false, closed = false;
    private Process proc;                  // io thread only
    private OutputStream in;               // io thread only

    Engine(Context c, Listener l) { ctx = c.getApplicationContext(); out = l; }

    synchronized void start() {
        if (closed) return;
        final int g = ++gen;
        io.execute(() -> open(g));
    }

    synchronized void send(String line) {
        if (closed) return;
        io.execute(() -> {
            write(line);
            // a search asked for while the app is out of sight ends at once
            if (paused && line.startsWith("go")) write("stop");
        });
    }

    synchronized void pause() {
        paused = true;
        if (!closed) io.execute(() -> write("stop"));
    }

    void resume() { paused = false; }

    synchronized void close() {
        if (closed) return;
        closed = true;
        gen++;
        io.execute(this::kill);
        io.shutdown();
    }

    private void open(int g) {
        kill();
        if (g != gen) return;
        try {
            File dir = ctx.getFilesDir();
            String bin = ctx.getApplicationInfo().nativeLibraryDir + "/libpikajieqi.so"; // not there on 32-bit phones: the page then uses the old engine
            // lower priority than the page, so moves stay smooth while the engine uses the cores
            ProcessBuilder pb = niceOk && new File(NICE).canExecute() ? new ProcessBuilder(NICE, "-n", "5", bin) : new ProcessBuilder(bin);
            Process p = pb.directory(dir).redirectErrorStream(true).start();
            proc = p;
            in = p.getOutputStream();
            Log.i(TAG, "engine started");
            Thread t = new Thread(() -> read(p, g), "pikafish-out");
            t.setDaemon(true);
            t.start();
        } catch (IOException e) {
            Log.e(TAG, "engine failed to start", e);
            if (g == gen) out.exit();
        }
    }

    private void write(String line) {
        if (in == null) return;
        try {
            in.write((line + "\n").getBytes(StandardCharsets.UTF_8));
            in.flush();
        } catch (IOException e) { in = null; } // it died: the reader reports that
    }

    private void kill() {
        if (proc == null) return;
        write("quit");
        proc.destroy();
        proc = null;
        in = null;
    }

    private void read(Process p, int g) {
        final JSONArray[] buf = {new JSONArray()}; // guarded by buf
        final boolean[] timer = {false};
        boolean spoke = false;
        try (BufferedReader r = new BufferedReader(new InputStreamReader(p.getInputStream(), StandardCharsets.UTF_8))) {
            String s;
            while ((s = r.readLine()) != null) {
                if (g != gen) return;
                spoke = true;
                if (s.startsWith("info string")) Log.i(TAG, s);
                boolean now = s.equals("readyok") || s.startsWith("bestmove");
                if (now) Log.i(TAG, s);
                synchronized (buf) {
                    buf[0].put(s);
                    if (!now && !timer[0]) {
                        timer[0] = true;
                        synchronized (this) {
                            if (closed) return;
                            io.schedule(() -> { synchronized (buf) { timer[0] = false; flush(buf, g); } }, BATCH_MS, TimeUnit.MILLISECONDS);
                        }
                    }
                    if (now) flush(buf, g);
                }
            }
        } catch (IOException ignored) {
            // the process was closed under us
        }
        synchronized (buf) { flush(buf, g); }
        if (g != gen) return;
        if (!spoke) niceOk = false;
        int code = -1;
        try { code = p.waitFor(); } catch (InterruptedException ignored) {}
        Log.w(TAG, "engine ended by itself, code " + code);
        if (g == gen) out.exit();
    }

    private void flush(JSONArray[] buf, int g) {
        if (buf[0].length() == 0) return;
        String s = buf[0].toString();
        buf[0] = new JSONArray();
        if (g == gen) out.lines(s);
    }
}
