// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * plat - X7 Android's platform layer: what the frontend (x7/, built with
 * X7_ANDROID) gets from Android instead of the handheld's Linux.
 *
 * The frontend runs as it does on the console: its own main loop on its
 * own thread (native_app_glue's), drawing into its canvas (gfx.h). This
 * layer gives it the window (fb_android.c), the buttons and the touch
 * screen (input_android.c), the activity's life (paused, resumed, the
 * window coming and going) and the Android services it needs, called
 * through JNI from C (jni.c): no Java code of its own (hasCode=false).
 */
#ifndef X7_PLAT_H
#define X7_PLAT_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

struct android_app;

/* --------------------------------------------------------- the activity */

extern struct android_app *plat_app;

/* Take in what Android sent (the activity's commands, the input events)
 * for up to timeout_ms (-1: until something comes, 0: what is there).
 * Returns 1 when something was taken in. Called by input_poll() and
 * standby_hold(), so the frontend's loop is the only one. */
int  plat_pump(int timeout_ms);
/* the activity is in front with its window: frames are drawn */
int  plat_visible(void);
/* bumped every time the window (or its size) changes: the next frame is
 * a whole one */
extern unsigned plat_window_gen;
/* the screen's size in pixels (the window's), 0 when there is none */
void plat_window_size(int *w, int *h);

/* ------------------------------------------------------------ the paths */

/*
 * The frontend's absolute paths (games.h path_of()) are mapped onto
 * Android's directories:
 *   /share/...                   the game card: the storage itself
 *                                (<storage>/roms the games)
 *   /share/system/...            the frontend's files: <storage>/X7Game/system
 *   /usr/share/x7game/...        the app's assets, extracted (files/usr)
 *   /run/..., /tmp/...           the app's cache (cache/run, cache/tmp)
 *   /boot/x7game/...             the app's own settings (files/boot)
 *   /proc, /sys, /dev            themselves
 */
void plat_path(char *dst, size_t n, const char *path);
const char *plat_files_dir(void);	/* the app's internal files */
const char *plat_cache_dir(void);
const char *plat_storage_dir(void);	/* <storage>: /storage/emulated/0 */

/* An asset stored uncompressed in the APK ("x7f/NotoSansSC.x7f"), mapped
 * read-only where it lies: no copy on the storage. NULL when it is not
 * there or compressed. plat_asset_munmap() takes what it gave. */
const void *plat_asset_mmap(const char *name, size_t *len);
void plat_asset_munmap(const void *p, size_t len);

/* the frontend may read and write the shared storage (All files access,
 * or the storage permission before Android 11) */
int  plat_storage_ok(void);
/* the frontend's folder on the storage (X7Game/system), made once the
 * access is there */
void plat_share_dirs(void);
/* the volumes the games can be on: [0] the internal storage, then each
 * removable one (/storage/<id>); how many */
int plat_volumes(char paths[][128], int max);
/* the owner's choice: "auto", "internal" or a volume's path; set: 0 saved
 * (the storage root follows at once), -1 not */
void plat_volume_get(char *dst, size_t n);
int plat_volume_set(const char *choice);
/* bumped each time the storage root moved, or files on it were changed by
 * hand (plat_storage_changed()): the games are to be read again */
unsigned plat_volume_gen(void);
void plat_storage_changed(void);
/* Android 12+'s wallpaper colour (Material You) as RGB565: 0, -1 none */
int plat_material_accent(uint16_t *rgb565);
/* ask for it: All files access's page in Android's Settings (11+), the
 * permission dialog before; the answer is seen on the next resume */
void plat_storage_ask(void);

/* --------------------------------------------------------- the services */

int  plat_sdk(void);			/* Build.VERSION.SDK_INT */
/* "<maker> <model>" (Build.MANUFACTURER, Build.MODEL), and
 * "Android <release>" */
void plat_device(char *model, size_t mn, char *android, size_t an);
/* the app's versionName ("0.1.42") */
void plat_app_version(char *dst, size_t n);
/* the system's night mode (Settings > Display > Theme: System) */
int  plat_night(void);
/* the media volume, 0..100 */
int  plat_volume_pct(void);
void plat_set_volume_pct(int pct);
/* the screen brightness, 0..100 (-1: Android's automatic brightness) */
int  plat_brightness_pct(void);
/* 0 ok, -1 the app may not (Modify system settings is off: asked) */
int  plat_set_brightness_pct(int pct);
/* Android's screen timeout (Settings > Display), seconds; 0 never (as
 * long as Android allows), -1 unknown; the set asks as brightness does */
int  plat_screen_timeout_s(void);
int  plat_set_screen_timeout_s(int s);
/* the screen stays on while the activity is in front, whatever the timeout
 * (the main loop's thread only: the activity must be there) */
void plat_keep_screen_on(int on);

/* The battery (the sticky ACTION_BATTERY_CHANGED): percent, charging,
 * plugged, temperature in 0.1 C, voltage in mV; -1 unknown. */
struct plat_battery {
	int pct, charging, plugged, temp_dc, mv, health;
};
int  plat_battery(struct plat_battery *b);

/* X7 Game is Android's home app now (the HOME intent resolves to it) */
int  plat_is_home(void);

/* open one of Android's own pages: an action of android.provider.Settings
 * ("android.settings.WIFI_SETTINGS"), with the app's package as data when
 * pkg_data */
int  plat_open_settings(const char *action, int pkg_data);

/* ------------------------------------------------------- the C library */

/* it has no explicit_bzero(): a memset the compiler may not leave out */
static inline void explicit_bzero(void *p, size_t n)
{
	memset(p, 0, n);
	__asm__ __volatile__("" : : "r" (p) : "memory");
}

/* ------------------------------------------------------------ the log */

void plat_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

#endif
