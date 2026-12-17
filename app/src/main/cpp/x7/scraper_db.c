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
#include "http_android.h"

struct src { const char *sys, *dir, *dat, *thumbs; };
#define NI(a,b,c) { a, "no-intro", b, c }
#define RD(a,b,c) { a, "redump", b, c }
static const struct src srcs[] = {
 NI("nes","Nintendo - Nintendo Entertainment System","Nintendo - Nintendo Entertainment System"),
 NI("fds","Nintendo - Family Computer Disk System","Nintendo - Family Computer Disk System"),
 NI("snes","Nintendo - Super Nintendo Entertainment System","Nintendo - Super Nintendo Entertainment System"),
 NI("gb","Nintendo - Game Boy","Nintendo - Game Boy"), NI("gbc","Nintendo - Game Boy Color","Nintendo - Game Boy Color"),
 NI("gba","Nintendo - Game Boy Advance","Nintendo - Game Boy Advance"), NI("n64","Nintendo - Nintendo 64","Nintendo - Nintendo 64"),
 NI("nds","Nintendo - Nintendo DS","Nintendo - Nintendo DS"), NI("virtualboy","Nintendo - Virtual Boy","Nintendo - Virtual Boy"),
 NI("pokemini","Nintendo - Pokemon Mini","Nintendo - Pokemon Mini"),
 NI("megadrive","Sega - Mega Drive - Genesis","Sega - Mega Drive - Genesis"), NI("mastersystem","Sega - Master System - Mark III","Sega - Master System - Mark III"),
 NI("gamegear","Sega - Game Gear","Sega - Game Gear"), NI("sg1000","Sega - SG-1000","Sega - SG-1000"), NI("sega32x","Sega - 32X","Sega - 32X"),
 NI("pico","Sega - PICO","Sega - PICO"), RD("segacd","Sega - Mega-CD - Sega CD","Sega - Mega-CD - Sega CD"),
 RD("psx","Sony - PlayStation","Sony - PlayStation"), RD("ps2","Sony - PlayStation 2","Sony - PlayStation 2"), RD("psp","Sony - PlayStation Portable","Sony - PlayStation Portable"),
 NI("pcengine","NEC - PC Engine - TurboGrafx 16","NEC - PC Engine - TurboGrafx 16"), RD("pcenginecd","NEC - PC Engine CD - TurboGrafx-CD","NEC - PC Engine CD - TurboGrafx-CD"),
 NI("atari2600","Atari - 2600","Atari - 2600"), NI("atari5200","Atari - 5200","Atari - 5200"), NI("atari7800","Atari - 7800","Atari - 7800"),
 NI("lynx","Atari - Lynx","Atari - Lynx"), NI("colecovision","Coleco - ColecoVision","Coleco - ColecoVision"), NI("intellivision","Mattel - Intellivision","Mattel - Intellivision"),
 NI("vectrex","GCE - Vectrex","GCE - Vectrex"), NI("o2em","Magnavox - Odyssey2","Magnavox - Odyssey2"),
 NI("ngp","SNK - Neo Geo Pocket","SNK - Neo Geo Pocket"), NI("ngpc","SNK - Neo Geo Pocket Color","SNK - Neo Geo Pocket Color"),
 NI("wswan","Bandai - WonderSwan","Bandai - WonderSwan"), NI("wswanc","Bandai - WonderSwan Color","Bandai - WonderSwan Color"),
 NI("msx1","Microsoft - MSX","Microsoft - MSX"), NI("msx2","Microsoft - MSX2","Microsoft - MSX2"), NI("zxspectrum","Sinclair - ZX Spectrum +3","Sinclair - ZX Spectrum"),
 {"neogeo","fbneo-split","FBNeo - Arcade Games","FBNeo - Arcade Games"}, {"arcade","fbneo-split","FBNeo - Arcade Games","FBNeo - Arcade Games"}, {"fbneo","fbneo-split","FBNeo - Arcade Games","FBNeo - Arcade Games"},
 {"amstradcpc","no-intro","Amstrad - CPC","Amstrad - CPC"},
};
static const struct src extra_srcs[] = {
 {"arcade","mame","MAME","MAME"}, {"neogeo","mame","MAME","MAME"},
};
const struct scrape_source *scrape_sources(const char *system, int *n)
{
	static struct scrape_source out[2];
	int k = 0;
	for (size_t i = 0; i < sizeof(srcs) / sizeof(srcs[0]); i++)
		if (!strcmp(system, srcs[i].sys)) { out[k++] = (struct scrape_source){srcs[i].sys, srcs[i].dir, srcs[i].dat, srcs[i].thumbs}; break; }
	for (size_t i = 0; i < sizeof(extra_srcs) / sizeof(extra_srcs[0]); i++)
		if (!strcmp(system, extra_srcs[i].sys)) out[k++] = (struct scrape_source){extra_srcs[i].sys, extra_srcs[i].dir, extra_srcs[i].dat, extra_srcs[i].thumbs};
	*n = k; return out;
}

struct ssmap { const char *sys; int id; };
static const struct ssmap ssids[] = {
 {"nes",3},{"fds",4},{"snes",5},{"gb",6},{"gbc",7},{"gba",8},{"n64",14},{"nds",15},{"virtualboy",23},{"pokemini",49},
 {"megadrive",1},{"mastersystem",2},{"gamegear",12},{"sg1000",13},{"sega32x",16},{"pico",19},{"segacd",20},{"psx",11},{"ps2",24},{"psp",31},
 {"pcengine",10},{"pcenginecd",52},{"atari2600",26},{"atari5200",27},{"atari7800",28},{"lynx",29},{"colecovision",48},{"intellivision",47},
 {"vectrex",46},{"o2em",51},{"ngp",54},{"ngpc",55},{"neogeo",42},{"arcade",68},{"fbneo",68},{"msx1",57},{"msx2",57},{"zxspectrum",58},{"amstradcpc",57},
 {"wswan",53},{"wswanc",53},
};
int scrape_ss_system(const char *system)
{
	for (size_t i = 0; i < sizeof(ssids) / sizeof(ssids[0]); i++) if (!strcmp(system, ssids[i].sys)) return ssids[i].id;
	return 0;
}

struct platform { const char *sys, *lb; int tgdb; };
static const struct platform platforms[] = {
 {"nes","Nintendo Entertainment System",7},{"fds","Nintendo Famicom Disk System",4936},{"snes","Super Nintendo Entertainment System",6},
 {"gb","Nintendo Game Boy",4},{"gbc","Nintendo Game Boy Color",41},{"gba","Nintendo Game Boy Advance",5},{"n64","Nintendo 64",3},{"nds","Nintendo DS",8},{"virtualboy","Nintendo Virtual Boy",4918},{"pokemini","Nintendo Pokemon Mini",4957},
 {"megadrive","Sega Genesis",18},{"mastersystem","Sega Master System",35},{"gamegear","Sega Game Gear",20},{"sg1000","Sega SG-1000",4949},{"sega32x","Sega 32X",33},{"pico","Sega Pico",4958},{"segacd","Sega CD",21},{"psx","Sony Playstation",10},{"ps2","Sony Playstation 2",11},{"psp","Sony PSP",13},
 {"pcengine","NEC TurboGrafx-16",34},{"pcenginecd","NEC TurboGrafx-CD",4955},{"atari2600","Atari 2600",22},{"atari5200","Atari 5200",26},{"atari7800","Atari 7800",27},{"lynx","Atari Lynx",4924},
 {"colecovision","ColecoVision",31},{"intellivision","Mattel Intellivision",32},{"vectrex","GCE Vectrex",4939},{"o2em","Magnavox Odyssey 2",4927},
 {"ngp","SNK Neo Geo Pocket",4922},{"ngpc","SNK Neo Geo Pocket Color",4923},{"neogeo","SNK Neo Geo AES",24},{"wswan","WonderSwan",4925},{"wswanc","WonderSwan Color",4926},
 {"msx1","Microsoft MSX",4929},{"msx2","Microsoft MSX2",4929},{"zxspectrum","Sinclair ZX Spectrum",4913},{"amstradcpc","Amstrad CPC",4914},{"arcade","Arcade",23},{"fbneo","Arcade",23},
};
#define NPLATFORMS (sizeof(platforms) / sizeof(platforms[0]))
int scrape_lb_platform(const char *system, char *dst, size_t n)
{
	for (size_t i = 0; i < NPLATFORMS; i++) if (!strcmp(system, platforms[i].sys)) { snprintf(dst, n, "%s", platforms[i].lb); return 0; }
	return -1;
}
int scrape_tgdb_platform(const char *system)
{
	for (size_t i = 0; i < NPLATFORMS; i++) if (!strcmp(system, platforms[i].sys)) return platforms[i].tgdb;
	return 0;
}
int scrape_tgdb_wanted(int id)
{
	for (size_t i = 0; i < NPLATFORMS; i++) if (platforms[i].tgdb == id) return 1;
	return 0;
}

static void safe_name(char *dst, size_t n, const char *s)
{
	size_t k = 0;
	for (; *s && k + 1 < n; s++) dst[k++] = (*s == '/' || *s == '\\' || *s == ':') ? '_' : *s;
	dst[k] = 0;
}
static int fresh(const char *path, int days)
{
	struct stat st;
	return !stat(path, &st) && st.st_size > 0 && time(NULL) - st.st_mtime < days * 86400;
}
static int download(const char *url, const char *path, struct scrape *s)
{
	char tmp[1200];
	snprintf(tmp, sizeof(tmp), "%s.dl", path);
	unlink(tmp);
	if (http_android_download(url, tmp, NULL, &s->cancel, 60000)) { unlink(tmp); return -1; }
	if (rename(tmp, path)) { unlink(tmp); return -1; }
	return 0;
}

/* ------------------------------------------- libretro DATs (CRC/serial/name) */

void scrape_title_key(const char *in, char *out, size_t n);
void scrape_thumb_name(const char *in, char *out, size_t n);
int scrape_box_choose(const char *candidate, const char *source, const char *prefs, int *score);

struct entry { char *key, *name; struct entry *next; };
#define HB 131072
static struct entry *tab[HB];
static char dat_system[32];
static int dat_loaded;
static unsigned hash(const char *s) { unsigned h = 2166136261u; while (*s) h = (h ^ (unsigned char)*s++) * 16777619u; return h; }
static void free_dat(void)
{
	for (int i = 0; i < HB; i++) {
		struct entry *e = tab[i];
		while (e) { struct entry *nx = e->next; free(e->key); free(e->name); free(e); e = nx; }
		tab[i] = NULL;
	}
}
static void addkey(const char *key, const char *name)
{
	unsigned h; struct entry *e;
	if (!key || !*key || !name || !*name) return;
	h = hash(key) & (HB - 1);
	for (e = tab[h]; e; e = e->next) if (!strcasecmp(e->key, key)) return;
	e = malloc(sizeof(*e)); if (!e) return;
	e->key = strdup(key); e->name = strdup(name);
	if (!e->key || !e->name) { free(e->key); free(e->name); free(e); return; }
	e->next = tab[h]; tab[h] = e;
}
static void serialkeys(const char *in, char *out, size_t n)
{
	char plain[128]; size_t k = 0, p = 0;
	for (size_t i = 0; in[i] && p + 1 < sizeof(plain); i++) if (isalnum((unsigned char)in[i])) plain[p++] = in[i];
	plain[p] = 0;
	for (size_t i = 0; plain[i] && k + 1 < n; i++) out[k++] = (char)toupper((unsigned char)plain[i]);
	out[k] = 0;
}
/* whitespace-delimited word <key> then its value (quoted or bare) */
static const char *attr(const char *line, const char *key, char *out, size_t n)
{
	size_t kl = strlen(key);
	const char *p = line;
	out[0] = 0;
	while ((p = strstr(p, key))) {
		int before = p == line || p[-1] == ' ' || p[-1] == '\t' || p[-1] == '(';
		int after = p[kl] == ' ' || p[kl] == '\t' || p[kl] == '"';
		if (before && after) {
			const char *q = p + kl;
			while (*q == ' ' || *q == '\t') q++;
			size_t z = 0;
			if (*q == '"') { q++; while (*q && *q != '"' && z + 1 < n) out[z++] = *q++; }
			else while (*q && !strchr(" )\t\r\n", *q) && z + 1 < n) out[z++] = *q++;
			out[z] = 0;
			return out;
		}
		p++;
	}
	return NULL;
}
static void parse_dat(const char *path)
{
	FILE *f = fopen(path, "r"); char *line = NULL; size_t cap = 0; ssize_t n;
	char *game = NULL; char v[512], ser[512];
	if (!f) return;
	while ((n = getline(&line, &cap, f)) >= 0) {
		char *p = line;
		while (*p == ' ' || *p == '\t') p++;
		if (!strncmp(p, "game (", 6) || !strncmp(p, "machine (", 9)) { free(game); game = NULL; }
		else if (!strncmp(p, "clrmamepro", 10)) { free(game); game = NULL; }
		if (game && !strncmp(p, "rom (", 5)) {
			const char *s = p + 5;
			if (attr(s, "crc", v, sizeof(v))) {
				unsigned crc;
				if (sscanf(v, "%x", &crc) == 1) { char k[16]; snprintf(k, sizeof(k), "C%08X", crc); addkey(k, game); }
			}
			if (attr(s, "serial", v, sizeof(v))) { char k[128]; serialkeys(v, k, sizeof(k)); addkey(k, game); }
			if (attr(s, "name", v, sizeof(v))) {
				char low[512]; size_t z = 0;
				for (; v[z] && z + 1 < sizeof(low); z++) low[z] = (char)tolower((unsigned char)v[z]);
				low[z] = 0;
				addkey(low, game);
				char *dot = strrchr(low, '.'); if (dot) { *dot = 0; addkey(low, game); }
			}
		} else if (game && !strncmp(p, "serial ", 7)) {
			if (attr(p, "serial", ser, sizeof(ser))) { char k[128]; serialkeys(ser, k, sizeof(k)); addkey(k, game); }
		} else if (!strncmp(p, "name ", 5) && attr(p, "name", v, sizeof(v))) {
			free(game); game = strdup(v);
		}
		if (game == NULL && (p[0] == '}')) continue;
	}
	free(game); free(line); fclose(f);
}
static void ensure_dat(const char *system)
{
	if (dat_loaded && !strcmp(dat_system, system)) return;
	free_dat();
	snprintf(dat_system, sizeof(dat_system), "%s", system);
	dat_loaded = 1;
	{
		int ns; const struct scrape_source *src = scrape_sources(system, &ns);
		for (int i = 0; i < ns; i++) {
			char safe[600], full[1200];
			safe_name(safe, sizeof(safe), src[i].dat);
			scraper_cache_path(full, sizeof(full), "dat/");
			strncat(full, safe, sizeof(full) - strlen(full) - 1);
			strncat(full, ".dat", sizeof(full) - strlen(full) - 1);
			parse_dat(full);
		}
	}
}
static const char *lookup(const char *key)
{
	struct entry *e; unsigned h;
	if (!key || !*key) return NULL;
	h = hash(key) & (HB - 1);
	for (e = tab[h]; e; e = e->next) if (!strcasecmp(e->key, key)) return e->name;
	return NULL;
}
int scrape_dat_find(const char *system, const char *crc, const char *serial, const char *file, char *name, size_t n)
{
	const char *found = NULL;
	char crc_key[32] = "", serial_key[128] = "", lower[512];
	ensure_dat(system);
	if (crc && crc[0]) snprintf(crc_key, sizeof(crc_key), "C%s", crc);
	if (serial && serial[0]) serialkeys(serial, serial_key, sizeof(serial_key));
	snprintf(lower, sizeof(lower), "%s", file);
	for (size_t i = 0; lower[i]; i++) lower[i] = (char)tolower((unsigned char)lower[i]);
	found = lookup(crc_key); if (!found && serial_key[0]) found = lookup(serial_key);
	if (!found) found = lookup(lower);
	if (!found) { char *dot = strrchr(lower, '.'); if (dot) { *dot = 0; found = lookup(lower); } }
	if (found) { snprintf(name, n, "%s", found); return 1; }
	return 0;
}
int scrape_prepare(const char *system, struct scrape *s)
{
	int ns; const struct scrape_source *src = scrape_sources(system, &ns);
	char dir[1200];
	scraper_cache_path(dir, sizeof(dir), "dat"); scraper_mkdirs(dir);
	for (int i = 0; i < ns; i++) {
		char safe[600], full[1200], url[2048];
		safe_name(safe, sizeof(safe), src[i].dat);
		scraper_cache_path(full, sizeof(full), "dat/");
		strncat(full, safe, sizeof(full) - strlen(full) - 1);
		strncat(full, ".dat", sizeof(full) - strlen(full) - 1);
		if (fresh(full, 30)) continue;
		if (s->cancel) break;
		char enc[1024];
		/* encode spaces and odd characters in the DAT name */
		{
			size_t k = 0;
			for (const char *p = src[i].dat; *p && k + 4 < sizeof(enc); p++) {
				unsigned char c = (unsigned char)*p;
				if (isalnum(c) || c == '-' || c == '_' || c == '.' ) enc[k++] = (char)c;
				else k += (size_t)snprintf(enc + k, sizeof(enc) - k, "%%%02X", c);
			}
			enc[k] = 0;
		}
		snprintf(url, sizeof(url), "https://raw.githubusercontent.com/libretro/libretro-database/master/metadat/%s/%s.dat", src[i].dir, enc);
		if (download(url, full, s)) unlink(full);
	}
	return 0;
}

/* ------------------------------------------------------ LaunchBox index */

static int lb_platform_idx(const char *name)
{
	for (size_t i = 0; i < NPLATFORMS; i++) if (!strcmp(name, platforms[i].lb)) return (int)i;
	return -1;
}
static int region_match(const char *region, const char *pref)
{
	static const char *const us[] = {"North America","United States","Canada",NULL};
	static const char *const eu[] = {"Europe","United Kingdom","Germany","France","Spain","Italy","Netherlands","Sweden","Scandinavia","Australia","Greece","Portugal","Finland","Norway","Denmark","Russia","Poland",NULL};
	static const char *const jp[] = {"Japan",NULL};
	static const char *const wor[] = {"World",NULL};
	const char *const *list = NULL;
	if (!strcasecmp(pref, "us") || !strcasecmp(pref, "usa") || !strcasecmp(pref, "en")) list = us;
	else if (!strcasecmp(pref, "eu") || !strcasecmp(pref, "europe")) list = eu;
	else if (!strcasecmp(pref, "jp") || !strcasecmp(pref, "japan")) list = jp;
	else if (!strcasecmp(pref, "wor") || !strcasecmp(pref, "world")) list = wor;
	if (list) for (int i = 0; list[i]; i++) if (!strcasecmp(region, list[i])) return 1;
	return !strcasecmp(region, pref);
}
static int box_score(const char *region)
{
	char prefs[128]; int np = 0;
	if (!region[0]) return 100;
	snprintf(prefs, sizeof(prefs), "%s", scraper.regions);
	for (char *tok = strtok(prefs, ","); tok && np < 8; tok = strtok(NULL, ",")) {
		while (*tok == ' ') tok++;
		if (region_match(region, tok)) return 1000 - np * 10;
		np++;
	}
	return 1;
}
/* Boxes are stored "region=file|region=file"; pick the preferred. */
static int choose_box(const char *boxes, char *out, size_t n)
{
	char buf[2048], *save = NULL, *tok;
	int best = -100000; out[0] = 0;
	snprintf(buf, sizeof(buf), "%s", boxes);
	for (tok = strtok_r(buf, "|", &save); tok; tok = strtok_r(NULL, "|", &save)) {
		char *eq = strchr(tok, '=');
		if (!eq) continue;
		*eq = 0;
		int sc = box_score(tok);
		if (sc > best) { best = sc; snprintf(out, n, "%s", eq + 1); }
	}
	return out[0] != 0;
}
void scrape_title_key(const char *in, char *out, size_t n);
int scrape_lb_find(const char *system, const char *title, char *box, size_t n)
{
	char plat[128], file[256], full[1200], line_key[512];
	char *line = NULL; size_t cap = 0, used;
	int matches = 0; char bestbox[1024] = ""; int bestscore = -100000;
	if (scrape_lb_platform(system, plat, sizeof(plat))) return 0;
	for (size_t i = 0; plat[i]; i++) if (!isalnum((unsigned char)plat[i])) plat[i] = '_';
	snprintf(file, sizeof(file), "%s.tsv", plat);
	scraper_cache_path(full, sizeof(full), "index/");
	strncat(full, file, sizeof(full) - strlen(full) - 1);
	FILE *f = fopen(full, "r"); if (!f) return 0;
	scrape_title_key(title, line_key, sizeof(line_key));
	while (getline(&line, &cap, f) >= 0) {
		used = strlen(line); if (used && line[used-1] == '\n') line[--used] = 0;
		char *p1 = strchr(line, '\t'); if (!p1) continue; *p1++ = 0;
		char *p2 = strchr(p1, '\t'); if (!p2) continue; *p2++ = 0;
		/* p1 names separated by '|', p2 boxes */
		char *names = strdup(p1), *save = NULL, *tok; int hit = 0;
		if (!names) continue;
		for (tok = strtok_r(names, "|", &save); tok; tok = strtok_r(NULL, "|", &save)) {
			char k[512]; scrape_title_key(tok, k, sizeof(k));
			if (!strcmp(k, line_key)) { hit = 1; break; }
		}
		free(names);
		if (!hit) continue;
		matches++;
		if (matches > 1) break; /* ambiguous: refuse */
		char b[1024];
		if (choose_box(p2, b, sizeof(b))) {
			snprintf(bestbox, sizeof(bestbox), "%s", b);
			bestscore = 0;
		}
	}
	free(line); fclose(f);
	if (matches == 1 && bestscore >= 0 && bestbox[0]) { snprintf(box, n, "%s", bestbox); return 1; }
	return 0;
}

/* LaunchBox Metadata.xml: compact in-memory games of the platforms we use */
struct lbg { char *id, *names, *boxes; int plat; int next; };
static struct lbg *lb_games;
static int lb_n, lb_cap;
#define LB_HB 131072
static int *lb_buckets;
static unsigned strhash(const char *s) { unsigned h = 2166136261u; while (*s) h = (h ^ (unsigned char)*s++) * 16777619u; return h; }
static int lb_add(const char *id, const char *name, int plat)
{
	if (lb_n == lb_cap) {
		int nc = lb_cap ? lb_cap * 2 : 4096;
		struct lbg *p = realloc(lb_games, (size_t)nc * sizeof(*lb_games));
		if (!p) return -1;
		lb_games = p; lb_cap = nc;
	}
	struct lbg *g = &lb_games[lb_n];
	g->id = strdup(id); g->names = strdup(name); g->boxes = strdup(""); g->plat = plat;
	if (!g->id || !g->names || !g->boxes) { free(g->id); free(g->names); free(g->boxes); return -1; }
	unsigned h = strhash(id) & (LB_HB - 1);
	g->next = lb_buckets[h];
	lb_buckets[h] = lb_n;
	return lb_n++;
}
static int lb_find(const char *id)
{
	unsigned h = strhash(id) & (LB_HB - 1);
	for (int i = lb_buckets[h]; i >= 0; i = lb_games[i].next) if (!strcmp(lb_games[i].id, id)) return i;
	return -1;
}
static void lb_append(char **dst, const char *s, char sep)
{
	if (!s || !*s) return;
	size_t a = strlen(*dst), b = strlen(s);
	char *p = malloc(a + b + 2);
	if (!p) return;
	memcpy(p, *dst, a); p[a] = sep;
	size_t k = a + 1;
	for (size_t i = 0; i < b && s[i]; i++) {
		char c = s[i];
		if (c == '\n' || c == '\r' || c == '\t' || c == '|') c = ' ';
		p[k++] = c;
	}
	p[k] = 0;
	free(*dst); *dst = p;
}
static void xml_unescape(char *s)
{
	char *r = s, *w = s;
	while (*r) {
		if (*r == '&') {
			char *semi = strchr(r, ';');
			if (semi && semi - r < 10) {
				int n = (int)(semi - r - 1);
				const char *e = r + 1;
				if (n == 3 && !strncmp(e, "amp", 3)) { *w++ = '&'; r = semi + 1; continue; }
				if (n == 2 && !strncmp(e, "lt", 2)) { *w++ = '<'; r = semi + 1; continue; }
				if (n == 2 && !strncmp(e, "gt", 2)) { *w++ = '>'; r = semi + 1; continue; }
				if (n == 4 && !strncmp(e, "quot", 4)) { *w++ = '"'; r = semi + 1; continue; }
				if (n == 4 && !strncmp(e, "apos", 4)) { *w++ = '\''; r = semi + 1; continue; }
				if (n > 1 && e[0] == '#') {
					unsigned cp = 0;
					if (e[1] == 'x' || e[1] == 'X') cp = (unsigned)strtoul(e + 2, NULL, 16);
					else cp = (unsigned)strtoul(e + 1, NULL, 10);
					if (cp >= 32 && cp < 127) { *w++ = (char)cp; r = semi + 1; continue; }
				}
			}
		}
		*w++ = *r++;
	}
	*w = 0;
}
int scrape_lb_build(struct scrape *s)
{
	char dir[1200], stamp[1200], tmp[1300], xml[1300];
	char *line = NULL; size_t cap = 0;
	int section = 0; /* 1 Game, 2 AlternateName, 3 Image */
	char id[64] = "", plat[256] = "", name[1024] = "", alt[1024] = "", file[512] = "", type[64] = "", reg[128] = "";
	scraper_cache_path(dir, sizeof(dir), "index"); scraper_mkdirs(dir);
	scraper_cache_path(stamp, sizeof(stamp), "index/.launchbox");
	if (fresh(stamp, 30)) return 0;
	scraper_cache_path(xml, sizeof(xml), "Metadata.xml");
	scraper_cache_path(tmp, sizeof(tmp), "Metadata.zip");
	snprintf(tmp, sizeof(tmp), "%s.dl", tmp);
	unlink(tmp);
	unlink(xml);
	if (http_android_zip_url_entry("https://gamesdb.launchbox-app.com/Metadata.zip", "Metadata.xml", xml, &s->cancel, 60000)) {
		unlink(tmp); unlink(xml); return -1;
	}
	FILE *f = fopen(xml, "r");
	if (!f) { unlink(xml); return -1; }
	lb_buckets = malloc(LB_HB * sizeof(int)); if (!lb_buckets) { fclose(f); unlink(xml); return -1; }
	for (int i = 0; i < LB_HB; i++) lb_buckets[i] = -1;
	lb_n = lb_cap = 0;
	while (getline(&line, &cap, f) >= 0 && !s->cancel) {
		char *p = line;
		while (*p == ' ' || *p == '\t') p++;
		char *e = p + strlen(p);
		while (e > p && (e[-1] == '\r' || e[-1] == '\n' || e[-1] == ' ' || e[-1] == '\t')) *--e = 0;
		if (!strcmp(p, "<Game>")) { section = 1; id[0] = plat[0] = name[0] = 0; continue; }
		if (!strcmp(p, "<GameAlternateName>")) { section = 2; id[0] = alt[0] = 0; continue; }
		if (!strcmp(p, "<GameImage>")) { section = 3; id[0] = file[0] = type[0] = reg[0] = 0; continue; }
		if (!strcmp(p, "</Game>")) {
			if (id[0] && name[0] && plat[0]) {
				int pi = lb_platform_idx(plat);
				if (pi >= 0) lb_add(id, name, pi);
			}
			section = 0; continue;
		}
		if (!strcmp(p, "</GameAlternateName>")) {
			if (id[0] && alt[0]) { int gi = lb_find(id); if (gi >= 0) lb_append(&lb_games[gi].names, alt, '|'); }
			section = 0; continue;
		}
		if (!strcmp(p, "</GameImage>")) {
			if (id[0] && file[0] && !strcmp(type, "Box - Front")) {
				int gi = lb_find(id);
				if (gi >= 0) {
					char ent[700]; snprintf(ent, sizeof(ent), "%s=%s", reg, file);
					lb_append(&lb_games[gi].boxes, ent, '|');
				}
			}
			section = 0; continue;
		}
		if (section && *p == '<') {
			char k[64] = "", v[2048] = "";
			if (sscanf(p, "<%63[^>]>%2047[^<]", k, v) == 2) {
				xml_unescape(v);
				if (!strcmp(k, "DatabaseID")) snprintf(id, sizeof(id), "%s", v);
				else if (!strcmp(k, "Platform")) snprintf(plat, sizeof(plat), "%s", v);
				else if (!strcmp(k, "Name")) snprintf(name, sizeof(name), "%s", v);
				else if (!strcmp(k, "AlternateName")) snprintf(alt, sizeof(alt), "%s", v);
				else if (!strcmp(k, "FileName")) snprintf(file, sizeof(file), "%s", v);
				else if (!strcmp(k, "Type")) snprintf(type, sizeof(type), "%s", v);
				else if (!strcmp(k, "Region")) snprintf(reg, sizeof(reg), "%s", v);
			}
		}
	}
	free(line); fclose(f);
	int ok = 0;
	if (!s->cancel && lb_games) {
		/* one file per platform, one game per line: id \t names \t boxes */
		for (size_t pi = 0; pi < NPLATFORMS; pi++) {
			int any = 0;
			for (int i = 0; i < lb_n; i++) if (lb_games[i].plat == (int)pi && lb_games[i].boxes[0]) { any = 1; break; }
			if (!any) continue;
			char fn[512]; snprintf(fn, sizeof(fn), "%s", platforms[pi].lb);
			for (size_t j = 0; fn[j]; j++) if (!isalnum((unsigned char)fn[j])) fn[j] = '_';
			strncat(fn, ".tsv", sizeof(fn) - strlen(fn) - 1);
			char path[1200]; scraper_cache_path(path, sizeof(path), "index/");
			strncat(path, fn, sizeof(path) - strlen(path) - 1);
			FILE *w = fopen(path, "w");
			if (!w) continue;
			for (int i = 0; i < lb_n; i++) if (lb_games[i].plat == (int)pi && lb_games[i].boxes[0])
				fprintf(w, "%s\t%s\t%s\n", lb_games[i].id, lb_games[i].names, lb_games[i].boxes);
			fclose(w);
		}
		ok = 1;
	}
	for (int i = 0; i < lb_n; i++) { free(lb_games[i].id); free(lb_games[i].names); free(lb_games[i].boxes); }
	free(lb_games); lb_games = NULL; lb_n = lb_cap = 0;
	free(lb_buckets); lb_buckets = NULL;
	unlink(xml);
	if (ok) { FILE *st = fopen(stamp, "w"); if (st) fclose(st); }
	return ok ? 0 : -1;
}
