// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * perm_android - the Android permission checks the setup screen needs that
 * the platform layer does not already have (plat.c's plat_storage_ok() and
 * plat_is_home() are the other two).
 *
 * The app has no Java of its own: these call the framework through JNI, as
 * android/plat.c does. Each returns 1 when the permission is granted, 0
 * when it is not (or could not be read).
 */
#ifndef X7_PERM_ANDROID_H
#define X7_PERM_ANDROID_H

/* Modify system settings (WRITE_SETTINGS): Settings.System.canWrite() */
int perm_write_settings_ok(void);
/* Query all packages (QUERY_ALL_PACKAGES): an install-time permission,
 * always granted when the manifest asked for it */
int perm_query_packages_ok(void);

#endif
