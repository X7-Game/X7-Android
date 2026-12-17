// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * apps_android - the device's installed apps for the Apps tab: the ones
 * with a launcher activity, their names, their categories and their real
 * icons, and starting them. All of it through JNI from C (jnu.h).
 *
 * Categories, as Daijishou files its apps: the app's own category
 * (ApplicationInfo.category: games, audio, video, images, social, news,
 * maps, productivity, accessibility) plus three of ours. An app of an
 * emulator's recipe (emulators.txt) is an Emulator whatever it says; an app
 * that says nothing is System when the system made it (FLAG_SYSTEM), else
 * Other.
 *
 * The icons are drawn by Android (Drawable.draw into a Bitmap, twice the
 * size, halved here), kept as RGB565 and a 0..32 alpha plane, and cached
 * on disk (cache/tmp/appicons, one file a launcher activity, rewritten
 * when the APK changes): a second start reads them, it does not draw.
 */
#ifndef X7_APPS_ANDROID_H
#define X7_APPS_ANDROID_H

#include <stddef.h>
#include <stdint.h>

/* in the order the tab shows them */
enum {
	AC_EMU, AC_GAMES, AC_AUDIO, AC_VIDEO, AC_IMAGE, AC_SOCIAL, AC_NEWS,
	AC_MAPS, AC_PRODUCTIVITY, AC_ACCESS, AC_SYSTEM, AC_OTHER, AC_COUNT
};

struct aapp {
	char *pkg;		/* "org.ppsspp.ppsspp" */
	char *cls;		/* its launcher activity */
	char label[64];		/* the name the launcher shows */
	char ver[40];		/* PackageInfo.versionName, "" when none */
	unsigned char cat;	/* AC_* */
	unsigned char system;	/* FLAG_SYSTEM */
	unsigned long long apk;	/* ApplicationInfo.sourceDir's size, 0 unknown */
	unsigned stamp;		/* the APK's mtime and size: the icon's key */
	uint64_t key;		/* hash of pkg and cls: the icon's file name */
};

/* the icon's side, in pixels */
#define AAPP_ICON	56

/* Look at the installed apps. The first call, and a call after the set
 * of launcher activities changed, reads them all (names, categories) and
 * sorts them by name; otherwise it only checks the set (one query).
 * 1: the list changed (indexes mean something else now), 0: as it was. */
int apps_android_scan(void);
int apps_android_count(void);
const struct aapp *apps_android_get(int i);
/* the index of the app with this package name, -1 when none */
int apps_android_find(const char *pkg);
/* the app's versionName ("" when none or i is not an app) */
const char *apps_android_version(int i);

/* a requested permission and whether Android grants it to the app */
#define AAPP_PERM_NAME	80
struct aapp_perm {
	char name[AAPP_PERM_NAME];
	unsigned char granted;
};
/* fill out[0..max) with app i's requested permissions and their grant
 * state (PackageInfo.requestedPermissions / requestedPermissionsFlags):
 * the count, or -1 when Android could not be asked */
int apps_android_perms(int i, struct aapp_perm *out, int max);

/* the app's storage: its APK's size (ApplicationInfo.sourceDir, from the
 * scan) and, when StorageStatsManager lets this app read it (needs
 * PACKAGE_USAGE_STATS), the app and data bytes; stats 0: only apk is
 * filled. 0 ok, -1 no such app. */
struct aapp_size {
	unsigned long long apk, app, data;
	int stats;
};
int apps_android_size(int i, struct aapp_size *out);

/* App i's icon: rgb[AAPP_ICON * AAPP_ICON] (RGB565, not premultiplied)
 * and a32[...] (0 clear .. 32 opaque). From the disk cache; when render
 * is set and it is not there, drawn by Android and written to the cache.
 * 0 loaded, 1 not cached (render 0), -1 no icon could be made */
int apps_android_icon(int i, uint16_t *rgb, uint8_t *a32, int render);

/* start app i: 0 Android took the intent, -1 it did not (why is English,
 * for the log) */
int apps_android_launch(int i, char *why, size_t n);
/* Android's own page of the app (permissions, storage, uninstall) */
int apps_android_info(int i);
/* Android's uninstall question for app i (not a system app): 0 shown */
int apps_android_uninstall(int i);

#endif
