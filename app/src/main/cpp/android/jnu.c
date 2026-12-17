// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * jnu - see jnu.h.
 */
#include <android_native_app_glue.h>
#include <pthread.h>
#include <string.h>

#include "jnu.h"
#include "plat.h"

static pthread_key_t env_key;
static pthread_once_t key_once = PTHREAD_ONCE_INIT;

/* a thread that attached itself detaches as it ends */
static void detach(void *p)
{
	(void)p;
	if (plat_app)
		(*plat_app->activity->vm)->DetachCurrentThread(
			plat_app->activity->vm);
}

static void make_key(void)
{
	pthread_key_create(&env_key, detach);
}

JNIEnv *jnu_env(void)
{
	JavaVM *vm;
	JNIEnv *e = NULL;

	if (!plat_app)
		return NULL;
	vm = plat_app->activity->vm;
	if ((*vm)->GetEnv(vm, (void **)&e, JNI_VERSION_1_6) == JNI_OK)
		return e;
	if ((*vm)->AttachCurrentThread(vm, &e, NULL) != JNI_OK)
		return NULL;
	pthread_once(&key_once, make_key);
	pthread_setspecific(env_key, e);
	return e;
}

jobject jnu_activity(void)
{
	return plat_app ? plat_app->activity->clazz : NULL;
}

int jnu_fail(JNIEnv *e, const char *what)
{
	if (!(*e)->ExceptionCheck(e))
		return 0;
	plat_log("jni: %s failed:", what);
	(*e)->ExceptionDescribe(e);	/* into logcat */
	(*e)->ExceptionClear(e);
	return 1;
}

int jnu_frame(JNIEnv *e, int n)
{
	return (*e)->PushLocalFrame(e, n) == 0 ? 0 : (jnu_fail(e, "frame"), -1);
}

void jnu_unframe(JNIEnv *e)
{
	(*e)->PopLocalFrame(e, NULL);
}

jclass jnu_class(JNIEnv *e, const char *name)
{
	jclass c = (*e)->FindClass(e, name);

	if (jnu_fail(e, name))
		return NULL;
	return c;
}

jstring jnu_str(JNIEnv *e, const char *s)
{
	jstring j = (*e)->NewStringUTF(e, s ? s : "");

	return jnu_fail(e, "string") ? NULL : j;
}

int jnu_cstr(JNIEnv *e, jstring s, char *dst, size_t n)
{
	const char *c;

	if (n)
		dst[0] = 0;
	if (!s || !n)
		return -1;
	c = (*e)->GetStringUTFChars(e, s, NULL);
	if (!c) {
		jnu_fail(e, "string chars");
		return -1;
	}
	strncpy(dst, c, n - 1);
	dst[n - 1] = 0;
	(*e)->ReleaseStringUTFChars(e, s, c);
	return 0;
}

jmethodID jnu_method(JNIEnv *e, jclass c, const char *name, const char *sig)
{
	jmethodID m;

	if (!c)
		return NULL;
	m = (*e)->GetMethodID(e, c, name, sig);
	return jnu_fail(e, name) ? NULL : m;
}

jmethodID jnu_smethod(JNIEnv *e, jclass c, const char *name, const char *sig)
{
	jmethodID m;

	if (!c)
		return NULL;
	m = (*e)->GetStaticMethodID(e, c, name, sig);
	return jnu_fail(e, name) ? NULL : m;
}

int jnu_sint(JNIEnv *e, const char *cls, const char *name, int def)
{
	jclass c = jnu_class(e, cls);
	jfieldID f;
	int v;

	if (!c)
		return def;
	f = (*e)->GetStaticFieldID(e, c, name, "I");
	if (jnu_fail(e, name)) {
		(*e)->DeleteLocalRef(e, c);
		return def;
	}
	v = (*e)->GetStaticIntField(e, c, f);
	(*e)->DeleteLocalRef(e, c);
	return v;
}

jobject jnu_service(JNIEnv *e, const char *name)
{
	jobject act = jnu_activity();
	jclass c = jnu_class(e, "android/content/Context");
	jmethodID m = jnu_method(e, c, "getSystemService",
				 "(Ljava/lang/String;)Ljava/lang/Object;");
	jstring s = jnu_str(e, name);
	jobject o = NULL;

	if (m && s) {
		o = (*e)->CallObjectMethod(e, act, m, s);
		if (jnu_fail(e, name))
			o = NULL;
	}
	if (s)
		(*e)->DeleteLocalRef(e, s);
	if (c)
		(*e)->DeleteLocalRef(e, c);
	return o;
}

jobject jnu_resolver(JNIEnv *e)
{
	jclass c = jnu_class(e, "android/content/Context");
	jmethodID m = jnu_method(e, c, "getContentResolver",
				 "()Landroid/content/ContentResolver;");
	jobject o = NULL;

	if (m) {
		o = (*e)->CallObjectMethod(e, jnu_activity(), m);
		if (jnu_fail(e, "getContentResolver"))
			o = NULL;
	}
	if (c)
		(*e)->DeleteLocalRef(e, c);
	return o;
}

jobject jnu_uri(JNIEnv *e, const char *s)
{
	jclass c = jnu_class(e, "android/net/Uri");
	jmethodID m = jnu_smethod(e, c, "parse",
				  "(Ljava/lang/String;)Landroid/net/Uri;");
	jstring js = jnu_str(e, s);
	jobject o = NULL;

	if (m && js) {
		o = (*e)->CallStaticObjectMethod(e, c, m, js);
		if (jnu_fail(e, "Uri.parse"))
			o = NULL;
	}
	if (js)
		(*e)->DeleteLocalRef(e, js);
	if (c)
		(*e)->DeleteLocalRef(e, c);
	return o;
}

int jnu_start(JNIEnv *e, jobject intent)
{
	jclass c = jnu_class(e, "android/content/Context");
	jmethodID m = jnu_method(e, c, "startActivity",
				 "(Landroid/content/Intent;)V");
	int rc = -1;

#ifdef X7_TEST_SAFE
	/* every launch of an emulator, a port, an Android app, Android's
	 * settings or the uninstaller */
	TS_SKIP("startActivity (intent)");
	if (c)
		(*e)->DeleteLocalRef(e, c);
	return -1;
#endif
	if (m && intent) {
		(*e)->CallVoidMethod(e, jnu_activity(), m, intent);
		rc = jnu_fail(e, "startActivity") ? -1 : 0;
	}
	if (c)
		(*e)->DeleteLocalRef(e, c);
	return rc;
}
