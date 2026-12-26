# mkassets.sh: make the phone's smaller copy of the game data (android/assets) from assets/pack
cd "$(dirname "${BASH_SOURCE[0]}")/.."; . tools/env.sh; mkdir -p obj/ap android/assets/pack android/assets/fonts
[ tools/apack.exe -nt src/apack.cpp ] || cl /nologo /O2 /fp:fast /arch:AVX2 /EHsc /std:c++17 /W3 /wd4244 /wd4305 /wd4267 /wd4018 /wd4996 /DNDEBUG /MT src/apack.cpp src/core.cpp /Foobj/ap/ /Fe:tools/apack.exe || exit 1
cp android/fonts/BarlowCondensed-SemiBold.ttf android/fonts/BarlowSemiCondensed-SemiBold.ttf android/fonts/OFL.txt android/assets/fonts/; ./tools/apack.exe tex || exit 1; ./tools/apack.exe sky || exit 1; ./tools/apack.exe mesh $(cd assets/pack && ls *.msh | sed 's/\.msh$//') && echo "phone assets ready"
