# phone renderer on Windows, for testing: same game objects, OpenGL ES through ANGLE
cd "$(dirname "${BASH_SOURCE[0]}")/.."; bash tools/mk.sh game || exit 1; . tools/env.sh
for l in EGL GLESv2; do [ -f obj/lib$l.lib ] || { (echo "LIBRARY lib$l.dll"; echo EXPORTS; dumpbin /nologo /exports android/test/lib$l.dll | awk '$1 ~ /^[0-9]+$/ && $4 ~ /^e?gl/ {print $4}') > obj/lib$l.def; lib /nologo /machine:x64 /def:obj/lib$l.def /out:obj/lib$l.lib > /dev/null; }; done
F="/nologo /O2 /fp:fast /arch:AVX2 /EHsc /std:c++17 /W3 /wd4244 /wd4305 /wd4267 /wd4018 /wd4996 /wd4005 /DNDEBUG /MT"
N=0; for f in src/gl/gfx_gl.cpp src/gl/shaders.h src/gfx.h src/core.h src/mats.inl src/uiprim.inl; do [ $f -nt obj/game/gfx_gl.obj ] && N=1; done
[ $N = 1 ] && { cl $F /Iandroid/inc /Isrc /c src/gl/gfx_gl.cpp /Foobj/game/gfx_gl.obj > obj/gfx_gl.txt 2>&1 || { grep -E "error|fatal" obj/gfx_gl.txt | head -30; rm -f obj/game/gfx_gl.obj; exit 1; }; }
O=""; for s in pch png core anim world audio fx ai game touch ui pak main gfx_gl; do O="$O obj/game/$s.obj"; done
link /nologo /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup /LIBPATH:obj /OUT:android/test/vespgl.exe $O user32.lib gdi32.lib && echo built gl
