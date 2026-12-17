// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * appsdroid - the Apps tab on Android: the device's own launchable apps
 * (android/apps_android.h), as a grid of their real icons under a row of
 * category chips (Emulators, Games, Audio, ... Other; empty ones are not
 * there), started on A. apps.c hands its tab to these calls when built
 * with X7_ANDROID.
 *
 * Buttons: Left/Right/Up/Down move on the grid; Up from the first row goes
 * to the chips, where Left/Right pick the category and Down (or A) goes
 * back to the grid; L2/R2 pick the category from anywhere; A opens the
 * app; X the options (Open, App Info: Android's page of the app, with its
 * Uninstall and permissions); B goes back to Games.
 *
 * Touch: a tap on a chip picks it, a tap on a tile opens the app, a swipe
 * moves, as everywhere (touch.h).
 */
#ifndef X7_APPSDROID_H
#define X7_APPSDROID_H

#ifdef X7_ANDROID

/* the tab's calls, as apps.h's (0 from draw: nothing to show) */
int  droid_apps_draw(void);
int  droid_apps_key(int k);
int  droid_apps_tick(double dt);
int  droid_apps_modal(void);
int  droid_apps_mode(void);
void droid_apps_close(void);
int  droid_apps_any_visible(void);
/* the apps may have changed (the tab is entered, the language changed):
 * looked at again at the next frame, cheaply when nothing did */
void droid_apps_refresh(void);
/* child mode's rules changed: the grid is made again */
void droid_apps_vis_changed(void);

#endif

#endif
