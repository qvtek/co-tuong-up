// Desktop app: the game page in a window, engine requests go to the C++ engine (all CPU cores).
// The page calls engine_post/engine_stop/engine_threads; replies come back through
// window.__ctuEngine(channel, message), the same as in the Android app. Pikafish is a separate process (engine.rs).
#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]

mod engine;

use engine::Engine;
use std::ffi::{c_char, c_int, c_void, CStr, CString};
use std::sync::OnceLock;
use tauri::{AppHandle, Manager, State};

extern "C" {
    fn ctu_init(cb: extern "C" fn(c_int, *const c_char, *mut c_void), user: *mut c_void);
    fn ctu_post(channel: c_int, request: *const c_char);
    fn ctu_stop(channel: c_int);
    fn ctu_threads() -> c_int;
}

static APP: OnceLock<AppHandle> = OnceLock::new();

extern "C" fn on_line(ch: c_int, line: *const c_char, _user: *mut c_void) {
    let s = unsafe { CStr::from_ptr(line) }.to_string_lossy().into_owned();
    if let Some(w) = APP.get().and_then(|a| a.get_webview_window("main")) {
        let _ = w.eval(&format!("window.__ctuEngine&&window.__ctuEngine({},{})", ch, s));
    }
}

#[tauri::command]
fn engine_post(ch: i32, req: String) {
    if let Ok(c) = CString::new(req) {
        unsafe { ctu_post(ch, c.as_ptr()) }
    }
}

#[tauri::command]
fn engine_stop(ch: i32) {
    unsafe { ctu_stop(ch) }
}

#[tauri::command]
fn engine_threads() -> i32 {
    unsafe { ctu_threads() }
}

// lines for Pikafish, in order; null means "start the engine"
#[tauri::command]
fn pika(eng: State<Engine>, ops: Vec<Option<String>>) {
    for op in ops {
        match op {
            None => eng.start(),
            Some(line) => eng.send(line),
        }
    }
}

// build number set by GitHub Actions (run number); 0 for a local build, which never asks to update
#[tauri::command]
fn app_build() -> i32 {
    option_env!("CTU_BUILD").and_then(|s| s.parse().ok()).unwrap_or(0)
}

// open the download of a new version in the browser; only this repo's release files
#[tauri::command]
fn open_url(url: String) {
    if !url.starts_with("https://github.com/qvtek/co-tuong-up/releases/") || url.contains('"') || url.contains(' ') {
        return;
    }
    #[cfg(windows)]
    let _ = std::process::Command::new("rundll32").args(["url.dll,FileProtocolHandler", &url]).spawn();
    #[cfg(target_os = "macos")]
    let _ = std::process::Command::new("open").arg(&url).spawn();
    #[cfg(all(unix, not(target_os = "macos")))]
    let _ = std::process::Command::new("xdg-open").arg(&url).spawn();
}

fn main() {
    tauri::Builder::default()
        .setup(|app| {
            let _ = APP.set(app.handle().clone());
            unsafe { ctu_init(on_line, std::ptr::null_mut()) };
            let dir = app.path().resource_dir()?.join("engine");
            let handle = app.handle().clone();
            app.manage(Engine::new(dir, move |js| {
                if let Some(w) = handle.get_webview_window("main") {
                    let _ = w.eval(js);
                }
            }));
            Ok(())
        })
        .invoke_handler(tauri::generate_handler![engine_post, engine_stop, engine_threads, app_build, open_url, pika])
        .build(tauri::generate_context!())
        .expect("không mở được cửa sổ")
        .run(|app, e| {
            if let tauri::RunEvent::Exit = e {
                if let Some(p) = app.try_state::<Engine>() {
                    p.close();
                }
            }
        });
}
