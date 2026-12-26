#!/usr/bin/env bash
# tools/thu-android.sh <APK> <arm64-v8a|x86_64>
# Cài APK lên máy ảo, bật chế độ máy bay, đi một nước rồi coi engine có trả nước không.
# Ảnh chụp và log nằm trong thu/<loại>/.
set -euo pipefail
P=vn.qvtek.cotuongup; T=thu/$2
mkdir -p "$T"
# trên máy ảo x86, tiến trình arm64 mang tên của lớp dịch
engine_ps() { adb shell ps -A -o PID,PPID,NAME,ARGS | tr -d '\r' | grep -E 'pikajieqi|program_runner'; }
trap 'adb logcat -d > $T/logcat.txt 2>/dev/null || true; adb exec-out screencap -p > $T/cuoi.png 2>/dev/null || true' EXIT
adb shell getprop ro.product.cpu.abilist
adb shell cmd connectivity airplane-mode enable
adb uninstall $P >/dev/null 2>&1 || true
adb install --abi "$2" "$1"
adb shell dumpsys package $P | grep primaryCpuAbi | grep "$2"
adb logcat -c
adb shell getprop | grep -i native.bridge || true
count() { adb logcat -d -s CoTuongUp:V | tr -d '\r' | grep -c "$1" || true; }
wait_for() { # <chuỗi> <số lần> <giây>
  for _ in $(seq "$3"); do [ "$(count "$1")" -ge "$2" ] && return 0; sleep 1; done
  echo "Đợi '$1' lần thứ $2 quá $3 giây"; adb logcat -d -s CoTuongUp:V AndroidRuntime:E chromium:I; adb logcat -d -b crash | tail -60; return 1
}
adb shell am start -W -n $P/.MainActivity
sleep 12; adb exec-out screencap -p > $T/1-mo-app.png
# Đi Tướng Đỏ tiến 1: nước dở nên không có trong sổ khai cuộc, máy phải tự tính (mức Khó, lúc này Pikafish mới được mở). Tướng nằm giữa màn hình,
# cách mép trên của trang 601 dp, ô trước mặt nó 561 dp (máy rộng 393 dp).
# Chiều cao thanh trạng thái mỗi máy mỗi khác nên thử vài mức.
size=$(adb shell wm size | tr -d '\r' | grep -oE '[0-9]+x[0-9]+' | tail -1); W=${size%x*}
dpi=$(adb shell wm density | tr -d '\r' | grep -oE '[0-9]+' | tail -1)
echo "màn hình $size, $dpi dpi"
for bar in 24 48 0 36; do
  adb shell input tap $((W/2)) $(((601+bar)*dpi/160)); sleep 1
  adb exec-out screencap -p > $T/2-chon.png
  adb shell input tap $((W/2)) $(((561+bar)*dpi/160)); sleep 8
  [ "$(count bestmove)" -ge 1 ] && break
done
wait_for bestmove 1 30
sleep 3; adb exec-out screencap -p > $T/3-may-tra-nuoc.png
# rời app rồi quay lại: engine vẫn sống
adb shell input keyevent KEYCODE_HOME; sleep 3
engine_ps
adb shell am start -W -n $P/.MainActivity; sleep 2
[ "$(count 'engine started')" = 1 ]
# bấm Back khi đang mở menu chỉ đóng menu, bấm nữa mới thoát; thoát hẳn thì engine phải tắt theo
adb shell input tap $((30*dpi/160)) $(((82+bar)*dpi/160)); sleep 2; adb exec-out screencap -p > $T/4-menu.png
adb shell input keyevent KEYCODE_BACK; sleep 2; adb exec-out screencap -p > $T/5-dong-menu.png
adb shell dumpsys activity activities | grep mResumedActivity | grep $P
engine_ps
adb shell input keyevent KEYCODE_BACK; sleep 4
if engine_ps; then echo "engine còn sót"; exit 1; fi
adb logcat -d -s CoTuongUp:V
echo "Ổn"
