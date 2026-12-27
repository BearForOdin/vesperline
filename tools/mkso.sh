# mkso.sh [arm64|arm|x64]: compile the game for Android into obj/<abi>/libvesperline.so
cd "$(dirname "${BASH_SOURCE[0]}")/.."; A=${1:-arm64}; case $A in arm64) T=aarch64-linux-android29; M="-march=armv8-a+simd";; arm) T=armv7a-linux-androideabi29; M="-march=armv7-a -mfpu=neon";; x64) T=x86_64-linux-android29; M="-msse4.2";; esac
N=$(pwd -W)/android/ndk/toolchains/llvm/prebuilt/windows-x86_64; G=android/ndk/sources/android/native_app_glue; O=obj/$A; mkdir -p $O; export N T M G O
C="$N/bin/clang++.exe --target=$T --sysroot=$N/sysroot -O2 -ffast-math -fno-finite-math-only -fPIC -fvisibility=hidden -ffunction-sections -fdata-sections -std=c++17 $M -DNDEBUG -w -I$G -Isrc"; export C
one() { s=$1; b=$(basename $s .cpp); [ $s = src/android/main.cpp ] && b=android_main; [ $O/$b.o -nt $s ] && [ $O/$b.o -nt src/game.h ] && [ $O/$b.o -nt src/core.h ] && [ $O/$b.o -nt src/gfx.h ] && [ $O/$b.o -nt src/gl/shaders.h ] && exit 0; $C -include src/pch.h -c $s -o $O/$b.o 2> $O/$b.txt || { echo "== $s"; grep -E "error" $O/$b.txt | head -12; rm -f $O/$b.o; exit 1; }; }; export -f one
[ -f $O/glue.o ] || $N/bin/clang++.exe -x c --target=$T --sysroot=$N/sysroot -O2 -fPIC -w -DANativeActivity_onCreate=glue_onCreate -c $G/android_native_app_glue.c -o $O/glue.o || exit 1
S="src/core.cpp src/anim.cpp src/world.cpp src/audio.cpp src/fx.cpp src/ai.cpp src/game.cpp src/touch.cpp src/ui.cpp src/gl/gfx_gl.cpp src/android/main.cpp"
printf '%s\n' $S | xargs -P ${JOBS:-3} -I{} bash -c 'one {}' || exit 1
L=""; for s in core anim world audio fx ai game touch ui gfx_gl android_main glue; do L="$L $O/$s.o"; done
$N/bin/clang++.exe --target=$T --sysroot=$N/sysroot -shared -o $O/libvesperline.full.so $L -static-libstdc++ -Wl,-soname,libvesperline.so -Wl,--gc-sections -Wl,-z,max-page-size=16384 -Wl,--no-undefined -Wl,--exclude-libs,ALL -landroid -llog -lEGL -lGLESv3 -laaudio -ldl -lm || exit 1
$N/bin/llvm-strip.exe -o $O/libvesperline.so $O/libvesperline.full.so && ls -la $O/libvesperline.so && $N/bin/llvm-readelf.exe -d $O/libvesperline.so | grep NEEDED && $N/bin/llvm-readelf.exe --dyn-syms $O/libvesperline.so | grep onCreate
