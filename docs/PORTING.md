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
- **Not yet:** anything that needs root or wireless debugging (the owner
  says when).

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
  the page slides, the Shelf view (more spines, longer lines of text) and
  the File Manager (wider panels).
- **Still centred:** the bodies of the Settings and Apps pages, the lists,
  the dialogs (their scrim covers the canvas). They are widened page by
  page.
- **Taller screens** (1:1, the Retroid Pocket's 1240x1080 = 640x556) use
  their height: the header is at the canvas's top and the hints, the
  page dots and the pick's "3/12" at its bottom (`gfx_anchor()`: `GFX_TOP`,
  `GFX_BOTTOM`; the default `GFX_MID` is the page's own place, so every
  module draws as before). The Games carousel, the 3D shelf of the list
  views and every page that draws itself (Battery, Storage ..., the
  dialogs and panels) stay in the page's rows, centred between the two.
  The Settings lists (`wlist.h` `tall`, set by nav.c for a page that is
  only its list) and the list views' rows (`lk_var.ext`) stand at the top
  and take the rows the screen adds (`GFX_EXTRA`): more rows at once. The
  rows above and below the page are filled by `frame.c` (`edge_bands()`:
  the page's first and last row go on) before the UI is drawn. A module
  that draws something at the screen's top or bottom edge does it between
  `gfx_anchor(GFX_TOP / GFX_BOTTOM)` and `gfx_anchor(was)`; `touch_add()`
  takes the anchor's rows into account.
- **The Games views** use the height too: the list views' rows go to just
  above the hints, their shelf (`listview.c`'s `scene_y()`, `foot_y()`)
  starts higher and its front runs down to the hints (`frame.c`
  `edge_bands()` carries the front's last rows below the 3D frame's 480);
  the carousels' middle item grows by up to 15 % and the item, its name
  and the line under it are centred between the header and the dots
  (`scenes.c`, `scene_name_y()`); the Search page has its title, field and
  more result rows at the top and the keyboard (`kbd.c`) at the bottom.
  In the Shelf view (`shelfview.c`) the ledge stays where it is, the shelf
  is lower and its spines are taller. The File Manager has more rows.
- **Not yet taller:** the Apps tab's grid (apps.c) and the pages of the
  Settings that draw themselves keep the 480-row page, centred; the toast
  and the volume pill stay in the page's rows.

At 640x480 the output is pixel-identical to the console's (checked with
the console's test harness).

## Touch

`x7/touch.c`. What is drawn says what a tap on it does (`touch_add()`):
the hints (a tap on `A OPEN` is A), the header's tabs and L/R badges.
Without a region, a swipe moves (one step, more for a long swipe), a long
press is X (the options). The regions follow the frame's dirty rows.

The carousels, the list rows, the Shelf's spines, the Apps tab, the File
Manager's rows and the dialogs are tapped directly. Under a dialog the
page's regions are gone; a tap beside the dialog is B. Without regions so
far: the on-screen keyboard's keys (`kbd.c`) and the List view's rows.

## Systems and emulators

- `tools/android/systems.txt`: every system of MainUI under X7 Game's
  folder names. `nes|famicom|fc`: the folder may have any of these names
  (the first found is used). `snesmsu1@snes`: the system draws another's
  model (the same console). Emulators: `ra:<core>` (RetroArch) and
  `sa:<id>` (a recipe of `emulators.txt`).
- `tools/android/emulators.txt`: the launch recipes (ES-DE's and
  MainUI's rules); `X7Game/system/emulators.txt` on the storage adds or
  replaces recipes.
- `android/emu_android.c`: the installed packages (read again after every
  return), the intent built in C (the game as a path, a `file://` uri or
  a storage document uri), and the wait in the background until the
  frontend is in front again.

## Folders of games

The OS's rule (`games.c` `analyze_folder()`): what a folder inside
`roms/<system>/` holds says what it is. One game and its files (a disc and
its tracks) is that game; several games are a category, a folder that
opens. Android adds one thing: in the systems whose games are a program's
own files (`md_roms()` `ROMS_DIRS`: DOS, ScummVM, EasyRPG, ONScripter, Cave
Story, Wolfenstein 3D, Daphne, American Laser Games, PlayStation 3) such a
folder is one game, and `dir_start()` picks the file that starts it. Delete
takes the whole folder of such a game, saves in it included, and its question
says so. So a folder is a category all the same when nothing in it starts a
program and it holds several whole games (archives, disc images) or only
folders that are games: one stray file beside them must not make them one.

A folder shown as one game can still be several (a menu's batch file beside
them, games one folder deeper), so Delete first goes through all of it
(`dir_sure()`, `count_games()`) and counts what can be a game by itself: a DOS
program (`SETUP.EXE` and the like aside), a system's own mark (`.scummvm`,
`RPG_RT.ldb`, `VSWAP.*`), an archive, a disc or disk image that no playlist
names. There must be exactly one - a DOS program may have one image beside it,
its CD - and no file that neither a program nor a mark beside or above explains.
A folder named for its system (`Keen.pc`, `lair.daphne`) is one game, and so is
a PlayStation 3 disc. All else, and what could not be looked at, is refused: the
text points to the File Manager. `tests/folders_test.c` puts every two kinds of
games into one folder in every way it knows.

A game in a category has its picture in `media/x7/<folders>/` too.

## The File Manager

The console starts `x7-files`, a program of its own. Here `run_app()` calls
`x7files_run()` (`x7files.c`) inside the app, so every start sets its state
anew. The top of its tree is the list of the storages (`plat_volumes()`),
not `/`: an app sees nothing else. There is no PIN; child mode does not
offer it.

`fileops.c` differs in four places: the file is flushed on a thread
(Android calls an app that does not answer for some seconds "not
responding"), a folder is told from one inside it by the kernel's paths (an
app may not look above the storages), a rename that changes only the case
goes by way of `<name>~1` (Android's storage has one name for both), and the
temporary names count up as long as the app runs.

One thing is new for the console too, as the camera and the downloads go on
writing during a move: a move to another storage copies and then deletes, and
now deletes only what it copied. What was added or written meanwhile stays,
with a message (`FO_E_CHANGED`), and a file that took the name of one on its
way is not written over.

## The BIOS checklist

`tools/android/bios.tsv` instead of the console's table: the files of the
RetroArch cores in `systems.txt`, with a tenth column that names the cores.
A row counts when the system's games start with one of them. A file is
looked for in `RetroArch/system/` on the internal storage, then in `bios/`
and `roms/bios/` on the games' storage. Standalone emulators keep theirs
where no other app can look.

## What is left out of the OS

Its files stay in `x7/`, so that a later merge is simple. They are not
built (`CMakeLists.txt`) or not shown (`X7_ANDROID`):

- "Use USB to", Transfer files and the PC remote: Android has its own USB
  file transfer.
- Mono and stereo: the console mixes for its one speaker, Android for its
  own.
- "Hold FN for", "Resume after power off", Reset Game: the console's
  buttons and its emulators' menu.
- PCSX-ReMIPSed, the Neo Geo cache and the ports: the console's emulators.
- Saves in `saves/.folders/`: an Android emulator keeps its saves where it
  wants them.

The Game Switcher is there, but empty: it needs saved positions, and no
Android emulator leaves them where another app can read them.

## Settings on Android

The console's daemons (x7-hwmon) write state files the pages read; the
app writes the same files from Android's data, so the pages stay the
console's:

- **Display** (`android/display_android.c`): brightness and Auto-sleep
  are Android's brightness and screen timeout (Modify system settings is
  asked the first time). Auto-dim is gone (Android dims by itself).
  Light / Dark / **System** (follows Android's dark mode, live).
- **Battery** (`android/hwmon_android.c`): the state, the 24-hour log and
  the use per app, from Android's battery broadcast.
- **Storage**: the card is the device's storage (`/share` is its root;
  the frontend's own files are `X7Game/system`). Categories: Games
  `roms/`, Saves `saves/` and `RetroArch/`, Photos `screenshots/`,
  `DCIM/`, `Pictures/`, Music, Movies, Books, BIOS `bios/`, System
  `X7Game/`, the rest Other. Photos and videos in those folders of
  Android's can be deleted too (`storscan.c` `cat_owns()`).
- **System**: the BIOS checklist, Home screen, Storage access, Swap A and
  B, the Game Switcher (Home button), Android settings; Time & date and
  Developer options open Android's own pages. The console-only rows are
  gone.
- **About**: the device, the app's version, Android's release, the
  storage.

## The plan

1. **Platform** - done.
2. **Systems and emulators** - done; recipes for Azahar-rf, Vita3K-Plus
   and the Arqulation emulators' own packages wait for research.
3. **Touch** - the hints, the tabs, the carousels, the Shelf, every list
   row (rows, toggles, sliders, the theme cards), the Apps grid, the File
   Manager, the dialogs. Still to do: the keyboard's keys, the List view,
   the Storage and Battery pages' own parts.
4. **Settings for Android** - Display, System, About, Storage done;
   Battery in progress; Sound (Android's volume), Memory (what Android
   shows of it) to check.
5. **Apps tab** - Android's launchable apps with their real icons, in
   category chips (`android/apps_android.c`, `x7/appsdroid.c`); done, to be
   checked on the device. The app list is the PackageManager's
   (queryIntentActivities, MAIN + LAUNCHER). A package of an emulator
   recipe is *Emulators*; else ApplicationInfo.category (Games, Audio,
   Video, Images, Social, News, Maps, Productivity, Accessibility); an
   app with none is *System* (FLAG_SYSTEM) or *Other*. The icons are drawn
   by Android into a Bitmap (twice the size, halved in C), kept as RGB565
   plus alpha, and cached in `cache/tmp/appicons`.
6. **Wide pages** - every page's body using the width (to do).
7. **Models** - a console and its media for every system without one,
   one system at a time (the Nintendo 64 first).
8. **Translations** - done: every text of Android's own is in the 15
   languages. A new one is marked `N_()` (`words_android.c`, or beside its
   use), `tools/i18n/extract.py` puts it into `strings.tsv`, and its row
   goes under `# X7 Android: its own texts` in each `assets/i18n/*.tsv`
   (`check.py` names what is missing).

## Building

```
./gradlew assembleRelease        # APK in app/build/outputs/apk/release
```

Needs JDK 17+, the Android SDK (platform 35, NDK 27.2.12479018, CMake
3.22.1) and Python 3 (the assets and the translation tables are made while
building).

The console's test build still works on the vendored sources (on Linux or
WSL), in `app/src/main/cpp/x7`:

```
make host I18N_DIR=../../../../../assets/i18n \
          I18N_GEN=../../../../../tools/i18n/gen.py
```

`X7FE_CANVAS=856x480` gives it a wide canvas. Its scripts take `@x:y` (a
tap) and `~x0:y0:x1:y1` (a swipe) in the page's coordinates. The OS's own
suites (`tests/` in its repository) run on these sources with `X7_SRC` set
to that folder. Android's own tests are `x7/tests/*.sh`: the folders of games
and what Delete takes (`folders_test.sh`), moves while another program writes
(`files_test.sh`), the BIOS checklist, the scraper.
