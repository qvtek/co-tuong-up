#!/usr/bin/env bash
# Dịch Pikafish cờ úp (nhánh jieqi_old, không cần mạng nơ-ron) cho Android: engine/build-pika-android.sh <thư mục ra>
# Máy 32-bit không có bản này, app tự dùng engine C++ cũ.
# Cần NDK r27c trở lên trong ANDROID_NDK_LATEST_HOME (hoặc ANDROID_NDK_HOME).
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
. "$here/PIKAFISH"
mkdir -p "$1"; out=$(cd "$1" && pwd)
ndk=${ANDROID_NDK_LATEST_HOME:-${ANDROID_NDK_HOME:?chưa có NDK}}
export PATH="$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin:$PATH"
grep Pkg.Revision "$ndk/source.properties"

work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
git init -q "$work"
git -C "$work" fetch -q --depth 1 "$PIKAFISH_REPO" "$PIKAFISH_COMMIT"
git -C "$work" checkout -q FETCH_HEAD
git -C "$work" apply "$here/pikafish-jieqi.patch"

build() { # <abi> <ARCH> <trình dịch>
  mkdir -p "$out/$1"; local f="$out/$1/libpikajieqi.so"
  make -C "$work/src" objclean >/dev/null
  # căn trang 16 KB: Android 15 trở lên có máy dùng trang 16 KB
  make -C "$work/src" -j"$(nproc)" build ARCH="$2" COMP=ndk COMPCXX="$3" EXTRALDFLAGS="-Wl,-z,max-page-size=16384"
  llvm-strip -o "$f" "$work/src/PikaJieQi"
  local a
  for a in $(llvm-readelf -lW "$f" | awk '$1=="LOAD"{print $NF}'); do
    [ $((a)) -ge 16384 ] || { echo "$1: căn trang $a, chưa đủ 16 KB"; exit 1; }
  done
  llvm-readelf -h "$f" | grep Machine; ls -l "$f"
}
# Tên phải có dạng lib*.so thì Android mới chép ra nativeLibraryDir, chỗ duy nhất được phép chạy file.
build arm64-v8a armv8 aarch64-linux-android24-clang++
build x86_64 x86-64-sse41-popcnt x86_64-linux-android24-clang++ # Chromebook, máy ảo
