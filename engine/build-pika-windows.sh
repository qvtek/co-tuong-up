#!/usr/bin/env bash
# Dịch Pikafish cờ úp cho Windows 64-bit, chạy trên Linux: engine/build-pika-windows.sh <thư mục ra>
# Cần gói g++-mingw-w64-x86-64-posix.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
. "$here/PIKAFISH"
mkdir -p "$1"; out=$(cd "$1" && pwd)
x86_64-w64-mingw32-c++-posix --version | head -1

work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
git init -q "$work"
git -C "$work" fetch -q --depth 1 "$PIKAFISH_REPO" "$PIKAFISH_COMMIT"
git -C "$work" checkout -q FETCH_HEAD
git -C "$work" apply "$here/pikafish-jieqi.patch"

build() { # <ARCH> <tên file ra>
  make -C "$work/src" objclean target_windows=yes >/dev/null
  make -C "$work/src" -j"$(nproc)" build ARCH="$1" COMP=mingw target_windows=yes
  x86_64-w64-mingw32-strip -o "$out/$2" "$work/src/PikaJieQi.exe"
  # chỉ được cần DLL có sẵn trong Windows
  local dll; dll=$(x86_64-w64-mingw32-objdump -p "$out/$2" | awk '/DLL Name/{print $3}'); echo "$2 cần:" $dll
  if grep -Eiq 'libstdc|libgcc|winpthread' <<<"$dll"; then echo "$2: chưa liên kết tĩnh"; exit 1; fi
  ls -l "$out/$2"
}
# Tên riêng, khỏi lẫn với Pikafish của phần mềm cờ khác trên cùng máy.
build x86-64-avx2 cotuongup-pikafish-avx2.exe
build x86-64-sse41-popcnt cotuongup-pikafish-sse41.exe
