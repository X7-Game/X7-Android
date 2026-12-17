// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * perm_android - see perm_android.h: the permission checks of the setup
 * screen, through JNI.
 */
#include "jnu.h"
#include "perm_android.h"

/* Settings.System.canWrite(context): the app may change the system
 * settings (the Modify system settings permission, an app-op) */
int perm_write_settings_ok(void)
{
	JNIEnv *e = jnu_env();
	jclass c;
	jmethodID m;
	int ok = 0;

	if (!e || jnu_frame(e, 8))
		return 0;
	c = jnu_class(e, "android/provider/Settings$System");
	m = jnu_smethod(e, c, "canWrite", "(Landroid/content/Context;)Z");
	if (m) {
		ok = (*e)->CallStaticBooleanMethod(e, c, m, jnu_activity());
		if (jnu_fail(e, "canWrite"))
			ok = 0;
	}
	jnu_unframe(e);
	return ok;
}

/* Context.checkSelfPermission("android.permission.QUERY_ALL_PACKAGES"):
 * PackageManager.PERMISSION_GRANTED is 0. The permission has protection
 * level normal: the manifest asks for it and it is granted at install */
int perm_query_packages_ok(void)
{
	JNIEnv *e = jnu_env();
	jclass c;
	jmethodID m;
	int ok = 0;

	if (!e || jnu_frame(e, 16))
		return 0;
	c = jnu_class(e, "android/content/Context");
	m = jnu_method(e, c, "checkSelfPermission",
		       "(Ljava/lang/String;)I");
	if (m) {
		jstring s = jnu_str(e, "android.permission.QUERY_ALL_PACKAGES");

		if (s) {
			ok = (*e)->CallIntMethod(e, jnu_activity(), m, s) == 0;
			if (jnu_fail(e, "checkSelfPermission"))
				ok = 0;
		}
	}
	jnu_unframe(e);
	return ok;
}
