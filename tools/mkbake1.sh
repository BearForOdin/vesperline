# rebuild only the named baker units
cd "$(dirname "${BASH_SOURCE[0]}")/.."; . tools/env.sh; F="/nologo /O2 /fp:fast /arch:AVX2 /EHsc /std:c++17 /W3 /wd4244 /wd4305 /wd4267 /wd4018 /DNDEBUG /MT"
printf '%s\n' "$@" | xargs -P 3 -I{} sh -c "cl $F /c src/{}.cpp /Foobj/bake/{}.obj | grep -E 'error|fatal' || true"; link /nologo /OUT:tools/bake.exe obj/bake/*.obj && echo linked
