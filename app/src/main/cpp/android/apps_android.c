// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * apps_android - see apps_android.h.
 */
#include <android/bitmap.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#include "apps_android.h"
#include "emu_android.h"
#include "jnu.h"
#include "plat.h"

#define APPS_MAX	600
#define ICON_DIR	"/tmp/appicons"
#define ICON_MAGIC	"X7IC"
#define ICON_VER	1
#define PX		(AAPP_ICON * AAPP_ICON)
#define FLAG_SYSTEM	0x1
#define FLAG_IS_GAME	0x02000000	/* deprecated, but old apps still say it */
#define NEW_TASK	0x10000000
#define RESET_TASK	0x00200000

static struct aapp *list;
static int nlist;
static unsigned list_hash;

/* ------------------------------------------------------------- helpers */

/* a UTF-8 string into dst, cut at a character */
static void copy_utf8(char *dst, size_t n, const char *s)
{
	size_t l = strlen(s);

	if (l >= n) {
		l = n - 1;
		while (l && ((unsigned char)s[l] & 0xC0) == 0x80)
			l--;
	}
	memcpy(dst, s, l);
	dst[l] = 0;
}

static uint64_t fnv64(const char *a, const char *b)
{
	uint64_t h = 1469598103934665603ULL;
	const unsigned char *s;

	for (s = (const unsigned char *)a; *s; s++)
		h = (h ^ *s) * 1099511628211ULL;
	h = (h ^ '/') * 1099511628211ULL;
	for (s = (const unsigned char *)b; *s; s++)
		h = (h ^ *s) * 1099511628211ULL;
	return h;
}

/* the object's String field into dst, 0 ok */
static int sfield(JNIEnv *e, jobject o, jfieldID f, char *dst, size_t n)
{
	jstring s = f && o ? (*e)->GetObjectField(e, o, f) : NULL;
	int rc = jnu_cstr(e, s, dst, n);

	if (s)
		(*e)->DeleteLocalRef(e, s);
	return rc;
}

static int cmp_app(const void *x, const void *y)
{
	const struct aapp *a = x, *b = y;
	int c = strcasecmp(a->label, b->label);

	return c ? c : strcmp(a->pkg, b->pkg);
}

static int cat_of(const char *pkg, int flags, int category)
{
	if (emu_android_pkg_is_emulator(pkg))
		return AC_EMU;
	/* ApplicationInfo.CATEGORY_*: 0 game, 1 audio, 2 video, 3 image,
	 * 4 social, 5 news, 6 maps, 7 productivity, 8 accessibility; -1 none */
	switch (category) {
	case 0: return AC_GAMES;
	case 1: return AC_AUDIO;
	case 2: return AC_VIDEO;
	case 3: return AC_IMAGE;
	case 4: return AC_SOCIAL;
	case 5: return AC_NEWS;
	case 6: return AC_MAPS;
	case 7: return AC_PRODUCTIVITY;
	case 8: return AC_ACCESS;
	}
	if (flags & FLAG_IS_GAME)
		return AC_GAMES;
	return flags & FLAG_SYSTEM ? AC_SYSTEM : AC_OTHER;
}

static void free_list(struct aapp *l, int n)
{
	int i;

	for (i = 0; i < n; i++) {
		free(l[i].pkg);
		free(l[i].cls);
	}
	free(l);
}

/* ---------------------------------------------------------------- scan */

struct jids {
	jclass cc, pmc, lc, ric, aic, apc, csc, pic;
	jmethodID gpm, gpn, qia, size, get, load_label, to_string, get_pi;
	jfieldID f_ai, f_pkg, f_name, f_exported, f_appinfo, f_flags, f_cat,
		 f_src, f_ver;
};

static int jids_get(JNIEnv *e, struct jids *j)
{
	memset(j, 0, sizeof(*j));
	j->cc = jnu_class(e, "android/content/Context");
	j->pmc = jnu_class(e, "android/content/pm/PackageManager");
	j->lc = jnu_class(e, "java/util/List");
	j->ric = jnu_class(e, "android/content/pm/ResolveInfo");
	j->aic = jnu_class(e, "android/content/pm/ActivityInfo");
	j->apc = jnu_class(e, "android/content/pm/ApplicationInfo");
	j->csc = jnu_class(e, "java/lang/CharSequence");
	j->pic = jnu_class(e, "android/content/pm/PackageInfo");
	if (!j->cc || !j->pmc || !j->lc || !j->ric || !j->aic || !j->apc ||
	    !j->csc || !j->pic)
		return -1;
	j->gpm = jnu_method(e, j->cc, "getPackageManager",
			    "()Landroid/content/pm/PackageManager;");
	j->gpn = jnu_method(e, j->cc, "getPackageName",
			    "()Ljava/lang/String;");
	j->qia = jnu_method(e, j->pmc, "queryIntentActivities",
		"(Landroid/content/Intent;I)Ljava/util/List;");
	j->size = jnu_method(e, j->lc, "size", "()I");
	j->get = jnu_method(e, j->lc, "get", "(I)Ljava/lang/Object;");
	j->load_label = jnu_method(e, j->ric, "loadLabel",
		"(Landroid/content/pm/PackageManager;)Ljava/lang/CharSequence;");
	j->to_string = jnu_method(e, j->csc, "toString",
				  "()Ljava/lang/String;");
	j->get_pi = jnu_method(e, j->pmc, "getPackageInfo",
		"(Ljava/lang/String;I)Landroid/content/pm/PackageInfo;");
	j->f_ai = (*e)->GetFieldID(e, j->ric, "activityInfo",
				   "Landroid/content/pm/ActivityInfo;");
	j->f_pkg = (*e)->GetFieldID(e, j->aic, "packageName",
				    "Ljava/lang/String;");
	j->f_name = (*e)->GetFieldID(e, j->aic, "name", "Ljava/lang/String;");
	j->f_exported = (*e)->GetFieldID(e, j->aic, "exported", "Z");
	j->f_appinfo = (*e)->GetFieldID(e, j->aic, "applicationInfo",
					"Landroid/content/pm/ApplicationInfo;");
	j->f_flags = (*e)->GetFieldID(e, j->apc, "flags", "I");
	j->f_cat = (*e)->GetFieldID(e, j->apc, "category", "I");
	j->f_src = (*e)->GetFieldID(e, j->apc, "sourceDir",
				    "Ljava/lang/String;");
	j->f_ver = (*e)->GetFieldID(e, j->pic, "versionName",
				    "Ljava/lang/String;");
	if (jnu_fail(e, "apps ids") || !j->gpm || !j->gpn || !j->qia ||
	    !j->size || !j->get || !j->load_label || !j->to_string ||
	    !j->get_pi || !j->f_ai || !j->f_pkg || !j->f_name ||
	    !j->f_exported || !j->f_appinfo || !j->f_flags || !j->f_cat ||
	    !j->f_src || !j->f_ver)
		return -1;
	return 0;
}

/* the launcher activities, as the PackageManager lists them */
static jobject query_launchers(JNIEnv *e, const struct jids *j, jobject pm)
{
	jclass ic = jnu_class(e, "android/content/Intent");
	jmethodID ctor = jnu_method(e, ic, "<init>", "(Ljava/lang/String;)V");
	jmethodID addc = jnu_method(e, ic, "addCategory",
		"(Ljava/lang/String;)Landroid/content/Intent;");
	jobject in, list2;

	if (!ctor || !addc)
		return NULL;
	in = (*e)->NewObject(e, ic, ctor,
			     jnu_str(e, "android.intent.action.MAIN"));
	if (!in || jnu_fail(e, "intent"))
		return NULL;
	(*e)->CallObjectMethod(e, in, addc,
			       jnu_str(e, "android.intent.category.LAUNCHER"));
	list2 = (*e)->CallObjectMethod(e, pm, j->qia, in, 0);
	if (jnu_fail(e, "queryIntentActivities"))
		return NULL;
	return list2;
}

int apps_android_scan(void)
{
	JNIEnv *e = jnu_env();
	struct jids j;
	jobject pm, lst;
	char self[160], pkg[200], cls[300];
	char **tp = NULL, **tc = NULL;
	int *ti = NULL;
	struct aapp *nl = NULL;
	int n, i, nt = 0, nn = 0, changed = 0;
	unsigned h = 2166136261u;

	if (!e || jnu_frame(e, 64))
		return 0;
	if (jids_get(e, &j))
		goto out;
	pm = (*e)->CallObjectMethod(e, jnu_activity(), j.gpm);
	if (!pm || jnu_fail(e, "getPackageManager"))
		goto out;
	{
		jstring s = (*e)->CallObjectMethod(e, jnu_activity(), j.gpn);

		if (jnu_fail(e, "getPackageName") || jnu_cstr(e, s, self,
							      sizeof(self)))
			self[0] = 0;
	}
	lst = query_launchers(e, &j, pm);
	if (!lst)
		goto out;
	n = (*e)->CallIntMethod(e, lst, j.size);
	if (jnu_fail(e, "list size") || n < 0)
		goto out;
	if (n > APPS_MAX)
		n = APPS_MAX;
	tp = calloc((size_t)(n ? n : 1), sizeof(*tp));
	tc = calloc((size_t)(n ? n : 1), sizeof(*tc));
	ti = calloc((size_t)(n ? n : 1), sizeof(*ti));
	if (!tp || !tc || !ti)
		goto out;

	/* pass 1: who they are (cheap): this app is not one of them */
	for (i = 0; i < n; i++) {
		jobject ri, ai;
		const char *c;

		/* a failed push leaves no inner frame: leave the outer one
		 * alone and stop, never pop a frame that was not pushed */
		if (jnu_frame(e, 16))
			break;
		ri = (*e)->CallObjectMethod(e, lst, j.get, i);
		ai = ri ? (*e)->GetObjectField(e, ri, j.f_ai) : NULL;
		if (ai && (*e)->GetBooleanField(e, ai, j.f_exported) &&
		    !sfield(e, ai, j.f_pkg, pkg, sizeof(pkg)) &&
		    !sfield(e, ai, j.f_name, cls, sizeof(cls)) &&
		    strcmp(pkg, self)) {
			tp[nt] = strdup(pkg);
			tc[nt] = strdup(cls);
			ti[nt] = i;
			if (tp[nt] && tc[nt]) {
				for (c = tp[nt]; *c; c++)
					h = (h ^ (unsigned char)*c) * 16777619u;
				h = (h ^ '/') * 16777619u;
				for (c = tc[nt]; *c; c++)
					h = (h ^ (unsigned char)*c) * 16777619u;
				nt++;
			} else {
				free(tp[nt]);
				free(tc[nt]);
			}
		}
		jnu_unframe(e);
		if (jnu_fail(e, "launcher entry"))
			continue;
	}
	if (nlist && nt == nlist && h == list_hash)
		goto out;		/* the same set */
	if (!nlist && !nt && list_hash == 1)
		goto out;		/* still none */

	/* pass 2: the names, the categories, the flags */
	nl = calloc((size_t)(nt ? nt : 1), sizeof(*nl));
	if (!nl)
		goto out;
	for (i = 0; i < nt; i++) {
		jobject ri, ai, app;
		jstring ls, so;
		struct aapp *a = &nl[nn];
		struct stat sb;
		char src[300];
		int flags = 0, cat = -1;

		/* a failed push leaves no inner frame: leave the outer one
		 * alone and stop, never pop a frame that was not pushed */
		if (jnu_frame(e, 32))
			break;
		ri = (*e)->CallObjectMethod(e, lst, j.get, ti[i]);
		ai = ri ? (*e)->GetObjectField(e, ri, j.f_ai) : NULL;
		app = ai ? (*e)->GetObjectField(e, ai, j.f_appinfo) : NULL;
		a->label[0] = 0;
		a->ver[0] = 0;
		a->apk = 0;
		src[0] = 0;
		if (ri) {
			ls = (*e)->CallObjectMethod(e, ri, j.load_label, pm);
			if (!jnu_fail(e, "loadLabel") && ls) {
				jstring ts = (*e)->CallObjectMethod(e, ls,
							j.to_string);

				if (jnu_fail(e, "label") ||
				    jnu_cstr(e, ts, a->label, sizeof(a->label)))
					a->label[0] = 0;
				if (ts)
					(*e)->DeleteLocalRef(e, ts);
			}
		}
		if (app) {
			flags = (*e)->GetIntField(e, app, j.f_flags);
			cat = (*e)->GetIntField(e, app, j.f_cat);
			so = (*e)->GetObjectField(e, app, j.f_src);
			if (jnu_cstr(e, so, src, sizeof(src)))
				src[0] = 0;
		}
		/* the version the app shows (versionName), asked for once here */
		{
			jstring sp = jnu_str(e, tp[i]);
			jobject pi = sp && j.get_pi ?
				(*e)->CallObjectMethod(e, pm, j.get_pi, sp, 0) :
				NULL;
			jstring vn;

			if (jnu_fail(e, "getPackageInfo") || !pi) {
				a->ver[0] = 0;
			} else {
				vn = (jstring)(*e)->GetObjectField(e, pi,
								   j.f_ver);
				if (jnu_fail(e, "versionName") ||
				    jnu_cstr(e, vn, a->ver, sizeof(a->ver)))
					a->ver[0] = 0;
				if (vn)
					(*e)->DeleteLocalRef(e, vn);
			}
			if (pi)
				(*e)->DeleteLocalRef(e, pi);
			if (sp)
				(*e)->DeleteLocalRef(e, sp);
		}
		jnu_fail(e, "app info");
		jnu_unframe(e);
		if (!a->label[0])
			copy_utf8(a->label, sizeof(a->label), tp[i]);
		a->pkg = tp[i];
		a->cls = tc[i];
		tp[i] = tc[i] = NULL;
		a->cat = (unsigned char)cat_of(a->pkg, flags, cat);
		a->system = (flags & FLAG_SYSTEM) != 0;
		a->key = fnv64(a->pkg, a->cls);
		a->stamp = 0;
		if (src[0] && !stat(src, &sb)) {
			a->stamp = (unsigned)sb.st_mtime ^
				   ((unsigned)sb.st_size * 2654435761u);
			if (sb.st_size > 0)
				a->apk = (unsigned long long)sb.st_size;
		}
		nn++;
	}
	qsort(nl, (size_t)nn, sizeof(*nl), cmp_app);
	free_list(list, nlist);
	list = nl;
	nlist = nn;
	nl = NULL;
	list_hash = nt || nn ? h : 1;
	changed = 1;
	plat_log("x7fe: apps: %d launchable apps", nlist);
out:
	if (nl)
		free_list(nl, nn);
	for (i = 0; tp && i < nt; i++) {
		free(tp[i]);
		free(tc[i]);
	}
	free(tp);
	free(tc);
	free(ti);
	jnu_unframe(e);
	if (changed) {
		/* the icon files of apps that are gone go with them */
		char dir[600];
		DIR *d;
		struct dirent *de;

		plat_path(dir, sizeof(dir), ICON_DIR);
		d = opendir(dir);
		while (d && (de = readdir(d))) {
			unsigned long long k;
			char tail;
			int m;

			if (sscanf(de->d_name, "%16llx.i%c", &k, &tail) != 2 ||
			    tail != 'c' || strlen(de->d_name) != 19)
				continue;
			for (m = 0; m < nlist; m++)
				if (list[m].key == k)
					break;
			if (m == nlist) {
				char path[700];

				snprintf(path, sizeof(path), "%s/%s", dir,
					 de->d_name);
				unlink(path);
			}
		}
		if (d)
			closedir(d);
	}
	return changed;
}

int apps_android_count(void)
{
	return nlist;
}

const struct aapp *apps_android_get(int i)
{
	return i >= 0 && i < nlist ? &list[i] : NULL;
}

int apps_android_find(const char *pkg)
{
	int i;

	if (!pkg || !*pkg)
		return -1;
	for (i = 0; i < nlist; i++)
		if (list[i].pkg && !strcmp(list[i].pkg, pkg))
			return i;
	return -1;
}

const char *apps_android_version(int i)
{
	const struct aapp *a = apps_android_get(i);

	return a ? a->ver : "";
}

/* --------------------------------------------------------------- icons */

static void icon_path(const struct aapp *a, char *dst, size_t n)
{
	char dir[600];

	plat_path(dir, sizeof(dir), ICON_DIR);
	snprintf(dst, n, "%s/%016llx.ic", dir, (unsigned long long)a->key);
}

/* header: "X7IC", version, side, flags (1: opaque, no alpha plane), a pad,
 * the APK's stamp. A broken file must not leave a caller's slot half painted:
 * gather the planes here, hand them over only once the whole file checks out */
static int cache_read(const struct aapp *a, uint16_t *rgb, uint8_t *a32)
{
	unsigned char h[12];
	uint16_t trgb[PX];
	uint8_t ta32[PX];
	char path[700];
	FILE *f;
	unsigned st;
	int ok = 0;

	icon_path(a, path, sizeof(path));
	f = fopen(path, "re");
	if (!f)
		return -1;
	if (fread(h, 1, sizeof(h), f) == sizeof(h) &&
	    !memcmp(h, ICON_MAGIC, 4) && h[4] == ICON_VER &&
	    h[5] == AAPP_ICON) {
		memcpy(&st, h + 8, 4);
		if (st == a->stamp &&
		    fread(trgb, 2, PX, f) == PX &&
		    ((h[6] & 1) ? (memset(ta32, 32, PX), 1) :
				  fread(ta32, 1, PX, f) == PX)) {
			memcpy(rgb, trgb, sizeof(trgb));
			memcpy(a32, ta32, sizeof(ta32));
			ok = 1;
		}
	}
	fclose(f);
	return ok ? 0 : -1;
}

static void cache_write(const struct aapp *a, const uint16_t *rgb,
			const uint8_t *a32)
{
	unsigned char h[12] = { 'X', '7', 'I', 'C', ICON_VER, AAPP_ICON };
	char path[700], dir[600];
	int i, opaque = 1;
	FILE *f;

	for (i = 0; i < PX; i++)
		if (a32[i] != 32) {
			opaque = 0;
			break;
		}
	h[6] = (unsigned char)opaque;
	memcpy(h + 8, &a->stamp, 4);
	plat_path(dir, sizeof(dir), ICON_DIR);
	mkdir(dir, 0755);
	icon_path(a, path, sizeof(path));
	f = fopen(path, "we");
	if (!f)
		return;
	if (fwrite(h, 1, sizeof(h), f) != sizeof(h) ||
	    fwrite(rgb, 2, PX, f) != PX ||
	    (!opaque && fwrite(a32, 1, PX, f) != PX)) {
		fclose(f);
		unlink(path);
		return;
	}
	fclose(f);
}

/* the 2 x 2 blocks of an RGBA_8888 bitmap (premultiplied) of 2*AAPP_ICON
 * a side, averaged into the icon's pixels */
static void downsample(const uint8_t *px, unsigned stride, uint16_t *rgb,
		       uint8_t *a32)
{
	int x, y;

	for (y = 0; y < AAPP_ICON; y++)
		for (x = 0; x < AAPP_ICON; x++) {
			unsigned r = 0, g = 0, b = 0, a = 0, k;

			for (k = 0; k < 4; k++) {
				const uint8_t *p = px + (unsigned)(2 * y + (int)(k >> 1)) * stride +
						   (unsigned)(2 * x + (int)(k & 1)) * 4;

				r += p[0];
				g += p[1];
				b += p[2];
				a += p[3];
			}
			if (!a) {
				rgb[y * AAPP_ICON + x] = 0;
				a32[y * AAPP_ICON + x] = 0;
				continue;
			}
			/* un-premultiply: the sums are over the same four
			 * alphas */
			r = r * 255 / a;
			g = g * 255 / a;
			b = b * 255 / a;
			if (r > 255)
				r = 255;
			if (g > 255)
				g = 255;
			if (b > 255)
				b = 255;
			rgb[y * AAPP_ICON + x] = (uint16_t)(((r >> 3) << 11) |
				((g >> 2) << 5) | (b >> 3));
			a32[y * AAPP_ICON + x] = (uint8_t)((a * 32 + 510) / 1020);
		}
}

/* Android draws the app's icon: 0 ok */
static int icon_render(const struct aapp *a, uint16_t *rgb, uint8_t *a32)
{
	JNIEnv *e = jnu_env();
	const int R = 2 * AAPP_ICON;
	jclass cc, pmc, cnc, bc, cfc, cvc, dc;
	jmethodID gpm, gai, ctor, cb, cvctor, sb, dr;
	jfieldID argb;
	jobject pm, cn, d, cfg, bmp, cv;
	void *pixels = NULL;
	AndroidBitmapInfo info;
	int rc = -1;

	if (!e || jnu_frame(e, 32))
		return -1;
	cc = jnu_class(e, "android/content/Context");
	pmc = jnu_class(e, "android/content/pm/PackageManager");
	cnc = jnu_class(e, "android/content/ComponentName");
	bc = jnu_class(e, "android/graphics/Bitmap");
	cfc = jnu_class(e, "android/graphics/Bitmap$Config");
	cvc = jnu_class(e, "android/graphics/Canvas");
	dc = jnu_class(e, "android/graphics/drawable/Drawable");
	gpm = jnu_method(e, cc, "getPackageManager",
			 "()Landroid/content/pm/PackageManager;");
	gai = jnu_method(e, pmc, "getActivityIcon",
		"(Landroid/content/ComponentName;)Landroid/graphics/drawable/Drawable;");
	ctor = jnu_method(e, cnc, "<init>",
			  "(Ljava/lang/String;Ljava/lang/String;)V");
	cb = jnu_smethod(e, bc, "createBitmap",
		"(IILandroid/graphics/Bitmap$Config;)Landroid/graphics/Bitmap;");
	cvctor = jnu_method(e, cvc, "<init>", "(Landroid/graphics/Bitmap;)V");
	sb = jnu_method(e, dc, "setBounds", "(IIII)V");
	dr = jnu_method(e, dc, "draw", "(Landroid/graphics/Canvas;)V");
	argb = cfc ? (*e)->GetStaticFieldID(e, cfc, "ARGB_8888",
				"Landroid/graphics/Bitmap$Config;") : NULL;
	if (jnu_fail(e, "icon ids") || !gpm || !gai || !ctor || !cb ||
	    !cvctor || !sb || !dr || !argb)
		goto out;
	pm = (*e)->CallObjectMethod(e, jnu_activity(), gpm);
	cn = pm ? (*e)->NewObject(e, cnc, ctor, jnu_str(e, a->pkg),
				  jnu_str(e, a->cls)) : NULL;
	d = cn ? (*e)->CallObjectMethod(e, pm, gai, cn) : NULL;
	if (jnu_fail(e, "getActivityIcon") || !d)
		goto out;
	cfg = (*e)->GetStaticObjectField(e, cfc, argb);
	bmp = cfg ? (*e)->CallStaticObjectMethod(e, bc, cb, R, R, cfg) : NULL;
	cv = bmp ? (*e)->NewObject(e, cvc, cvctor, bmp) : NULL;
	if (jnu_fail(e, "icon bitmap") || !cv)
		goto out;
	(*e)->CallVoidMethod(e, d, sb, 0, 0, R, R);
	(*e)->CallVoidMethod(e, d, dr, cv);
	if (jnu_fail(e, "icon draw"))
		goto out;
	if (AndroidBitmap_getInfo(e, bmp, &info) != ANDROID_BITMAP_RESULT_SUCCESS ||
	    info.format != ANDROID_BITMAP_FORMAT_RGBA_8888 ||
	    info.width != (uint32_t)R || info.height != (uint32_t)R ||
	    AndroidBitmap_lockPixels(e, bmp, &pixels) !=
	    ANDROID_BITMAP_RESULT_SUCCESS || !pixels)
		goto out;
	downsample(pixels, info.stride, rgb, a32);
	AndroidBitmap_unlockPixels(e, bmp);
	rc = 0;
	{
		/* the pixels are ours now: the 50 KB goes at once, not at the
		 * next collection (a first start draws a hundred of them) */
		jmethodID rec = jnu_method(e, bc, "recycle", "()V");

		if (rec)
			(*e)->CallVoidMethod(e, bmp, rec);
		jnu_fail(e, "recycle");
	}
out:
	jnu_unframe(e);
	return rc;
}

int apps_android_icon(int i, uint16_t *rgb, uint8_t *a32, int render)
{
	const struct aapp *a = apps_android_get(i);

	if (!a)
		return -1;
	if (!cache_read(a, rgb, a32))
		return 0;
	if (!render)
		return 1;
	if (icon_render(a, rgb, a32))
		return -1;
	cache_write(a, rgb, a32);
	return 0;
}

/* -------------------------------------------------------------- launch */

/* an Intent of action (+ the launcher category and component when cls) */
static jobject make_intent(JNIEnv *e, const char *action, const char *pkg,
			   const char *cls, const char *data, int flags)
{
	jclass ic = jnu_class(e, "android/content/Intent");
	jclass cnc = jnu_class(e, "android/content/ComponentName");
	jmethodID ctor = jnu_method(e, ic, "<init>", "(Ljava/lang/String;)V");
	jmethodID addc = jnu_method(e, ic, "addCategory",
		"(Ljava/lang/String;)Landroid/content/Intent;");
	jmethodID setc = jnu_method(e, ic, "setComponent",
		"(Landroid/content/ComponentName;)Landroid/content/Intent;");
	jmethodID setd = jnu_method(e, ic, "setData",
		"(Landroid/net/Uri;)Landroid/content/Intent;");
	jmethodID addf = jnu_method(e, ic, "addFlags",
				    "(I)Landroid/content/Intent;");
	jmethodID cctor = jnu_method(e, cnc, "<init>",
		"(Ljava/lang/String;Ljava/lang/String;)V");
	jobject in;

	if (!ctor || !addc || !setc || !setd || !addf || !cctor)
		return NULL;
	in = (*e)->NewObject(e, ic, ctor, jnu_str(e, action));
	if (!in || jnu_fail(e, "intent"))
		return NULL;
	if (cls) {
		jobject cn = (*e)->NewObject(e, cnc, cctor, jnu_str(e, pkg),
					     jnu_str(e, cls));

		if (!cn || jnu_fail(e, "component"))
			return NULL;
		(*e)->CallObjectMethod(e, in, addc, jnu_str(e,
				"android.intent.category.LAUNCHER"));
		(*e)->CallObjectMethod(e, in, setc, cn);
	}
	if (data) {
		jobject u = jnu_uri(e, data);

		if (u)
			(*e)->CallObjectMethod(e, in, setd, u);
	}
	(*e)->CallObjectMethod(e, in, addf, flags);
	return jnu_fail(e, "intent setup") ? NULL : in;
}

int apps_android_launch(int i, char *why, size_t n)
{
	JNIEnv *e = jnu_env();
	const struct aapp *a = apps_android_get(i);
	jobject in;
	int rc = -1;

	if (!a || !e || jnu_frame(e, 16)) {
		snprintf(why, n, "no such app");
		return -1;
	}
	in = make_intent(e, "android.intent.action.MAIN", a->pkg, a->cls, NULL,
			 NEW_TASK | RESET_TASK);
	if (in)
		rc = jnu_start(e, in);
	jnu_unframe(e);
	if (rc)
		snprintf(why, n, "Android did not start %s", a->pkg);
	else
		plat_log("x7fe: launch %s/%s", a->pkg, a->cls);
	return rc;
}

int apps_android_info(int i)
{
	JNIEnv *e = jnu_env();
	const struct aapp *a = apps_android_get(i);
	char uri[260];
	jobject in;
	int rc = -1;

	if (!a || !e || jnu_frame(e, 16))
		return -1;
	snprintf(uri, sizeof(uri), "package:%s", a->pkg);
	in = make_intent(e, "android.settings.APPLICATION_DETAILS_SETTINGS",
			 NULL, NULL, uri, NEW_TASK);
	if (in)
		rc = jnu_start(e, in);
	jnu_unframe(e);
	return rc;
}

int apps_android_uninstall(int i)
{
	JNIEnv *e = jnu_env();
	const struct aapp *a = apps_android_get(i);
	char uri[260];
	jobject in;
	int rc = -1;

	if (!a || a->system || !e || jnu_frame(e, 16))
		return -1;
	/* Android's own question (REQUEST_DELETE_PACKAGES, a normal
	 * permission: given at install) */
	snprintf(uri, sizeof(uri), "package:%s", a->pkg);
	in = make_intent(e, "android.intent.action.DELETE", NULL, NULL, uri,
			 NEW_TASK);
	if (in)
		rc = jnu_start(e, in);
	jnu_unframe(e);
	return rc;
}

/* ------------------------------------------------- the app's permissions */

int apps_android_perms(int i, struct aapp_perm *out, int max)
{
	JNIEnv *e = jnu_env();
	const struct aapp *a = apps_android_get(i);
	jclass cc, pmc, pic;
	jmethodID gpm, gpi;
	jfieldID f_req = NULL, f_flags = NULL;
	jobject pm, pi;
	jobjectArray ra;
	jintArray fa = NULL;
	jsize len, k;
	int n = -1;

	if (!a || !out || max < 0)
		return -1;
	if (!e || jnu_frame(e, 32))
		return -1;
	cc = jnu_class(e, "android/content/Context");
	pmc = jnu_class(e, "android/content/pm/PackageManager");
	pic = jnu_class(e, "android/content/pm/PackageInfo");
	gpm = jnu_method(e, cc, "getPackageManager",
			 "()Landroid/content/pm/PackageManager;");
	gpi = jnu_method(e, pmc, "getPackageInfo",
		"(Ljava/lang/String;I)Landroid/content/pm/PackageInfo;");
	if (jnu_fail(e, "perm ids") || !cc || !pmc || !pic || !gpm || !gpi)
		goto out;
	f_req = (*e)->GetFieldID(e, pic, "requestedPermissions",
				 "[Ljava/lang/String;");
	if (jnu_fail(e, "requestedPermissions"))
		f_req = NULL;
	f_flags = (*e)->GetFieldID(e, pic, "requestedPermissionsFlags", "[I");
	if (jnu_fail(e, "requestedPermissionsFlags"))
		f_flags = NULL;
	if (!f_req || !f_flags)
		goto out;
	pm = (*e)->CallObjectMethod(e, jnu_activity(), gpm);
	if (jnu_fail(e, "getPackageManager") || !pm)
		goto out;
	/* PackageManager.GET_PERMISSIONS = 0x1000 */
	pi = (*e)->CallObjectMethod(e, pm, gpi, jnu_str(e, a->pkg),
				    0x1000);
	if (jnu_fail(e, "getPackageInfo") || !pi)
		goto out;
	ra = (jobjectArray)(*e)->GetObjectField(e, pi, f_req);
	fa = (jintArray)(*e)->GetObjectField(e, pi, f_flags);
	if (!ra) {
		n = 0;		/* none requested */
		goto out;
	}
	len = (*e)->GetArrayLength(e, ra);
	if (len > max)
		len = max;
	n = 0;
	for (k = 0; k < len; k++) {
		jstring s = (jstring)(*e)->GetObjectArrayElement(e, ra, k);
		jint flags = 0;
		int granted = 0;

		if (fa && k < (*e)->GetArrayLength(e, fa)) {
			(*e)->GetIntArrayRegion(e, fa, k, 1, &flags);
			if (jnu_fail(e, "permission flags"))
				flags = 0;
			/* PackageInfo.REQUESTED_PERMISSION_GRANTED is 2 (1 is
			 * REQUESTED_PERMISSION_REQUIRED, set on nearly all) */
			granted = (flags & 2) != 0;
		}
		if (s && !jnu_cstr(e, s, out[n].name, AAPP_PERM_NAME)) {
			out[n].granted = (unsigned char)(granted ? 1 : 0);
			n++;
		}
		if (s)
			(*e)->DeleteLocalRef(e, s);
	}
out:
	jnu_unframe(e);
	return n;
}

/* ----------------------------------------------------- the app's storage */

int apps_android_size(int i, struct aapp_size *out)
{
	JNIEnv *e = jnu_env();
	const struct aapp *a = apps_android_get(i);
	jclass cc, smc, ssc, pc, stc;
	jmethodID gfd, gup, muh, qsp, gab, gdb;
	jobject sm, ssm, files, uuid, uh, st;
	jstring jp;
	int rc = 0;

	if (!out)
		return -1;
	memset(out, 0, sizeof(*out));
	if (!a)
		return -1;
	out->apk = a->apk;
	if (!e || jnu_frame(e, 64))
		return 0;
	cc = jnu_class(e, "android/content/Context");
	smc = jnu_class(e, "android/os/storage/StorageManager");
	ssc = jnu_class(e, "android/app/usage/StorageStatsManager");
	pc = jnu_class(e, "android/os/Process");
	stc = jnu_class(e, "android/app/usage/StorageStats");
	if (jnu_fail(e, "size ids") || !cc || !smc || !ssc || !pc || !stc)
		goto out;
	gfd = jnu_method(e, cc, "getFilesDir", "()Ljava/io/File;");
	gup = jnu_method(e, smc, "getUuidForPath",
			 "(Ljava/io/File;)Ljava/util/UUID;");
	muh = jnu_smethod(e, pc, "myUserHandle",
			  "()Landroid/os/UserHandle;");
	qsp = jnu_method(e, ssc, "queryStatsForPackage",
		"(Ljava/util/UUID;Ljava/lang/String;Landroid/os/UserHandle;)"
		"Landroid/app/usage/StorageStats;");
	gab = jnu_method(e, stc, "getAppBytes", "()J");
	gdb = jnu_method(e, stc, "getDataBytes", "()J");
	if (!gfd || !gup || !muh || !qsp || !gab || !gdb)
		goto out;
	sm = jnu_service(e, "storage");
	ssm = jnu_service(e, "storagestats");
	if (jnu_fail(e, "storage services") || !sm || !ssm)
		goto out;
	files = (*e)->CallObjectMethod(e, jnu_activity(), gfd);
	uuid = files ? (*e)->CallObjectMethod(e, sm, gup, files) : NULL;
	if (jnu_fail(e, "uuid for path") || !uuid)
		goto out;
	uh = (*e)->CallStaticObjectMethod(e, pc, muh);
	if (jnu_fail(e, "myUserHandle") || !uh)
		goto out;
	jp = jnu_str(e, a->pkg);
	st = jp ? (*e)->CallObjectMethod(e, ssm, qsp, uuid, jp, uh) : NULL;
	/* without PACKAGE_USAGE_STATS Android throws SecurityException here:
	 * the APK's size is what there is to show */
	if ((*e)->ExceptionCheck(e)) {
		(*e)->ExceptionClear(e);
		st = NULL;
	}
	if (st) {
		jlong app_b = (*e)->CallLongMethod(e, st, gab);
		jlong data_b = 0;

		if (!jnu_fail(e, "getAppBytes")) {
			data_b = (*e)->CallLongMethod(e, st, gdb);
			if (!jnu_fail(e, "getDataBytes")) {
				out->app = app_b > 0 ? (unsigned long long)app_b : 0;
				out->data = data_b > 0 ? (unsigned long long)data_b : 0;
				out->stats = 1;
			}
		}
	}
out:
	jnu_unframe(e);
	return rc;
}
