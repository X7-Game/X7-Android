// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * emu_android - see emu_android.h.
 *
 * emulators.txt, one recipe a line, '|' between the fields:
 *
 *   id|name|components|action|category|data|extras|flags|type
 *
 *   components  pkg/activity,... tried in order (".X" is pkg's own .X); the
 *               first installed one that Android starts is used
 *   action      the intent's action ("none": no action); %PKG% filled in
 *   data        the intent's data, a placeholder (%ROMSAF%, %ROMURI%)
 *   extras      key=value;... (value "bool:true", "int:3", "array:a,b"
 *               are typed; the rest strings)
 *   flags       NEW_TASK,CLEAR_TASK,CLEAR_TOP,...
 *   type        the data's MIME type, when the emulator's filter asks for
 *               one (a file:// uri has none of its own); optional
 *
 * The placeholders: %ROM% the file's path, %ROMURI% its file:// uri,
 * %ROMSAF% its document uri of Android's storage provider (through the
 * ROMs folder: the emulator must have been given that folder, or the
 * storage, in its own settings), %GAMEDIR% its folder, %BASENAME% its
 * name without the extension, %FILECONTENT% its first line (a Vita title
 * id), %PKG%, %CORE%, %CORE_PATH%, %RA_CONFIG%. %ROMPROVIDER% and
 * %ROMDOC% (a content provider of the launcher's own, which an app with
 * no Java code cannot have) are taken as %ROMSAF%.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "emu_android.h"
#include "games.h"
#include "i18n.h"
#include "jnu.h"
#include "plat.h"

#define EMU_FILE	"/usr/share/x7game/emulators.txt"
#define EMU_USER	"/share/system/emulators.txt"
#define EMU_MAX		64
#define COMP_MAX	8
#define EXTRA_MAX	6

struct recipe {
	char id[32], name[48];
	char *comp[COMP_MAX];
	int ncomp;
	char *action, *category, *data, *type;
	char *ek[EXTRA_MAX], *ev[EXTRA_MAX];
	int nextra;
	unsigned flags;
};

static struct recipe rec[EMU_MAX];
static int nrec, loaded;

/* the packages installed, sorted */
static char **pkgs;
static int npkgs, pkgs_read;
static unsigned pkg_stamp;

extern volatile int quit_sig;

/* ------------------------------------------------------------ recipes */

static const struct { const char *name; unsigned bit; } flag_names[] = {
	{ "NEW_TASK", 0x10000000 }, { "CLEAR_TASK", 0x00008000 },
	{ "CLEAR_TOP", 0x04000000 }, { "SINGLE_TOP", 0x20000000 },
	{ "NO_HISTORY", 0x40000000 }, { "NO_ANIMATION", 0x00010000 },
	{ "RESET_TASK_IF_NEEDED", 0x00200000 },
	{ "EXCLUDE_FROM_RECENTS", 0x00800000 },
};

static char *dup_or_null(const char *s)
{
	return s && *s ? strdup(s) : NULL;
}

/* the next '|' field of *p (cut in place) */
static char *field(char **p)
{
	char *s = *p, *e;

	if (!s)
		return "";
	e = strchr(s, '|');
	if (e) {
		*e = 0;
		*p = e + 1;
	} else {
		*p = NULL;
	}
	return s;
}

static struct recipe *find(const char *id)
{
	int i;

	for (i = 0; i < nrec; i++)
		if (!strcmp(rec[i].id, id))
			return &rec[i];
	return NULL;
}

static void parse_line(char *line)
{
	char *p = line, *id, *name, *comps, *extras, *flags, *t, *save;
	struct recipe *r;

	line[strcspn(line, "\r\n")] = 0;
	if (!line[0] || line[0] == '#')
		return;
	id = field(&p);
	name = field(&p);
	comps = field(&p);
	if (!id[0] || !comps[0])
		return;
	r = find(id);
	if (!r) {		/* a later file replaces an earlier recipe */
		if (nrec == EMU_MAX)
			return;
		r = &rec[nrec++];
	}
	memset(r, 0, sizeof(*r));
	snprintf(r->id, sizeof(r->id), "%s", id);
	snprintf(r->name, sizeof(r->name), "%s", name[0] ? name : id);
	for (t = strtok_r(comps, ",", &save); t && r->ncomp < COMP_MAX;
	     t = strtok_r(NULL, ",", &save))
		if (strchr(t, '/'))
			r->comp[r->ncomp++] = strdup(t);
	r->action = dup_or_null(field(&p));
	r->category = dup_or_null(field(&p));
	r->data = dup_or_null(field(&p));
	extras = field(&p);
	flags = field(&p);
	r->type = dup_or_null(field(&p));
	for (t = strtok_r(extras, ";", &save); t && r->nextra < EXTRA_MAX;
	     t = strtok_r(NULL, ";", &save)) {
		char *eq = strchr(t, '=');

		if (!eq)
			continue;
		*eq = 0;
		r->ek[r->nextra] = strdup(t);
		r->ev[r->nextra++] = strdup(eq + 1);
	}
	for (t = strtok_r(flags, ",", &save); t; t = strtok_r(NULL, ",", &save)) {
		size_t i;

		for (i = 0; i < sizeof(flag_names) / sizeof(flag_names[0]); i++)
			if (!strcmp(t, flag_names[i].name))
				r->flags |= flag_names[i].bit;
	}
}

static void load_file(const char *logical)
{
	char path[600], line[1024];
	FILE *f;

	path_of(path, sizeof(path), logical);
	f = fopen(path, "re");
	if (!f)
		return;
	while (fgets(line, sizeof(line), f))
		parse_line(line);
	fclose(f);
}

static void load(void)
{
	if (loaded)
		return;
	loaded = 1;
	load_file(EMU_FILE);
	load_file(EMU_USER);	/* the user's own, over the built-in */
	fprintf(stderr, "x7fe: emulators: %d recipes\n", nrec);
}

/* ----------------------------------------------------------- packages */

static int pkg_cmp(const void *a, const void *b)
{
	return strcmp(*(char *const *)a, *(char *const *)b);
}

static void read_packages(void)
{
	JNIEnv *e = jnu_env();
	jclass cc, pmc, lc, aic;
	jmethodID gpm, gia, size, get;
	jfieldID pn;
	jobject pm, list;
	int i, n;

	for (i = 0; i < npkgs; i++)
		free(pkgs[i]);
	free(pkgs);
	pkgs = NULL;
	npkgs = 0;
	pkgs_read = 1;
	if (!e || jnu_frame(e, 16))
		return;
	cc = jnu_class(e, "android/content/Context");
	pmc = jnu_class(e, "android/content/pm/PackageManager");
	lc = jnu_class(e, "java/util/List");
	aic = jnu_class(e, "android/content/pm/ApplicationInfo");
	gpm = jnu_method(e, cc, "getPackageManager",
			 "()Landroid/content/pm/PackageManager;");
	gia = jnu_method(e, pmc, "getInstalledApplications",
			 "(I)Ljava/util/List;");
	size = jnu_method(e, lc, "size", "()I");
	get = jnu_method(e, lc, "get", "(I)Ljava/lang/Object;");
	pn = aic ? (*e)->GetFieldID(e, aic, "packageName",
				    "Ljava/lang/String;") : NULL;
	if (!gpm || !gia || !size || !get || !pn || jnu_fail(e, "packages"))
		goto out;
	pm = (*e)->CallObjectMethod(e, jnu_activity(), gpm);
	list = pm ? (*e)->CallObjectMethod(e, pm, gia, 0) : NULL;
	if (jnu_fail(e, "getInstalledApplications") || !list)
		goto out;
	n = (*e)->CallIntMethod(e, list, size);
	pkgs = calloc((size_t)(n > 0 ? n : 1), sizeof(*pkgs));
	if (!pkgs)
		goto out;
	for (i = 0; i < n; i++) {
		jobject ai = (*e)->CallObjectMethod(e, list, get, i);
		jstring s = ai ? (*e)->GetObjectField(e, ai, pn) : NULL;
		char buf[256];

		if (!jnu_cstr(e, s, buf, sizeof(buf)))
			pkgs[npkgs++] = strdup(buf);
		if (s)
			(*e)->DeleteLocalRef(e, s);
		if (ai)
			(*e)->DeleteLocalRef(e, ai);
	}
	jnu_fail(e, "package list");
	qsort(pkgs, (size_t)npkgs, sizeof(*pkgs), pkg_cmp);
	/* the stamp: the names, FNV-1a */
	pkg_stamp = 2166136261u;
	for (i = 0; i < npkgs; i++) {
		const unsigned char *s = (const unsigned char *)pkgs[i];

		for (; *s; s++)
			pkg_stamp = (pkg_stamp ^ *s) * 16777619u;
		pkg_stamp = (pkg_stamp ^ '\n') * 16777619u;
	}
out:
	jnu_unframe(e);
	fprintf(stderr, "x7fe: emulators: %d packages installed\n", npkgs);
}

static int has_pkg(const char *pkg)
{
	if (!pkgs_read)
		read_packages();
	return npkgs && bsearch(&pkg, pkgs, (size_t)npkgs, sizeof(*pkgs),
				pkg_cmp) != NULL;
}

/* the component's package (into dst) */
static void comp_pkg(const char *comp, char *dst, size_t n)
{
	size_t l = strcspn(comp, "/");

	snprintf(dst, n, "%.*s", (int)l, comp);
}

/* the first installed component of r, -1 none */
static int installed_comp(const struct recipe *r)
{
	char pkg[128];
	int i;

	for (i = 0; i < r->ncomp; i++) {
		comp_pkg(r->comp[i], pkg, sizeof(pkg));
		if (has_pkg(pkg))
			return i;
	}
	return -1;
}

int emu_android_has_package(const char *pkg)
{
	return pkg && *pkg && has_pkg(pkg);
}

void emu_android_refresh(void)
{
	pkgs_read = 0;
}

unsigned emu_android_stamp(void)
{
	if (!pkgs_read)
		read_packages();
	return pkg_stamp;
}

int emu_android_pkg_is_emulator(const char *pkg)
{
	size_t l = strlen(pkg);
	int i, j;

	load();
	for (i = 0; i < nrec; i++)
		for (j = 0; j < rec[i].ncomp; j++)
			if (!strncmp(rec[i].comp[j], pkg, l) &&
			    rec[i].comp[j][l] == '/')
				return 1;
	return 0;
}

/* the token's recipe; *core gets ra:'s core */
static struct recipe *recipe_of(const char *token, const char **core)
{
	load();
	*core = NULL;
	if (!strncmp(token, "ra:", 3)) {
		*core = token + 3;
		return find("retroarch");
	}
	if (!strncmp(token, "sa:", 3))
		token += 3;
	return find(token);
}

int emu_android_installed(const char *token)
{
	const char *core;
	struct recipe *r = recipe_of(token, &core);

	return r && installed_comp(r) >= 0;
}

void emu_android_name(const char *token, char *dst, size_t n)
{
	const char *core;
	struct recipe *r = recipe_of(token, &core);

	if (r && core)
		snprintf(dst, n, "%s (%s)", r->name, core);
	else if (r)
		snprintf(dst, n, "%s", r->name);
	else
		snprintf(dst, n, "%s", token);
}

/* ------------------------------------------------------------- launch */

struct ctx {
	const char *file, *pkg, *core;
	char saf[1024], uri[1024], content[128];
	int have_saf, have_uri, have_content;
};

/* the storage provider's document id of an absolute path: "primary:roms/
 * psx/a.chd" on the shared storage, "1234-ABCD:roms/..." on a card */
static int doc_id(const char *path, char *dst, size_t n)
{
	const char *st = plat_storage_dir();
	size_t sl = strlen(st);

	if (!strncmp(path, st, sl) && (path[sl] == '/' || !path[sl])) {
		snprintf(dst, n, "primary:%s", path[sl] ? path + sl + 1 : "");
		return 0;
	}
	if (!strncmp(path, "/storage/", 9)) {
		const char *vol = path + 9, *sl2 = strchr(vol, '/');

		if (!sl2)
			sl2 = vol + strlen(vol);
		snprintf(dst, n, "%.*s:%s", (int)(sl2 - vol), vol,
			 *sl2 ? sl2 + 1 : "");
		return 0;
	}
	return -1;
}

/* the tree the document uri goes through: the volume's roms folder when
 * the file is in one, else the volume's root */
static void tree_id(const char *doc, char *dst, size_t n)
{
	const char *colon = strchr(doc, ':');
	size_t vl = colon ? (size_t)(colon - doc) : 0;

	if (colon && !strncmp(colon + 1, "roms/", 5))
		snprintf(dst, n, "%.*s:roms", (int)vl, doc);
	else
		snprintf(dst, n, "%.*s:", (int)vl, doc);
}

static int make_saf(JNIEnv *e, struct ctx *c)
{
	char doc[700], tree[200];
	jclass dc;
	jmethodID bt, bd, ts;
	jobject turi, duri;
	jstring s;

	if (doc_id(c->file, doc, sizeof(doc)))
		return -1;
	tree_id(doc, tree, sizeof(tree));
	dc = jnu_class(e, "android/provider/DocumentsContract");
	bt = jnu_smethod(e, dc, "buildTreeDocumentUri",
		"(Ljava/lang/String;Ljava/lang/String;)Landroid/net/Uri;");
	bd = jnu_smethod(e, dc, "buildDocumentUriUsingTree",
		"(Landroid/net/Uri;Ljava/lang/String;)Landroid/net/Uri;");
	if (!bt || !bd)
		return -1;
	turi = (*e)->CallStaticObjectMethod(e, dc, bt,
		jnu_str(e, "com.android.externalstorage.documents"),
		jnu_str(e, tree));
	duri = turi ? (*e)->CallStaticObjectMethod(e, dc, bd, turi,
						   jnu_str(e, doc)) : NULL;
	if (jnu_fail(e, "document uri") || !duri)
		return -1;
	ts = jnu_method(e, (*e)->GetObjectClass(e, duri), "toString",
			"()Ljava/lang/String;");
	s = ts ? (*e)->CallObjectMethod(e, duri, ts) : NULL;
	return jnu_cstr(e, s, c->saf, sizeof(c->saf));
}

static int make_uri(JNIEnv *e, struct ctx *c)
{
	jclass fc = jnu_class(e, "java/io/File");
	jclass uc = jnu_class(e, "android/net/Uri");
	jmethodID ctor = jnu_method(e, fc, "<init>", "(Ljava/lang/String;)V");
	jmethodID from = jnu_smethod(e, uc, "fromFile",
				     "(Ljava/io/File;)Landroid/net/Uri;");
	jmethodID ts = jnu_method(e, uc, "toString", "()Ljava/lang/String;");
	jobject f, u;

	if (!ctor || !from || !ts)
		return -1;
	f = (*e)->NewObject(e, fc, ctor, jnu_str(e, c->file));
	u = f ? (*e)->CallStaticObjectMethod(e, uc, from, f) : NULL;
	if (jnu_fail(e, "file uri") || !u)
		return -1;
	return jnu_cstr(e, (*e)->CallObjectMethod(e, u, ts), c->uri,
			sizeof(c->uri));
}

/* the first line of a small file (a Vita title id), else the name
 * without the extension */
static void file_content(struct ctx *c)
{
	FILE *f = fopen(c->file, "re");
	const char *base = strrchr(c->file, '/');
	char *dot;

	c->content[0] = 0;
	if (f) {
		fseek(f, 0, SEEK_END);
		if (ftell(f) < 4096) {
			fseek(f, 0, SEEK_SET);
			if (fgets(c->content, sizeof(c->content), f)) {
				char *s = c->content;

				if (!strncmp(s, "\xEF\xBB\xBF", 3))
					memmove(s, s + 3, strlen(s + 3) + 1);
				s[strcspn(s, "\r\n")] = 0;
			}
		}
		fclose(f);
	}
	if (c->content[0])
		return;
	snprintf(c->content, sizeof(c->content), "%s", base ? base + 1 : c->file);
	dot = strrchr(c->content, '.');
	if (dot)
		*dot = 0;
}

/* t with its placeholders filled in */
static void sub(JNIEnv *e, struct ctx *c, const char *t, char *dst, size_t n)
{
	size_t o = 0;

	while (*t && o + 1 < n) {
		const char *v = NULL;
		char tmp[700];
		size_t skip = 0;

		if (*t == '%') {
			const char *end = strchr(t + 1, '%');
			char key[24];

			if (end && end - t - 1 < (long)sizeof(key)) {
				snprintf(key, sizeof(key), "%.*s",
					 (int)(end - t - 1), t + 1);
				skip = (size_t)(end - t + 1);
				if (!strcmp(key, "ROM")) {
					v = c->file;
				} else if (!strcmp(key, "ROMSAF") ||
					   !strcmp(key, "ROMPROVIDER") ||
					   !strcmp(key, "ROMDOC")) {
					if (!c->have_saf)
						c->have_saf = make_saf(e, c) ? -1 : 1;
					v = c->have_saf > 0 ? c->saf : "";
				} else if (!strcmp(key, "ROMURI")) {
					if (!c->have_uri)
						c->have_uri = make_uri(e, c) ? -1 : 1;
					v = c->have_uri > 0 ? c->uri : "";
				} else if (!strcmp(key, "GAMEDIR")) {
					const char *sl = strrchr(c->file, '/');

					snprintf(tmp, sizeof(tmp), "%.*s",
						 (int)(sl ? sl - c->file : 0), c->file);
					v = tmp;
				} else if (!strcmp(key, "BASENAME")) {
					const char *sl = strrchr(c->file, '/');
					char *dot;

					snprintf(tmp, sizeof(tmp), "%s",
						 sl ? sl + 1 : c->file);
					dot = strrchr(tmp, '.');
					if (dot)
						*dot = 0;
					v = tmp;
				} else if (!strcmp(key, "FILECONTENT")) {
					if (!c->have_content) {
						file_content(c);
						c->have_content = 1;
					}
					v = c->content;
				} else if (!strcmp(key, "PKG")) {
					v = c->pkg;
				} else if (!strcmp(key, "CORE")) {
					v = c->core ? c->core : "";
				} else if (!strcmp(key, "CORE_PATH")) {
					snprintf(tmp, sizeof(tmp),
						 "/data/data/%s/cores/%s_libretro_android.so",
						 c->pkg, c->core ? c->core : "");
					v = tmp;
				} else if (!strcmp(key, "RA_CONFIG")) {
					snprintf(tmp, sizeof(tmp),
						 "%s/Android/data/%s/files/retroarch.cfg",
						 plat_storage_dir(), c->pkg);
					v = tmp;
				} else {
					skip = 0;	/* not ours: as is */
				}
			}
		}
		if (v) {
			size_t l = strlen(v);

			if (o + l >= n)
				l = n - 1 - o;
			memcpy(dst + o, v, l);
			o += l;
			t += skip;
		} else {
			dst[o++] = *t++;
		}
	}
	dst[o] = 0;
}

/* intent.putExtra(k, typed v) */
static void put_extra(JNIEnv *e, jobject in, jclass ic, struct ctx *c,
		      const char *k, const char *v)
{
	char val[1024];

	if (!strncmp(v, "bool:", 5)) {
		jmethodID m = jnu_method(e, ic, "putExtra",
			"(Ljava/lang/String;Z)Landroid/content/Intent;");

		if (m)
			(*e)->CallObjectMethod(e, in, m, jnu_str(e, k),
					       (jboolean)!strcmp(v + 5, "true"));
	} else if (!strncmp(v, "int:", 4)) {
		jmethodID m = jnu_method(e, ic, "putExtra",
			"(Ljava/lang/String;I)Landroid/content/Intent;");

		if (m)
			(*e)->CallObjectMethod(e, in, m, jnu_str(e, k),
					       (jint)atoi(v + 4));
	} else if (!strncmp(v, "array:", 6)) {
		jmethodID m = jnu_method(e, ic, "putExtra",
			"(Ljava/lang/String;[Ljava/lang/String;)Landroid/content/Intent;");
		jclass sc = jnu_class(e, "java/lang/String");
		char list[512], *t, *save;
		int cnt = 0, i = 0;
		jobjectArray arr;

		snprintf(list, sizeof(list), "%s", v + 6);
		for (t = list; *t; t++)
			cnt += *t == ',';
		cnt++;
		arr = sc ? (*e)->NewObjectArray(e, cnt, sc, NULL) : NULL;
		if (!m || !arr)
			return;
		for (t = strtok_r(list, ",", &save); t && i < cnt;
		     t = strtok_r(NULL, ",", &save)) {
			sub(e, c, t, val, sizeof(val));
			(*e)->SetObjectArrayElement(e, arr, i++, jnu_str(e, val));
		}
		(*e)->CallObjectMethod(e, in, m, jnu_str(e, k), arr);
	} else {
		jmethodID m = jnu_method(e, ic, "putExtra",
			"(Ljava/lang/String;Ljava/lang/String;)Landroid/content/Intent;");

		sub(e, c, v, val, sizeof(val));
		if (m)
			(*e)->CallObjectMethod(e, in, m, jnu_str(e, k),
					       jnu_str(e, val));
	}
	jnu_fail(e, k);
}

/* Settings.Secure's default_input_method (RetroArch keeps its on-screen
 * keyboard working with it) */
static void ime_of(JNIEnv *e, char *dst, size_t n)
{
	jclass c = jnu_class(e, "android/provider/Settings$Secure");
	jmethodID m = jnu_smethod(e, c, "getString",
		"(Landroid/content/ContentResolver;Ljava/lang/String;)Ljava/lang/String;");
	jstring s = m ? (*e)->CallStaticObjectMethod(e, c, m, jnu_resolver(e),
		jnu_str(e, "default_input_method")) : NULL;

	if (jnu_fail(e, "ime") || jnu_cstr(e, s, dst, n))
		dst[0] = 0;
}

/* one component tried: 0 Android started it */
static int start_one(JNIEnv *e, const struct recipe *r, const char *comp,
		     struct ctx *c)
{
	char pkg[128], cls[256], buf[1024];
	const char *act = strchr(comp, '/') + 1;
	jclass ic, cnc;
	jmethodID ctor0, ctor1, setc, addc, setd, flags;
	jobject in, cn;
	int i, rc = -1;

	if (jnu_frame(e, 64))
		return -1;
	comp_pkg(comp, pkg, sizeof(pkg));
	c->pkg = pkg;
	if (act[0] == '.')
		snprintf(cls, sizeof(cls), "%s%s", pkg, act);
	else
		snprintf(cls, sizeof(cls), "%s", act);
	ic = jnu_class(e, "android/content/Intent");
	cnc = jnu_class(e, "android/content/ComponentName");
	ctor0 = jnu_method(e, ic, "<init>", "()V");
	ctor1 = jnu_method(e, ic, "<init>", "(Ljava/lang/String;)V");
	setc = jnu_method(e, ic, "setComponent",
		"(Landroid/content/ComponentName;)Landroid/content/Intent;");
	addc = jnu_method(e, ic, "addCategory",
		"(Ljava/lang/String;)Landroid/content/Intent;");
	setd = jnu_method(e, ic, "setData",
		"(Landroid/net/Uri;)Landroid/content/Intent;");
	flags = jnu_method(e, ic, "addFlags", "(I)Landroid/content/Intent;");
	if (!ctor0 || !ctor1 || !setc || !addc || !setd || !flags || !cnc)
		goto out;
	if (r->action && !strcmp(r->action, "none")) {
		in = (*e)->NewObject(e, ic, ctor0);
	} else {
		sub(e, c, r->action ? r->action : "android.intent.action.MAIN",
		    buf, sizeof(buf));
		in = (*e)->NewObject(e, ic, ctor1, jnu_str(e, buf));
	}
	{
		jmethodID cctor = jnu_method(e, cnc, "<init>",
			"(Ljava/lang/String;Ljava/lang/String;)V");

		cn = cctor ? (*e)->NewObject(e, cnc, cctor, jnu_str(e, pkg),
					     jnu_str(e, cls)) : NULL;
	}
	if (jnu_fail(e, "intent") || !in || !cn)
		goto out;
	(*e)->CallObjectMethod(e, in, setc, cn);
	if (r->category)
		(*e)->CallObjectMethod(e, in, addc, jnu_str(e, r->category));
	if (r->data) {
		sub(e, c, r->data, buf, sizeof(buf));
		if (buf[0] && r->type)
			(*e)->CallObjectMethod(e, in, jnu_method(e, ic,
				"setDataAndType", "(Landroid/net/Uri;Ljava/lang/String;)Landroid/content/Intent;"),
				jnu_uri(e, buf), jnu_str(e, r->type));
		else if (buf[0])
			(*e)->CallObjectMethod(e, in, setd, jnu_uri(e, buf));
	}
	for (i = 0; i < r->nextra; i++)
		put_extra(e, in, ic, c, r->ek[i], r->ev[i]);
	if (!strcmp(r->id, "retroarch")) {
		ime_of(e, buf, sizeof(buf));
		if (buf[0])
			put_extra(e, in, ic, c, "IME", buf);
	}
	(*e)->CallObjectMethod(e, in, flags,
			       (jint)(r->flags ? r->flags : 0x10000000));
	if (jnu_fail(e, "intent setup"))
		goto out;
	fprintf(stderr, "x7fe: launch %s/%s with %s\n", pkg, cls, c->file);
	rc = jnu_start(e, in);
out:
	jnu_unframe(e);
	return rc;
}

int emu_android_launch(const char *token, const char *file, char *why,
		       size_t n)
{
	JNIEnv *e = jnu_env();
	const char *core;
	struct recipe *r = recipe_of(token, &core);
	struct ctx c;
	char pkg[128];
	int i, any = 0;

	if (!r) {
		snprintf(why, n, "%s", T("Unknown emulator"));
		return -1;
	}
	if (!e) {
		snprintf(why, n, "%s", T("Could not start the emulator."));
		return -1;
	}
	memset(&c, 0, sizeof(c));
	c.file = file;
	c.core = core;
	/* the freshest list: an emulator may have come or gone */
	read_packages();
	for (i = 0; i < r->ncomp; i++) {
		comp_pkg(r->comp[i], pkg, sizeof(pkg));
		if (!has_pkg(pkg))
			continue;
		any = 1;
		if (!start_one(e, r, r->comp[i], &c))
			return 0;
	}
	if (any)
		snprintf(why, n, "%s", T("Could not start the emulator."));
	else
		snprintf(why, n, T("%s is not installed"), r->name);
	return -1;
}

static long long mono_ms(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec * 1000LL + ts.tv_nsec / 1000000;
}

int emu_android_wait(void)
{
	long long t0 = mono_ms();

	/* the emulator comes to the front: the frontend is paused. Android
	 * drops a start it will not make without a word: not in 5 s, it
	 * did not happen */
	while (plat_visible() && !quit_sig) {
		if (mono_ms() - t0 > 5000)
			return -1;
		plat_pump(100);
	}
	/* the game runs: wait for the frontend to be in front again */
	while (!plat_visible() && !quit_sig)
		plat_pump(60000);
	emu_android_refresh();
	return 0;
}
