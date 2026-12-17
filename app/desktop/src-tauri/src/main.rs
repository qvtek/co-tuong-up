// Desktop app: the game page in a window, engine requests go to the C++ engine (all CPU cores).
// The page calls engine_post/engine_stop/engine_threads; replies come back through
// window.__ctuEngine(channel, message), the same as in the Android app.
#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]

use std::ffi::{c_char, c_int, c_void, CStr, CString};
use std::sync::OnceLock;
use tauri::{AppHandle, Manager};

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

fn main() {
    tauri::Builder::default()
        .setup(|app| {
            let _ = APP.set(app.handle().clone());
            unsafe { ctu_init(on_line, std::ptr::null_mut()) };
            Ok(())
        })
        .invoke_handler(tauri::generate_handler![engine_post, engine_stop, engine_threads])
        .run(tauri::generate_context!())
        .expect("không mở được cửa sổ");
}
