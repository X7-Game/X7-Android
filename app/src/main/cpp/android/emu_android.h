// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * emu_android - the emulators on Android: which are installed, and
 * starting a game in one.
 *
 * systems.txt names a system's emulators as tokens:
 *   ra:<core>   RetroArch with that libretro core
 *   sa:<id>     a standalone emulator, <id> a recipe of emulators.txt
 * The recipes (tools/android/emulators.txt, ES-DE's and MainUI's launch
 * rules) say the packages and activities to try, the intent's action,
 * data, extras and flags; /share/system/emulators.txt may add or replace
 * recipes (same format).
 */
#ifndef X7_EMU_ANDROID_H
#define X7_EMU_ANDROID_H

#include <stddef.h>

/* the token's emulator is installed (RetroArch for ra:) */
int  emu_android_installed(const char *token);
/* the package is installed (the list read once, until a refresh) */
int  emu_android_has_package(const char *pkg);
/* the packages installed are looked at again (after a return from a
 * game or from Android's pages: one may have been installed) */
void emu_android_refresh(void);
/* a number that changes when the installed packages do */
unsigned emu_android_stamp(void);
/* main.c: the frontend is in front again (standby.c) */
void android_resumed(void);
/* the package is one of an emulator's recipes (any of its components): the
 * Apps tab files it under Emulators */
int  emu_android_pkg_is_emulator(const char *pkg);
/* the name to show: "RetroArch (fceumm)", "DuckStation" */
void emu_android_name(const char *token, char *dst, size_t n);
/* Start the game file in the token's emulator. 0: the emulator was
 * started; -1: why says what went wrong (translated by the caller). */
int  emu_android_launch(const char *token, const char *file, char *why,
			size_t n);
/* after a launch: wait (taking in Android's events) until the emulator
 * has gone and the frontend is in front again. -1: the emulator never
 * came to the front (Android dropped the start) */
int  emu_android_wait(void);

#endif
