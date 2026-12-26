cd "$(dirname "${BASH_SOURCE[0]}")/.."; . tools/env.sh; mkdir -p obj/bake; F="/nologo /O2 /Ob3 /fp:fast /arch:AVX2 /EHsc /std:c++17 /W3 /wd4244 /wd4305 /wd4267 /wd4018 /DNDEBUG /MT"
for s in ${@:-core mesher simplify models_humans models_guns models_aliens models_props bake}; do echo $s; done | xargs -P 3 -I{} sh -c "cl $F /c src/{}.cpp /Foobj/bake/{}.obj | grep -v '^{}.cpp' || true"
link /nologo /OUT:tools/bake.exe obj/bake/*.obj && echo linked
