# incremental build:  mk.sh view | game      (precompiled header, only changed units are rebuilt)
cd "$(dirname "${BASH_SOURCE[0]}")/.."; . tools/env.sh; mkdir -p obj/game; F="/nologo /O2 /fp:fast /arch:AVX2 /EHsc /std:c++17 /W3 /wd4244 /wd4305 /wd4267 /wd4018 /wd4996 /DNDEBUG /MT"
COMMON="core gfx"; [ "$1" = view ] && S="$COMMON view" || S="$COMMON anim world audio fx ai game touch ui pak main"
P=obj/game/pch.pch; for h in core gfx game pch; do [ src/$h.h -nt $P ] && NP=1; done
if [ -n "$NP" ] || [ ! -f $P ]; then echo '#include "pch.h"' > obj/game/pch.cpp; cl $F /Isrc /c /Ycpch.h /Fp$P obj/game/pch.cpp /Foobj/game/pch.obj > obj/pch.txt 2>&1 || { grep -E 'error|fatal' obj/pch.txt | head -20; rm -f $P; exit 1; }; fi
[ -f obj/game/png.obj ] || cl $F /c src/png.cpp /Foobj/game/png.obj > obj/png.txt 2>&1
for s in $S; do n=0; [ obj/game/$s.obj -nt $P ] || n=1; [ src/$s.cpp -nt obj/game/$s.obj ] && n=1; case $s in world|view|gfx) for h in level sdf; do [ src/$h.h -nt obj/game/$s.obj ] && n=1; done;; esac; [ $n = 1 ] && echo $s; done > obj/todo.txt
[ -s obj/todo.txt ] && { xargs -P ${JOBS:-3} -I{} sh -c "cl $F /Isrc /Yupch.h /FIpch.h /Fp$P /c src/{}.cpp /Foobj/game/{}.obj > obj/{}.txt 2>&1 || { grep -E 'error|fatal' obj/{}.txt | head -20; rm -f obj/game/{}.obj; }; grep -E 'warning C4(700|701|715|533)' obj/{}.txt | head" < obj/todo.txt; }
[ obj/game/boot.obj -nt src/boot.cpp ] || cl /nologo /O2 /EHsc /MT /c src/boot.cpp /Foobj/game/boot.obj > obj/boot.txt 2>&1 || cat obj/boot.txt
[ res/app.res -nt res/app.rc ] || rc /nologo /fo res/app.res res/app.rc
O="obj/game/pch.obj obj/game/png.obj"; for s in $S; do [ -f obj/game/$s.obj ] || exit 1; O="$O obj/game/$s.obj"; done
if [ "$1" = view ]; then link /nologo /OUT:tools/view.exe $O; else link /nologo res/app.res obj/game/boot.obj /MANIFEST:EMBED /MANIFESTINPUT:res/app.manifest /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup /MAP:obj/vesperline.map /OUT:vesperline.exe $O; fi && echo built
