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
#include <time.h>
#include "scraper.h"
#include "scraper_json.h"
#include "scraper_db.h"
#include "games.h"
#include "image_android.h"
#include "http_android.h"
#include "plat.h"
#include "scraper_credentials.h"

struct scrape scraper;
static pthread_t thread;
static FILE *logfile;
static pthread_mutex_t loglock = PTHREAD_MUTEX_INITIALIZER;

void scraper_hashes(const char *, char *, size_t, char *, size_t, char *, size_t);
void scrape_title_key(const char *, char *, size_t);
void scrape_thumb_name(const char *, char *, size_t);
int scrape_tgdb_index(struct scrape *);
int scrape_dat_find(const char *system, const char *crc, const char *serial,
                    const char *file, char *name, size_t n);
int scrape_lb_find(const char *system, const char *title, char *box, size_t n);
int scrape_tgdb_find(const char *system, const char *serial, const char *title,
                     char *box, size_t n);
int scrape_prepare(const char *system, struct scrape *s);
int scrape_lb_build(struct scrape *s);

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

/* a config whose systems list was never written: all systems */
static int active_systems_zero(void)
{
	for (int i = 0; i < 160; i++) if (scraper.systems[i]) return 0;
	return 1;
}

void scraper_settings_load(void)
{
	char path[600]; FILE *f; char line[1024];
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
			size_t l = strlen(eq);
			for (int i = 0; i < 160 && (size_t)i * 2 + 1 < l; i++) {
				int a = isdigit((unsigned char)eq[i * 2]) ? eq[i * 2] - '0' : tolower((unsigned char)eq[i * 2]) - 'a' + 10;
				int b = isdigit((unsigned char)eq[i * 2 + 1]) ? eq[i * 2 + 1] - '0' : tolower((unsigned char)eq[i * 2 + 1]) - 'a' + 10;
				scraper.systems[i] = (unsigned char)((a << 4) | b);
			}
		}
	}
	fclose(f);
	if (!scraper.all_systems && active_systems_zero()) scraper.all_systems = 1;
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
	fprintf(f, "only_missing=%d\nall_systems=%d\nsystems=", scraper.only_missing ? 1 : 0, scraper.all_systems ? 1 : 0);
	for (int i = 0; i < 160; i++) fprintf(f, "%02x", scraper.systems[i]);
	fputc('\n', f);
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

struct reply { int code; unsigned char *data; size_t n; };
static struct reply get(const char *url)
{
	static const char *const hdr[] = { "User-Agent", "X7Game-Android", NULL };
	struct reply r = {-1, NULL, 0};
	r.code = http_android_get(url, hdr, &r.data, &r.n, 30000);
	return r;
}

static int download_file(const char *url, const char *path, volatile int *cancel, int timeout)
{
	char tmp[1200];
	snprintf(tmp, sizeof(tmp), "%s.dl", path);
	unlink(tmp);
	if (http_android_download(url, tmp, NULL, cancel, timeout)) { unlink(tmp); return -1; }
	if (rename(tmp, path)) { unlink(tmp); return -1; }
	return 0;
}

static int write_label(const char *dest, const uint16_t *px, int w, int h)
{
	char tmp[1200];
	unsigned char head[8] = {'X','7','L','1', (unsigned char)(w & 255), (unsigned char)(w >> 8), (unsigned char)(h & 255), (unsigned char)(h >> 8)};
	FILE *f;
	int ok = 0;
	if (w < 1 || w > 256 || h < 1 || h > 256) return 0;
	snprintf(tmp, sizeof(tmp), "%s.tmp", dest);
	f = fopen(tmp, "wb");
	if (!f) return 0;
	if (fwrite(head, 1, 8, f) == 8 && fwrite(px, 2, (size_t)w * h, f) == (size_t)w * h && !fflush(f) && !fsync(fileno(f))) ok = 1;
	fclose(f);
	if (ok && !rename(tmp, dest)) return 1;
	unlink(tmp);
	return 0;
}

/* Decode a downloaded image into the label format the frontend draws. */
static int decode_save(const char *img, float aspect, uint16_t bg, int front, const char *dest)
{
	uint16_t *px = NULL; int w, h, ok;
	if (image_android_label(img, aspect, bg, front, &px, &w, &h)) return 0;
	ok = write_label(dest, px, w, h);
	free(px);
	return ok;
}

static int save_art(const char *url, float aspect, uint16_t bg, int front, const char *dest)
{
	char tmp[1200];
	int ok;
	if (strncmp(url, "https://", 8)) return 0;
	scraper_cache_path(tmp, sizeof(tmp), "tmp/media.bin");
	scraper_mkdirs(plat_cache_dir()); /* parent of scraper/ may not exist */
	{
		char dir[1200]; scraper_cache_path(dir, sizeof(dir), "tmp"); scraper_mkdirs(dir);
	}
	if (download_file(url, tmp, &scraper.cancel, 60000)) return 0;
	ok = decode_save(tmp, aspect, bg, front, dest);
	unlink(tmp);
	return ok;
}

/* ------------------------------------------------------------ ScreenScraper */

static int ss_off;
enum { SS_OK = 0, SS_NET = 1, SS_FATAL = 2 };

static int ss_media_url(struct jval *root, const char *const *types, char *url, size_t un)
{
	struct jval *resp = json_get(root, "response"), *jeu = json_get(resp, "jeu");
	struct jval *medias = json_get(jeu, "medias");
	size_t count = json_len(medias);
	char prefs[128]; int np = 0; char ptok[8][8];
	snprintf(prefs, sizeof(prefs), "%s", scraper.regions);
	for (char *tok = strtok(prefs, ","); tok && np < 8; tok = strtok(NULL, ",")) {
		while (*tok == ' ') tok++;
		snprintf(ptok[np++], sizeof(ptok[0]), "%s", tok);
	}
	for (int t = 0; types[t]; t++) {
		const char *best = NULL; int bestscore = -100000;
		for (size_t i = 0; i < count; i++) {
			struct jval *v = json_at(medias, i), *ty = json_get(v, "type"), *u = json_get(v, "url");
			struct jval *reg = json_get(v, "region");
			if (!ty || ty->type != 1 || !u || u->type != 1 || !u->s || strcmp(ty->s, types[t])) continue;
			if (strncmp(u->s, "https://", 8)) continue;
			char rs[64] = ""; if (reg && reg->type == 1 && reg->s) snprintf(rs, sizeof(rs), "%s", reg->s);
			int sc = 100;
			if (!rs[0]) sc = 500;
			else for (int p = 0; p < np; p++) {
				const char *code = ptok[p];
				if (!strcasecmp(code, "us") || !strcasecmp(code, "usa")) code = "us";
				else if (!strcasecmp(code, "eu") || !strcasecmp(code, "europe")) code = "eu";
				else if (!strcasecmp(code, "jp") || !strcasecmp(code, "japan")) code = "jp";
				else if (!strcasecmp(code, "wor") || !strcasecmp(code, "world")) code = "wor";
				if (!strcasecmp(rs, code)) { sc = 1000 - p * 10; break; }
			}
			if (sc > bestscore) { bestscore = sc; best = u->s; }
		}
		if (best) { snprintf(url, un, "%s", best); return 0; }
	}
	return -1;
}

static int ss_art(const char *system, const char *file, float aspect, uint16_t bg, const char *dest)
{
	int sid = scrape_ss_system(system);
	char q[2048], url[4096], crc[16] = "", md5[33] = "", sha[41] = "";
	char tmp[1200];
	struct stat st; char size[32] = "0";
	struct reply r;
	int found = 0, state;
	if (!sid || !SS_DEV_ID[0] || !SS_DEV_PASSWORD[0] || ss_off) return 0;
	scraper_hashes(file, crc, sizeof(crc), md5, sizeof(md5), sha, sizeof(sha));
	enc(SS_DEV_ID, q, sizeof(q));
	snprintf(url, sizeof(url), "https://api.screenscraper.fr/api2/jeuInfos.php?devid=%s", q);
	size_t used = strlen(url);
	enc(SS_DEV_PASSWORD, q, sizeof(q));
	used += (size_t)snprintf(url + used, sizeof(url) - used, "&devpassword=%s", q);
	enc(scraper.soft, q, sizeof(q));
	used += (size_t)snprintf(url + used, sizeof(url) - used, "&softname=%s&output=json&systemeid=%d&romtype=rom", q, sid);
	enc(strrchr(file, '/') ? strrchr(file, '/') + 1 : file, q, sizeof(q));
	used += (size_t)snprintf(url + used, sizeof(url) - used, "&romnom=%s", q);
	if (!stat(file, &st)) snprintf(size, sizeof(size), "%lld", (long long)st.st_size);
	used += (size_t)snprintf(url + used, sizeof(url) - used, "&romtaille=%s", size);
	if (crc[0]) used += (size_t)snprintf(url + used, sizeof(url) - used, "&crc=%s&md5=%s&sha1=%s", crc, md5, sha);
	if (scraper.user[0]) {
		enc(scraper.user, q, sizeof(q));
		used += (size_t)snprintf(url + used, sizeof(url) - used, "&ssid=%s", q);
		enc(scraper.password, q, sizeof(q));
		used += (size_t)snprintf(url + used, sizeof(url) - used, "&sspassword=%s", q);
	}
	r = get(url);
	if (r.code == 200) {
		static const char *const types[] = {"support-2D", "box-2D", "sstitle", "ss", "wheel", NULL};
		struct jval *root = json_parse((const char *)r.data, r.n);
		if (root && ss_media_url(root, types, url, sizeof(url)) == 0) {
			scraper_cache_path(tmp, sizeof(tmp), "tmp/ss_media.bin");
			{ char dir[1200]; scraper_cache_path(dir, sizeof(dir), "tmp"); scraper_mkdirs(dir); }
			if (!download_file(url, tmp, &scraper.cancel, 60000)) {
				found = decode_save(tmp, aspect, bg, 0, dest);
				unlink(tmp);
			}
		}
		json_free(root);
		state = SS_OK;
		usleep(700000);	/* one request at a time: kind to the API quota */
	} else if (r.code == 401 || r.code == 403 || r.code == 423 || r.code == 426 || r.code == 430 || r.code == 431 || r.code == 429) {
		state = SS_FATAL;
	} else state = SS_NET;
	if (state == SS_FATAL) {
		ss_off = 1;
		scraper_log("ScreenScraper disabled for this run (HTTP %d)", r.code);
	}
	free(r.data);
	return found;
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

static int write_cache(const char *path, const char *data, size_t n)
{
	char tmp[1200]; FILE *f;
	snprintf(tmp, sizeof(tmp), "%s.new", path);
	f = fopen(tmp, "wb");
	if (!f) return -1;
	int ok = fwrite(data, 1, n, f) == n && !fflush(f);
	fclose(f);
	if (!ok || rename(tmp, path)) { unlink(tmp); return -1; }
	return 0;
}

/* GitHub tree fallback when the web listing cannot be read. */
static int listing_github(const char *set, const char *cat, const char *path)
{
	char url[1024], repo[512]; size_t k = 0;
	for (const char *s = set; *s && k + 1 < sizeof(repo); s++) repo[k++] = *s == ' ' ? '_' : *s;
	repo[k] = 0;
	snprintf(url, sizeof(url), "https://api.github.com/repos/libretro-thumbnails/%s/git/trees/HEAD?recursive=1", repo);
	struct reply r = get(url);
	if (r.code != 200 || !r.data) { free(r.data); return -1; }
	struct jval *root = json_parse((const char *)r.data, r.n), *tree = json_get(root, "tree");
	size_t count = 0, cap = 65536;
	char *buf = malloc(cap); size_t used = 0;
	size_t clen = strlen(cat);
	if (buf && tree) {
		for (struct jval *it = tree->items; it; it = it->next) {
			struct jval *pv = json_get(it, "path");
			if (!pv || pv->type != 1 || !pv->s) continue;
			size_t plen = strlen(pv->s);
			if (plen < clen + 6 || strncmp(pv->s, cat, clen) || pv->s[clen] != '/' || strcasecmp(pv->s + plen - 4, ".png")) continue;
			const char *name = pv->s + clen + 1; size_t blen = plen - clen - 5;
			if (!blen || memchr(name, '\n', blen) || memchr(name, '\r', blen)) continue;
			if (used + blen + 2 > cap) {
				size_t ncap = cap * 2; while (ncap < used + blen + 2) ncap *= 2;
				char *nb = realloc(buf, ncap); if (!nb) break;
				buf = nb; cap = ncap;
			}
			memcpy(buf + used, name, blen); used += blen; buf[used++] = '\n'; count++;
		}
	}
	int rc = -1;
	if (buf && count) rc = write_cache(path, buf, used);
	free(buf); json_free(root); free(r.data);
	return rc;
}

static int listing(const char *set, const char *cat, char *out, size_t n)
{
	char name[600], safe[600], path[1200], url[2048];
	struct stat st;
	snprintf(name, sizeof(name), "%s_%s.txt", set, cat);
	safe_file_name(name, safe, sizeof(safe));
	scraper_cache_path(path, sizeof(path), "index");
	scraper_mkdirs(path);
	strncat(path, "/", sizeof(path) - strlen(path) - 1);
	strncat(path, safe, sizeof(path) - strlen(path) - 1);
	if (!stat(path, &st) && st.st_size > 0 && time(NULL) - st.st_mtime < 7 * 86400) { snprintf(out, n, "%s", path); return 0; }
	snprintf(url, sizeof(url), "https://thumbnails.libretro.com/");
	enc(set, url + strlen(url), sizeof(url) - strlen(url));
	strncat(url, "/", sizeof(url) - strlen(url) - 1);
	strncat(url, cat, sizeof(url) - strlen(url) - 1);
	strncat(url, "/", sizeof(url) - strlen(url) - 1);
	struct reply r = get(url);
	if (r.code == 200 && r.data && r.n) {
		char tmp[1300]; FILE *f;
		snprintf(tmp, sizeof(tmp), "%s.new", path);
		f = fopen(tmp, "w");
		int count = f ? parse_listing((const char *)r.data, r.n, f) : 0;
		if (f) fclose(f);
		if (count > 0) { if (!rename(tmp, path)) { free(r.data); snprintf(out, n, "%s", path); return 0; } }
		unlink(tmp);
	}
	free(r.data);
	if (!listing_github(set, cat, path)) { snprintf(out, n, "%s", path); return 0; }
	return -1;
}

static int name_in_list(const char *list, const char *name)
{
	FILE *f = fopen(list, "r"); char line[1024]; int hit = 0;
	if (!f) return 0;
	while (fgets(line, sizeof(line), f)) { line[strcspn(line, "\r\n")] = 0; if (!strcmp(line, name)) { hit = 1; break; } }
	fclose(f); return hit;
}

static int region_tag_score(const char *line)
{
	static const char *codes[] = {"us","wor","eu","jp","uk","fr","de","es","it","au","br","kr","cn","tw","ru","pt","nl","se",NULL};
	static const char *tags[] = {"(USA)","(World)","(Europe)","(Japan)","(UK)","(France)","(Germany)","(Spain)","(Italy)","(Australia)","(Brazil)","(Korea)","(China)","(Taiwan)","(Russia)","(Portugal)","(Netherlands)","(Sweden)"};
	char prefs[128]; int np = 0; char ptok[8][8];
	snprintf(prefs, sizeof(prefs), "%s", scraper.regions);
	for (char *tok = strtok(prefs, ","); tok && np < 8; tok = strtok(NULL, ",")) {
		while (*tok == ' ') tok++;
		snprintf(ptok[np++], sizeof(ptok[0]), "%s", tok);
	}
	for (int p = 0; p < np; p++) for (int i = 0; codes[i]; i++)
		if (!strcasecmp(ptok[p], codes[i]) && strcasestr(line, tags[i])) return 50 - p * 5;
	return 0;
}

static int list_lookup(const char *list, const char *exact, const char *title, char *out, size_t n)
{
	char tk[512], line[1024];
	FILE *f;
	if (exact[0] && name_in_list(list, exact)) { snprintf(out, n, "%s", exact); return 1; }
	scrape_title_key(title, tk, sizeof(tk));
	if (!tk[0]) return 0;
	f = fopen(list, "r"); if (!f) return 0;
	{
		int best = -100000; out[0] = 0;
		while (fgets(line, sizeof(line), f)) {
			line[strcspn(line, "\r\n")] = 0;
			if (!line[0]) continue;
			char lk[512]; scrape_title_key(line, lk, sizeof(lk));
			if (strcmp(lk, tk)) continue;
			int sc = 10 + region_tag_score(line);
			if (strcasestr(line, "(Beta") || strcasestr(line, "(Proto") || strcasestr(line, "(Demo") || strcasestr(line, "(Hack") || strcasestr(line, "(Sample") || strcasestr(line, "(Test")) sc -= 1000;
			if (sc > best) { best = sc; snprintf(out, n, "%s", line); }
		}
		fclose(f);
		return out[0] != 0 && best > -100000;
	}
}

static int ident_serial(const char *file, const char *system, char *out, size_t n)
{
	FILE *f = fopen(file, "rb"); unsigned char b[4096]; size_t got;
	out[0] = 0;
	if (!f) return 0;
	got = fread(b, 1, sizeof(b), f);
	fclose(f);
	if (!strcmp(system, "gba") && got >= 0xb4) {
		int ok = 1; for (int i = 0; i < 4; i++) if (!isalnum(b[0xb0 + i])) ok = 0;
		if (ok) { memcpy(out, b + 0xb0, 4); out[4] = 0; return 1; }
	}
	if (!strcmp(system, "nds") && got >= 0x10) {
		int ok = 1; for (int i = 0; i < 4; i++) if (!isalnum(b[0x0c + i])) ok = 0;
		if (ok) { memcpy(out, b + 0x0c, 4); out[4] = 0; return 1; }
	}
	return 0;
}

static int has_ext(const char *file, const char *ext)
{
	size_t l = strlen(file), e = strlen(ext);
	return l > e && !strcasecmp(file + l - e, ext);
}

static int libretro_art(const char *system, const char *file, float aspect, uint16_t bg, const char *dest)
{
	int ns; const struct scrape_source *src = scrape_sources(system, &ns);
	const char *base = strrchr(file, '/') ? strrchr(file, '/') + 1 : file;
	char stem[512], crc[16] = "", md5[33] = "", sha[41] = "", serial[32] = "";
	static const char *const cats[] = {"Named_Boxarts", "Named_Titles", "Named_Snaps", NULL};
	for (int i = 0; i < ns && !scraper.cancel; i++) {
		char canonical[1024] = "", title[512], list[1200], thumb[1024], url[4096];
		snprintf(title, sizeof(title), "%s", base);
		{ char *dot = strrchr(title, '.'); if (dot) *dot = 0; }
		snprintf(stem, sizeof(stem), "%s", title);
		crc[0] = 0;
		if (!has_ext(base, ".zip") && !has_ext(base, ".7z")) {
			struct stat st;
			if (!stat(file, &st) && st.st_size > 0 && st.st_size <= 64LL * 1024 * 1024)
				scraper_hashes(file, crc, sizeof(crc), md5, sizeof(md5), sha, sizeof(sha));
		}
		ident_serial(file, system, serial, sizeof(serial));
		if (!scrape_dat_find(system, crc, serial[0] ? serial : NULL, base, canonical, sizeof(canonical))) {
			/* no DAT entry: the file's name is still worth a title match */
			snprintf(canonical, sizeof(canonical), "%s", stem);
		}
		for (int c = 0; cats[c] && !scraper.cancel; c++) {
			if (listing(src[i].thumbs, cats[c], list, sizeof(list))) continue;
			if (!list_lookup(list, canonical, title, thumb, sizeof(thumb))) continue;
			snprintf(url, sizeof(url), "https://thumbnails.libretro.com/");
			enc(src[i].thumbs, url + strlen(url), sizeof(url) - strlen(url));
			strncat(url, "/", sizeof(url) - strlen(url) - 1);
			strncat(url, cats[c], sizeof(url) - strlen(url) - 1);
			strncat(url, "/", sizeof(url) - strlen(url) - 1);
			enc(thumb, url + strlen(url), sizeof(url) - strlen(url));
			strncat(url, ".png", sizeof(url) - strlen(url) - 1);
			if (save_art(url, aspect, bg, 0, dest)) return 1;
			if (!scraper.cancel) {
				char repo[512]; size_t k = 0;
				for (const char *s = src[i].thumbs; *s && k + 1 < sizeof(repo); s++) repo[k++] = *s == ' ' ? '_' : *s;
				repo[k] = 0;
				snprintf(url, sizeof(url), "https://raw.githubusercontent.com/libretro-thumbnails/%s/HEAD/%s/", repo, cats[c]);
				enc(thumb, url + strlen(url), sizeof(url) - strlen(url));
				strncat(url, ".png", sizeof(url) - strlen(url) - 1);
				if (save_art(url, aspect, bg, 0, dest)) return 1;
			}
		}
	}
	return 0;
}

/* ------------------------------------------------------------- GameTDB */

static int gametdb_art(const char *file, const char *system, float aspect, uint16_t bg, const char *dest)
{
	char id[16] = "", serial[32] = "";
	unsigned char b[16];
	static const char *const nds_regs[] = {"US","EN","JA",NULL};
	if (!strcmp(system, "gc") || !strcmp(system, "wii")) {
		FILE *f = fopen(file, "rb"); if (!f) return 0;
		int ok = fread(b, 1, 6, f) == 6; fclose(f);
		if (!ok) return 0;
		for (int i = 0; i < 6; i++) if (!isalnum(b[i])) return 0;
		memcpy(id, b, 6); id[6] = 0;
		const char *own = NULL;
		switch (b[3]) {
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
		char url[1024];
		for (int i = 0; i < nr; i++) {
			snprintf(url, sizeof(url), "https://art.gametdb.com/wii/coverfullHQ/%s/%s.png", regs[i], id);
			if (save_art(url, aspect, bg, 1, dest)) return 1;
			snprintf(url, sizeof(url), "https://art.gametdb.com/wii/cover/%s/%s.png", regs[i], id);
			if (save_art(url, aspect, bg, 0, dest)) return 1;
		}
		return 0;
	}
	if (!strcmp(system, "nds")) {
		if (!ident_serial(file, system, serial, sizeof(serial))) return 0;
		char url[1024];
		for (int i = 0; nds_regs[i]; i++) {
			snprintf(url, sizeof(url), "https://art.gametdb.com/ds/coverHQ/%s/%s.jpg", nds_regs[i], serial);
			if (save_art(url, aspect, bg, 0, dest)) return 1;
			snprintf(url, sizeof(url), "https://art.gametdb.com/ds/coverM/%s/%s.jpg", nds_regs[i], serial);
			if (save_art(url, aspect, bg, 0, dest)) return 1;
		}
		return 0;
	}
	(void)id;
	return 0;
}

/* ---------------------------------------------------------- TheGamesDB */

static int tgdb_art(const char *file, const char *system, float aspect, uint16_t bg, const char *dest)
{
	char serial[32] = "", box[1024] = "", title[512];
	ident_serial(file, system, serial, sizeof(serial));
	snprintf(title, sizeof(title), "%s", strrchr(file, '/') ? strrchr(file, '/') + 1 : file);
	{ char *dot = strrchr(title, '.'); if (dot) *dot = 0; }
	if (!scrape_tgdb_find(system, serial[0] ? serial : NULL, title, box, sizeof(box))) return 0;
	char url[2048];
	snprintf(url, sizeof(url), "https://cdn.thegamesdb.net/images/medium/%s", box);
	return save_art(url, aspect, bg, 0, dest);
}

/* ------------------------------------------------------------ LaunchBox */

static int lb_art(const char *file, const char *system, float aspect, uint16_t bg, const char *dest)
{
	char title[512], box[1024] = "", url[2048];
	snprintf(title, sizeof(title), "%s", strrchr(file, '/') ? strrchr(file, '/') + 1 : file);
	{ char *dot = strrchr(title, '.'); if (dot) *dot = 0; }
	if (!scrape_lb_find(system, title, box, sizeof(box))) return 0;
	snprintf(url, sizeof(url), "https://images.launchbox-app.com/%s", box);
	return save_art(url, aspect, bg, 0, dest);
}

/* --------------------------------------------------------------- worker */

static int art_for(const char *file, const char *system, float aspect, uint16_t bg, const char *dest)
{
	for (int i = 0; i < 5 && !scraper.cancel; i++) {
		int src = scraper.priority[i], ok = 0;
		if (src == 0) ok = ss_art(system, file, aspect, bg, dest);
		else if (src == 1) ok = libretro_art(system, file, aspect, bg, dest);
		else if (src == 2) ok = tgdb_art(file, system, aspect, bg, dest);
		else if (src == 3) ok = gametdb_art(file, system, aspect, bg, dest);
		else if (src == 4) ok = lb_art(file, system, aspect, bg, dest);
		if (ok) return 1;
	}
	return 0;
}

static int system_supported(const char *folder, int want_ss, int want_lr, int want_tgdb, int want_gtdb, int want_lb)
{
	int ns;
	if (want_ss && SS_DEV_ID[0] && SS_DEV_PASSWORD[0] && scrape_ss_system(folder)) return 1;
	if (want_lr) { scrape_sources(folder, &ns); if (ns > 0) return 1; }
	if (want_tgdb && scrape_tgdb_platform(folder)) return 1;
	if (want_gtdb && (!strcmp(folder, "gc") || !strcmp(folder, "wii") || !strcmp(folder, "nds"))) return 1;
	if (want_lb) { char plat[128]; if (!scrape_lb_platform(folder, plat, sizeof(plat))) return 1; }
	return 0;
}

/* what the worker scrapes, copied on the main thread in scraper_start():
 * the shared game lists (and models) can be freed while the worker is on
 * the network (a game launch, a rescan), so it must never hold pointers
 * into them across a download */
struct scrape_gamecopy {
	char name[128];
	char file[512];
};

struct scrape_syscopy {
	char folder[32];
	char name[64];
	float aspect;
	uint16_t bg;
	struct scrape_gamecopy *games;
	int ng;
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
		int ng = 0;

		if (!sys) continue;
		if (!scraper.all_systems && !scraper.systems[i]) continue;
		if (!system_supported(sys->folder, want[0], want[1], want[2], want[3], want[4])) continue;
		games = games_list(i, &ng);
		if (!games || ng <= 0) continue;
		copy = &plan->sys[plan->nsys];
		copy->games = calloc((size_t)ng, sizeof(*copy->games));
		if (!copy->games) { plan_free(plan); return NULL; }
		snprintf(copy->folder, sizeof(copy->folder), "%s", sys->folder);
		snprintf(copy->name, sizeof(copy->name), "%s", sys->name);
		copy->aspect = 1.0f;
		copy->bg = 0;
		model = games_model(i);
		if (model && model->media.aspect > 0) copy->aspect = model->media.aspect;
		if (model) copy->bg = model->media.fallback;
		for (int g = 0; g < ng; g++) {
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
	ss_off = 0;
	scraper_cache_path(root, sizeof(root), ""); scraper_mkdirs(root);
	scraper_cache_path(sub, sizeof(sub), "dat"); scraper_mkdirs(sub);
	scraper_cache_path(sub, sizeof(sub), "index"); scraper_mkdirs(sub);
	scraper_cache_path(sub, sizeof(sub), "tmp"); scraper_mkdirs(sub);
	scraper_log("start: %s", scraper.all_systems ? "all systems" : "chosen systems");
	set_msg("Collecting games...");
	pthread_mutex_lock(&loglock);
	scraper.total = plan ? plan->total : 0;
	pthread_mutex_unlock(&loglock);
	if (!plan || !plan->total) { set_msg("Nothing to scrape"); set_running(0); plan_free(plan); return NULL; }
	if (want[2] && !scraper.cancel) {
		set_msg("Downloading TheGamesDB index...");
		scrape_tgdb_index(&scraper);
	}
	if (want[4] && !scraper.cancel) {
		set_msg("Downloading LaunchBox index...");
		scrape_lb_build(&scraper);
	}
	for (int i = 0; i < plan->nsys && !scraper.cancel; i++) {
		const struct scrape_syscopy *sys = &plan->sys[i];
		char base[600], lbase[600], key[512], dest[1400];
		if (want[1] && !scraper.cancel) {
			set_msg(sys->name);
			scrape_prepare(sys->folder, &scraper);
		}
		/* the games' paths are already the real ones: the folder is
		 * mapped into its own buffer (path_of may not map in place) */
		snprintf(lbase, sizeof(lbase), "%s/%s", ROMS, sys->folder);
		path_of(base, sizeof(base), lbase);
		snprintf(dest, sizeof(dest), "%s/media/x7", base);
		scraper_mkdirs(dest);
		for (int g = 0; g < sys->ng && !scraper.cancel; g++) {
			const struct scrape_gamecopy *game = &sys->games[g];
			const char *rel;
			char file[1200];
			int ok;
			if (strncmp(game->file, base, strlen(base)) || game->file[strlen(base)] != '/') {
				scraper_log("%s: not under %s", game->file, base);
				pthread_mutex_lock(&loglock);
				scraper.done++; scraper.missing++;
				pthread_mutex_unlock(&loglock);
				continue;
			}
			rel = game->file + strlen(base) + 1;
			snprintf(key, sizeof(key), "%.*s", strchr(rel, '/') ? (int)(strchr(rel, '/') - rel) : (int)strlen(rel), rel);
			snprintf(dest, sizeof(dest), "%s/media/x7/%s.x7l", base, key);
			snprintf(file, sizeof(file), "%s", game->file);
			set_current(sys->name, game->name);
			if (scraper.only_missing && !access(dest, F_OK)) {
				pthread_mutex_lock(&loglock);
				scraper.skipped++; scraper.done++;
				pthread_mutex_unlock(&loglock);
				continue;
			}
			ok = art_for(file, sys->folder, sys->aspect, sys->bg, dest);
			pthread_mutex_lock(&loglock);
			if (ok) scraper.found++; else scraper.missing++;
			scraper.done++;
			pthread_mutex_unlock(&loglock);
			scraper_log("%s/%s: %s", sys->folder, key, ok ? "found" : "missing");
		}
	}
	if (scraper.cancel) set_msg("Cancelled");
	else set_msgf("Done: %d found, %d missing, %d skipped", scraper.found, scraper.missing, scraper.skipped);
	{
		struct scrape_snapshot done;

		scraper_snapshot(&done);
		scraper_log("end: %s", done.message);
	}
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
	/* on this thread, before the worker starts: games_list() and the
	 * models are the main thread's, and the lists can be freed under
	 * the worker, so the worker gets its own copy */
	plan = plan_build(want);
	if (!plan) { set_msg("Could not start"); return; }
	scraper.running = 1;
	scraper.cancel = 0;
	pthread_mutex_lock(&loglock);
	scraper.done = scraper.found = scraper.missing = scraper.skipped = scraper.errors = 0;
	scraper.total = 0;
	scraper.current[0] = 0;
	pthread_mutex_unlock(&loglock);
	set_msg("Starting...");
	/* a plain mark of the build (the key itself is never logged) */
#if SS_KEY_PRESENT
	scraper_log("%s", "x7-screenscraper-key-built-in");
#else
	scraper_log("%s", "x7-screenscraper-key-missing");
#endif
	scraper_log("run: priority %d,%d,%d,%d,%d only_missing=%d ss=%s user=%s",
		scraper.priority[0], scraper.priority[1], scraper.priority[2], scraper.priority[3], scraper.priority[4],
		scraper.only_missing, (SS_DEV_ID[0] && SS_DEV_PASSWORD[0]) ? "dev" : "off", scraper.user[0] ? "set" : "anonymous");
	if (pthread_create(&thread, NULL, worker, plan)) { set_running(0); plan_free(plan); set_msg("Could not start"); return; }
	pthread_detach(thread);
}

void scraper_cancel(void)
{
	if (scraper.running) { scraper.cancel = 1; set_msg("Stopping..."); }
}

void scraper_tick(void)
{
	ensure_logfile();
}
