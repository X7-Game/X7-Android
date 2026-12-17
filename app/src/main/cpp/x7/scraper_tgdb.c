// SPDX-License-Identifier: GPL-3.0-or-later
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <time.h>
#include <sys/stat.h>
#include <unistd.h>
#include "scraper.h"
#include "scraper_db.h"
#include "scraper_stream.h"
#include "http_android.h"

void scrape_title_key(const char *in, char *out, size_t n);

struct gg {
	char *id, *title, *alt, *serial, *front;
	char region[24];
	int platform, next;
};
static struct gg *games;
static size_t ng, cap;
#define TG_HB 131072
static int *buckets;

static unsigned strhash(const char *s) { unsigned h = 2166136261u; while (*s) h = (h ^ (unsigned char)*s++) * 16777619u; return h; }
static void append_tok(char *dst, size_t n, const char *tok, char sep)
{
	size_t used = strlen(dst), tl = strlen(tok);
	if (used && used + 1 < n) dst[used++] = sep;
	if (used + tl >= n) tl = n - used - 1;
	memcpy(dst + used, tok, tl); dst[used + tl] = 0;
}
static void field(struct jstream *j, char *dst, size_t n)
{
	int t = js_next(j);
	if (t == JT_STR || t == JT_NUM) snprintf(dst, n, "%s", j->s);
	else if (t == JT_OBJ || t == JT_ARR) js_skip(j, t);
	else dst[0] = 0;
}
static void read_alternates(struct jstream *j, char *dst, size_t n)
{
	int t = js_next(j);
	if (t != JT_ARR) { js_skip(j, t); return; }
	while ((t = js_next(j)) != JT_END_ARR && t != JT_END && t != JT_BAD) {
		if (t == JT_STR) append_tok(dst, n, j->s, '|');
		else js_skip(j, t);
	}
}
static void read_uids(struct jstream *j, char *dst, size_t n)
{
	int t = js_next(j);
	if (t != JT_ARR) { js_skip(j, t); return; }
	while ((t = js_next(j)) != JT_END_ARR && t != JT_END && t != JT_BAD) {
		if (t == JT_OBJ) {
			while ((t = js_next(j)) == JT_NAME) {
				if (!strcmp(j->s, "uid")) {
					int v = js_next(j);
					if (v == JT_STR) append_tok(dst, n, j->s, '|');
					else js_skip(j, v);
				} else js_skip(j, js_next(j));
			}
		} else js_skip(j, t);
	}
}
static int tg_find(const char *id)
{
	if (!buckets) return -1;
	for (int i = buckets[strhash(id) & (TG_HB - 1)]; i >= 0; i = games[i].next)
		if (!strcmp(games[i].id, id)) return i;
	return -1;
}
static int tg_add(struct gg *g)
{
	if (ng == cap) {
		size_t nc = cap ? cap * 2 : 2048;
		struct gg *p = realloc(games, nc * sizeof(*games));
		if (!p) return -1;
		games = p; cap = nc;
	}
	g->next = buckets[strhash(g->id) & (TG_HB - 1)];
	buckets[strhash(g->id) & (TG_HB - 1)] = (int)ng;
	games[ng] = *g;
	return (int)ng++;
}
static const char *tgdb_region(int rid, int cid)
{
	switch (cid) {
	case 50: return "USA"; case 8: return "Canada"; case 28: return "Japan";
	case 18: return "UK"; case 4: return "Australia"; case 13: return "Germany";
	case 17: return "France"; case 15: return "Spain"; case 37: return "Poland";
	case 40: return "Russia"; case 14: return "Denmark"; case 11: return "China";
	case 7: return "Brazil";
	}
	switch (rid) {
	case 1: case 2: return "USA"; case 3: return "China"; case 4: return "Japan";
	case 5: return "Korea"; case 6: return "Europe";
	}
	return "";
}
static void parse_game(struct jstream *j)
{
	char id[32] = "", title[512] = "", alt[2048] = "", serial[1024] = "";
	int platform = -1, rid = 0, cid = 0, t;
	while ((t = js_next(j)) == JT_NAME) {
		if (!strcmp(j->s, "id")) field(j, id, sizeof(id));
		else if (!strcmp(j->s, "game_title")) field(j, title, sizeof(title));
		else if (!strcmp(j->s, "platform")) { char b[32]; field(j, b, sizeof(b)); platform = atoi(b); }
		else if (!strcmp(j->s, "alternates")) read_alternates(j, alt, sizeof(alt));
		else if (!strcmp(j->s, "uids")) read_uids(j, serial, sizeof(serial));
		else if (!strcmp(j->s, "region_id")) { char b[32]; field(j, b, sizeof(b)); rid = atoi(b); }
		else if (!strcmp(j->s, "country_id")) { char b[32]; field(j, b, sizeof(b)); cid = atoi(b); }
		else js_skip(j, js_next(j));
	}
	if (platform > 0 && id[0] && title[0] && scrape_tgdb_wanted(platform)) {
		struct gg g;
		memset(&g, 0, sizeof(g));
		g.id = strdup(id); g.title = strdup(title); g.alt = strdup(alt);
		g.serial = strdup(serial); g.front = strdup("");
		snprintf(g.region, sizeof(g.region), "%s", tgdb_region(rid, cid));
		g.platform = platform;
		if (!g.id || !g.title || !g.alt || !g.serial || !g.front) {
			free(g.id); free(g.title); free(g.alt); free(g.serial); free(g.front);
		} else tg_add(&g);
	}
}
static void parse_boxart(struct jstream *j)
{
	int t;
	while ((t = js_next(j)) == JT_NAME) {
		char gid[64]; snprintf(gid, sizeof(gid), "%s", j->s);
		int v = js_next(j);
		if (v == JT_ARR) {
			while ((t = js_next(j)) != JT_END_ARR && t != JT_END && t != JT_BAD) {
				char type[32] = "", side[32] = "", file[512] = "";
				if (t == JT_OBJ) {
					while ((t = js_next(j)) == JT_NAME) {
						if (!strcmp(j->s, "type")) field(j, type, sizeof(type));
						else if (!strcmp(j->s, "side")) field(j, side, sizeof(side));
						else if (!strcmp(j->s, "filename")) field(j, file, sizeof(file));
						else js_skip(j, js_next(j));
					}
				} else js_skip(j, t);
				if (!strcmp(type, "boxart") && !strcmp(side, "front") && file[0]) {
					int gi = tg_find(gid);
					if (gi >= 0 && !games[gi].front[0]) { free(games[gi].front); games[gi].front = strdup(file); }
				}
			}
		} else js_skip(j, v);
	}
}
static void free_games(void)
{
	for (size_t i = 0; i < ng; i++) {
		free(games[i].id); free(games[i].title); free(games[i].alt); free(games[i].serial); free(games[i].front);
	}
	free(games); games = NULL; ng = cap = 0;
	free(buckets); buckets = NULL;
}
static int write_index(void)
{
	FILE *files[6000] = {0};
	int ok = 0;
	char dir[1200];
	scraper_cache_path(dir, sizeof(dir), "index"); scraper_mkdirs(dir);
	for (size_t i = 0; i < ng; i++) {
		struct gg *g = &games[i];
		if (!g->front[0] || g->platform <= 0 || g->platform >= 6000) continue;
		FILE *f = files[g->platform];
		if (!f) {
			char path[1200];
			scraper_cache_path(path, sizeof(path), "index/");
			char pn[32]; snprintf(pn, sizeof(pn), "%d.tsv", g->platform);
			strncat(path, pn, sizeof(path) - strlen(path) - 1);
			f = fopen(path, "w");
			if (!f) continue;
			files[g->platform] = f;
		}
		/* normalise and de-duplicate serial keys */
		char serials[1024] = ""; char *save = NULL;
		for (char *tok = strtok_r(g->serial, "|", &save); tok; tok = strtok_r(NULL, "|", &save)) {
			char k[128]; size_t z = 0;
			for (const char *p = tok; *p && z + 1 < sizeof(k); p++) if (isalnum((unsigned char)*p)) k[z++] = (char)toupper((unsigned char)*p);
			k[z] = 0;
			if (k[0] && !strstr(serials, k)) append_tok(serials, sizeof(serials), k, '|');
		}
		{
			char *title = strdup(g->title), *alt = g->alt[0] ? strdup(g->alt) : NULL;
			for (char *p = title; p && *p; p++) if (*p == '\t' || *p == '|' || *p == '\n' || *p == '\r') *p = ' ';
			for (char *p = alt; p && *p; p++) if (*p == '\t' || *p == '\n' || *p == '\r') *p = ' ';
			fprintf(f, "%s\t%s", g->id, title ? title : "");
			if (alt) fprintf(f, "|%s", alt);
			fprintf(f, "\t%s\t%s\t%s\n", serials, g->region, g->front);
			free(title); free(alt);
		}
	}
	for (int i = 0; i < 6000; i++) if (files[i]) { fclose(files[i]); ok = 1; }
	return ok;
}
int scrape_tgdb_index(struct scrape *s)
{
	char stamp[1200], jsonp[1200], tmp[1300], dir[1200];
	struct stat st;
	scraper_cache_path(stamp, sizeof(stamp), "index/.thegamesdb");
	scraper_cache_path(dir, sizeof(dir), "index"); scraper_mkdirs(dir);
	if (!stat(stamp, &st) && time(NULL) - st.st_mtime < 30 * 86400) return 0;
	scraper_cache_path(jsonp, sizeof(jsonp), "tmp/tgdb.json");
	snprintf(tmp, sizeof(tmp), "%s.dl", jsonp);
	unlink(tmp); unlink(jsonp);
	if (http_android_download("https://cdn.thegamesdb.net/json/database-latest.json", tmp, NULL, &s->cancel, 120000)) {
		unlink(tmp); return -1;
	}
	if (rename(tmp, jsonp)) { unlink(tmp); return -1; }
	FILE *f = fopen(jsonp, "r");
	if (!f) { unlink(jsonp); return -1; }
	buckets = malloc(TG_HB * sizeof(int));
	if (!buckets) { fclose(f); unlink(jsonp); return -1; }
	for (int i = 0; i < TG_HB; i++) buckets[i] = -1;
	ng = cap = 0;
	struct jstream j; js_open(&j, f);
	int t;
	if (js_next(&j) == JT_OBJ) {
		while ((t = js_next(&j)) == JT_NAME && !s->cancel) {
			if (!strcmp(j.s, "data")) {
				int v = js_next(&j);
				if (v != JT_OBJ) { js_skip(&j, v); continue; }
				while ((t = js_next(&j)) == JT_NAME) {
					if (!strcmp(j.s, "games")) {
						int vv = js_next(&j);
						if (vv == JT_ARR) {
							while ((t = js_next(&j)) != JT_END_ARR && t != JT_END && t != JT_BAD && !s->cancel) {
								if (t == JT_OBJ) parse_game(&j);
								else js_skip(&j, t);
							}
						} else js_skip(&j, vv);
					} else js_skip(&j, js_next(&j));
				}
			} else if (!strcmp(j.s, "include")) {
				int v = js_next(&j);
				if (v != JT_OBJ) { js_skip(&j, v); continue; }
				while ((t = js_next(&j)) == JT_NAME) {
					if (!strcmp(j.s, "boxart")) {
						int vv = js_next(&j);
						if (vv == JT_OBJ) parse_boxart(&j);
						else js_skip(&j, vv);
					} else js_skip(&j, js_next(&j));
				}
			} else js_skip(&j, js_next(&j));
		}
	}
	js_close(&j); fclose(f);
	unlink(jsonp);
	int ok = write_index();
	free_games();
	if (ok && !s->cancel) { FILE *stf = fopen(stamp, "w"); if (stf) fclose(stf); }
	return ok ? 0 : -1;
}

static int region_rank(const char *region)
{
	char prefs[128]; int np = 0;
	if (!region[0]) return 100;
	snprintf(prefs, sizeof(prefs), "%s", scraper.regions);
	for (char *tok = strtok(prefs, ","); tok && np < 8; tok = strtok(NULL, ",")) {
		while (*tok == ' ') tok++;
		const char *r = NULL;
		if (!strcasecmp(tok, "us") || !strcasecmp(tok, "usa")) r = "USA";
		else if (!strcasecmp(tok, "eu") || !strcasecmp(tok, "europe")) r = "Europe";
		else if (!strcasecmp(tok, "jp") || !strcasecmp(tok, "japan")) r = "Japan";
		else if (!strcasecmp(tok, "wor") || !strcasecmp(tok, "world")) r = "World";
		else if (!strcasecmp(tok, "uk")) r = "UK";
		if (r && !strcasecmp(region, r)) return 1000 - np * 10;
		if (!strcasecmp(region, tok)) return 1000 - np * 10;
		np++;
	}
	return 1;
}
int scrape_tgdb_find(const char *system, const char *serial, const char *title, char *box, size_t n)
{
	char file[64], full[1200], key[512], norm[128] = "";
	int id = scrape_tgdb_platform(system);
	if (!id) return 0;
	if (serial && serial[0]) {
		size_t z = 0;
		for (const char *p = serial; *p && z + 1 < sizeof(norm); p++) if (isalnum((unsigned char)*p)) norm[z++] = (char)toupper((unsigned char)*p);
		norm[z] = 0;
	}
	snprintf(file, sizeof(file), "%d.tsv", id);
	scraper_cache_path(full, sizeof(full), "index/");
	strncat(full, file, sizeof(full) - strlen(full) - 1);
	box[0] = 0;
	scrape_title_key(title, key, sizeof(key));
	FILE *f = fopen(full, "r");
	char *line = NULL; size_t cap = 0;
	int bestscore = -100000, bestcount = 0; char bestfront[512] = "";
	if (f) {
		while (getline(&line, &cap, f) >= 0) {
			char *nl = strpbrk(line, "\r\n");
			if (nl) *nl = 0;
			char *p1 = strchr(line, '\t'); if (!p1) continue; *p1++ = 0;
			char *p2 = strchr(p1, '\t'); if (!p2) continue; *p2++ = 0;
			char *p3 = strchr(p2, '\t'); if (!p3) continue; *p3++ = 0;
			if (norm[0] && p2[0]) {
				char *ser = strdup(p2), *sv = NULL, *tok; int hit = 0;
				if (ser) {
					for (tok = strtok_r(ser, "|", &sv); tok; tok = strtok_r(NULL, "|", &sv)) if (!strcasecmp(tok, norm)) { hit = 1; break; }
					free(ser);
				}
				if (hit) { snprintf(box, n, "%s", p3); free(line); fclose(f); return 1; }
			}
			if (!key[0] || !p1[0]) continue;
			char *names = strdup(p1), *sv = NULL, *tok; int hit = 0;
			if (!names) continue;
			for (tok = strtok_r(names, "|", &sv); tok; tok = strtok_r(NULL, "|", &sv)) {
				char k1[512]; scrape_title_key(tok, k1, sizeof(k1));
				if (!strcmp(k1, key)) { hit = 1; break; }
			}
			free(names);
			if (!hit) continue;
			int sc = region_rank(p2);
			if (sc > bestscore) { bestscore = sc; bestcount = 1; snprintf(bestfront, sizeof(bestfront), "%s", p3); }
			else if (sc == bestscore) bestcount++;
		}
		free(line); fclose(f);
	}
	if (bestcount == 1 && bestfront[0]) { snprintf(box, n, "%s", bestfront); return 1; }
	return 0;
}
