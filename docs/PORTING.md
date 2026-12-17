# Porting X7 Game's frontend to Android

How the frontend of [X7 Game](https://github.com/MarsInsanity/X7Game) runs
on Android, what was decided, and what is still to do.

## Decisions (the owner's)

- **C only.** A `NativeActivity` with `android:hasCode="false"`: no Java or
  Kotlin of its own. Android's services are called from C through JNI
  (`app/src/main/cpp/android/jnu.c`).
- **Android 9 (API 28) and newer.** Target API 35.
- **Wide screens use their width** (the canvas, below), from the start.
- **ROM folders keep X7 Game's (RecalBox) names**, under `roms/` on the
  storage.
- **Local builds are allowed** for checking; releases are built by GitHub
  Actions.
- **Not yet:** anything that needs root or wireless debugging, and testing
  on a device over ADB (the owner says when).

## How it fits together

```
app/src/main/cpp/
  x7/        the console's frontend, vendored (UPSTREAM says from where),
             changed only where Android needs it (#ifdef X7_ANDROID) and
             for the canvas and touch, which the console's test build
             exercises too
  android/   the platform layer: the activity and its life (plat.c), the
             window (fb_android.c), the buttons and the touch screen
             (input_android.c), JNI helpers (jnu.c)
tools/android/mkassets.py   the APK's assets (models, sounds, licences)
```

- **The loop** is the console's: `main.c` runs on native_app_glue's
  thread. `input_poll()` takes in Android's events while it waits; when
  the activity is in the background, `standby_hold()` sleeps until it is
  back, as the console's standby does.
- **The paths** stay the console's (`/share`, `/run`, `/boot`,
  `/usr/share/x7game`); `path_of()` maps them (`plat_path()`):
  - `/share/roms` -> `<storage>/roms`
  - `/share/...` -> `<storage>/X7Game/...` (saves, settings, logs)
  - `/usr/share/x7game/...` -> the app's files (the extracted assets)
  - `/run`, `/tmp` -> the app's cache; `/boot` -> the app's files
- **The assets**: the models, sounds and licences are extracted once per
  build (1.5 MB). The glyph tables (5.6 MB) are stored uncompressed in
  the APK and mapped from it; the native library is not extracted either.
- **Sound**: AAudio, opened when a sound plays, closed after 3 s of
  silence (the console's card logic).

## The canvas (wide and tall screens)

The console draws a 640x480 frame. Here the frame is the *canvas*: 480
rows and as wide as the screen's shape (16:9 is 856x480), or 640 wide and
taller on a screen narrower than 4:3. The window's buffers are that size
in RGB565, and Android's compositor stretches them to the screen, so the
look stays the console's: low resolution, 16-bit colour, 3D at half size.

`gfx.h` explains it. In short:

- The console's 640x480 page sits in the canvas's middle. `gfx_hi[y][x]`
  with `0 <= x < 640` is that page, so every page draws as before.
- The margins are `x < 0` and `x >= 640` (`GFX_X0` .. `GFX_X1`). A page
  that knows the canvas draws there; every redrawn row's margins get the
  page colour anyway (the 3D buffer is cleared across the whole width).
- **Already wide:** the 3D (the carousels show more systems), the header
  (tabs at the left edge, status at the right), the hints, the page dots,
  the page slides.
- **Still centred:** the bodies of the Settings and Apps pages, the lists,
  the dialogs. They are widened page by page.
- **Taller screens** (1:1, the Retroid Pocket's 1240x1080) get bars above
  and below in the page colour for now.

At 640x480 the output is pixel-identical to the console's (checked with
the console's test harness).

## Touch

`x7/touch.c`. What is drawn says what a tap on it does (`touch_add()`):
the hints (a tap on `A OPEN` is A), the header's tabs and L/R badges.
Without a region, a swipe moves (one step, more for a long swipe), a long
press is X (the options). The regions follow the frame's dirty rows.

Next: rows of lists, the carousel's items, the keyboard's keys, the
sliders and the dialogs' buttons, so every page is used directly.

## The plan

1. **Platform** - done: the activity, the window, buttons, touch basics,
   sound, the paths, the assets, the storage permission.
2. **Systems and emulators** - MainUI's systems with X7 Game's folder
   names; the emulators of the owner's list started by Android intents
   (RetroArch and its cores, the standalone emulators).
3. **Touch everywhere** - every page used directly by the finger.
4. **Settings for Android** - Battery, Storage and Memory on Android's
   data; Light / Dark / System; brightness, volume, the home app, the
   storage access, Android's own pages where they do the job.
5. **Wide pages** - every page's body using the width.
6. **Models** - a console and its media for every system without one,
   following `assets/models/README.md`, two models at a time.

## Building

```
./gradlew assembleRelease        # APK in app/build/outputs/apk/release
```

Needs JDK 17+, the Android SDK (platform 35, NDK 27.2.12479018, CMake
3.22.1) and Python 3 (the assets and the translation tables are made while
building).

The console's test build still works on the vendored sources (on Linux or
WSL): `make host` in `app/src/main/cpp/x7`, with `X7FE_CANVAS=856x480` for a
wide canvas. Its scripts take `@x:y` (a tap) and `~x0:y0:x1:y1` (a swipe)
in the page's coordinates.
