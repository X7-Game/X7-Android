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
#include "scraper_match.h"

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
		/* "Yoshi&#039;s Island" */
		scrape_unescape(title); scrape_unescape(alt);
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
					char *front = gi >= 0 && !games[gi].front[0] ? strdup(file) : NULL;
					if (front) { free(games[gi].front); games[gi].front = front; }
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
/* the games written: those with a box front. 0: they could not be */
static int write_index(void)
{
	FILE *files[6000] = {0};
	int n = 0, bad = 0;
	char name[32];
	for (size_t i = 0; i < ng; i++) {
		struct gg *g = &games[i];
		if (!g->front[0] || g->platform <= 0 || g->platform >= 6000) continue;
		FILE *f = files[g->platform];
		if (!f) {
			snprintf(name, sizeof(name), "%d.tsv", g->platform);
			if (!(f = scrape_index_open(name))) { bad = 1; break; }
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
		n++;
	}
	for (int i = 0; i < 6000; i++) if (files[i]) {
		snprintf(name, sizeof(name), "%d.tsv", i);
		if (scrape_index_close(files[i], name)) bad = 1;
	}
	return bad ? 0 : n;
}
int scrape_tgdb_index(struct scrape *s)
{
	char stamp[1200], jsonp[1200], dir[1200];
	struct stat st;
	int none, whole;
	scraper_cache_path(stamp, sizeof(stamp), "index/.thegamesdb-2");
	scraper_cache_path(dir, sizeof(dir), "index"); scraper_mkdirs(dir);
	/* without a new list the old one is used, if there is one */
	none = stat(stamp, &st) ? -1 : 0;
	if (!none && time(NULL) - st.st_mtime < 30 * 86400) return 0;
	scraper_cache_path(jsonp, sizeof(jsonp), "tmp/tgdb.json");
	unlink(jsonp);
	if (scraper_download("https://cdn.thegamesdb.net/json/database-latest.json", jsonp, 120000)) {
		scraper_log("TheGamesDB list: not downloaded");
		return none;
	}
	FILE *f = fopen(jsonp, "r");
	if (!f) { unlink(jsonp); return none; }
	buckets = malloc(TG_HB * sizeof(int));
	if (!buckets) { fclose(f); unlink(jsonp); return none; }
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
					int vv, box = !strcmp(j.s, "boxart");
					vv = js_next(&j);
					if (!box || vv != JT_OBJ) { js_skip(&j, vv); continue; }
					/* {"base_url": ..., "data": {"<game id>": [picture, ...]}} */
					while ((t = js_next(&j)) == JT_NAME) {
						int data = !strcmp(j.s, "data");
						vv = js_next(&j);
						if (data && vv == JT_OBJ) parse_boxart(&j);
						else js_skip(&j, vv);
					}
				}
			} else js_skip(&j, js_next(&j));
		}
	}
	/* cut short it is no list: the old one stays */
	whole = js_next(&j) == JT_END && !s->cancel;
	js_close(&j); fclose(f);
	unlink(jsonp);
	int ok = whole ? write_index() : 0;
	scraper_log("TheGamesDB list: %d games", ok);
	free_games();
	if (ok) { FILE *stf = fopen(stamp, "w"); if (stf) fclose(stf); }
	return ok ? 0 : none;
}

/* where a game from <region> stands for a dump from <from>: 2 for each of its
 * regions passed over, 1 more when it is that one's wider region. -1: from
 * elsewhere */
static int region_place(const char *region, const struct scrape_regions *from)
{
	const char *wider = scrape_region_wider(region);
	for (int i = 0; i < from->n; i++) {
		if (!strcmp(region, from->r[i])) return 2 * i;
		if (wider && !strcmp(wider, from->r[i])) return 2 * i + 1;
	}
	return -1;
}

/* The box front of the game with that serial, else of the game called
 * <title>. TheGamesDB often has an entry a country for a game: the dump's
 * country counts first, then one with none said, then the user's; and an
 * entry of a special edition or a hack ("Zero Wing (Collector's Edition)")
 * is behind the plain ones that may be the dump's. Two that can't be told
 * apart (the NES Tetris of two publishers): none */
int scrape_tgdb_find(const char *system, const char *serial, const char *title, char *box, size_t n)
{
	char file[64], full[1200], key[512], close[512], norm[128] = "", *line = NULL;
	int id = scrape_tgdb_platform(system), best = 1 << 20, twice = 0, by_serial = 0;
	struct scrape_regions from, wanted;
	size_t cap = 0;
	FILE *f;

	box[0] = 0;
	if (!id) return 0;
	if (serial) {
		size_t z = 0;
		for (const char *p = serial; *p && z + 1 < sizeof(norm); p++) if (isalnum((unsigned char)*p)) norm[z++] = (char)toupper((unsigned char)*p);
		norm[z] = 0;
	}
	snprintf(file, sizeof(file), "index/%d.tsv", id);
	scraper_cache_path(full, sizeof(full), file);
	scrape_title_key(title, key, sizeof(key));
	scrape_title_close(title, close, sizeof(close));
	scrape_regions_from(title, &from);
	scrape_regions_wanted(title, &wanted);
	if (!(f = fopen(full, "r"))) return 0;
	while (!by_serial && getline(&line, &cap, f) >= 0) {
		/* id, names, serials, region, front */
		char *col[5], *p = line, *sv = NULL;
		int c = 0, spelled = -1, edition = 0, plain = 0, main = 2, at;
		line[strcspn(line, "\r\n")] = 0;
		while (c < 5 && p) {
			col[c++] = p;
			if ((p = strchr(p, '\t'))) *p++ = 0;
		}
		if (c < 5) continue;
		for (char *t = norm[0] ? strtok_r(col[2], "|", &sv) : NULL; t; t = strtok_r(NULL, "|", &sv))
			if (!strcasecmp(t, norm)) { by_serial = 1; snprintf(box, n, "%s", col[4]); }
		if (by_serial) break;
		for (char *t = key[0] ? strtok_r(col[1], "|", &sv) : NULL; t; t = strtok_r(NULL, "|", &sv), main = 0) {
			char k[512];
			int same = 0, special = scrape_special(t);
			if (main) edition = special;
			scrape_title_key(t, k, sizeof(k));
			if (strcmp(k, key)) continue;
			if (!special) { plain = 1; scrape_title_close(t, k, sizeof(k)); same = !strcmp(k, close); }
			if (main + same > spelled) spelled = main + same;
		}
		if (spelled < 0) continue;
		plain = plain && !edition;
		if ((at = region_place(col[3], &from)) >= 0) at += plain ? 0 : 200;
		else if (!col[3][0]) at = plain ? 100 : 400;
		else if ((at = region_place(col[3], &wanted)) >= 0) at += plain ? 300 : 500;
		else at = 600;	/* nobody asked for it: only when it is alone */
		at = at * 4 + 3 - spelled;
		if (at == best) twice = 1;
		if (at >= best) continue;
		best = at; twice = 0;
		snprintf(box, n, "%s", col[4]);
	}
	free(line); fclose(f);
	if (twice && !by_serial) box[0] = 0;
	return box[0] != 0;
}
