// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * plat - see plat.h: the activity (native_app_glue), its life, the paths,
 * the assets and the Android services.
 */
#define _GNU_SOURCE
#include <android/asset_manager.h>
#include <android/configuration.h>
#include <android/log.h>
#include <android/native_activity.h>
#include <android/window.h>
#include <android_native_app_glue.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include "hwmon_android.h"
#include "i18n.h"
#include "jnu.h"
#include "plat.h"
#include "theme.h"

#define TAG	"X7Game"

/* the frontend's main() (main.c, built with -Dmain=x7_main) and its stop
 * flag */
extern int x7_main(void);
extern volatile int quit_sig;
/* input_android.c: the glue's input callback */
extern int32_t input_android_event(struct android_app *app, AInputEvent *ev);
extern void input_android_reset(void);

struct android_app *plat_app;
unsigned plat_window_gen;

static int resumed, focused, have_window;
static int win_w, win_h;
static char files_dir[512], cache_dir[512], storage_dir[512];
static int sdk_int;

/* ---------------------------------------------------------------- log */

void plat_log(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	__android_log_vprint(ANDROID_LOG_INFO, TAG, fmt, ap);
	va_end(ap);
}

/* the frontend says what it does on stderr (as on the console): a pipe
 * into logcat, a line at a time */
static int log_pipe[2] = { -1, -1 };

static void *log_reader(void *arg)
{
	char buf[1024];
	size_t have = 0;

	(void)arg;
	for (;;) {
		ssize_t r = read(log_pipe[0], buf + have, sizeof(buf) - 1 - have);
		char *nl;

		if (r <= 0)
			break;
		have += (size_t)r;
		buf[have] = 0;
		while ((nl = memchr(buf, '\n', have))) {
			*nl = 0;
			__android_log_write(ANDROID_LOG_INFO, TAG, buf);
			have -= (size_t)(nl + 1 - buf);
			memmove(buf, nl + 1, have);
		}
		if (have == sizeof(buf) - 1) {	/* a line too long: as is */
			buf[have] = 0;
			__android_log_write(ANDROID_LOG_INFO, TAG, buf);
			have = 0;
		}
	}
	return NULL;
}

static void stderr_to_log(void)
{
	pthread_t t;

	if (pipe(log_pipe))
		return;
	dup2(log_pipe[1], 2);
	setvbuf(stderr, NULL, _IOLBF, 0);
	if (pthread_create(&t, NULL, log_reader, NULL) == 0)
		pthread_detach(t);
}

/* -------------------------------------------------------- the UI thread */

/* Hide the status and navigation bars (a swipe shows them for a while).
 * View calls must run on the activity's own thread: this is called from
 * the callbacks below, which do (activity->env is that thread's). */
static void immersive(ANativeActivity *a)
{
	JNIEnv *e = a->env;
	jclass ac, wc, vc;
	jobject win, decor;
	jmethodID m;

	if ((*e)->PushLocalFrame(e, 16))
		return;
	ac = (*e)->GetObjectClass(e, a->clazz);
	m = (*e)->GetMethodID(e, ac, "getWindow", "()Landroid/view/Window;");
	win = m ? (*e)->CallObjectMethod(e, a->clazz, m) : NULL;
	if ((*e)->ExceptionCheck(e) || !win)
		goto out;
	wc = (*e)->GetObjectClass(e, win);
	if (a->sdkVersion >= 30) {
		jclass tc = (*e)->FindClass(e, "android/view/WindowInsets$Type");
		jmethodID sb = tc ? (*e)->GetStaticMethodID(e, tc, "systemBars",
							   "()I") : NULL;
		jobject ctl;
		jclass cc;
		int types;

		m = (*e)->GetMethodID(e, wc, "getInsetsController",
				      "()Landroid/view/WindowInsetsController;");
		ctl = m ? (*e)->CallObjectMethod(e, win, m) : NULL;
		if ((*e)->ExceptionCheck(e) || !ctl || !sb)
			goto out;
		types = (*e)->CallStaticIntMethod(e, tc, sb);
		cc = (*e)->GetObjectClass(e, ctl);
		m = (*e)->GetMethodID(e, cc, "setSystemBarsBehavior", "(I)V");
		if (m)	/* BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE */
			(*e)->CallVoidMethod(e, ctl, m, 2);
		m = (*e)->GetMethodID(e, cc, "hide", "(I)V");
		if (m)
			(*e)->CallVoidMethod(e, ctl, m, types);
	} else {
		m = (*e)->GetMethodID(e, wc, "getDecorView",
				      "()Landroid/view/View;");
		decor = m ? (*e)->CallObjectMethod(e, win, m) : NULL;
		if ((*e)->ExceptionCheck(e) || !decor)
			goto out;
		vc = (*e)->GetObjectClass(e, decor);
		m = (*e)->GetMethodID(e, vc, "setSystemUiVisibility", "(I)V");
		/* IMMERSIVE_STICKY | FULLSCREEN | HIDE_NAVIGATION |
		 * LAYOUT_FULLSCREEN | LAYOUT_HIDE_NAVIGATION | LAYOUT_STABLE */
		if (m)
			(*e)->CallVoidMethod(e, decor, m, 0x1706);
	}
out:
	if ((*e)->ExceptionCheck(e)) {
		(*e)->ExceptionDescribe(e);
		(*e)->ExceptionClear(e);
	}
	(*e)->PopLocalFrame(e, NULL);
}

/* the glue's own callbacks, wrapped: the bars go again whenever the
 * activity comes back or gets the focus */
static void (*glue_on_resume)(ANativeActivity *a);
static void (*glue_on_focus)(ANativeActivity *a, int focused);

static void on_resume_ui(ANativeActivity *a)
{
	immersive(a);
	glue_on_resume(a);
}

static void on_focus_ui(ANativeActivity *a, int f)
{
	if (f)
		immersive(a);
	glue_on_focus(a, f);
}

/* native_app_glue's entry point, renamed when it is compiled
 * (CMakeLists.txt): ours calls it, then wraps two of its callbacks */
extern void glue_ANativeActivity_onCreate(ANativeActivity *a, void *state,
					  size_t len);

JNIEXPORT void ANativeActivity_onCreate(ANativeActivity *a, void *state,
					size_t len)
{
	glue_ANativeActivity_onCreate(a, state, len);
	glue_on_resume = a->callbacks->onResume;
	glue_on_focus = a->callbacks->onWindowFocusChanged;
	a->callbacks->onResume = on_resume_ui;
	a->callbacks->onWindowFocusChanged = on_focus_ui;
}

/* ------------------------------------------------------- the activity */

int plat_visible(void)
{
	return resumed && have_window;
}

void plat_window_size(int *w, int *h)
{
	*w = have_window ? win_w : 0;
	*h = have_window ? win_h : 0;
}

/* fb_android.c: the window came or went, or changed its size */
extern void fb_android_window(ANativeWindow *w);

static void window_changed(void)
{
	ANativeWindow *w = have_window ? plat_app->window : NULL;

	if (w) {
		win_w = ANativeWindow_getWidth(w);
		win_h = ANativeWindow_getHeight(w);
	}
	plat_window_gen++;
	fb_android_window(w);
}

static void on_cmd(struct android_app *app, int32_t cmd)
{
	/* the lifecycle in the log: what a black screen is waiting for */
	if (cmd == APP_CMD_INIT_WINDOW || cmd == APP_CMD_TERM_WINDOW ||
	    cmd == APP_CMD_RESUME || cmd == APP_CMD_PAUSE ||
	    cmd == APP_CMD_START || cmd == APP_CMD_STOP)
		plat_log("activity: cmd %d (window %d, resumed %d)", (int)cmd,
			 app->window != NULL, resumed);
	switch (cmd) {
	case APP_CMD_INIT_WINDOW:
		have_window = app->window != NULL;
		window_changed();
		break;
	case APP_CMD_TERM_WINDOW:
		have_window = 0;
		window_changed();
		break;
	case APP_CMD_CONFIG_CHANGED:
		/* Android's dark mode may have changed: followed when the theme is
		 * System */
		theme_system_changed();
		i18n_system_changed();	/* the system language too */
		theme_material_changed();	/* and the wallpaper's colour */
		/* fall through: the size may have changed too */
	case APP_CMD_WINDOW_RESIZED:
	case APP_CMD_CONTENT_RECT_CHANGED:
		if (have_window && app->window &&
		    (ANativeWindow_getWidth(app->window) != win_w ||
		     ANativeWindow_getHeight(app->window) != win_h))
			window_changed();
		else
			plat_window_gen++;	/* night mode etc.: redraw */
		break;
	case APP_CMD_RESUME:
		resumed = 1;
		plat_window_gen++;
		break;
	case APP_CMD_PAUSE:
		resumed = 0;
		/* the battery's files whole: the process may be frozen next */
		hwmon_android_flush();
		input_android_reset();
		break;
	case APP_CMD_GAINED_FOCUS:
		focused = 1;
		break;
	case APP_CMD_LOST_FOCUS:
		focused = 0;
		input_android_reset();
		break;
	case APP_CMD_DESTROY:
		quit_sig = 1;
		break;
	default:
		break;
	}
}

/* display_android.c: x7-hwmon's display side, every turn of the pump */
extern void display_android_tick(void);

int plat_pump(int timeout_ms)
{
	int any = 0;

	for (;;) {
		struct android_poll_source *src = NULL;
		int events, id;

		id = ALooper_pollOnce(any ? 0 : timeout_ms, NULL, &events,
				      (void **)&src);
		if (id < 0)	/* timeout, wake, or nothing left */
			break;
		any = 1;
		if (src)
			src->process(plat_app, src);
		if (plat_app->destroyRequested)
			quit_sig = 1;
	}
	/* what x7-hwmon would do meanwhile (each is cheap when nothing is
	 * due) */
	if (files_dir[0]) {
		display_android_tick();
		hwmon_android_tick();
	}
	return any;
}

/* ------------------------------------------------------------ the paths */

const char *plat_files_dir(void) { return files_dir; }
const char *plat_cache_dir(void) { return cache_dir; }
const char *plat_storage_dir(void) { return storage_dir; }

static int starts(const char *s, const char *prefix, const char **rest)
{
	size_t n = strlen(prefix);

	if (strncmp(s, prefix, n) || (s[n] && s[n] != '/'))
		return 0;
	*rest = s + n;
	return 1;
}

void plat_path(char *dst, size_t n, const char *path)
{
	const char *r;

	/* the card is the storage (the Storage page counts all of it); only
	 * the frontend's own files go into a folder of their own */
#ifdef X7_TEST_SAFE
	/* the test build's frontend files (settings, positions, caches,
	 * gamelists' work files ...) are its own, not the owner's on the card */
	if (starts(path, "/share/system", &r))
		snprintf(dst, n, "%s/share-system%s", files_dir, r);
	else
#endif
	if (starts(path, "/share/system", &r))
		snprintf(dst, n, "%s/X7Game/system%s", storage_dir, r);
	else if (starts(path, "/share", &r))
		snprintf(dst, n, "%s%s", storage_dir, r);
	else if (starts(path, "/usr/share/x7game", &r))
		snprintf(dst, n, "%s/usr%s", files_dir, r);
	else if (starts(path, "/run", &r))
		snprintf(dst, n, "%s/run%s", cache_dir, r);
	else if (starts(path, "/tmp", &r))
		snprintf(dst, n, "%s/tmp%s", cache_dir, r);
	else if (starts(path, "/boot", &r))
		snprintf(dst, n, "%s/boot%s", files_dir, r);
	else
		snprintf(dst, n, "%s", path);
}

/* mkdir -p */
static void mkdirs(const char *path)
{
	char p[600];
	char *s;

	snprintf(p, sizeof(p), "%s", path);
	for (s = p + 1; *s; s++) {
		if (*s != '/')
			continue;
		*s = 0;
		mkdir(p, 0755);
		*s = '/';
	}
	mkdir(p, 0755);
}

static void games_volume(void);

void plat_share_dirs(void)
{
	char p[600];

	if (!plat_storage_ok())
		return;
	/* the volumes can be read now: the games may be on one of them
	 * (an access just given at the setup screen) */
	games_volume();
#ifdef X7_TEST_SAFE
	/* the frontend's files are the app's own (plat_path): the card's
	 * X7Game folder is left alone */
	snprintf(p, sizeof(p), "%s/share-system", files_dir);
	mkdirs(p);
	TS_SKIP("mkdir %s/X7Game/system", storage_dir);
	return;
#endif
	snprintf(p, sizeof(p), "%s/X7Game/system", storage_dir);
	mkdirs(p);
}

/* the external storage's root (Environment.getExternalStorageDirectory) */
static void find_storage(JNIEnv *e)
{
	jclass c = jnu_class(e, "android/os/Environment");
	jmethodID m = jnu_smethod(e, c, "getExternalStorageDirectory",
				  "()Ljava/io/File;");
	jobject f = m ? (*e)->CallStaticObjectMethod(e, c, m) : NULL;

	snprintf(storage_dir, sizeof(storage_dir), "/storage/emulated/0");
	if (!jnu_fail(e, "storage") && f) {
		jclass fc = (*e)->GetObjectClass(e, f);
		jmethodID p = jnu_method(e, fc, "getAbsolutePath",
					 "()Ljava/lang/String;");
		jstring s = p ? (*e)->CallObjectMethod(e, f, p) : NULL;

		if (!jnu_fail(e, "storage path") && s)
			jnu_cstr(e, s, storage_dir, sizeof(storage_dir));
	}
}

/* a "roms" folder in dir, any case (the cards are FAT or exFAT) */
static int has_roms(const char *dir)
{
	DIR *d = opendir(dir);
	struct dirent *de;
	int yes = 0;

	if (!d)
		return 0;
	while (!yes && (de = readdir(d)))
		yes = !strcasecmp(de->d_name, "roms");
	closedir(d);
	return yes;
}

/* The games decide the storage, as X7DATA does on the console: the
 * internal storage when it has a roms folder, else the first removable
 * volume that has one (/storage/<id>: an SD card, a USB drive), else the
 * internal storage still (where the folders get made). The volumes can
 * only be read with All files access: before it, the internal storage. */
/* The games' volume, the owner's choice (files/boot/x7game/storage):
 * "auto" (or none) where the roms folder is - the internal storage when it
 * has one, else the first removable volume with one - "internal", or a
 * volume's path (/storage/<id>: an SD/TF card, a USB drive). A chosen
 * card that is not there falls back to automatic. */
static char primary_dir[512];	/* the internal storage */
static unsigned volume_gen;

#define VOLUME_FILE "/boot/x7game/storage"

static void volume_choice(char *dst, size_t n)
{
	char p[600];
	FILE *f;

	dst[0] = 0;
	snprintf(p, sizeof(p), "%s%s", files_dir, VOLUME_FILE);
	f = fopen(p, "re");
	if (f) {
		if (fgets(dst, (int)n, f))
			dst[strcspn(dst, "\r\n")] = 0;
		fclose(f);
	}
	if (!dst[0])
		snprintf(dst, n, "auto");
}

static void games_volume(void)
{
	DIR *d;
	struct dirent *de;
	char p[600], want[512], was[512];
	struct stat st;

	if (!primary_dir[0])
		snprintf(primary_dir, sizeof(primary_dir), "%s", storage_dir);
	snprintf(was, sizeof(was), "%s", storage_dir);
	volume_choice(want, sizeof(want));
	if (!strcmp(want, "internal")) {
		snprintf(storage_dir, sizeof(storage_dir), "%s", primary_dir);
		goto out;
	}
	if (!strncmp(want, "/storage/", 9) && !stat(want, &st) &&
	    S_ISDIR(st.st_mode) && access(want, R_OK | X_OK) == 0) {
		snprintf(storage_dir, sizeof(storage_dir), "%s", want);
		goto out;
	}
	/* automatic */
	snprintf(storage_dir, sizeof(storage_dir), "%s", primary_dir);
	if (has_roms(storage_dir))
		goto out;
	d = opendir("/storage");
	if (!d)
		goto out;
	while ((de = readdir(d))) {
		if (de->d_name[0] == '.' || !strcmp(de->d_name, "emulated") ||
		    !strcmp(de->d_name, "self"))
			continue;
		snprintf(p, sizeof(p), "/storage/%s", de->d_name);
		if (has_roms(p)) {
			snprintf(storage_dir, sizeof(storage_dir), "%s", p);
			break;
		}
	}
	closedir(d);
out:
	if (strcmp(was, storage_dir)) {
		volume_gen++;
		plat_log("storage: %s", storage_dir);
	}
}

int plat_volumes(char paths[][128], int max)
{
	DIR *d;
	struct dirent *de;
	int n = 0;

	if (!primary_dir[0])
		snprintf(primary_dir, sizeof(primary_dir), "%s", storage_dir);
	if (n < max)
		snprintf(paths[n++], 128, "%s", primary_dir);
	d = opendir("/storage");
	if (!d)
		return n;
	while (n < max && (de = readdir(d))) {
		if (de->d_name[0] == '.' || !strcmp(de->d_name, "emulated") ||
		    !strcmp(de->d_name, "self"))
			continue;
		snprintf(paths[n++], 128, "/storage/%s", de->d_name);
	}
	closedir(d);
	return n;
}

void plat_volume_get(char *dst, size_t n)
{
	volume_choice(dst, n);
}

int plat_volume_set(const char *choice)
{
	char p[600];
	FILE *f;

	snprintf(p, sizeof(p), "%s%s", files_dir, VOLUME_FILE);
	f = fopen(p, "we");
	if (!f)
		return -1;
	fprintf(f, "%s\n", choice && choice[0] ? choice : "auto");
	if (fclose(f))
		return -1;
	games_volume();
	plat_share_dirs();
	/* a storage picked by hand gets its roms folder: the empty Games page
	 * then shows where each system's games go */
	if (strcmp(choice ? choice : "", "auto") && choice && choice[0]) {
		snprintf(p, sizeof(p), "%s/roms", storage_dir);
		if (!has_roms(storage_dir))
			mkdir(p, 0775);
	}
	return 0;
}

unsigned plat_volume_gen(void)
{
	return volume_gen;
}

void plat_storage_changed(void)
{
	volume_gen++;
}
/* ------------------------------------------------------------ the assets */

/* The APK's assets/x7/ (the models, the sounds, the licences) into
 * files/usr once per build: index.txt lists them, its first line is the
 * build's stamp. The glyph tables (x7f/) stay in the APK, stored
 * uncompressed, and are mapped from it (plat_asset_mmap). */
static void extract_assets(void)
{
	AAssetManager *am = plat_app->activity->assetManager;
	AAsset *idx = AAssetManager_open(am, "x7/index.txt", AASSET_MODE_BUFFER);
	char stamp_path[600], have[128] = "", *list, *line, *save = NULL;
	const char *buf;
	size_t len;
	FILE *f;
	int n = 0;

	if (!idx) {
		plat_log("assets: no index");
		return;
	}
	len = (size_t)AAsset_getLength(idx);
	buf = AAsset_getBuffer(idx);
	list = buf ? strndup(buf, len) : NULL;
	AAsset_close(idx);
	if (!list)
		return;
	snprintf(stamp_path, sizeof(stamp_path), "%s/usr/.stamp", files_dir);
	f = fopen(stamp_path, "re");
	if (f) {
		if (!fgets(have, sizeof(have), f))
			have[0] = 0;
		fclose(f);
	}
	line = strtok_r(list, "\n", &save);
	if (!line || !strncmp(have, line, strlen(line))) {
		free(list);	/* this build's are there */
		return;
	}
	plat_log("assets: extracting %s", line);
	{
		char stamp[128];

		snprintf(stamp, sizeof(stamp), "%s\n", line);
		while ((line = strtok_r(NULL, "\n", &save))) {
			char src[400], dst[600], dir[600], *sl;
			AAsset *a;

			snprintf(src, sizeof(src), "x7/%s", line);
			snprintf(dst, sizeof(dst), "%s/usr/%s", files_dir, line);
			snprintf(dir, sizeof(dir), "%s", dst);
			sl = strrchr(dir, '/');
			if (sl) {
				*sl = 0;
				mkdirs(dir);
			}
			a = AAssetManager_open(am, src, AASSET_MODE_STREAMING);
			if (!a)
				continue;
			f = fopen(dst, "we");
			if (f) {
				char b[16384];
				int r;

				while ((r = AAsset_read(a, b, sizeof(b))) > 0)
					fwrite(b, 1, (size_t)r, f);
				fclose(f);
				n++;
			}
			AAsset_close(a);
		}
		f = fopen(stamp_path, "we");
		if (f) {
			fputs(stamp, f);
			fclose(f);
		}
	}
	plat_log("assets: %d files", n);
	free(list);
}

const void *plat_asset_mmap(const char *name, size_t *len)
{
	AAssetManager *am = plat_app->activity->assetManager;
	AAsset *a = AAssetManager_open(am, name, AASSET_MODE_RANDOM);
	off64_t start, length;
	long pg = sysconf(_SC_PAGESIZE);
	off64_t base;
	void *m;
	int fd;

	if (!a)
		return NULL;
	fd = AAsset_openFileDescriptor64(a, &start, &length);
	AAsset_close(a);
	if (fd < 0)	/* compressed in the APK: never mapped */
		return NULL;
	base = start & ~((off64_t)pg - 1);
	m = mmap(NULL, (size_t)(length + (start - base)), PROT_READ,
		 MAP_PRIVATE, fd, base);
	close(fd);
	if (m == MAP_FAILED)
		return NULL;
	*len = (size_t)length;
	return (const char *)m + (start - base);
}

void plat_asset_munmap(const void *p, size_t len)
{
	long pg = sysconf(_SC_PAGESIZE);
	uintptr_t a = (uintptr_t)p & ~((uintptr_t)pg - 1);

	munmap((void *)a, len + ((uintptr_t)p - a));
}

/* ---------------------------------------------------------- the services */

int plat_sdk(void)
{
	return sdk_int;
}

static void package_name(JNIEnv *e, char *dst, size_t n);

/* a static String field of a class */
static void static_str(JNIEnv *e, const char *cls, const char *name,
		       char *dst, size_t n)
{
	jclass c = jnu_class(e, cls);
	jfieldID f = c ? (*e)->GetStaticFieldID(e, c, name,
						"Ljava/lang/String;") : NULL;

	dst[0] = 0;
	if (jnu_fail(e, name) || !f)
		return;
	jnu_cstr(e, (*e)->GetStaticObjectField(e, c, f), dst, n);
}

void plat_device(char *model, size_t mn, char *android, size_t an)
{
	JNIEnv *e = jnu_env();
	char maker[64], mod[96], rel[32];

	snprintf(model, mn, "Android");
	snprintf(android, an, "Android");
	if (!e || jnu_frame(e, 16))
		return;
	static_str(e, "android/os/Build", "MANUFACTURER", maker, sizeof(maker));
	static_str(e, "android/os/Build", "MODEL", mod, sizeof(mod));
	static_str(e, "android/os/Build$VERSION", "RELEASE", rel, sizeof(rel));
	jnu_unframe(e);
	/* the maker once: "Retroid Pocket 5", not "Retroid Retroid ..." */
	if (maker[0] && strncasecmp(mod, maker, strlen(maker)))
		snprintf(model, mn, "%s %s", maker, mod);
	else if (mod[0])
		snprintf(model, mn, "%s", mod);
	if (rel[0])
		snprintf(android, an, "Android %s", rel);
}

void plat_app_version(char *dst, size_t n)
{
	JNIEnv *e = jnu_env();
	jclass cc, pmc, pic;
	jmethodID gpm, gpi;
	jfieldID vn;
	jobject pm, pi;
	char pkg[128];

	snprintf(dst, n, "?");
	if (!e || jnu_frame(e, 16))
		return;
	cc = jnu_class(e, "android/content/Context");
	pmc = jnu_class(e, "android/content/pm/PackageManager");
	pic = jnu_class(e, "android/content/pm/PackageInfo");
	gpm = jnu_method(e, cc, "getPackageManager",
			 "()Landroid/content/pm/PackageManager;");
	gpi = jnu_method(e, pmc, "getPackageInfo",
		"(Ljava/lang/String;I)Landroid/content/pm/PackageInfo;");
	vn = pic ? (*e)->GetFieldID(e, pic, "versionName",
				    "Ljava/lang/String;") : NULL;
	if (gpm && gpi && vn && !jnu_fail(e, "version")) {
		package_name(e, pkg, sizeof(pkg));
		pm = (*e)->CallObjectMethod(e, jnu_activity(), gpm);
		pi = pm ? (*e)->CallObjectMethod(e, pm, gpi, jnu_str(e, pkg), 0)
			: NULL;
		if (!jnu_fail(e, "getPackageInfo") && pi)
			jnu_cstr(e, (*e)->GetObjectField(e, pi, vn), dst, n);
	}
	jnu_unframe(e);
}

int plat_night(void)
{
	return plat_app && AConfiguration_getUiModeNight(plat_app->config) ==
		ACONFIGURATION_UI_MODE_NIGHT_YES;
}

/* the package name */
static void package_name(JNIEnv *e, char *dst, size_t n)
{
	jclass c = jnu_class(e, "android/content/Context");
	jmethodID m = jnu_method(e, c, "getPackageName", "()Ljava/lang/String;");
	jstring s = m ? (*e)->CallObjectMethod(e, jnu_activity(), m) : NULL;

	if (jnu_fail(e, "getPackageName") || jnu_cstr(e, s, dst, n))
		snprintf(dst, n, "io.github.x7game");
}

int plat_open_settings(const char *action, int pkg_data)
{
	JNIEnv *e = jnu_env();
	jclass ic;
	jmethodID ctor, setd, flags;
	jobject in;
	int rc = -1;

#ifdef X7_TEST_SAFE
	TS_SKIP("open Android settings %s", action);
	return -1;
#endif
	if (!e || jnu_frame(e, 16))
		return -1;
	ic = jnu_class(e, "android/content/Intent");
	ctor = jnu_method(e, ic, "<init>", "(Ljava/lang/String;)V");
	setd = jnu_method(e, ic, "setData",
			  "(Landroid/net/Uri;)Landroid/content/Intent;");
	flags = jnu_method(e, ic, "addFlags", "(I)Landroid/content/Intent;");
	if (ctor && setd && flags) {
		in = (*e)->NewObject(e, ic, ctor, jnu_str(e, action));
		if (!jnu_fail(e, "Intent") && in) {
			if (pkg_data) {
				char pkg[128], uri[160];

				package_name(e, pkg, sizeof(pkg));
				snprintf(uri, sizeof(uri), "package:%s", pkg);
				(*e)->CallObjectMethod(e, in, setd,
						       jnu_uri(e, uri));
			}
			/* FLAG_ACTIVITY_NEW_TASK */
			(*e)->CallObjectMethod(e, in, flags, 0x10000000);
			if (!jnu_fail(e, "intent"))
				rc = jnu_start(e, in);
		}
	}
	jnu_unframe(e);
	return rc;
}

int plat_is_home(void)
{
	JNIEnv *e = jnu_env();
	jclass ic, cc, pmc, ric, aic;
	jmethodID ctor, addc, gpm, resolve;
	jfieldID ai, pn;
	jobject in, pm, ri, info;
	char pkg[128], mine[128];
	int yes = 0;

	if (!e || jnu_frame(e, 24))
		return 0;
	ic = jnu_class(e, "android/content/Intent");
	cc = jnu_class(e, "android/content/Context");
	pmc = jnu_class(e, "android/content/pm/PackageManager");
	ric = jnu_class(e, "android/content/pm/ResolveInfo");
	aic = jnu_class(e, "android/content/pm/PackageItemInfo");
	ctor = jnu_method(e, ic, "<init>", "(Ljava/lang/String;)V");
	addc = jnu_method(e, ic, "addCategory",
			  "(Ljava/lang/String;)Landroid/content/Intent;");
	gpm = jnu_method(e, cc, "getPackageManager",
			 "()Landroid/content/pm/PackageManager;");
	resolve = jnu_method(e, pmc, "resolveActivity",
		"(Landroid/content/Intent;I)Landroid/content/pm/ResolveInfo;");
	ai = ric ? (*e)->GetFieldID(e, ric, "activityInfo",
				    "Landroid/content/pm/ActivityInfo;") : NULL;
	pn = aic ? (*e)->GetFieldID(e, aic, "packageName",
				    "Ljava/lang/String;") : NULL;
	if (jnu_fail(e, "home") || !ctor || !addc || !gpm || !resolve ||
	    !ai || !pn)
		goto out;
	in = (*e)->NewObject(e, ic, ctor,
			     jnu_str(e, "android.intent.action.MAIN"));
	(*e)->CallObjectMethod(e, in, addc,
			       jnu_str(e, "android.intent.category.HOME"));
	pm = (*e)->CallObjectMethod(e, jnu_activity(), gpm);
	/* MATCH_DEFAULT_ONLY: the one Android starts, the default */
	ri = pm ? (*e)->CallObjectMethod(e, pm, resolve, in, 0x10000) : NULL;
	info = ri ? (*e)->GetObjectField(e, ri, ai) : NULL;
	if (jnu_fail(e, "resolveActivity") || !info ||
	    jnu_cstr(e, (*e)->GetObjectField(e, info, pn), pkg, sizeof(pkg)))
		goto out;
	package_name(e, mine, sizeof(mine));
	yes = !strcmp(pkg, mine);
out:
	jnu_unframe(e);
	return yes;
}

int plat_storage_ok(void)
{
	JNIEnv *e = jnu_env();
	int ok = 0;

	if (!e || jnu_frame(e, 8))
		return 0;
	if (sdk_int >= 30) {
		jclass c = jnu_class(e, "android/os/Environment");
		jmethodID m = jnu_smethod(e, c, "isExternalStorageManager",
					  "()Z");

		ok = m && (*e)->CallStaticBooleanMethod(e, c, m);
		if (jnu_fail(e, "isExternalStorageManager"))
			ok = 0;
	} else {
		jclass c = jnu_class(e, "android/content/Context");
		jmethodID m = jnu_method(e, c, "checkSelfPermission",
					 "(Ljava/lang/String;)I");

		ok = m && (*e)->CallIntMethod(e, jnu_activity(), m,
			jnu_str(e, "android.permission.WRITE_EXTERNAL_STORAGE"))
			== 0;
		if (jnu_fail(e, "checkSelfPermission"))
			ok = 0;
	}
	jnu_unframe(e);
	return ok;
}

void plat_storage_ask(void)
{
	JNIEnv *e;

	if (sdk_int >= 30) {
		if (plat_open_settings(
			"android.settings.MANAGE_APP_ALL_FILES_ACCESS_PERMISSION",
			1))
			plat_open_settings(
				"android.settings.MANAGE_ALL_FILES_ACCESS_PERMISSION",
				0);
		return;
	}
	e = jnu_env();
#ifdef X7_TEST_SAFE
	TS_SKIP("requestPermissions (storage)");
	return;
#endif
	if (!e || jnu_frame(e, 8))
		return;
	{
		jclass sc = jnu_class(e, "java/lang/String");
		jobjectArray arr = sc ? (*e)->NewObjectArray(e, 2, sc, NULL) : NULL;
		jclass ac = jnu_class(e, "android/app/Activity");
		jmethodID m = jnu_method(e, ac, "requestPermissions",
					 "([Ljava/lang/String;I)V");

		if (arr && m) {
			(*e)->SetObjectArrayElement(e, arr, 0, jnu_str(e,
				"android.permission.READ_EXTERNAL_STORAGE"));
			(*e)->SetObjectArrayElement(e, arr, 1, jnu_str(e,
				"android.permission.WRITE_EXTERNAL_STORAGE"));
			(*e)->CallVoidMethod(e, jnu_activity(), m, arr, 1);
			jnu_fail(e, "requestPermissions");
		}
	}
	jnu_unframe(e);
}

/* AudioManager's STREAM_MUSIC */
int plat_volume_pct(void)
{
	JNIEnv *e = jnu_env();
	jobject am;
	jclass c;
	jmethodID gv, gm;
	int v = -1, mx;

	if (!e || jnu_frame(e, 8))
		return -1;
	am = jnu_service(e, "audio");
	c = am ? (*e)->GetObjectClass(e, am) : NULL;
	gv = jnu_method(e, c, "getStreamVolume", "(I)I");
	gm = jnu_method(e, c, "getStreamMaxVolume", "(I)I");
	if (gv && gm) {
		mx = (*e)->CallIntMethod(e, am, gm, 3);
		v = (*e)->CallIntMethod(e, am, gv, 3);
		if (jnu_fail(e, "volume") || mx <= 0)
			v = -1;
		else
			v = (v * 100 + mx / 2) / mx;
	}
	jnu_unframe(e);
	return v;
}

void plat_set_volume_pct(int pct)
{
	JNIEnv *e = jnu_env();
	jobject am;
	jclass c;
	jmethodID sv, gm;

#ifdef X7_TEST_SAFE
	TS_SKIP("set media volume %d%%", pct);
	return;
#endif
	if (!e || jnu_frame(e, 8))
		return;
	am = jnu_service(e, "audio");
	c = am ? (*e)->GetObjectClass(e, am) : NULL;
	sv = jnu_method(e, c, "setStreamVolume", "(III)V");
	gm = jnu_method(e, c, "getStreamMaxVolume", "(I)I");
	if (sv && gm) {
		int mx = (*e)->CallIntMethod(e, am, gm, 3);

		if (!jnu_fail(e, "max volume") && mx > 0) {
			pct = pct < 0 ? 0 : pct > 100 ? 100 : pct;
			(*e)->CallVoidMethod(e, am, sv, 3,
					     (pct * mx + 50) / 100, 0);
			jnu_fail(e, "setStreamVolume");
		}
	}
	jnu_unframe(e);
}

static void ask_write_settings(void);

/* Settings.System's screen_brightness (0..255) and its mode */
static int settings_int(JNIEnv *e, const char *name, int def)
{
	jclass c = jnu_class(e, "android/provider/Settings$System");
	jmethodID m = jnu_smethod(e, c, "getInt",
		"(Landroid/content/ContentResolver;Ljava/lang/String;I)I");
	int v = def;

	if (m) {
		v = (*e)->CallStaticIntMethod(e, c, m, jnu_resolver(e),
					      jnu_str(e, name), def);
		if (jnu_fail(e, name))
			v = def;
	}
	return v;
}

int plat_brightness_pct(void)
{
	JNIEnv *e = jnu_env();
	int v = -1;

	if (!e || jnu_frame(e, 16))
		return -1;
	if (settings_int(e, "screen_brightness_mode", 0) == 1)
		v = -1;
	else {
		v = settings_int(e, "screen_brightness", -1);
		v = v < 0 ? -1 : (v * 100 + 127) / 255;
	}
	jnu_unframe(e);
	return v;
}

int plat_set_brightness_pct(int pct)
{
	JNIEnv *e = jnu_env();
	jclass c;
	jmethodID can, put;
	int rc = -1;

#ifdef X7_TEST_SAFE
	TS_SKIP("set system brightness %d%%", pct);
	return 0;
#endif
	if (!e || jnu_frame(e, 16))
		return -1;
	c = jnu_class(e, "android/provider/Settings$System");
	can = jnu_smethod(e, c, "canWrite", "(Landroid/content/Context;)Z");
	put = jnu_smethod(e, c, "putInt",
		"(Landroid/content/ContentResolver;Ljava/lang/String;I)Z");
	if (can && put && (*e)->CallStaticBooleanMethod(e, c, can,
							jnu_activity()) &&
	    !jnu_fail(e, "canWrite")) {
		jobject cr = jnu_resolver(e);

		pct = pct < 1 ? 1 : pct > 100 ? 100 : pct;
		(*e)->CallStaticBooleanMethod(e, c, put, cr,
			jnu_str(e, "screen_brightness_mode"), 0);
		(*e)->CallStaticBooleanMethod(e, c, put, cr,
			jnu_str(e, "screen_brightness"), (pct * 255 + 50) / 100);
		rc = jnu_fail(e, "brightness") ? -1 : 0;
	} else {
		jnu_fail(e, "canWrite");
		ask_write_settings();
	}
	jnu_unframe(e);
	return rc;
}

/* Modify system settings' page, once in a while: a slider's steps must
 * not open it again and again */
static void ask_write_settings(void)
{
	static struct timespec at;
	struct timespec now;

	clock_gettime(CLOCK_MONOTONIC, &now);
	if (at.tv_sec && now.tv_sec - at.tv_sec < 10)
		return;
	at = now;
	plat_open_settings("android.settings.action.MANAGE_WRITE_SETTINGS", 1);
}

/* Settings.System may be written: Modify system settings is on; else its
 * page is opened (the answer is seen when the user comes back) */
static int can_write_settings(JNIEnv *e)
{
	jclass c = jnu_class(e, "android/provider/Settings$System");
	jmethodID can = jnu_smethod(e, c, "canWrite",
				    "(Landroid/content/Context;)Z");
	int ok = can && (*e)->CallStaticBooleanMethod(e, c, can,
						      jnu_activity());

	if (jnu_fail(e, "canWrite"))
		ok = 0;
	if (!ok)
		ask_write_settings();
	return ok;
}

#define NEVER_MS	2147483647	/* what Android's "never" is, where it
					   has one */

int plat_screen_timeout_s(void)
{
	JNIEnv *e = jnu_env();
	int ms;

	if (!e || jnu_frame(e, 16))
		return -1;
	ms = settings_int(e, "screen_off_timeout", -1);
	jnu_unframe(e);
	if (ms < 0)
		return -1;
	return ms >= NEVER_MS / 2 ? 0 : (ms + 500) / 1000;
}

int plat_set_screen_timeout_s(int s)
{
	JNIEnv *e = jnu_env();
	jclass c;
	jmethodID put;
	int rc = -1;

#ifdef X7_TEST_SAFE
	TS_SKIP("set system screen timeout %d s", s);
	return 0;
#endif
	if (!e || jnu_frame(e, 16))
		return -1;
	c = jnu_class(e, "android/provider/Settings$System");
	put = jnu_smethod(e, c, "putInt",
		"(Landroid/content/ContentResolver;Ljava/lang/String;I)Z");
	if (put && can_write_settings(e)) {
		(*e)->CallStaticBooleanMethod(e, c, put, jnu_resolver(e),
			jnu_str(e, "screen_off_timeout"),
			s <= 0 ? NEVER_MS : s * 1000);
		rc = jnu_fail(e, "screen timeout") ? -1 : 0;
	}
	jnu_unframe(e);
	return rc;
}

void plat_keep_screen_on(int on)
{
	uint32_t f = AWINDOW_FLAG_KEEP_SCREEN_ON;

	ANativeActivity_setWindowFlags(plat_app->activity, on ? f : 0,
				       on ? 0 : f);
}

int plat_battery(struct plat_battery *b)
{
	JNIEnv *e = jnu_env();
	jclass cc, fc, ic;
	jmethodID reg, fctor, extra;
	jobject filter, in;
	int level, scale, status;

	memset(b, 0xff, sizeof(*b));	/* -1: unknown */
	if (!e || jnu_frame(e, 16))
		return -1;
	cc = jnu_class(e, "android/content/Context");
	fc = jnu_class(e, "android/content/IntentFilter");
	ic = jnu_class(e, "android/content/Intent");
	reg = jnu_method(e, cc, "registerReceiver",
		"(Landroid/content/BroadcastReceiver;Landroid/content/IntentFilter;)"
		"Landroid/content/Intent;");
	fctor = jnu_method(e, fc, "<init>", "(Ljava/lang/String;)V");
	extra = jnu_method(e, ic, "getIntExtra", "(Ljava/lang/String;I)I");
	if (!reg || !fctor || !extra)
		goto out;
	filter = (*e)->NewObject(e, fc, fctor,
			jnu_str(e, "android.intent.action.BATTERY_CHANGED"));
	in = filter ? (*e)->CallObjectMethod(e, jnu_activity(), reg, NULL,
					     filter) : NULL;
	if (jnu_fail(e, "battery") || !in)
		goto out;
#define EXTRA(k)	(*e)->CallIntMethod(e, in, extra, jnu_str(e, k), -1)
	level = EXTRA("level");
	scale = EXTRA("scale");
	status = EXTRA("status");
	b->plugged = EXTRA("plugged");
	b->temp_dc = EXTRA("temperature");
	b->mv = EXTRA("voltage");
	b->health = EXTRA("health");
#undef EXTRA
	if (jnu_fail(e, "battery extras"))
		goto out;
	b->pct = level >= 0 && scale > 0 ? level * 100 / scale : -1;
	/* BATTERY_STATUS_CHARGING 2, FULL 5 (still on the charger) */
	b->charging = status == 2 ? 1 : 0;
	b->plugged = b->plugged > 0 ? 1 : 0;
	jnu_unframe(e);
	return 0;
out:
	jnu_unframe(e);
	return -1;
}

/* file:// uris to the emulators: the default StrictMode VM policy of an
 * app that targets Android 7+ throws on them (FileUriExposedException);
 * VmPolicy.LAX lets them through, as the emulators read the files with
 * their own storage access */
static void lax_vm_policy(JNIEnv *e)
{
	jclass sc = jnu_class(e, "android/os/StrictMode");
	jclass pc = jnu_class(e, "android/os/StrictMode$VmPolicy");
	jfieldID lax = pc ? (*e)->GetStaticFieldID(e, pc, "LAX",
		"Landroid/os/StrictMode$VmPolicy;") : NULL;
	jmethodID set = jnu_smethod(e, sc, "setVmPolicy",
				    "(Landroid/os/StrictMode$VmPolicy;)V");

	if (jnu_fail(e, "VmPolicy.LAX") || !lax || !set)
		return;
	(*e)->CallStaticVoidMethod(e, sc, set,
				   (*e)->GetStaticObjectField(e, pc, lax));
	jnu_fail(e, "setVmPolicy");
}

/* ------------------------------------------------------------- the start */

void android_main(struct android_app *app)
{
	JNIEnv *e;
	char p[600];

	plat_app = app;
	app->onAppCmd = on_cmd;
	app->onInputEvent = input_android_event;
	sdk_int = app->activity->sdkVersion;
	stderr_to_log();
	e = jnu_env();
	snprintf(files_dir, sizeof(files_dir), "%s",
		 app->activity->internalDataPath);
	/* files/ and cache/ are siblings in the app's data directory */
	snprintf(cache_dir, sizeof(cache_dir), "%s", files_dir);
	{
		char *sl = strrchr(cache_dir, '/');

		if (sl)
			snprintf(sl, sizeof(cache_dir) - (size_t)(sl - cache_dir),
				 "/cache");
	}
	if (e) {
		jnu_frame(e, 32);
		find_storage(e);
		lax_vm_policy(e);
		jnu_unframe(e);
	}
	games_volume();
	mkdirs(files_dir);
	snprintf(p, sizeof(p), "%s/run", cache_dir);
	mkdirs(p);
	snprintf(p, sizeof(p), "%s/tmp", cache_dir);
	mkdirs(p);
	snprintf(p, sizeof(p), "%s/boot/x7game", files_dir);
	mkdirs(p);
#ifdef X7_TEST_SAFE
	snprintf(p, sizeof(p), "%s/share-system", files_dir);	/* plat_path */
	mkdirs(p);
	plat_log("test-safe: ON (asan test build; destructive and outward "
		 "actions are no-ops)");
#endif
	extract_assets();
	plat_log("start: sdk %d, files %s, storage %s", sdk_int, files_dir,
		 storage_dir);

	/* the frontend wants a screen from its first frame: wait for the
	 * window */
	while (!have_window && !quit_sig)
		plat_pump(-1);
	if (!quit_sig)
		x7_main();
	plat_log("the frontend ended");
	/* a frontend that ended by itself (not destroyed): the activity
	 * goes, the glue waits for the destroy */
	if (!app->destroyRequested)
		ANativeActivity_finish(app->activity);
	while (!app->destroyRequested)
		plat_pump(-1);
}

/* Android 12's dynamic colour (Material You): the wallpaper's primary,
 * android.R.color.system_accent1_600, as RGB565; -1 before Android 12 or
 * when it cannot be read */
int plat_material_accent(uint16_t *rgb565)
{
	JNIEnv *e;
	jclass rc, resc;
	jfieldID fid;
	jmethodID gr, gc;
	jobject res;
	int id, argb, ok = -1;

	if (sdk_int < 31)
		return -1;
	e = jnu_env();
	if (!e || jnu_frame(e, 16))
		return -1;
	rc = jnu_class(e, "android/R$color");
	fid = rc ? (*e)->GetStaticFieldID(e, rc, "system_accent1_600", "I") :
		   NULL;
	if (jnu_fail(e, "system_accent1_600") || !fid)
		goto out;
	id = (*e)->GetStaticIntField(e, rc, fid);
	gr = jnu_method(e, jnu_class(e, "android/content/Context"),
			"getResources", "()Landroid/content/res/Resources;");
	res = gr ? (*e)->CallObjectMethod(e, jnu_activity(), gr) : NULL;
	resc = jnu_class(e, "android/content/res/Resources");
	gc = resc ? jnu_method(e, resc, "getColor",
			       "(ILandroid/content/res/Resources$Theme;)I") :
		    NULL;
	if (jnu_fail(e, "getResources") || !res || !gc)
		goto out;
	argb = (*e)->CallIntMethod(e, res, gc, id, NULL);
	if (jnu_fail(e, "getColor"))
		goto out;
	*rgb565 = (uint16_t)((((argb >> 16) & 0xF8) << 8) |
			     (((argb >> 8) & 0xFC) << 3) |
			     ((argb & 0xFF) >> 3));
	ok = 0;
out:
	jnu_unframe(e);
	return ok;
}