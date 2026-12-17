# X7 Game for Android

The frontend of [X7 Game](https://github.com/MarsInsanity/X7Game), the
lightweight Linux for the R36SX handheld, on Android: its 3D game list of
consoles and cartridges, its Apps and Settings pages (Battery, Storage,
Memory and the rest), the same look and the same buttons, plus the touch
screen.

It is written in C, like the original, which runs on a single 900 MHz
MIPS core with no GPU: a small app, light on memory and storage.

**Status: early.** The frontend starts, draws on wide screens and is
driven by a gamepad or the touch screen. Starting games in the
emulators is the next step. See [docs/PORTING.md](docs/PORTING.md) for
how it works and the plan.

- Android 9 or newer
- RetroArch and the standalone emulators (planned list in
  [docs/PORTING.md](docs/PORTING.md))
- Games in `roms/<system>/` on the storage, with X7 Game's folder names

## Building

```
./gradlew assembleRelease
```

JDK 17+, the Android SDK (platform 35, NDK 27.2.12479018, CMake 3.22.1)
and Python 3.

## Credits and licences

GPL-3.0-or-later, as X7 Game. The frontend is X7 Game's
([UPSTREAM](UPSTREAM) says which version). It carries:

- Roboto, Noto Sans SC, JP, Arabic and Thai glyphs: SIL Open Font
  Licence 1.1 (`app/src/main/cpp/x7/OFL-*.txt`)
- stb_image (Sean Barrett): MIT or public domain
  (`app/src/main/cpp/x7/LICENSE.stb_image`)
- Android's native_app_glue (the NDK): Apache 2.0
