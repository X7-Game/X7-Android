// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * jnu - small JNI helpers: the app has no Java code of its own, so every
 * Android service is called from C through the framework's classes.
 *
 * Every helper clears a pending Java exception (logged once) and says so
 * by its return value: NULL, -1 or 0, never a crash. Local references
 * are the caller's to delete; jnu_frame()/jnu_unframe() bound them.
 */
#ifndef X7_JNU_H
#define X7_JNU_H

#include <jni.h>
#include <stddef.h>

/* this thread's env, attached on first use (the frontend's thread is
 * attached for its whole life; others detach themselves) */
JNIEnv *jnu_env(void);
/* the activity (a Context), a global reference */
jobject jnu_activity(void);

/* a pending exception: logged with what, cleared; 1 when there was one */
int jnu_fail(JNIEnv *e, const char *what);

/* a local frame of n references, popped by jnu_unframe */
int jnu_frame(JNIEnv *e, int n);
void jnu_unframe(JNIEnv *e);

jclass jnu_class(JNIEnv *e, const char *name);
jstring jnu_str(JNIEnv *e, const char *s);
/* s into dst (UTF-8, cut to fit); 0 ok, -1 NULL or failed */
int jnu_cstr(JNIEnv *e, jstring s, char *dst, size_t n);

/* method and field lookups that clear their failure (NULL) */
jmethodID jnu_method(JNIEnv *e, jclass c, const char *name, const char *sig);
jmethodID jnu_smethod(JNIEnv *e, jclass c, const char *name, const char *sig);
/* a static int field (a constant), def when it cannot be read */
int jnu_sint(JNIEnv *e, const char *cls, const char *name, int def);

/* context.getSystemService(name), NULL when none */
jobject jnu_service(JNIEnv *e, const char *name);
/* context.getContentResolver() */
jobject jnu_resolver(JNIEnv *e);
/* Uri.parse(s) */
jobject jnu_uri(JNIEnv *e, const char *s);
/* context.startActivity(intent): 0 ok, -1 failed (not found, refused) */
int jnu_start(JNIEnv *e, jobject intent);

#endif
