// SPDX-License-Identifier: GPL-3.0-or-later
#include <jni.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "http_android.h"
#include "jnu.h"

static jobject url_open(JNIEnv *e, const char *url)
{
	jclass c = jnu_class(e, "java/net/URL");
	jmethodID m = c ? jnu_method(e, c, "<init>", "(Ljava/lang/String;)V") : NULL;
	jstring s = jnu_str(e, url);
	jobject u = NULL;
	if (m && s) {
		u = (*e)->NewObject(e, c, m, s);
		if (jnu_fail(e, "URL")) u = NULL;
	}
	if (s) (*e)->DeleteLocalRef(e, s);
	if (c) (*e)->DeleteLocalRef(e, c);
	return u;
}

static jobject connect(JNIEnv *e, const char *url, int timeout,
		       const char *const *headers)
{
	jclass c = jnu_class(e, "java/net/HttpURLConnection");
	/* openConnection is URL's; the rest are the connection's */
	jclass uc = jnu_class(e, "java/net/URL");
	jmethodID open = uc ? jnu_method(e, uc, "openConnection", "()Ljava/net/URLConnection;") : NULL;
	jmethodID ct = jnu_method(e, c, "setConnectTimeout", "(I)V");
	jmethodID rt = jnu_method(e, c, "setReadTimeout", "(I)V");
	jmethodID prop = jnu_method(e, c, "setRequestProperty", "(Ljava/lang/String;Ljava/lang/String;)V");
	jobject u = url_open(e, url), h = NULL;
	if (u && open) {
		h = (*e)->CallObjectMethod(e, u, open);
		if (jnu_fail(e, "openConnection")) h = NULL;
	}
	if (u) (*e)->DeleteLocalRef(e, u);
	if (uc) (*e)->DeleteLocalRef(e, uc);
	if (!h) return NULL;
	if (ct) (*e)->CallVoidMethod(e, h, ct, timeout);
	if (rt) (*e)->CallVoidMethod(e, h, rt, timeout);
	if (headers) {
		for (int i = 0; headers[i] && headers[i + 1]; i += 2) {
			jstring k = jnu_str(e, headers[i]), v = jnu_str(e, headers[i + 1]);
			if (k && v) (*e)->CallVoidMethod(e, h, prop, k, v);
			if (k) (*e)->DeleteLocalRef(e, k);
			if (v) (*e)->DeleteLocalRef(e, v);
		}
	}
	if (jnu_fail(e, "HTTP settings")) {
		(*e)->DeleteLocalRef(e, h); return NULL;
	}
	/* Callers use the concrete class's methods; it is safe to keep it. */
	return h;
}

static int response(JNIEnv *e, jobject h)
{
	jclass c = jnu_class(e, "java/net/HttpURLConnection");
	jmethodID m = jnu_method(e, c, "getResponseCode", "()I");
	int code = -1;
	if (m) { code = (*e)->CallIntMethod(e, h, m); jnu_fail(e, "responseCode"); }
	if (c) (*e)->DeleteLocalRef(e, c);
	return code;
}

static jobject stream(JNIEnv *e, jobject h, int code)
{
	jclass c = jnu_class(e, "java/net/HttpURLConnection");
	jmethodID in = jnu_method(e, c, "getInputStream", "()Ljava/io/InputStream;");
	jmethodID er = jnu_method(e, c, "getErrorStream", "()Ljava/io/InputStream;");
	jobject s = NULL;
	if (in) {
		s = (*e)->CallObjectMethod(e, h, code >= 200 && code < 300 ? in : er);
		jnu_fail(e, "HTTP stream");
	}
	if (c) (*e)->DeleteLocalRef(e, c);
	return s;
}

static void close_http(JNIEnv *e, jobject s, jobject h)
{
	jclass ic = jnu_class(e, "java/io/InputStream");
	jmethodID cm = jnu_method(e, ic, "close", "()V");
	jclass hc = jnu_class(e, "java/net/HttpURLConnection");
	jmethodID dm = jnu_method(e, hc, "disconnect", "()V");
	if (s && cm) (*e)->CallVoidMethod(e, s, cm);
	if (h && dm) (*e)->CallVoidMethod(e, h, dm);
	if (ic) (*e)->DeleteLocalRef(e, ic);
	if (hc) (*e)->DeleteLocalRef(e, hc);
}

int http_android_get(const char *url, const char *const *headers,
		     unsigned char **out, size_t *n, int timeout_ms)
{
	JNIEnv *e = jnu_env();
	jobject h = NULL, s = NULL;
	jbyteArray a;
	jclass ic;
	jmethodID read;
	int code = -1, rc = -1;
	size_t used = 0, cap = 8192;
	unsigned char *b;
	*out = NULL; *n = 0;
#ifdef X7_TEST_SAFE
	TS_SKIP("http GET %.*s", (int)strcspn(url, "?"), url);	/* no query: it may hold a key */
	return -1;
#endif
	if (!e) return -1;
	if (jnu_frame(e, 32)) return -1;
	b = malloc(cap);
	if (!b) goto done;
	h = connect(e, url, timeout_ms, headers);
	if (!h) goto done;
	code = response(e, h);
	s = stream(e, h, code);
	ic = jnu_class(e, "java/io/InputStream");
	read = jnu_method(e, ic, "read", "([B)I");
	if (!s || !read || code < 0) goto done;
	/* one array for the whole read: a new one per iteration filled the
	 * 32-slot local frame when read() returned 0 or failed */
	a = (*e)->NewByteArray(e, 8192);
	if (!a) goto done;
	for (;;) {
		int got;

		got = (*e)->CallIntMethod(e, s, read, a);
		if (jnu_fail(e, "HTTP read")) break;
		if (got < 0) { rc = code; break; }
		if (got == 0) continue;
		if (used + (size_t)got + 1 > cap) {
			unsigned char *nb;
			cap = (used + (size_t)got + 1) * 2;
			if (cap > 256u * 1024 * 1024) break;
			nb = realloc(b, cap);
			if (!nb) break;
			b = nb;
		}
		(*e)->GetByteArrayRegion(e, a, 0, got, (jbyte *)(b + used));
		used += (size_t)got;
	}
	(*e)->DeleteLocalRef(e, a);
	b[used] = 0;
done:
	if (rc == code && code >= 0) { *out = b; *n = used; b = NULL; }
	free(b);
	close_http(e, s, h);
	jnu_unframe(e);
	return rc;
}

static int copy_stream(JNIEnv *e, jobject s, FILE *f, volatile int *cancel,
		       size_t *total)
{
	jclass ic = jnu_class(e, "java/io/InputStream");
	jmethodID read = jnu_method(e, ic, "read", "([B)I");
	unsigned char buf[16384];
	if (!s || !read) return -1;
	for (;;) {
		jbyteArray a = (*e)->NewByteArray(e, sizeof(buf));
		int got;
		if (!a) return -1;
		got = (*e)->CallIntMethod(e, s, read, a);
		if (jnu_fail(e, "download read")) { (*e)->DeleteLocalRef(e, a); return -1; }
		if (got < 0) { (*e)->DeleteLocalRef(e, a); return 0; }
		if (cancel && *cancel) { (*e)->DeleteLocalRef(e, a); return -1; }
		(*e)->GetByteArrayRegion(e, a, 0, got, (jbyte *)buf);
		if (fwrite(buf, 1, (size_t)got, f) != (size_t)got) { (*e)->DeleteLocalRef(e, a); return -1; }
		*total += (size_t)got;
		(*e)->DeleteLocalRef(e, a);
	}
}

int http_android_download(const char *url, const char *dest,
			  const char *const *headers, volatile int *cancel,
			  int timeout_ms)
{
	JNIEnv *e = jnu_env();
	jobject h = NULL, s = NULL;
	FILE *f = NULL;
	int code, rc = -1;
	size_t n = 0;
#ifdef X7_TEST_SAFE
	TS_SKIP("http download %.*s -> %s", (int)strcspn(url, "?"), url, dest);
	return -1;
#endif
	if (!e) return -1;
	if (jnu_frame(e, 32)) return -1;
	h = connect(e, url, timeout_ms, headers);
	if (!h) goto done;
	code = response(e, h);
	if (code < 200 || code >= 300) { rc = code > 0 ? -code : -1; goto done; }
	s = stream(e, h, code);
	f = fopen(dest, "wb");
	if (!f || copy_stream(e, s, f, cancel, &n)) goto done;
	if (fflush(f) || fsync(fileno(f))) goto done;
	rc = n > 0 ? 0 : -1;
done:
	if (f) fclose(f);
	close_http(e, s, h);
	jnu_unframe(e);
	return rc;
}

/* java.util.zip.ZipInputStream: no third-party unzip library or temp ZIP. */
int http_android_zip_entry(const unsigned char *zip, size_t n,
			   const char *entry, const char *dest)
{
	JNIEnv *e = jnu_env();
	jobject bi = NULL, zi = NULL, ent = NULL, is = NULL;
	jclass bc, zc, ec, ic;
	jmethodID ctor, next, name, close, read, cn;
	jbyteArray a = NULL;
	FILE *f = NULL;
	int rc = -1;
	if (!e) return -1;
	if (jnu_frame(e, 32)) return -1;
	bc = jnu_class(e, "java/io/ByteArrayInputStream");
	ctor = jnu_method(e, bc, "<init>", "([B)V");
	a = (*e)->NewByteArray(e, (jsize)n);
	if (!a || !ctor) goto done;
	(*e)->SetByteArrayRegion(e, a, 0, (jsize)n, (const jbyte *)zip);
	bi = (*e)->NewObject(e, bc, ctor, a);
	zc = jnu_class(e, "java/util/zip/ZipInputStream");
	ctor = jnu_method(e, zc, "<init>", "(Ljava/io/InputStream;)V");
	if (!bi || !ctor) goto done;
	zi = (*e)->NewObject(e, zc, ctor, bi);
	ec = jnu_class(e, "java/util/zip/ZipEntry");
	next = jnu_method(e, zc, "getNextEntry", "()Ljava/util/zip/ZipEntry;");
	name = jnu_method(e, ec, "getName", "()Ljava/lang/String;");
	close = jnu_method(e, zc, "close", "()V");
	if (!zi || !next || !name || !close) goto done;
	while ((ent = (*e)->CallObjectMethod(e, zi, next))) {
		char nm[512];
		jstring js = (*e)->CallObjectMethod(e, ent, name);
		if (!js) break;
		jnu_cstr(e, js, nm, sizeof(nm));
		(*e)->DeleteLocalRef(e, js);
		(*e)->DeleteLocalRef(e, ent); ent = NULL;
		if (strcmp(nm, entry)) continue;
		ic = jnu_class(e, "java/io/InputStream");
		read = jnu_method(e, ic, "read", "([B)I");
		/* The ZipInputStream itself is the current entry's stream. */
		is = zi;
		f = fopen(dest, "wb");
		if (!f || copy_stream(e, is, f, NULL, &(size_t){0})) goto done;
		if (!fflush(f) && !fsync(fileno(f))) rc = 0;
		goto done;
	}
done:
	if (f) fclose(f);
	if (rc) unlink(dest);
	if (zi && close) (*e)->CallVoidMethod(e, zi, close);
	jnu_fail(e, "ZIP entry");
	jnu_unframe(e);
	return rc;
}

/* The same entry read straight from an HTTPS ZIP stream. */
int http_android_zip_url_entry(const char *url, const char *entry,
			       const char *dest, volatile int *cancel,
			       int timeout_ms)
{
	JNIEnv *e = jnu_env();
	jobject h = NULL, s = NULL, zi = NULL, ent = NULL;
	jclass zc = NULL, ec = NULL;
	jmethodID ctor, next, name, close;
	int rc = -1;
	FILE *f = NULL;
#ifdef X7_TEST_SAFE
	TS_SKIP("http zip download %.*s", (int)strcspn(url, "?"), url);
	return -1;
#endif
	if (!e) return -1;
	if (jnu_frame(e, 32)) return -1;
	h = connect(e, url, timeout_ms, NULL);
	if (!h) goto done;
	{
		int code = response(e, h);
		if (code < 200 || code >= 300) goto done;
		s = stream(e, h, code);
		if (!s) goto done;
	}
	zc = jnu_class(e, "java/util/zip/ZipInputStream");
	ctor = jnu_method(e, zc, "<init>", "(Ljava/io/InputStream;)V");
	zi = zc && ctor ? (*e)->NewObject(e, zc, ctor, s) : NULL;
	if (!zi) goto done;
	ec = jnu_class(e, "java/util/zip/ZipEntry");
	next = jnu_method(e, zc, "getNextEntry", "()Ljava/util/zip/ZipEntry;");
	name = jnu_method(e, ec, "getName", "()Ljava/lang/String;");
	close = jnu_method(e, zc, "close", "()V");
	if (!next || !name || !close) goto done;
	while ((ent = (*e)->CallObjectMethod(e, zi, next))) {
		char nm[512];
		jstring js = (*e)->CallObjectMethod(e, ent, name);
		if (!js) break;
		jnu_cstr(e, js, nm, sizeof(nm));
		(*e)->DeleteLocalRef(e, js);
		(*e)->DeleteLocalRef(e, ent); ent = NULL;
		if (strcmp(nm, entry)) continue;
		f = fopen(dest, "wb");
		if (!f || copy_stream(e, zi, f, cancel, &(size_t){0})) goto done;
		if (!fflush(f) && !fsync(fileno(f))) rc = 0;
		goto done;
	}
done:
	if (f) fclose(f);
	if (rc) unlink(dest);
	if (zi && close) (*e)->CallVoidMethod(e, zi, close);
	close_http(e, s, h);
	jnu_fail(e, "ZIP url entry");
	jnu_unframe(e);
	return rc;
}
