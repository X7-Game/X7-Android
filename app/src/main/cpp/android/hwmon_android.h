// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * hwmon_android - the battery files that x7-hwmon writes on the handheld,
 * written by the app itself here (batlog.h is the format's contract; the
 * readers in x7/ parse exactly these files).
 */
#ifndef X7_HWMON_ANDROID_H
#define X7_HWMON_ANDROID_H

/* every turn of the event pump: works only when something is due (the
 * battery state every 10 s, a log sample every 300 s), cheap otherwise */
void hwmon_android_tick(void);

/* what is in front of the frontend: ("menu", "menu") the frontend itself,
 * ("emu", "<emulator token>") while a game it started runs */
void hwmon_android_front(const char *kind, const char *name);

/* the files now (going to the background, say) */
void hwmon_android_flush(void);

#endif
