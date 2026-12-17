#!/bin/bash
# Biên dịch engine C++ ra WebAssembly rồi nhúng vào index.html, giữa hai dấu /*WASM*/ và /*ENDWASM*/.
# Cần Emscripten (emsdk): source <emsdk>/emsdk_env.sh trước khi chạy.
#   tools/build_wasm.sh            build và nhúng vào index.html
#   tools/build_wasm.sh out.js     chỉ build ra file (để thử trong Node)
set -e
cd "$(dirname "$0")/.."
OUT=${1:-/tmp/ctu_wasm_$$.js}
em++ -O3 -std=c++17 -fwasm-exceptions engine/wasm.cpp engine/ctu_engine.cpp -Iengine -o "$OUT" \
  -sMODULARIZE -sEXPORT_NAME=CtuWasm -sSINGLE_FILE -sENVIRONMENT=worker,node \
  -sALLOW_MEMORY_GROWTH -sINITIAL_MEMORY=33554432 -sFILESYSTEM=0 \
  -sEXPORTED_FUNCTIONS=_ctu_handle -sEXPORTED_RUNTIME_METHODS=ccall
if [ -z "$1" ]; then
  python3 - "$OUT" <<'PY'
import sys,re
js=open(sys.argv[1],encoding='utf-8').read()
assert '</script' not in js
p='index.html'; s=open(p,encoding='utf-8').read()
a=s.index('/*WASM*/')+len('/*WASM*/'); b=s.index('/*ENDWASM*/')
s=s[:a]+'\n'+js.strip()+'\n'+s[b:]
open(p,'w',encoding='utf-8').write(s)
print('index.html: wasm', len(js)//1024, 'KB')
PY
  rm -f "$OUT"
fi
