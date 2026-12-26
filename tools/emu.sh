# emu.sh: install the emulator build and play a few seconds by touch, taking screenshots
cd "$(dirname "${BASH_SOURCE[0]}")/.."; A="$(cygpath -u "${ANDROID_HOME:-$LOCALAPPDATA/Android/Sdk}")/platform-tools/adb.exe"; T="$A shell input"; shot() { $A exec-out screencap -p > obj/shots/emu$1.png; }
$A shell am force-stop com.vesperline.game; timeout 60 $A install -r $(pwd -W)/obj/apk/emu.apk | tail -1; $A shell logcat -c; $A shell am start -n com.vesperline.game/android.app.NativeActivity > /dev/null; for i in $(seq 1 25); do $A shell 'logcat -d -s vesperline:V' | grep -q "ready in\|fatal" && break; sleep 2; done; sleep 3
$T tap 140 310; sleep 3; shot 1; $T tap 288 610; sleep 5; shot 2
