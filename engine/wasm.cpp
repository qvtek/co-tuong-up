// WebAssembly entry for the website's worker: ctu_handle(request JSON) sends every reply line to
// the worker's JavaScript function __ctuLine (see the wasm worker code in index.html).
#include <emscripten.h>
#include <string>
#include "ctu_engine.h"

EM_JS(void, ctu_emit, (const char* s), { __ctuLine(UTF8ToString(s)); });

extern "C" EMSCRIPTEN_KEEPALIVE void ctu_handle(const char* req) {
  ctu::handle(req, [](const std::string& line) { ctu_emit(line.c_str()); });
}
