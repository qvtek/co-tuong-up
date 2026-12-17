// Compiles the C++ engine (../../../engine) into the app.
fn main() {
    let eng = std::path::Path::new("../../../engine");
    let mut b = cc::Build::new();
    b.cpp(true)
        .file(eng.join("ctu_engine.cpp"))
        .file(eng.join("ctu_capi.cpp"))
        .include(eng)
        .opt_level(3)
        .flag_if_supported("-std=c++17")
        .flag_if_supported("/std:c++17")
        .flag_if_supported("/EHsc");
    b.compile("ctu");
    for f in ["ctu_engine.cpp", "ctu_capi.cpp", "ctu_engine.h", "ctu_capi.h", "json.h"] {
        println!("cargo:rerun-if-changed={}", eng.join(f).display());
    }
    tauri_build::build()
}
