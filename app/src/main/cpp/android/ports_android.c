// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * ports_android - ports.h on Android: the Ports system is MainUI's, the
 * Android apps a rom root's ports folder names. Each port is a small text
 * file "<Name>.android" whose first line is the app's package name
 * ("com.example.doom64"); its art is images/<Name>.png beside it (labels.c),
 * its name the file's. The console's ports (a folder each, checked by
 * x7-portcfg, started by x7-launch in its sandbox) are Linux programs and
 * cannot run here, so ports.c is left out of the Android build.
 *
 * A port whose app is not installed is listed greyed, its row saying so;
 * starting one is emu_android_launch("port", <file>) (emu_android.c).
 */
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "emu_android.h"
#include "jnu.h"
#include "games.h"
#include "gmeta.h"
#include "i18n.h"
#include "ports.h"

#define EXT	".android"

int ports_is(const char *folder)
{
	return folder && !strcmp(folder, PORTS_FOLDER);
}

int ports_available(void)
{
	return 1;	/* an app is all a port needs */
}

/* the port's package: the file's first line, trimmed; 0 ok */
int ports_android_package(const char *file, char *pkg, size_t n)
{
	FILE *f = fopen(file, "re");
	char *s, *e;

	if (!f)
		return -1;
	if (!fgets(pkg, (int)n, f)) {
		fclose(f);
		return -1;
	}
	fclose(f);
	for (s = pkg; *s && isspace((unsigned char)*s); s++)
		;
	memmove(pkg, s, strlen(s) + 1);
	for (e = pkg + strlen(pkg); e > pkg && isspace((unsigned char)e[-1]);)
		*--e = 0;
	/* a package name: letters, digits, _ and dots */
	for (s = pkg; *s; s++)
		if (!isalnum((unsigned char)*s) && *s != '_' && *s != '.')
			return -1;
	return pkg[0] ? 0 : -1;
}

static int is_port_file(const char *name)
{
	size_t l = strlen(name), x = strlen(EXT);

	return name[0] != '.' && l > x && !strcasecmp(name + l - x, EXT);
}

int ports_check(const char *id, struct portinfo *pi)
{
	memset(pi, 0, sizeof(*pi));
	pi->state = GPORT_OK;
	pi->native = 1;		/* an app: it draws itself */
	snprintf(pi->name, sizeof(pi->name), "%s", id ? id : "");
	return 0;
}

static int by_name(const void *a, const void *b)
{
	return strcasecmp(((const struct ggame *)a)->name,
			  ((const struct ggame *)b)->name);
}

int ports_scan(const char *base, struct ggame **out)
{
	struct ggame *g = NULL, *e;
	struct dirent *de;
	size_t n = 0, cap = 0;
	DIR *d;

	*out = NULL;
	d = opendir(base);
	while (d && (de = readdir(d))) {
		char pkg[128];
		size_t l;

		if (!is_port_file(de->d_name))
			continue;
		if (n == cap) {
			size_t nc = cap ? cap * 2 : 16;
			struct ggame *ng = realloc(g, nc * sizeof(*ng));

			if (!ng)
				break;
			g = ng;
			cap = nc;
		}
		e = &g[n];
		memset(e, 0, sizeof(*e));
		if (snprintf(e->file, sizeof(e->file), "%s/%s", base,
			     de->d_name) >= (int)sizeof(e->file))
			continue;
		l = strlen(de->d_name) - strlen(EXT);
		snprintf(e->name, sizeof(e->name), "%.*s",
			 (int)(l < sizeof(e->name) ? l : sizeof(e->name) - 1),
			 de->d_name);
		gmeta_clear(&e->meta);
		e->port_native = 1;
		if (ports_android_package(e->file, pkg, sizeof(pkg)) ||
		    !emu_android_has_package(pkg)) {
			e->port = GPORT_BAD;	/* its row: not installed */
			e->meta.flags |= GMETA_UNSUPPORTED;
		} else {
			e->port = GPORT_OK;
		}
		n++;
	}
	if (d)
		closedir(d);
	if (!g && !(g = calloc(1, sizeof(*g))))
		return -1;
	qsort(g, n, sizeof(*g), by_name);
	*out = g;
	return (int)n;
}

const char *ports_note(const struct ggame *g)
{
	return g->port == GPORT_BAD ? T("The app is not installed") : NULL;
}

/* the port's id: its file's name without .android (its art is
 * images/<id>.png) */
int ports_id(const struct ggame *g, char *dst, size_t n)
{
	const char *b, *dot;

	if (!g->port)
		return -1;
	b = strrchr(g->file, '/');
	b = b ? b + 1 : g->file;
	dot = strrchr(b, '.');
	if (!dot || dot == b || (size_t)(dot - b) >= n)
		return -1;
	memcpy(dst, b, (size_t)(dot - b));
	dst[dot - b] = 0;
	return 0;
}

int ports_android_launch(const char *file, char *why, size_t n)
{
	JNIEnv *e = jnu_env();
	jclass cc, pmc, ic;
	jmethodID gpm, gli, flags;
	jobject pm, in = NULL;
	char pkg[128];
	int rc = -1;

	if (ports_android_package(file, pkg, sizeof(pkg))) {
		snprintf(why, n, "%s", T("Damaged port"));
		return -1;
	}
	if (!e || jnu_frame(e, 16)) {
		snprintf(why, n, "%s", T("Could not start the port."));
		return -1;
	}
	cc = jnu_class(e, "android/content/Context");
	pmc = jnu_class(e, "android/content/pm/PackageManager");
	ic = jnu_class(e, "android/content/Intent");
	gpm = jnu_method(e, cc, "getPackageManager",
			 "()Landroid/content/pm/PackageManager;");
	gli = jnu_method(e, pmc, "getLaunchIntentForPackage",
			 "(Ljava/lang/String;)Landroid/content/Intent;");
	flags = jnu_method(e, ic, "addFlags", "(I)Landroid/content/Intent;");
	if (gpm && gli && flags && !jnu_fail(e, "port launch")) {
		pm = (*e)->CallObjectMethod(e, jnu_activity(), gpm);
		in = pm ? (*e)->CallObjectMethod(e, pm, gli,
						 jnu_str(e, pkg)) : NULL;
		if (jnu_fail(e, "getLaunchIntentForPackage"))
			in = NULL;
	}
	if (in) {
		/* its own task, brought to the front as it was left */
		(*e)->CallObjectMethod(e, in, flags, (jint)0x10200000);
		if (!jnu_fail(e, "port intent"))
			rc = jnu_start(e, in);
	}
	jnu_unframe(e);
	if (rc)
		snprintf(why, n, "%s", in ? T("Could not start the port.") :
			 T("The app is not installed"));
	else
		fprintf(stderr, "x7fe: port %s: launch %s\n", file, pkg);
	return rc;
}