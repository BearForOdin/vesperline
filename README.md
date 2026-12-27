# Vesperline

A first-person sci-fi shooter for Windows and Android, written in C++ with its own renderer. You and two squadmates hold the Halcyon Relay for twelve waves so the last ship can leave the planet Vesper.

![Three soldiers face a giant creature at sunset](site/img/share.jpg)

Download from Google Drive: **[VESPERLINE.exe](https://drive.google.com/uc?export=download&id=1dTUentprqlEcelX2hkS_GrAk7fItHdiK)** for Windows 10 and 11 (version 1.0.2), **[VESPERLINE.apk](https://drive.google.com/uc?export=download&id=1wUXRQpB75N__ksd9Oq37UCzO5TgaIk8_)** for Android 10 and newer (version 1.0.3).

- Three soldiers with their own abilities. The two you leave out fight beside you.
- Seven weapons with four upgrades each and five armour upgrades. New parts appear on the gun and the suit.
- Five kinds of creature, and a boss on wave twelve.
- Sunset, storm and night, with a full wireframe view on F2.
- No engine, no account, no network code.

## Build for Windows

You need Visual Studio 2022 or newer Build Tools (C++), a Windows 10 or 11 SDK, Git Bash and Python 3. Set the compiler and SDK versions at the top of `tools/env.sh` to the ones you have.

```sh
bash tools/mk.sh game     # vesperline.exe, runs from this folder
```

The first start also compiles the shaders, so it takes longer than later ones. To make the one-file download, copy the compiled shaders to where the packer looks, then pack:

```sh
mkdir -p dist/VESPERLINE-Windows/cache && cp cache/*.cso dist/VESPERLINE-Windows/cache/
python tools/pack.py      # dist/VESPERLINE.exe with every game file inside
```

Compressing everything takes several minutes the first time. After that only changed files are packed again.

## Build for Android

You also need the Android SDK (build-tools 36.0.0 and platform android-36), and a Java 17 or newer runtime unpacked into `android/dl/jre/x/`.

```sh
mkdir -p android/ndk && python android/tools/ndkget.py android/ndk get   # only the parts of the NDK that are used
bash tools/mkassets.sh                           # smaller textures and models for phones
bash tools/mkso.sh arm64
bash tools/mkso.sh arm                           # for phones with a 32-bit Android
bash tools/mkapk.sh                              # dist/VESPERLINE.apk, signed
```

The first run of `mkapk.sh` creates a signing key in `android/key/`. Keep it and never commit it: Android accepts an update only if it is signed with the same key.

## Where things are

| Path | What it holds |
| --- | --- |
| `src/game.cpp`, `src/ai.cpp`, `src/anim.cpp` | Rules, weapons and upgrades; creatures and squadmates; walking and aiming |
| `src/gfx.cpp`, `src/shaders/` | Direct3D 11 renderer |
| `src/gl/` | OpenGL ES 3 renderer for phones |
| `src/audio.cpp` | Sound and music, made while the game runs |
| `src/models_*.cpp`, `src/mesher.cpp`, `src/bake.cpp` | Every model, described in code and turned into meshes |
| `src/pak.cpp`, `tools/pack.py` | The one-file Windows download |
| `src/android/`, `android/` | Phone start-up, touch and packaging |
| `assets/pack/` | Finished models, textures and skies |
| `tests/` | Scripts that drive the game and save pictures: `vesperline.exe --test tests/play.txt --size 1280 720` |
| `site/` | The web page |

`assets/pack/` can be rebuilt from source with `tools/fetch.py`, `tools/mkbake.sh` and `tools/bakeall.sh`.

## Credits

Code, models, animation, sound and music were made for this game. Surface photos and skies are from [Poly Haven](https://polyhaven.com) (CC0). Phones use the Barlow typeface by Jeremy Tribby (SIL Open Font License, in `android/fonts/OFL.txt`). Image and font reading uses the stb libraries by Sean Barrett (public domain). The headers in `android/inc/` are from the Khronos Group and the ANGLE project under their own licences.
