// SPDX-License-Identifier: GPL-3.0-or-later
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdarg.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/stat.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <time.h>
#include "scraper.h"
#include "scraper_json.h"
#include "scraper_stream.h"
#include "scraper_db.h"
#include "scraper_match.h"
#include "scraper_hash.h"
#include "games.h"
#include "image_android.h"
#include "scraper_fit.h"
#include "http_android.h"
#include "i18n.h"
#include "plat.h"
#include "scraper_credentials.h"

#define SYSTEMS_FILE	"/usr/share/x7game/systems.txt"

struct scrape scraper;
static pthread_t thread;
static FILE *logfile;
static pthread_mutex_t loglock = PTHREAD_MUTEX_INITIALIZER;

int scrape_tgdb_index(struct scrape *);
void scraper_log(const char *fmt, ...)
{
	pthread_mutex_lock(&loglock);
	if (logfile) { va_list ap; va_start(ap, fmt); vfprintf(logfile, fmt, ap); va_end(ap); fputc('\n', logfile); fflush(logfile); }
	pthread_mutex_unlock(&loglock);
}

/* the log file, opened once: under the same lock scraper_log() writes with */
static void ensure_logfile(void)
{
	pthread_mutex_lock(&loglock);
	if (!logfile) {
		char path[600], dir[600];
		snprintf(dir, sizeof(dir), "%s", plat_cache_dir()); scraper_mkdirs(dir);
		snprintf(path, sizeof(path), "%s/scraper.log", plat_cache_dir());
		logfile = fopen(path, "a");
	}
	pthread_mutex_unlock(&loglock);
}

void scraper_snapshot(struct scrape_snapshot *out)
{
	if (!out) return;
	pthread_mutex_lock(&loglock);
	snprintf(out->current, sizeof(out->current), "%s", scraper.current);
	snprintf(out->message, sizeof(out->message), "%s", scraper.message);
	snprintf(out->status, sizeof(out->status), "%s", scraper.status);
	out->running = scraper.running;
	out->total = scraper.total;
	out->done = scraper.done;
	out->found = scraper.found;
	out->missing = scraper.missing;
	out->skipped = scraper.skipped;
	out->errors = scraper.errors;
	pthread_mutex_unlock(&loglock);
}

void scraper_cache_path(char *dst, size_t n, const char *rel)
{
	snprintf(dst, n, "%s/scraper", plat_cache_dir());
	if (rel && *rel) { strncat(dst, "/", n - strlen(dst) - 1); strncat(dst, rel, n - strlen(dst) - 1); }
}

void scraper_mkdirs(const char *path)
{
	char tmp[1200]; snprintf(tmp, sizeof(tmp), "%s", path);
	for (char *p = tmp + 1; *p; p++) if (*p == '/') { *p = 0; mkdir(tmp, 0700); *p = '/'; }
	mkdir(tmp, 0700);
}

static void defaults(void)
{
	if (!scraper.priority[0] && !scraper.priority[1] && !scraper.priority[2] && !scraper.priority[3] && !scraper.priority[4]) {
		int p[5] = {0, 1, 2, 3, 4}; memcpy(scraper.priority, p, sizeof(p));
	}
	if (!scraper.regions[0]) snprintf(scraper.regions, sizeof(scraper.regions), "us,wor,eu,jp");
	if (!scraper.soft[0]) snprintf(scraper.soft, sizeof(scraper.soft), "X7-Game-Android");
}

static void strip_nl(char *s)
{
	s[strcspn(s, "\r\n")] = 0;
}

/* where the folder is in the chosen systems */
static char *chosen_at(const char *folder)
{
	size_t l = strlen(folder);
	for (char *p = scraper.systems; l && (p = strstr(p, folder)); p += l)
		if (p[l] == ',' && (p == scraper.systems || p[-1] == ',')) return p;
	return NULL;
}

int scraper_chosen(const char *folder) { return chosen_at(folder) != NULL; }

void scraper_choose(const char *folder, int on)
{
	char *p = chosen_at(folder);
	size_t l = strlen(folder), used = strlen(scraper.systems);
	if (p && !on) memmove(p, p + l + 1, strlen(p + l + 1) + 1);
	if (!p && on && used + l + 2 <= sizeof(scraper.systems)) snprintf(scraper.systems + used, sizeof(scraper.systems) - used, "%s,", folder);
}

void scraper_settings_load(void)
{
	char path[600]; FILE *f; char line[sizeof(scraper.systems) + 16];
	int old = 0;
	defaults();
	/* the pictures games already have stay unless asked otherwise */
	scraper.only_missing = 1;
	snprintf(path, sizeof(path), "%s/scraper.conf", plat_files_dir());
	f = fopen(path, "r");
	if (!f) { scraper.all_systems = 1; return; }
	while (fgets(line, sizeof(line), f)) {
		char *eq = strchr(line, '='); if (!eq) continue;
		*eq++ = 0; strip_nl(line); strip_nl(eq);
		if (!strcmp(line, "user")) snprintf(scraper.user, sizeof(scraper.user), "%s", eq);
		else if (!strcmp(line, "password")) snprintf(scraper.password, sizeof(scraper.password), "%s", eq);
		else if (!strcmp(line, "soft")) snprintf(scraper.soft, sizeof(scraper.soft), "%s", eq);
		else if (!strcmp(line, "regions")) snprintf(scraper.regions, sizeof(scraper.regions), "%s", eq);
		else if (!strcmp(line, "priority")) {
			int p[5], n = sscanf(eq, "%d,%d,%d,%d,%d", &p[0], &p[1], &p[2], &p[3], &p[4]);
			if (n == 5) {
				int seen = 0;
				for (int i = 0; i < 5; i++) if (p[i] < 0 || p[i] > 4 || (seen & (1 << p[i]))) { seen = 0; break; } else seen |= 1 << p[i];
				if (seen == 31) memcpy(scraper.priority, p, sizeof(p));
			}
		} else if (!strcmp(line, "only_missing")) scraper.only_missing = atoi(eq) ? 1 : 0;
		else if (!strcmp(line, "all_systems")) scraper.all_systems = atoi(eq) ? 1 : 0;
		else if (!strcmp(line, "systems")) {
			int places = strlen(eq) == 320 && !strchr(eq, ',') ? 160 : 0, n = games_nshown();
			scraper.systems[0] = 0;
			/* up to 0.1.45: two digits for each place in the list */
			for (int i = 0; i < places && i < n; i++) if (strncmp(eq + i * 2, "00", 2)) { scraper_choose(games_get(i)->folder, 1); old = 1; }
			for (char *save, *t = places ? NULL : strtok_r(eq, ",", &save); t; t = strtok_r(NULL, ",", &save)) scraper_choose(t, 1);
		}
	}
	fclose(f);
	/* none was ever chosen */
	if (!scraper.all_systems && !scraper.systems[0]) scraper.all_systems = 1;
	if (old) scraper_settings_save();
}

static void conf_field(FILE *f, const char *key, const char *val)
{
	fprintf(f, "%s=", key);
	for (; *val; val++) if (*val != '\r' && *val != '\n') fputc(*val, f);
	fputc('\n', f);
}

void scraper_settings_save(void)
{
	char path[600], tmp[640]; FILE *f;
	snprintf(path, sizeof(path), "%s/scraper.conf", plat_files_dir());
	snprintf(tmp, sizeof(tmp), "%s.tmp", path);
	f = fopen(tmp, "w"); if (!f) return;
	chmod(tmp, 0600);
	conf_field(f, "user", scraper.user);
	conf_field(f, "password", scraper.password);
	conf_field(f, "soft", scraper.soft);
	conf_field(f, "regions", scraper.regions);
	fprintf(f, "priority=%d,%d,%d,%d,%d\n", scraper.priority[0], scraper.priority[1], scraper.priority[2], scraper.priority[3], scraper.priority[4]);
	fprintf(f, "only_missing=%d\nall_systems=%d\n", scraper.only_missing ? 1 : 0, scraper.all_systems ? 1 : 0);
	conf_field(f, "systems", scraper.systems);
	int rc = fflush(f) || fsync(fileno(f)) ? -1 : 0;
	fclose(f);
	if (!rc && rename(tmp, path)) rc = -1;
	if (rc) unlink(tmp);
}

static void enc(const char *s, char *out, size_t n)
{
	size_t k = 0;
	for (; *s && k + 4 < n; s++) {
		unsigned char c = (unsigned char)*s;
		if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') out[k++] = (char)c;
		else k += (size_t)snprintf(out + k, n - k, "%%%02X", c);
	}
	out[k] = 0;
}

/* ------------------------------------------------------------ requests */

struct reply { int code; unsigned char *data; size_t n; };

/* the servers that failed, and until when they are left alone */
static struct rest { char host[64]; time_t until; int rc; } rests[8];
#define NRESTS	(sizeof(rests) / sizeof(rests[0]))

/* libretro's own server is given up for this run: it has not what its lists
 * say (in 2026: nothing at all), and GitHub has all of it too */
#define LR_SERVER	"https://thumbnails.libretro.com/"
static int lr_off;

static long long uptime_ms(void)
{
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec * 1000LL + t.tv_nsec / 1000000;
}

static time_t uptime(void) { return (time_t)(uptime_ms() / 1000); }

/* the place of <url>'s server, a new one's instead of the one that needs it
 * the least */
static struct rest *rest_of(const char *url)
{
	const char *host = strstr(url, "//") ? strstr(url, "//") + 2 : url;
	char name[64];
	struct rest *r = rests;

	snprintf(name, sizeof(name), "%.*s", (int)strcspn(host, "/"), host);
	for (struct rest *p = rests; p < rests + NRESTS; p++) {
		if (!strcmp(p->host, name)) return p;
		if (p->until < r->until) r = p;
	}
	memset(r, 0, sizeof(*r));
	snprintf(r->host, sizeof(r->host), "%s", name);
	return r;
}

static int any_rests(void)
{
	for (size_t i = 0; i < NRESTS; i++) if (uptime() < rests[i].until) return 1;
	return 0;
}

/* a failure that passes: the network, a busy server, GitHub's limit */
static int passing(const char *url, int rc)
{
	int github = !strncmp(url, "https://api.github", 18) || !strncmp(url, "https://raw.github", 18);
	return rc == -1 || rc == -429 || rc <= -500 || (rc == -403 && github);
}

/* ScreenScraper's lookups start 1.2 s apart or more (X7 Scraper's pace
 * without an account); its pictures need not wait. Never two at once */
static void ss_pace(const char *url)
{
	static long long next;
	long long now;

	if (!strstr(url, "screenscraper.fr/api2/jeu")) return;
	while ((now = uptime_ms()) < next && !scraper.cancel) usleep((useconds_t)(next - now) * 1000);
	next = now + 1200;
}

/* One GET, into the file <path> or, when that is NULL, into <r>: 0, else less,
 * the HTTP status (-404) or -1. After a failure that passes it is tried again
 * in 2, 4 and 8 seconds, only once when it took long to fail; a server that
 * goes on failing is left alone for some minutes, and that is its answer until
 * then */
static int request(const char *url, const char *path, struct reply *r, int timeout)
{
	static const char *const hdr[] = { "User-Agent", "X7Game-Android", NULL };
	struct rest *s = rest_of(url);
	int rc, slow = 0;

	if (uptime() < s->until) return s->rc;
	for (int n = 0; ; n++) {
		time_t t;
		ss_pace(url);
		if (scraper.cancel) return -1;
		t = uptime();
		if (path) rc = http_android_download(url, path, NULL, &scraper.cancel, timeout);
		else {
			free(r->data);
			memset(r, 0, sizeof(*r));
			r->code = http_android_get(url, hdr, &r->data, &r->n, timeout);
			rc = r->code == 200 && r->n ? 0 : r->code == 200 || r->code < 1 ? -1 : -r->code;
		}
		slow |= uptime() - t > 15;
		if (scraper.cancel || !passing(url, rc)) return rc;
		if (!strncmp(url, LR_SERVER, sizeof(LR_SERVER) - 1)) { lr_off = 1; return rc; }
		if (n == 3 || (n && slow) || rc == -403) break;
		for (int ms = 2000 << n; ms > 0 && !scraper.cancel; ms -= 100) usleep(100000);
	}
	s->rc = rc;
	s->until = uptime() + (rc == -1 && !slow ? 60 : 300);
	scraper_log("%s left alone for a while (%d)", s->host, rc);
	return rc;
}

int scraper_download(const char *url, const char *path, int timeout)
{
	char tmp[1200];
	int rc;
	snprintf(tmp, sizeof(tmp), "%s.dl", path);
	if (!(rc = request(url, tmp, NULL, timeout)) && rename(tmp, path)) rc = -1;
	if (rc) unlink(tmp);
	return rc;
}

/* ------------------------------------------------------------- stickers */

/* The date of a sticker that is a second choice, as a source before it did not
 * answer: "missing only" does not count it. Two days either way, as a FAT card
 * keeps the local time */
#define SECOND_DATE	473472000	/* 1985-01-02 */

static int is_second(const char *path)
{
	struct stat st;
	return !stat(path, &st) && llabs((long long)st.st_mtime - SECOND_DATE) < 2 * 86400;
}

/* why the stickers can't be written (errno: the card is full, or gone): the
 * run ends, as every other would fail too */
static int no_write;

static int write_label(const char *dest, const uint16_t *px, int w, int h, int second)
{
	const struct timespec date[2] = {{ .tv_sec = SECOND_DATE }, { .tv_sec = SECOND_DATE }};
	char tmp[1200];
	unsigned char head[8] = {'X','7','L','1', (unsigned char)(w & 255), (unsigned char)(w >> 8), (unsigned char)(h & 255), (unsigned char)(h >> 8)};
	FILE *f;
	int ok, err;
	if (w < 1 || w > 256 || h < 1 || h > 256) return 0;
	snprintf(tmp, sizeof(tmp), "%s.tmp", dest);
	f = fopen(tmp, "wb");
	if (!f && errno == ENOENT) {	/* the first picture of a folder's games */
		char *name = strrchr(tmp, '/');
		*name = 0; scraper_mkdirs(tmp); *name = '/';
		f = fopen(tmp, "wb");
	}
	ok = f && fwrite(head, 1, 8, f) == 8 && fwrite(px, 2, (size_t)w * h, f) == (size_t)w * h && !fflush(f) && !fsync(fileno(f));
	err = errno;
	if (f) fclose(f);
	if (ok && second) utimensat(AT_FDCWD, tmp, date, 0);
	if (ok && !rename(tmp, dest)) return 1;
	if (ok) err = errno;
	unlink(tmp);
	scraper_log("%s: %s", dest, strerror(err));
	/* a name too long for the card is this game's trouble alone */
	if (err != ENAMETOOLONG) no_write = err;
	return 0;
}

/* ---------------------------------------------------- a game's picture */

/* X7 Scraper's way (the desktop scraper): the kinds of picture that suit the
 * system's 3D medium, in order; every picture got is fitted to the medium's
 * picture area (scraper_fit) and the share of it that had to be cut off says
 * how well it suits */

#define TRIES 3		/* pictures of one kind a source is asked for */

enum want { WANT_LABEL, WANT_BOX, WANT_TITLE, WANT_PLAY };
enum { SRC_SS, SRC_LIBRETRO, SRC_TGDB, SRC_GAMETDB, SRC_LB, SRC_OWN };
static const char *const want_name[] = {"label", "box front", "title screen", "gameplay"};
static const char *const src_name[] = {"ScreenScraper", "libretro", "TheGamesDB", "GameTDB", "LaunchBox", "the cart itself"};

/* one game's search */
struct art {
	/* model: the 3D medium the picture is fitted to; key: what each
	 * source is asked for (source_keys) */
	const char *file, *model;
	const char (*key)[32];
	float aspect;
	int kind;
	char stem[512];		/* the file's name without its extension */
	/* the best sticker so far: the first that suits, else the one that
	 * lost the least of its picture */
	uint16_t *px;
	int w, h, src, enough;
	enum want want;
	float loss;
	unsigned silent;	/* the sources (1 << SRC_x) that did not answer */
	/* asked once, kept for every kind of picture */
	int ss_asked, lb_asked, nnames;
	struct jval *ss, *game;	/* ScreenScraper's answer, the game in it */
	struct scrape_lb_game lb;
	struct scrape_rom rom;
	char names[SCRAPE_NAMES][512];
};

static int has_ext(const char *file, const char *ext)
{
	size_t l = strlen(file), e = strlen(ext);
	return l > e && !strcasecmp(file + l - e, ext);
}

/* an arcade game: a set of files, known by its name */
static int is_set(const struct art *a)
{
	return a->kind == KIND_BOARD || !strcmp(a->model, "neogeo");
}

/* the file as the databases know it, with its sums if it is no bigger than
 * <limit> */
static const struct scrape_rom *rom(struct art *a, long long limit)
{
	if (!a->rom.name[0] || (!a->rom.crc[0] && a->rom.size <= limit)) scraper_rom(a->file, is_set(a), limit, &a->rom);
	return &a->rom;
}

/* the kinds of picture to look for, in order */
static int wants(const struct art *a, enum want *w)
{
	int n = 0;
	/* an arcade game's "label" and "box" are photos of the cabinet or
	 * flyers: the title screen only */
	if (a->kind == KIND_BOARD) { w[n++] = WANT_TITLE; return n; }
	if (a->kind == KIND_SCREEN) { w[n++] = WANT_TITLE; w[n++] = WANT_PLAY; w[n++] = WANT_BOX; return n; }
	w[n++] = WANT_LABEL;
	w[n++] = WANT_BOX;
	if (a->kind == KIND_COMPUTER || !strcmp(a->model, "neogeo")) w[n++] = WANT_TITLE;
	return n;
}

/* how a picture of that kind goes on the medium (a photo of the whole
 * medium is LaunchBox's: FIT_PHOTO, see lb_offer). A computer's disk or
 * cassette is no screen: its title screen is cut like a box front */
static enum fit_shows shows_as(const struct art *a, enum want want)
{
	if (want == WANT_LABEL) return FIT_LABEL;
	if (want == WANT_BOX || a->kind == KIND_COMPUTER) return FIT_BOX;
	return FIT_SCREEN;
}

/* a full DVD keep-case wrap (back, spine, front): the front alone, the
 * right-hand 135 x 190 of it */
static void cut_front(uint8_t *rgba, int *w, int h)
{
	int sw = *w, fw;
	if ((long long)sw * 5 < (long long)h * 6) return;
	fw = h * 135 / 190;
	if (fw < 1) fw = 1;
	if (fw > sw) fw = sw;
	for (int y = 0; y < h; y++)
		memmove(rgba + (size_t)y * fw * 4, rgba + ((size_t)y * sw + sw - fw) * 4, (size_t)fw * 4);
	*w = fw;
}

/* GitHub has a picture that is the same as another as a link: a line of text
 * with the other's path. 1: <url> is that one's now */
static int follow_link(const char *file, char *url, size_t n)
{
	char to[600], *p = to, *dir = strrchr(url, '/');
	FILE *f = fopen(file, "rb");
	size_t got = f ? fread(to, 1, sizeof(to) - 1, f) : 0;

	if (f) fclose(f);
	to[got] = 0;
	if (strlen(to) != got || strchr(to, '\n') || !has_ext(to, ".png") || !dir) return 0;
	for (*dir = 0; !strncmp(p, "../", 3); p += 3) {
		if (!(dir = strrchr(url, '/'))) return 0;
		*dir = 0;
	}
	for (char *part, *save = NULL; (part = strtok_r(p, "/", &save)); p = NULL) {
		size_t used = strlen(url);
		if (used + 2 < n) { url[used++] = '/'; enc(part, url + used, n - used); }
	}
	return 1;
}

/* One picture: downloaded, fitted, kept when it is the best so far.
 * a->enough: nothing more to look for. 1 it was there, else 0 or, as
 * request(), less */
static int try_url(struct art *a, const char *from, enum want want, int src, enum fit_shows shows, int front)
{
	char tmp[1200], url[4096];
	uint8_t *rgba = NULL;
	uint16_t *px = NULL;
	struct fit_image img;
	int iw, ih, w, h, rc;
	float loss;

	if (a->enough || scraper.cancel || strncmp(from, "https://", 8)) return 0;
	snprintf(url, sizeof(url), "%s", from);
	scraper_cache_path(tmp, sizeof(tmp), "tmp/media.bin");
	for (int links = 0; ; links++) {
		if ((rc = scraper_download(url, tmp, 60000))) {
			/* what libretro's own server has not, GitHub has */
			if (passing(url, rc) && strncmp(url, LR_SERVER, sizeof(LR_SERVER) - 1)) a->silent |= 1u << src;
			return rc;
		}
		if (!image_android_rgba(tmp, &rgba, &iw, &ih)) break;
		if (src != SRC_LIBRETRO || links == 2 || !follow_link(tmp, url, sizeof(url))) { unlink(tmp); return 0; }
	}
	unlink(tmp);
	if (front) cut_front(rgba, &iw, ih);
	img = (struct fit_image){ rgba, iw, ih };
	if (!scraper_fit(&img, a->model, a->aspect, shows, &px, &w, &h, &loss)) {
		/* there is always more than one label: a poor one is kept
		 * while another is looked for. Any other picture ends it */
		if (want != WANT_LABEL || loss <= FIT_SUITS) a->enough = 1;
		if (!a->px || loss < a->loss) {
			free(a->px);
			a->px = px; a->w = w; a->h = h; a->loss = loss; a->want = want; a->src = src;
		} else free(px);
	}
	free(rgba);
	return 1;
}

/* ------------------------------------------------------------ ScreenScraper */

#define SS_API	"https://api.screenscraper.fr/api2/"

/* why it refused the last time it was asked, for the user */
static const char *ss_why;

static int ss_rests(void) { return uptime() < rest_of(SS_API)->until; }

/* Does its answer refuse, by the code or its words? Then it is left alone for
 * 5 minutes: a busy server's no is over soon, that of the day's quota at
 * midnight in France */
static int ss_refused(int code, const char *text)
{
	static const struct { int code; const char *words, *why; } no[] = {
		{0, "utilisateur", N_("the user name or the password is wrong")},
		{403, "veloppeur", N_("it does not accept this build's key")},
		{401, "non membres", N_("only its members can use it at the moment")},
		{423, "totalement ferm", N_("it is closed at the moment")},
		{426, "blacklist", N_("it does not accept this version")},
		{430, "quota", N_("today's quota is used up")},
	};
	for (size_t i = 0; i < sizeof(no) / sizeof(no[0]); i++) {
		struct rest *s;
		if (!(code && code == no[i].code) && !strcasestr(text, no[i].words)) continue;
		if (ss_why != no[i].why) scraper_log("ScreenScraper refuses (%d): %s", code, no[i].why);
		ss_why = no[i].why;
		s = rest_of(SS_API);
		s->rc = -(code ? code : 403);
		s->until = uptime() + 300;
		return 1;
	}
	return 0;
}

/* "&<key>=<val>" at the end of <url> */
static void ss_arg(char *url, size_t n, const char *key, const char *val)
{
	char q[2048];
	size_t used = strlen(url);
	enc(val, q, sizeof(q));
	snprintf(url + used, n - used, "&%s=%s", key, q);
}

/* the address of <page> with <args>, the key and the login */
static void ss_url(char *url, size_t n, const char *page, const char *args)
{
	snprintf(url, n, SS_API "%s.php?output=json%s", page, args);
	ss_arg(url, n, "devid", SS_DEV_ID);
	ss_arg(url, n, "devpassword", SS_DEV_PASSWORD);
	ss_arg(url, n, "softname", scraper.soft);
	if (!scraper.user[0]) return;
	ss_arg(url, n, "ssid", scraper.user);
	ss_arg(url, n, "sspassword", scraper.password);
}

/* With a wrong password it gives its games all the same, but no more of them a
 * day than to a visitor. Only this page of it says so, and counts for none */
static int ss_bad_login;

static void ss_login(void)
{
	char url[4096];
	struct reply got = {0};
	if (!scraper.user[0] || !SS_DEV_ID[0] || !SS_DEV_PASSWORD[0]) return;
	ss_url(url, sizeof(url), "ssuserInfos", "");
	ss_bad_login = request(url, NULL, &got, 30000) == -403 && got.data && strcasestr((const char *)got.data, "utilisateur");
	free(got.data);
	if (ss_bad_login) scraper_log("ScreenScraper: the user name or the password is wrong");
}

/* One request, for <page> with <args>: the answer. NULL: none, or *unknown,
 * no such game */
static struct jval *ss_ask(struct art *a, const char *page, const char *args, int *unknown)
{
	char url[4096];
	struct reply got = {0};
	struct jval *v = NULL;
	const char *text;
	int rc;

	ss_url(url, sizeof(url), page, args);
	rc = request(url, NULL, &got, 30000);
	/* a refusal is no JSON, which has a "quotarefu" */
	text = got.data && got.data[0] != '{' ? (const char *)got.data : "";
	/* 431: not found, and too many of those today for it to note this one */
	*unknown = rc == -404 || rc == -431;
	if (!rc) v = json_parse((const char *)got.data, got.n);
	if (v || *unknown) ss_why = NULL;
	/* neither a game nor a refusal is no answer */
	else if (passing(url, rc) || ss_refused(-rc, text) || !rc) a->silent |= 1u << SRC_SS;
	free(got.data);
	return v;
}

/* is the title one of the game's names (it has one for each region)? */
static int ss_named(struct jval *game, const char *title)
{
	struct jval *names = json_get(game, "noms");
	char want[512], k[512];
	scrape_title_key(title, want, sizeof(want));
	for (struct jval *v = names ? names->items : NULL; v && want[0]; v = v->next) {
		struct jval *t = json_get(v, "text");
		if (!t || !t->s) continue;
		scrape_title_key(t->s, k, sizeof(k));
		if (!strcmp(k, want)) return 1;
	}
	return 0;
}

/* It may answer "Virtua Fighter 4" to "Virtua Fighter 4 - Evolution". When
 * the file's title is that of the game and more, the game of the whole title
 * is looked for; if there is none, that was just its shorter name */
static void ss_whole_title(struct art *a, int sid)
{
	char title[512], args[2100];
	size_t len = strcspn(a->stem, "([");
	struct jval *found, *games;
	int shorter = 0, unknown;

	for (const char *s = a->stem; (s = strstr(s, " - ")); s += 3) {
		snprintf(title, sizeof(title), "%.*s", (int)(s - a->stem), a->stem);
		shorter |= ss_named(a->game, title);
	}
	if (!shorter || ss_named(a->game, a->stem)) return;
	while (len && a->stem[len - 1] == ' ') len--;
	snprintf(title, sizeof(title), "%.*s", (int)len, a->stem);
	snprintf(args, sizeof(args), "&systemeid=%d", sid);
	ss_arg(args, sizeof(args), "recherche", title);
	found = ss_ask(a, "jeuRecherche", args, &unknown);
	games = json_get(json_get(found, "response"), "jeux");
	for (struct jval *g = games ? games->items : NULL; g; g = g->next) {
		struct jval *id = json_get(json_get(g, "systeme"), "id");
		if ((id && id->s && atoi(id->s) != sid) || !ss_named(g, title)) continue;
		json_free(a->ss);
		a->ss = found;
		a->game = g;
		return;
	}
	json_free(found);
}

/* the game on ScreenScraper: asked for once, the answer kept. NULL: not asked
 * (no key, no system), not found or no answer */
static struct jval *ss_game(struct art *a)
{
	int sid;
	char args[2600];
	const struct scrape_rom *r;
	if (a->ss_asked) return a->game;
	a->ss_asked = 1;
	if (!scrape_ss_system(a->key[SRC_SS], 0) || !SS_DEV_ID[0] || !SS_DEV_PASSWORD[0]) return NULL;
	if (ss_rests()) { a->silent |= 1u << SRC_SS; return NULL; }
	r = rom(a, 256LL * 1024 * 1024);
	/* a system's second id only when its first does not know the game */
	for (int n = 0; (sid = scrape_ss_system(a->key[SRC_SS], n)) && !scraper.cancel; n++) {
		struct jval *no;
		size_t used;
		int unknown;
		snprintf(args, sizeof(args), "&systemeid=%d&romtype=rom", sid);
		ss_arg(args, sizeof(args), "romnom", r->name);
		used = strlen(args);
		used += (size_t)snprintf(args + used, sizeof(args) - used, "&romtaille=%lld", r->size);
		if (r->crc[0]) used += (size_t)snprintf(args + used, sizeof(args) - used, "&crc=%s", r->crc);
		if (r->md5[0]) snprintf(args + used, sizeof(args) - used, "&md5=%s&sha1=%s", r->md5, r->sha1);
		a->ss = ss_ask(a, "jeuInfos", args, &unknown);
		a->game = json_get(json_get(a->ss, "response"), "jeu");
		/* a file it knows as no game: a BIOS, a demo disc */
		no = json_get(a->game, "notgame");
		if (no && no->s && !strcmp(no->s, "true")) { json_free(a->ss); a->ss = a->game = NULL; unknown = 1; }
		if (!unknown) break;
	}
	if (a->game) ss_whole_title(a, sid);
	return a->game;
}

/* ScreenScraper's region code for what the settings may say */
static const char *ss_code(const char *r)
{
	if (!strcasecmp(r, "usa")) return "us";
	if (!strcasecmp(r, "europe")) return "eu";
	if (!strcasecmp(r, "japan")) return "jp";
	if (!strcasecmp(r, "world")) return "wor";
	return r;
}

/* a picture of that type; *disc1: of the first disc, or of no disc in
 * particular */
static const char *ss_media(struct jval *v, const char *type, int *disc1)
{
	struct jval *ty = json_get(v, "type"), *u = json_get(v, "url"), *sup = json_get(v, "support");
	const char *n = sup && sup->s ? sup->s : "";
	if (!ty || ty->type != 1 || !ty->s || strcmp(ty->s, type) || !u || u->type != 1 || !u->s || strncmp(u->s, "http", 4) || !strstr(u->s, "//")) return NULL;
	*disc1 = !n[0] || !strcmp(n, "0") || !strcmp(n, "1");
	return u->s;
}

/* The URLs of the game's pictures of <type>, the best first, at most TRIES:
 * the user's regions in order, then no region, then the others; for the NES
 * a Japanese one after all of them. Of a game on several discs, disc 1's.
 * They point into the answer. */
static int ss_pictures(struct jval *game, const char *type, const char *model, const char **url)
{
	struct jval *medias = json_get(game, "medias"), *v;
	char prefs[128], *save = NULL, ptok[8][8];
	int np = 0, n = 0, first = 0, disc1, score[TRIES];

	snprintf(prefs, sizeof(prefs), "%s", scraper.regions);
	for (char *tok = strtok_r(prefs, ",", &save); tok && np < 8; tok = strtok_r(NULL, ",", &save)) {
		while (*tok == ' ') tok++;
		snprintf(ptok[np++], sizeof(ptok[0]), "%s", tok);
	}
	if (!medias || medias->type != 4) return 0;
	for (v = medias->items; v; v = v->next) if (ss_media(v, type, &disc1) && disc1) first = 1;
	for (v = medias->items; v; v = v->next) {
		const char *u = ss_media(v, type, &disc1), *rs;
		struct jval *reg = json_get(v, "region");
		int sc, i;
		if (!u || (first && !disc1)) continue;
		rs = reg && reg->type == 1 && reg->s ? reg->s : "";
		sc = rs[0] ? 200 : 100;
		for (int p = 0; p < np; p++) if (!strcasecmp(rs, ss_code(ptok[p]))) { sc = p; break; }
		if (!strcmp(model, "nes") && !strcasecmp(rs, "jp")) sc = 300;
		/* into the list kept in order */
		for (i = n; i > 0 && score[i - 1] > sc; i--) ;
		if (i == TRIES) continue;
		if (n < TRIES) n++;
		for (int k = n - 1; k > i; k--) { url[k] = url[k - 1]; score[k] = score[k - 1]; }
		url[i] = u; score[i] = sc;
	}
	return n;
}

static void ss_offer(struct art *a, enum want want)
{
	static const char *const types[] = {"support-texture", "box-2D", "sstitle", "ss"};
	const char *url[TRIES];
	struct jval *game = ss_game(a);
	/* its pictures are refused too, but may be there when it is down */
	int n = game && !(ss_why && ss_rests()) ? ss_pictures(game, types[want], a->model, url) : 0;
	for (int i = 0; i < n && !a->enough && !scraper.cancel; i++) {
		/* no bigger than a sticker needs */
		char small[4096];
		int rc;
		snprintf(small, sizeof(small), "https:%s%cmaxwidth=480&maxheight=480&outputformat=png", strstr(url[i], "//"), strchr(url[i], '?') ? '&' : '?');
		rc = try_url(a, small, want, SRC_SS, shows_as(a, want), 0);
		if (rc < 0 && ss_refused(-rc, "")) { a->silent |= 1u << SRC_SS; break; }
	}
}

/* ------------------------------------------------------- libretro thumbnails */

static void safe_file_name(const char *in, char *out, size_t n)
{
	size_t k = 0;
	for (; *in && k + 1 < n; in++) out[k++] = (*in == '/' || *in == '\\' || *in == ':') ? '_' : *in;
	out[k] = 0;
}

static void url_decode(const char *in, size_t inlen, char *out, size_t n)
{
	size_t k = 0;
	for (size_t i = 0; i < inlen && k + 1 < n; i++) {
		if (in[i] == '%' && i + 2 < inlen && isxdigit((unsigned char)in[i+1]) && isxdigit((unsigned char)in[i+2])) {
			int a = isdigit((unsigned char)in[i+1]) ? in[i+1] - '0' : tolower((unsigned char)in[i+1]) - 'a' + 10;
			int b = isdigit((unsigned char)in[i+2]) ? in[i+2] - '0' : tolower((unsigned char)in[i+2]) - 'a' + 10;
			out[k++] = (char)((a << 4) | b);
			i += 2;
		} else out[k++] = in[i];
	}
	out[k] = 0;
}

/* Parse an Apache-style folder listing into thumbnail names (no .png). */
static int parse_listing(const char *html, size_t n, FILE *out)
{
	const char *p = html, *end = html + n;
	int count = 0;
	while (p < end && (p = strcasestr(p, "href=")) && p < end) {
		p += 5;
		if (p < end && (*p == '"' || *p == '\'')) {
			char q = *p++;
			const char *e = memchr(p, q, (size_t)(end - p));
			if (!e) break;
			size_t len = (size_t)(e - p);
			const char *qmark = memchr(p, '?', len); if (qmark) len = (size_t)(qmark - p);
			const char *hash = memchr(p, '#', len); if (hash) len = (size_t)(hash - p);
			if (len > 4 && !strncasecmp(p + len - 4, ".png", 4)) {
				const char *base = p; size_t blen = len - 4;
				for (size_t i = 0; i < len - 4; i++) if (p[i] == '/') { base = p + i + 1; blen = len - 4 - i - 1; }
				char name[1024];
				url_decode(base, blen, name, sizeof(name));
				int clean = 1;
				for (size_t i = 0; name[i]; i++) if (name[i] == '\r' || name[i] == '\n' || name[i] == '\t') { clean = 0; break; }
				if (clean && name[0]) { fprintf(out, "%s\n", name); count++; }
			}
			p = e + 1;
		}
	}
	return count;
}

static void list_path(const char *set, const char *cat, char *path, size_t n)
{
	char name[600], safe[600];
	snprintf(name, sizeof(name), "%s_%s.txt", set, cat);
	safe_file_name(name, safe, sizeof(safe));
	scraper_cache_path(path, n, "index");
	scraper_mkdirs(path);
	strncat(path, "/", n - strlen(path) - 1);
	strncat(path, safe, n - strlen(path) - 1);
}

static void repo_of(const char *set, char *repo, size_t n)
{
	snprintf(repo, n, "%s", set);
	for (; *repo; repo++) if (*repo == ' ') *repo = '_';
}

/* The same lists from GitHub, for when the server's can't be read. GitHub
 * answers an app without an account only so often an hour: one request a set
 * writes all three, an empty one too, so that it is not asked for again.
 * 0, else as request() */
static int listing_github(const char *set)
{
	static const char *const cats[] = {"Named_Boxarts", "Named_Titles", "Named_Snaps"};
	char url[1024], repo[512], tmp[1200], path[3][1200], fresh[3][1300];
	struct jstream j;
	FILE *in, *out[3];
	int t, rc;

	repo_of(set, repo, sizeof(repo));
	snprintf(url, sizeof(url), "https://api.github.com/repos/libretro-thumbnails/%s/git/trees/HEAD?recursive=1", repo);
	scraper_cache_path(tmp, sizeof(tmp), "tmp/tree.json");
	if ((rc = scraper_download(url, tmp, 60000))) return rc;
	if (!(in = fopen(tmp, "r"))) return -1;
	for (int c = 0; c < 3; c++) {
		list_path(set, cats[c], path[c], sizeof(path[0]));
		snprintf(fresh[c], sizeof(fresh[0]), "%s.new", path[c]);
		out[c] = fopen(fresh[c], "w");
	}
	/* {..., "tree": [{"path": "Named_Boxarts/Tetris (World).png", ...}, ...]}:
	 * up to 15 MB, so as a stream */
	js_open(&j, in);
	while ((t = js_next(&j)) != JT_END && t != JT_BAD) {
		size_t len;
		if (t != JT_NAME || strcmp(j.s, "path") || js_next(&j) != JT_STR) continue;
		len = strlen(j.s);
		for (int c = 0; c < 3; c++) {
			size_t l = strlen(cats[c]);
			if (out[c] && len > l + 5 && !strncmp(j.s, cats[c], l) && j.s[l] == '/' && has_ext(j.s, ".png") && !strpbrk(j.s, "\r\n"))
				fprintf(out[c], "%.*s\n", (int)(len - l - 5), j.s + l + 1);
		}
	}
	js_close(&j); fclose(in); unlink(tmp);
	rc = t == JT_END ? 0 : -1;	/* else it was cut short */
	for (int c = 0; c < 3; c++) {
		int bad = !out[c];
		if (!bad && !ftell(out[c])) fputc('\n', out[c]);
		if (!bad) { bad = fflush(out[c]) || ferror(out[c]); fclose(out[c]); }
		if (bad || rc || rename(fresh[c], path[c])) { unlink(fresh[c]); rc = -1; }
	}
	/* megabytes, and no use: not again for the next game */
	if (rc) { rest_of(url)->rc = rc; rest_of(url)->until = uptime() + 300; }
	return rc;
}

/* the set's list of that kind of picture, in <path>. 0, else as request() */
static int listing(const char *set, const char *cat, char *path, size_t n)
{
	char url[2048];
	struct stat st;
	struct reply r = {0};
	int old, rc;
	list_path(set, cat, path, n);
	old = !stat(path, &st) && st.st_size > 0;
	if (old && time(NULL) - st.st_mtime < 7 * 86400) return 0;
	snprintf(url, sizeof(url), LR_SERVER);
	enc(set, url + strlen(url), sizeof(url) - strlen(url));
	strncat(url, "/", sizeof(url) - strlen(url) - 1);
	strncat(url, cat, sizeof(url) - strlen(url) - 1);
	strncat(url, "/", sizeof(url) - strlen(url) - 1);
	if (!lr_off && !request(url, NULL, &r, 30000)) {
		char tmp[1300]; FILE *f;
		snprintf(tmp, sizeof(tmp), "%s.new", path);
		f = fopen(tmp, "w");
		int count = f ? parse_listing((const char *)r.data, r.n, f) : 0;
		if (f) fclose(f);
		if (count > 0 && !rename(tmp, path)) { free(r.data); return 0; }
		unlink(tmp);
	}
	free(r.data);
	rc = listing_github(set);
	if (rc && old) {
		/* the old one is better than none, and is good for a day more */
		const struct timespec date[2] = {{ .tv_sec = time(NULL) - 6 * 86400 }, { .tv_sec = time(NULL) - 6 * 86400 }};
		utimensat(AT_FDCWD, path, date, 0);
		return 0;
	}
	return rc;
}

/* the game code in the head of a GBA or DS rom, "" when there is none */
static int ident_serial(const char *file, const char *system, char out[5])
{
	long at = !strcmp(system, "gba") ? 0xac : !strcmp(system, "nds") ? 0x0c : -1;
	FILE *f = at < 0 || has_ext(file, ".zip") || has_ext(file, ".7z") ? NULL : fopen(file, "rb");
	int ok = f && !fseek(f, at, SEEK_SET) && fread(out, 1, 4, f) == 4;

	if (f) fclose(f);
	for (int i = 0; ok && i < 4; i++) ok = isalnum((unsigned char)out[i]) != 0;
	out[ok ? 4 : 0] = 0;
	return ok;
}

/* The names the game may go by in the free sources, which match titles, in
 * a->names; how many. First the one libretro's DATs have for the file's name
 * or else its sum or serial (an arcade set's name is no title), then the
 * file's own */
static int names(struct art *a)
{
	const char *base = strrchr(a->file, '/') ? strrchr(a->file, '/') + 1 : a->file;
	const char *key = a->key[SRC_LIBRETRO];
	char serial[5], dat[512];
	int ns, known;

	if (a->nnames) return a->nnames;
	if (!strcmp(a->key[SRC_SS], "daphne") && scrape_daphne(a->stem))
		return a->nnames = scrape_names_add(a->names, 0, SCRAPE_NAMES, scrape_daphne(a->stem));
	scrape_sources(key, &ns);
	if (ns) {
		known = scrape_dat_find(key, NULL, NULL, base, dat, sizeof(dat));
		if (!known && !is_set(a)) {
			const struct scrape_rom *r = rom(a, 64LL * 1024 * 1024);
			ident_serial(a->file, a->model, serial);
			known = scrape_dat_find(key, r->crc, serial, r->name, dat, sizeof(dat));
		}
		if (known) a->nnames = scrape_names_add(a->names, 0, SCRAPE_NAMES, dat);
	}
	a->nnames = scrape_names_add(a->names, a->nnames, SCRAPE_NAMES, a->stem);
	return a->nnames;
}

static void libretro_offer(struct art *a, enum want want)
{
	static const char *const cats[] = {NULL, "Named_Boxarts", "Named_Titles", "Named_Snaps"};
	const struct scrape_source *src;
	int ns, n;

	if (!cats[want]) return;	/* no labels there */
	/* it has other games of those two names only */
	if (!strcmp(a->key[SRC_SS], "daphne") && (!strncmp(a->stem, "badland", 7) || !strncmp(a->stem, "cobra", 5))) return;
	scrape_sources(a->key[SRC_LIBRETRO], &ns);
	if (!ns) return;
	n = names(a);
	/* after names(): it fills the same array */
	src = scrape_sources(a->key[SRC_LIBRETRO], &ns);
	for (int i = 0; i < ns && !a->enough && !scraper.cancel; i++) {
		char list[1200], thumb[1024], set[600], file[3100], repo[512], url[4096];
		int rc = listing(src[i].thumbs, cats[want], list, sizeof(list));
		if (rc) { if (rc != -404) a->silent |= 1u << SRC_LIBRETRO; continue; }
		if (!scrape_list_find(list, a->names, n, thumb, sizeof(thumb))) continue;
		enc(thumb, file, sizeof(file));
		if (!lr_off) {
			enc(src[i].thumbs, set, sizeof(set));
			snprintf(url, sizeof(url), LR_SERVER "%s/%s/%s.png", set, cats[want], file);
			rc = try_url(a, url, want, SRC_LIBRETRO, shows_as(a, want), 0);
			/* listed, and not there */
			lr_off = rc <= 0;
		}
		if (rc > 0) continue;
		repo_of(src[i].thumbs, repo, sizeof(repo));
		snprintf(url, sizeof(url), "https://raw.githubusercontent.com/libretro-thumbnails/%s/HEAD/%s/%s.png", repo, cats[want], file);
		try_url(a, url, want, SRC_LIBRETRO, shows_as(a, want), 0);
	}
}

/* ------------------------------------------------------------- GameTDB */

/* The id at the head of a GameCube or Wii disc. It comes after the head of
 * the image's own kind, and none of these packs it */
static int disc_id(const char *file, char id[7])
{
	static const struct { const char *magic; long at; } kinds[] = {{"RVZ\1", 0x58}, {"WIA\1", 0x58}, {"WBFS", 0x200}, {"CISO", 0x8000}};
	FILE *f = fopen(file, "rb");
	int ok;

	if (!f) return 0;
	ok = fread(id, 1, 6, f) == 6;
	for (int i = 0; ok && i < 4; i++)
		if (!memcmp(id, kinds[i].magic, 4)) { ok = !fseek(f, kinds[i].at, SEEK_SET) && fread(id, 1, 6, f) == 6; break; }
	fclose(f);
	for (int i = 0; ok && i < 6; i++) ok = isalnum((unsigned char)id[i]) != 0;
	id[6] = 0;
	return ok;
}

/* a cover is a box front; GameCube and Wii games have a picture of the disc
 * too, which is its label */
static void gametdb_offer(struct art *a, enum want want)
{
	char id[7], serial[5], url[1024];
	static const char *const nds_regs[] = {"US","EN","JA",NULL};
	int disc = !strcmp(a->model, "gamecube") || !strcmp(a->model, "wii");
	if (want != WANT_BOX && !(want == WANT_LABEL && disc)) return;
	if (disc) {
		const char *own = NULL;
		if (!disc_id(a->file, id)) return;
		switch (id[3]) {
		case 'E': case 'N': own = "US"; break;
		case 'J': own = "JA"; break;
		case 'W': case 'C': own = "ZH"; break;
		case 'K': case 'Q': own = "KO"; break;
		case 'D': own = "DE"; break;
		case 'F': own = "FR"; break;
		case 'S': own = "ES"; break;
		case 'I': own = "IT"; break;
		case 'H': own = "NL"; break;
		}
		const char *regs[5]; int nr = 0;
		if (own) regs[nr++] = own;
		regs[nr++] = "US"; regs[nr++] = "EN"; regs[nr++] = "JA"; regs[nr] = NULL;
		for (int i = 0; i < nr && !a->enough && !scraper.cancel; i++) {
			if (want == WANT_LABEL) {
				snprintf(url, sizeof(url), "https://art.gametdb.com/wii/disc/%s/%s.png", regs[i], id);
				try_url(a, url, want, SRC_GAMETDB, FIT_PHOTO, 0);
				continue;
			}
			snprintf(url, sizeof(url), "https://art.gametdb.com/wii/coverfullHQ/%s/%s.png", regs[i], id);
			try_url(a, url, want, SRC_GAMETDB, FIT_BOX, 1);
			snprintf(url, sizeof(url), "https://art.gametdb.com/wii/cover/%s/%s.png", regs[i], id);
			try_url(a, url, want, SRC_GAMETDB, FIT_BOX, 0);
		}
	} else if (!strcmp(a->model, "nds")) {
		if (!ident_serial(a->file, a->model, serial)) return;
		for (int i = 0; nds_regs[i] && !a->enough && !scraper.cancel; i++) {
			snprintf(url, sizeof(url), "https://art.gametdb.com/ds/coverHQ/%s/%s.jpg", nds_regs[i], serial);
			try_url(a, url, want, SRC_GAMETDB, FIT_BOX, 0);
			snprintf(url, sizeof(url), "https://art.gametdb.com/ds/coverM/%s/%s.jpg", nds_regs[i], serial);
			try_url(a, url, want, SRC_GAMETDB, FIT_BOX, 0);
		}
	}
}

/* ---------------------------------------------------------- TheGamesDB */

/* the sources (1 << SRC_x) whose list could not be had; LaunchBox's for want
 * of room to unpack it */
static unsigned no_list;
static int no_room;

static void tgdb_offer(struct art *a, enum want want)
{
	char serial[5], box[1024] = "", url[2048];
	if (want != WANT_BOX) return;
	if (!scrape_tgdb_platform(a->key[SRC_TGDB])) return;
	if (no_list & 1u << SRC_TGDB) { a->silent |= 1u << SRC_TGDB; return; }
	ident_serial(a->file, a->model, serial);
	for (int i = 0, n = names(a); i < n && !box[0]; i++)
		scrape_tgdb_find(a->key[SRC_TGDB], serial, a->names[i], box, sizeof(box));
	if (!box[0]) return;
	snprintf(url, sizeof(url), "https://cdn.thegamesdb.net/images/medium/%s", box);
	try_url(a, url, want, SRC_TGDB, FIT_BOX, 0);
}

/* ------------------------------------------------------------ LaunchBox */

static void lb_offer(struct art *a, enum want want)
{
	static const char hex[] = "0123456789ABCDEF";
	char file[TRIES][512], url[2048], plat[128];
	const char *list;
	int n;

	/* photos only of a medium whose make has been measured; nearly every
	 * Commodore 64 photo is of a cassette, and the model is a cartridge */
	if (want == WANT_LABEL && (!scraper_fit_has_shell(a->model) || !strcmp(a->model, "c64"))) return;
	if (scrape_lb_platform(a->key[SRC_LB], plat, sizeof(plat))) return;
	if (no_list & 1u << SRC_LB) { a->silent |= 1u << SRC_LB; return; }
	if (!a->lb_asked) {
		a->lb_asked = 1;
		n = names(a);
		for (int i = 0; i < n; i++) scrape_lb_find(a->key[SRC_LB], a->names[i], &a->lb);
	}
	list = want == WANT_LABEL ? a->lb.photos : want == WANT_BOX ? a->lb.boxes
		: want == WANT_TITLE ? a->lb.titles : a->lb.plays;
	n = scrape_lb_best(list, a->names[0], want == WANT_LABEL ? a->model : NULL, file, TRIES);
	for (int i = 0; i < n && !a->enough && !scraper.cancel; i++) {
		size_t k = (size_t)snprintf(url, sizeof(url), "https://images.launchbox-app.com/");
		for (const unsigned char *p = (const unsigned char *)file[i]; *p && k + 4 < sizeof(url); p++) {
			if (isalnum(*p) || strchr("-_.~/", *p)) url[k++] = (char)*p;
			else { url[k++] = '%'; url[k++] = hex[*p >> 4]; url[k++] = hex[*p & 15]; }
		}
		url[k] = 0;
		try_url(a, url, want, SRC_LB, want == WANT_LABEL ? FIT_PHOTO : shows_as(a, want), 0);
	}
}

/* --------------------------------------------------------------- worker */

/* a PICO-8 cart (.p8.png) is a picture of itself: its label box, else the
 * whole of it. No source is asked */
static void own_picture(struct art *a)
{
	uint8_t *rgba = NULL;
	struct fit_image img;
	int iw, ih;

	if (image_android_rgba(a->file, &rgba, &iw, &ih)) return;
	img = (struct fit_image){ rgba, iw, ih };
	if (!scraper_fit(&img, a->model, a->aspect, FIT_PHOTO, &a->px, &a->w, &a->h, &a->loss) ||
	    !scraper_fit(&img, a->model, a->aspect, FIT_LABEL, &a->px, &a->w, &a->h, &a->loss)) {
		a->want = WANT_LABEL; a->src = SRC_OWN; a->enough = 1;
	}
	free(rgba);
}

/* For each kind of picture in order, each source in the user's order offers
 * what it has of it. 1 a sticker was written (a->want, src, loss say from
 * what), 0 no picture, -1 stopped before the choice was made. When a source
 * before the chosen one did not answer (a->silent) the sticker is for now
 * only, and 2: the game has one already, which stays */
static int art_for(struct art *a, const char *dest)
{
	const char *base = strrchr(a->file, '/') ? strrchr(a->file, '/') + 1 : a->file;
	enum want w[3];
	int n = wants(a, w), rc = 0, has = !access(dest, F_OK);

	snprintf(a->stem, sizeof(a->stem), "%s", base);
	if (has_ext(a->stem, ".p8.png")) a->stem[strlen(a->stem) - 7] = 0;
	else { char *dot = strrchr(a->stem, '.'); if (dot) *dot = 0; }
	if (a->kind == KIND_OWN && has_ext(base, ".p8.png")) {
		own_picture(a);
		n = 0;
	}
	for (int k = 0; k < n && !a->enough && !scraper.cancel && !(has && a->silent); k++) {
		/* a label or box however poor beats a computer's title screen */
		if (w[k] == WANT_TITLE && a->px) break;
		for (int i = 0; i < 6 && !a->enough && !scraper.cancel && !(has && a->silent); i++) {
			int src = i < 5 ? scraper.priority[i] : SRC_GAMETDB;
			/* GameTDB's discs are smaller than the sticker: it is
			 * asked for them after all others */
			if ((src == SRC_GAMETDB && w[k] == WANT_LABEL) != (i == 5)) continue;
			/* a cartridge system's title screen (neogeo) is
			 * ScreenScraper's only */
			if (src != SRC_SS && (w[k] == WANT_TITLE || w[k] == WANT_PLAY) &&
			    (a->kind == KIND_LABEL || a->kind == KIND_OWN)) continue;
			if (src == SRC_SS) ss_offer(a, w[k]);
			else if (src == SRC_LIBRETRO) libretro_offer(a, w[k]);
			else if (src == SRC_TGDB) tgdb_offer(a, w[k]);
			else if (src == SRC_GAMETDB) gametdb_offer(a, w[k]);
			else if (src == SRC_LB) lb_offer(a, w[k]);
		}
	}
	/* stopped: not a second-best sticker for want of a better one */
	if (scraper.cancel && !a->enough) rc = -1;
	else if (has && a->silent) rc = 2;
	else if (a->px) rc = write_label(dest, a->px, a->w, a->h, a->silent != 0);
	free(a->px); a->px = NULL;
	json_free(a->ss); a->ss = a->game = NULL;
	scrape_lb_free(&a->lb);
	return rc;
}

/* What each source is asked for: the system's own platform where the source
 * has one, else that of the model it is on (systems.txt's '@parent'). Super
 * Game Boy games are Game Boy games, not the SNES's. */
static void source_keys(const char *own, const char *model, char key[5][32])
{
	const char *parent = strcmp(own, "sgb") ? model : "gb";
	char plat[128];
	int ns;

	scrape_sources(own, &ns);
	snprintf(key[SRC_SS], 32, "%.31s", scrape_ss_system(own, 0) ? own : parent);
	snprintf(key[SRC_LIBRETRO], 32, "%.31s", ns ? own : parent);
	snprintf(key[SRC_TGDB], 32, "%.31s", scrape_tgdb_platform(own) ? own : parent);
	snprintf(key[SRC_GAMETDB], 32, "%.31s", model);
	snprintf(key[SRC_LB], 32, "%.31s", !scrape_lb_platform(own, plat, sizeof(plat)) ? own : parent);
}

static int system_supported(const char key[5][32], int want_ss, int want_lr, int want_tgdb, int want_gtdb, int want_lb)
{
	int ns;
	const char *g = key[SRC_GAMETDB];
	if (want_ss && SS_DEV_ID[0] && SS_DEV_PASSWORD[0] && scrape_ss_system(key[SRC_SS], 0)) return 1;
	if (want_lr) { scrape_sources(key[SRC_LIBRETRO], &ns); if (ns > 0) return 1; }
	if (want_tgdb && scrape_tgdb_platform(key[SRC_TGDB])) return 1;
	if (want_gtdb && (!strcmp(g, "gamecube") || !strcmp(g, "wii") || !strcmp(g, "nds"))) return 1;
	if (want_lb) { char plat[128]; if (!scrape_lb_platform(key[SRC_LB], plat, sizeof(plat))) return 1; }
	return 0;
}

/* what the worker scrapes, copied on the main thread in scraper_start():
 * the shared game lists (and models) can be freed while the worker is on
 * the network (a game launch, a rescan), so it must never hold pointers
 * into them across a download */
struct scrape_gamecopy {
	char name[128];
	char file[512];
	int klen;		/* the length of its entry key (games_key_of()),
				   which its path in the system's folder starts with */
	int ok;			/* as it was counted: art_for()'s answer */
	unsigned silent;	/* struct art's; LATER: not even asked */
};
#define LATER	(1u << SRC_OWN)

struct scrape_syscopy {
	char folder[32];
	char name[64];
	char model[32];		/* the 3D model's id (model_of) */
	char key[5][32];	/* what each source is asked for */
	float aspect;
	struct scrape_gamecopy *games;
	int ng, nsilent;	/* nsilent: the games with a silent source */
};

struct scrape_plan {
	struct scrape_syscopy *sys;
	int nsys;
	int total;
};

static void plan_free(struct scrape_plan *plan)
{
	if (!plan) return;
	for (int i = 0; i < plan->nsys; i++) free(plan->sys[i].games);
	free(plan->sys);
	free(plan);
}

/* The system's own name (its systems.txt line's first) and its model id, as
 * games.c has it (the name after the '@', else the first); mame's is arcade.
 * own and model: n bytes each */
static void model_of(const char *folder, char *own, char *model, size_t n)
{
	char full[600], line[512];
	FILE *f;

	snprintf(own, n, "%s", folder);
	snprintf(model, n, "%s", folder);
	path_of(full, sizeof(full), SYSTEMS_FILE);
	f = fopen(full, "re");
	if (f) {
		while (fgets(line, sizeof(line), f)) {
			char names[96], *at, *t, *save, *canon = NULL;
			int hit = 0;
			if (line[0] == '#' || sscanf(line, "%95s", names) != 1) continue;
			at = strchr(names, '@');
			if (at) *at++ = 0;
			for (t = strtok_r(names, "|", &save); t; t = strtok_r(NULL, "|", &save)) {
				if (!canon) canon = t;
				if (!strcmp(t, folder)) hit = 1;
			}
			if (hit) {
				snprintf(own, n, "%s", canon);
				snprintf(model, n, "%s", at && *at ? at : canon);
				break;
			}
		}
		fclose(f);
	}
	if (!strcmp(model, "mame")) snprintf(model, n, "arcade");
	if (!strcmp(own, "mame")) snprintf(own, n, "arcade");
}

/* the systems and games to scrape, copied off the shared lists (main
 * thread only, before the worker starts); NULL when out of memory */
static struct scrape_plan *plan_build(const int want[5])
{
	struct scrape_plan *plan = calloc(1, sizeof(*plan));
	int nshown = games_nshown();

	if (!plan) return NULL;
	if (nshown > 0) {
		plan->sys = calloc((size_t)nshown, sizeof(*plan->sys));
		if (!plan->sys) { free(plan); return NULL; }
	}
	for (int i = 0; i < nshown; i++) {
		const struct gsystem *sys = games_get(i);
		struct scrape_syscopy *copy;
		struct x7_system *model;
		const struct ggame *games;
		char own[32], id[32], key[5][32];
		int ng = 0;

		if (!sys) continue;
		if (!scraper.all_systems && !scraper_chosen(sys->folder)) continue;
		model_of(sys->folder, own, id, sizeof(id));
		source_keys(own, id, key);
		if (!system_supported(key, want[0], want[1], want[2], want[3], want[4])) continue;
		games = games_all(i, &ng);	/* those in folders too */
		if (!games || ng <= 0) continue;
		copy = &plan->sys[plan->nsys];
		copy->games = calloc((size_t)ng, sizeof(*copy->games));
		if (!copy->games) { plan_free(plan); return NULL; }
		snprintf(copy->folder, sizeof(copy->folder), "%s", sys->folder);
		snprintf(copy->name, sizeof(copy->name), "%s", sys->name);
		snprintf(copy->model, sizeof(copy->model), "%s", id);
		memcpy(copy->key, key, sizeof(copy->key));
		copy->aspect = 1.0f;
		model = games_model(i);
		if (model && model->media.aspect > 0) copy->aspect = model->media.aspect;
		for (int g = 0; g < ng; g++) {
			char k[G_ENTRY_MAX];
			copy->games[g].klen = games_key_of(sys->folder, &games[g], k, sizeof(k)) ? 0 : (int)strlen(k);
			snprintf(copy->games[g].name, sizeof(copy->games[g].name), "%s", games[g].name);
			snprintf(copy->games[g].file, sizeof(copy->games[g].file), "%s", games[g].file);
		}
		copy->ng = ng;
		plan->nsys++;
		plan->total += ng;
	}
	return plan;
}

/* the progress fields: written under loglock, read via scraper_snapshot() */
static void set_msg(const char *s)
{
	pthread_mutex_lock(&loglock);
	snprintf(scraper.message, sizeof(scraper.message), "%s", s);
	pthread_mutex_unlock(&loglock);
}

static void set_msgf(const char *fmt, ...)
{
	va_list ap;

	pthread_mutex_lock(&loglock);
	va_start(ap, fmt);
	vsnprintf(scraper.message, sizeof(scraper.message), fmt, ap);
	va_end(ap);
	pthread_mutex_unlock(&loglock);
}

static void set_current(const char *sys, const char *game)
{
	pthread_mutex_lock(&loglock);
	snprintf(scraper.current, sizeof(scraper.current), "%s: %s", sys, game);
	pthread_mutex_unlock(&loglock);
}

static void count(int ok, int by)
{
	pthread_mutex_lock(&loglock);
	if (ok == 1) scraper.found += by;
	else if (ok == 2) scraper.skipped += by;
	else scraper.missing += by;
	scraper.done += by;
	pthread_mutex_unlock(&loglock);
}

/* a game is done; <again>: it was before, and this is instead */
static void game_done(struct scrape_syscopy *sys, struct scrape_gamecopy *game, int again, int ok, unsigned silent)
{
	if (again) count(game->ok, -1);
	sys->nsilent += (silent != 0) - (game->silent != 0);
	/* a sticker it kept is still the one it got before */
	if (!again || ok != 2) game->ok = ok;
	game->silent = silent;
	count(game->ok, 1);
}

/* what the user should know of the run, a line each: why it ended early, which
 * sources did not answer, why one was left out. <over>: else the run may still
 * get the better pictures itself */
static void set_status(const struct scrape_plan *plan, int over)
{
	char s[sizeof(scraper.status)] = "", names[80] = "";
	unsigned silent = no_list;
	int n = 0;
	size_t k = 0;
#define ADD(...) do { if (k < sizeof(s)) k += (size_t)snprintf(s + k, sizeof(s) - k, __VA_ARGS__); } while (0)
#define SAY(...) do { ADD(__VA_ARGS__); ADD("\n"); } while (0)

	for (int i = 0; i < plan->nsys; i++) {
		n += plan->sys[i].nsilent;
		for (int g = 0; plan->sys[i].nsilent && g < plan->sys[i].ng; g++) silent |= plan->sys[i].games[g].silent;
	}
	if (no_room) silent &= ~(1u << SRC_LB);
	if (no_write) SAY(T("Stopped, as the pictures can't be saved: %s"), strerror(no_write));
	for (int i = 0; n && i < SRC_OWN; i++) if (silent >> i & 1)
		snprintf(names + strlen(names), sizeof(names) - strlen(names), "%s%s", *names ? ", " : "", src_name[i]);
	if (*names) SAY(T("No answer from %s"), names);
	if (no_room) SAY(T("LaunchBox: its list needs %d MB of free storage"), SCRAPE_LB_ROOM);
	if (n && over) SAY(T("%d of the games can get a better picture later: run it again"), n);
	if (ss_bad_login) SAY(T("ScreenScraper: %s"), T("the user name or the password is wrong"));
	if (ss_why) SAY(T("ScreenScraper: %s"), T(ss_why));
#undef SAY
#undef ADD
	pthread_mutex_lock(&loglock);
	snprintf(scraper.status, sizeof(scraper.status), "%s", s);
	pthread_mutex_unlock(&loglock);
}

static void set_running(int running)
{
	pthread_mutex_lock(&loglock);
	scraper.running = running;
	pthread_mutex_unlock(&loglock);
}

static void *worker(void *arg)
{
	struct scrape_plan *plan = arg;
	char root[1200], sub[1200];
	int want[5] = {0, 0, 0, 0, 0};
	for (int i = 0; i < 5; i++) if (scraper.priority[i] >= 0 && scraper.priority[i] < 5) want[scraper.priority[i]] = 1;
	memset(rests, 0, sizeof(rests));
	ss_why = NULL; ss_bad_login = 0; lr_off = 0; no_list = 0; no_room = 0; no_write = 0;
	scraper_cache_path(root, sizeof(root), ""); scraper_mkdirs(root);
	scraper_cache_path(sub, sizeof(sub), "dat"); scraper_mkdirs(sub);
	scraper_cache_path(sub, sizeof(sub), "index"); scraper_mkdirs(sub);
	scraper_cache_path(sub, sizeof(sub), "tmp"); scraper_mkdirs(sub);
	scraper_log("start: %s", scraper.all_systems ? "all systems" : "chosen systems");
	set_msg(T("Collecting games..."));
	pthread_mutex_lock(&loglock);
	scraper.total = plan ? plan->total : 0;
	pthread_mutex_unlock(&loglock);
	if (!plan || !plan->total) { set_msg(T("Nothing to scrape")); set_running(0); plan_free(plan); return NULL; }
	if (want[SRC_SS]) ss_login();
	if (ss_bad_login) set_status(plan, 0);
	if (want[SRC_TGDB] && !scraper.cancel) {
		set_msgf(T("Downloading %s index..."), src_name[SRC_TGDB]);
		if (scrape_tgdb_index(&scraper)) no_list |= 1u << SRC_TGDB;
	}
	if (want[SRC_LB] && !scraper.cancel) {
		set_msgf(T("Downloading %s index..."), src_name[SRC_LB]);
		int rc = scrape_lb_build(&scraper);
		if (rc) no_list |= 1u << SRC_LB;
		no_room = rc == -2;
	}
	/* all the games, then once more those a source did not answer for, if it
	 * is back */
	for (int again = 0; again < 2; again++) for (int i = 0; i < plan->nsys && !scraper.cancel && !no_write; i++) {
		struct scrape_syscopy *sys = &plan->sys[i];
		char base[600], lbase[600], key[512], dest[1400];
		if (again && (!sys->nsilent || no_list || any_rests())) continue;
		if (want[SRC_LIBRETRO] && !scraper.cancel) {
			set_msg(sys->name);
			scrape_prepare(sys->key[SRC_LIBRETRO], &scraper);
		}
		/* the games' paths are already the real ones: the folder is
		 * mapped into its own buffer (path_of may not map in place) */
		snprintf(lbase, sizeof(lbase), "%s/%s", ROMS, sys->folder);
		path_of(base, sizeof(base), lbase);
		snprintf(dest, sizeof(dest), "%s/media/x7", base);
		scraper_mkdirs(dest);
		for (int g = 0; g < sys->ng && !scraper.cancel && !no_write; g++) {
			struct scrape_gamecopy *game = &sys->games[g];
			const char *rel;
			char file[1200];
			int ok;
			if (again && (!game->silent || any_rests())) continue;
			if (!game->klen || strncmp(game->file, base, strlen(base)) || game->file[strlen(base)] != '/') {
				scraper_log("%s: not under %s", game->file, base);
				game_done(sys, game, 0, 0, 0);
				continue;
			}
			rel = game->file + strlen(base) + 1;
			snprintf(key, sizeof(key), "%.*s", game->klen, rel);
			snprintf(dest, sizeof(dest), "%s/media/x7/%s.x7l", base, key);
			snprintf(file, sizeof(file), "%s", game->file);
			set_current(sys->name, game->name);
			if (!again && scraper.only_missing && !access(dest, F_OK)) {
				/* a second choice is no picture yet, but this is
				 * not the time for a better one */
				int second = is_second(dest), later = second && (no_list || any_rests());
				if (!second || later) {
					game_done(sys, game, 0, 2, later ? LATER : 0);
					continue;
				}
			}
			struct art a = { .file = file, .model = sys->model, .key = sys->key,
					 .aspect = sys->aspect, .kind = scrape_kind(sys->model) };
			ok = art_for(&a, dest);
			if (ok < 0) break;
			game_done(sys, game, again, ok, a.silent);
			set_status(plan, 0);
			if (ok == 1) scraper_log("%s/%s: %s from %s, loss %.2f%s", sys->folder, key, want_name[a.want],
						 src_name[a.src], (double)a.loss, a.silent ? ", for now" : "");
			else scraper_log("%s/%s: %s", sys->folder, key, ok ? "kept, a source did not answer" : "missing");
		}
	}
	set_status(plan, 1);
	scraper_log("end: %s%d found, %d missing, %d skipped", scraper.cancel ? "cancelled, " : "",
		    scraper.found, scraper.missing, scraper.skipped);
	set_running(0);
	plan_free(plan);
	return NULL;
}

void scraper_start(void)
{
	int want[5] = {0, 0, 0, 0, 0};
	struct scrape_plan *plan;

	if (scraper.running) return;
	scraper_settings_load();
	defaults();
	ensure_logfile();
	for (int i = 0; i < 5; i++) if (scraper.priority[i] >= 0 && scraper.priority[i] < 5) want[scraper.priority[i]] = 1;
	/* on this thread, before the worker starts: games_all() and the
	 * models are the main thread's, and the lists can be freed under
	 * the worker, so the worker gets its own copy */
	plan = plan_build(want);
	if (!plan) { set_msg(T("Could not start")); return; }
	scraper.running = 1;
	scraper.cancel = 0;
	pthread_mutex_lock(&loglock);
	scraper.done = scraper.found = scraper.missing = scraper.skipped = scraper.errors = 0;
	scraper.total = 0;
	scraper.current[0] = scraper.status[0] = 0;
	pthread_mutex_unlock(&loglock);
	set_msg(T("Starting..."));
	/* a plain mark of the build (the key itself is never logged) */
#if SS_KEY_PRESENT
	scraper_log("%s", "x7-screenscraper-key-built-in");
#else
	scraper_log("%s", "x7-screenscraper-key-missing");
#endif
	scraper_log("run: priority %d,%d,%d,%d,%d only_missing=%d ss=%s user=%s",
		scraper.priority[0], scraper.priority[1], scraper.priority[2], scraper.priority[3], scraper.priority[4],
		scraper.only_missing, (SS_DEV_ID[0] && SS_DEV_PASSWORD[0]) ? "dev" : "off", scraper.user[0] ? "set" : "anonymous");
	if (pthread_create(&thread, NULL, worker, plan)) { set_running(0); plan_free(plan); set_msg(T("Could not start")); return; }
	pthread_detach(thread);
}

void scraper_cancel(void)
{
	if (scraper.running) { scraper.cancel = 1; set_msg(T("Stopping...")); }
}

void scraper_tick(void)
{
	ensure_logfile();
}
