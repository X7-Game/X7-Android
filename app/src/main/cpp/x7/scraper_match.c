// SPDX-License-Identifier: GPL-3.0-or-later
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <stdio.h>
#include "scraper.h"
#include "scraper_match.h"

/* ------------------------------------------------------------- titles */

/* U+00C0 to U+017F without their accents; a space: no letter of ours */
static const char bare[] =
	"aaaaaa ceeeeiiii nooooo ouuuuy  aaaaaa ceeeeiiii nooooo ouuuuy y"
	"aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiiiiijjkk"
	" llllllllllnnnnnnnnnoooooo  rrrrrrssssssssttttttuuuuuuuuuuuuwwyyyzzzzzzs";
_Static_assert(sizeof(bare) == 192 + 1, "a letter for each of U+00C0 to U+017F");

/* the length of the article at <s>, 0: none */
static size_t article(const char *s)
{
	static const char *const a[] = {"the", "an", "a"};
	for (int i = 0; i < 3; i++) {
		size_t l = strlen(a[i]);
		if (!strncasecmp(s, a[i], l) && !isalnum((unsigned char)s[l])) return l;
	}
	return 0;
}

/* the title in small letters, without its tags, accents and articles */
static void words(const char *in, char *out, size_t n)
{
	char s[512], *cut;
	const char *p = s;
	size_t k = 0, l;
	snprintf(s, sizeof(s), "%s", in);
	if ((cut = strstr(s, " ("))) *cut = 0;
	if ((cut = strstr(s, " ["))) *cut = 0;
	for (l = strlen(s); l && s[l - 1] == ' '; ) s[--l] = 0;
	while (*p == ' ') p++;
	if ((l = article(p)) && p[l] == ' ') p += l + 1;
	while (*p && k + 6 < n) {
		unsigned char c = (unsigned char)*p, d = (unsigned char)p[1];
		/* ", The" at the end, or before " - " or ": " */
		if (c == ',' && d == ' ' && (l = article(p + 2)) &&
		    (!p[2 + l] || !strncmp(p + 2 + l, " - ", 3) || !strncmp(p + 2 + l, ": ", 2))) { p += 2 + l; continue; }
		if ((d & 0xc0) == 0x80) {
			if (c >= 0xc3 && c <= 0xc5) {
				char b = bare[(c - 0xc3) * 64 + (d & 63)];
				if (b != ' ') { out[k++] = b; p += 2; continue; }
			}
			/* an accent on its own (U+0300 to U+036F) */
			if (c == 0xcc || (c == 0xcd && d < 0xb0)) { p += 2; continue; }
		}
		/* "Track _ Field": libretro's way to write "&" */
		if (c == '&' || (c == '_' && d == ' ' && p > s && p[-1] == ' ')) { memcpy(out + k, " and ", 5); k += 5; }
		else if (c != '\'') out[k++] = (char)(c < 0x80 ? tolower(c) : c);
		p++;
	}
	out[k] = 0;
}

void scrape_title_key(const char *in, char *out, size_t n)
{
	size_t k = 0;
	words(in, out, n);
	for (const char *p = out; *p; p++) if ((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9')) out[k++] = *p;
	out[k] = 0;
}

void scrape_title_close(const char *in, char *out, size_t n)
{
	size_t k = 0;
	words(in, out, n);
	for (const char *p = out; *p; p++) {
		if (strchr(":,.!?", *p)) continue;
		if (!strncmp(p, " - ", 3)) p += 2;
		if (*p == ' ' && (!k || out[k - 1] == ' ')) continue;
		out[k++] = *p;
	}
	while (k && out[k - 1] == ' ') k--;
	out[k] = 0;
}

void scrape_thumb_name(const char *in, char *out, size_t n)
{
	size_t k = 0;
	for (; *in && k + 1 < n; in++) out[k++] = strchr("&*/:`<>?\\|", *in) ? '_' : *in;
	out[k] = 0;
}

static int name_put(char (*names)[512], int n, int max, const char *s)
{
	if (n >= max || !*s) return n;
	for (int i = 0; i < n; i++) if (!strcmp(names[i], s)) return n;
	snprintf(names[n], sizeof(names[0]), "%s", s);
	return n + 1;
}

int scrape_names_add(char (*names)[512], int n, int max, const char *name)
{
	const char *tags = strstr(name, " ("), *end = tags ? tags : name + strlen(name);
	n = name_put(names, n, max, name);
	for (const char *a = name, *b; a < end; a = b + 3) {
		char one[512];
		for (b = a; b < end && strncmp(b, " ~ ", 3) && strncmp(b, " / ", 3); ) b++;
		if (a == name && b == end) break;	/* one title */
		snprintf(one, sizeof(one), "%.*s%s", (int)(b - a), a, tags ? tags : "");
		n = name_put(names, n, max, one);
	}
	return n;
}

/* --------------------------------------------------------------- tags */

int scrape_tag_next(const char **p, char *tag, size_t n)
{
	for (const char *a = strchr(*p, '('); a; ) {
		const char *b = a + 1 + strcspn(a + 1, "()");
		if (*b != ')') { a = *b ? b : NULL; continue; }	/* "((": from the second */
		*p = b + 1;
		for (a++; a < b && *a == ' '; ) a++;
		while (b > a && b[-1] == ' ') b--;
		snprintf(tag, n, "%.*s", (int)(b - a), a);
		return 1;
	}
	return 0;
}

int scrape_tag_has(const char *name, const char *tag)
{
	char t[256];
	while (scrape_tag_next(&name, t, sizeof(t))) if (!strcasecmp(t, tag)) return 1;
	return 0;
}

/* ------------------------------------------------------------ regions */

static const char *const region_words[] = {
	"USA","Europe","Japan","World","Asia","Korea","China","Taiwan","Hong Kong","Brazil","Australia","Canada","France","Germany","Spain",
	"Italy","Netherlands","Sweden","UK","Russia","Scandinavia","Denmark","Finland","Norway","Portugal","Greece","Poland","Mexico","Latin America",NULL};

static void region_put(struct scrape_regions *w, const char *r)
{
	for (int i = 0; i < w->n; i++) if (!strcmp(w->r[i], r)) return;
	if (w->n < (int)(sizeof(w->r) / sizeof(w->r[0]))) w->r[w->n++] = r;
}

/* the regions of one tag ("USA, Europe") */
static void tag_regions(const char *tag, struct scrape_regions *w)
{
	for (const char *a = tag; *a; ) {
		size_t l;
		while (*a == ' ' || *a == ',') a++;
		for (l = strcspn(a, ","); l && a[l - 1] == ' '; ) l--;
		for (int i = 0; region_words[i]; i++)
			if (strlen(region_words[i]) == l && !strncmp(region_words[i], a, l)) region_put(w, region_words[i]);
		a += strcspn(a, ",");
	}
}

/* the regions a dump's name says */
static void name_regions(const char *name, struct scrape_regions *w)
{
	char tag[256];
	w->n = 0;
	while (scrape_tag_next(&name, tag, sizeof(tag))) tag_regions(tag, w);
}

const char *scrape_region_wider(const char *region)
{
	static const char *const wider[][2] = {{"Canada","USA"},{"Taiwan","Asia"},{"Hong Kong","Asia"},{"France","Europe"},{"Germany","Europe"},
		{"Spain","Europe"},{"Italy","Europe"},{"UK","Europe"},{"Netherlands","Europe"},{"Sweden","Europe"},{"Scandinavia","Europe"},
		{"Denmark","Europe"},{"Finland","Europe"},{"Norway","Europe"},{"Portugal","Europe"},{"Greece","Europe"},{"Poland","Europe"},
		{"Russia","Europe"},{"Australia","Europe"}};
	for (size_t i = 0; i < sizeof(wider) / sizeof(wider[0]); i++) if (!strcmp(region, wider[i][0])) return wider[i][1];
	return NULL;
}

/* the user's, in their order */
static void user_regions(struct scrape_regions *w)
{
	static const char *const codes[][2] = {{"us","USA"},{"wor","World"},{"eu","Europe"},{"jp","Japan"},{"fr","France"},{"de","Germany"},
		{"es","Spain"},{"it","Italy"},{"uk","UK"},{"au","Australia"},{"kr","Korea"},{"br","Brazil"},{"cn","China"},{"tw","Taiwan"},
		{"asi","Asia"},{"nl","Netherlands"},{"se","Sweden"},{"ru","Russia"},{"pt","Portugal"}};
	char prefs[128], *save = NULL;
	snprintf(prefs, sizeof(prefs), "%s", scraper.regions);
	for (char *tok = strtok_r(prefs, ", ", &save); tok; tok = strtok_r(NULL, ", ", &save)) {
		for (size_t i = 0; i < sizeof(codes) / sizeof(codes[0]); i++) if (!strcasecmp(tok, codes[i][0])) region_put(w, codes[i][1]);
		for (int i = 0; region_words[i]; i++) if (!strcasecmp(tok, region_words[i])) region_put(w, region_words[i]);
	}
}

/* the name's, those the user prefers first ("(Japan, USA)"), and their
 * wider ones */
static void with_wider(const char *name, struct scrape_regions *w)
{
	struct scrape_regions own, user = { .n = 0 };
	name_regions(name, &own);
	user_regions(&user);
	w->n = 0;
	for (int i = 0; i < user.n; i++)
		for (int k = 0; k < own.n; k++) if (!strcmp(user.r[i], own.r[k])) region_put(w, own.r[k]);
	for (int i = 0; i < own.n; i++) region_put(w, own.r[i]);
	for (int i = 0; i < own.n; i++) {
		const char *r = scrape_region_wider(own.r[i]);
		if (r) region_put(w, r);
	}
}

void scrape_regions_from(const char *name, struct scrape_regions *w)
{
	struct scrape_regions user = { .n = 0 };
	with_wider(name, w);
	user_regions(&user);
	if (user.n && (!w->n || !strcmp(w->r[0], "World"))) region_put(w, user.r[0]);
}

void scrape_regions_wanted(const char *name, struct scrape_regions *w)
{
	with_wider(name, w);
	user_regions(w);
	region_put(w, "World");
}

int scrape_tag_region(const char *tag, const struct scrape_regions *w)
{
	static const char *const v[][2] = {{"usa","USA"},{"us","USA"},{"na","USA"},{"america","USA"},{"american","USA"},
		{"japan","Japan"},{"jp","Japan"},{"japanese","Japan"},{"famicom","Japan"},{"europe","Europe"},{"eu","Europe"},{"european","Europe"},{"pal","Europe"},
		{"australia","Australia"},{"australian","Australia"},{"brazil","Brazil"},{"brazilian","Brazil"},{"korea","Korea"},{"korean","Korea"},
		{"north",""},{"version",""}};
	int said = 0, ours = 0;

	for (size_t l; *tag; tag += l) {
		size_t i;
		for (l = 0; isalnum((unsigned char)tag[l]); ) l++;
		if (!l) { l = 1; continue; }
		for (i = 0; i < sizeof(v) / sizeof(v[0]); i++) if (strlen(v[i][0]) == l && !strncasecmp(tag, v[i][0], l)) break;
		if (i == sizeof(v) / sizeof(v[0])) return 0;
		if (v[i][1][0]) said = 1;
		for (int k = 0; k < w->n; k++) if (!strcmp(w->r[k], v[i][1])) ours = 1;
	}
	return ours ? 1 : said ? -1 : 0;
}

int scrape_special(const char *name)
{
	const struct scrape_regions none = { .n = 0 };
	char tag[256];
	while ((name = strpbrk(name, "(["))) {
		size_t l = strcspn(++name, ")]");
		snprintf(tag, sizeof(tag), "%.*s", (int)l, name);
		if (!scrape_tag_region(tag, &none)) return 1;
		name += l;
	}
	return 0;
}

/* ------------------------------------------------- libretro's pictures */

/* a tag that says the dump is not the game as it was sold */
static int unwanted(const char *tag)
{
	static const char *const v[] = {"Beta","Proto","Prototype","Demo","Sample","Kiosk","Promo","Pirate","Hack","Unl","Aftermarket",
		"Alt","Bootleg","Debug","Program","Test","Possible Proto",NULL};
	for (int i = 0; v[i]; i++) {
		size_t l = strlen(v[i]);
		if (!strncasecmp(tag, v[i], l) && !isalnum((unsigned char)tag[l])) return 1;
	}
	return 0;
}

/* how well libretro's picture <candidate> fits the dump <source>. Not over
 * -100: never to be taken */
static int name_score(const char *candidate, const char *source)
{
	struct scrape_regions c, s, user = { .n = 0 };
	const char *p = candidate, *q = source;
	char tag[256];
	int sc = 0, extra = 0, same = 0, pref = -1;

	name_regions(candidate, &c);
	name_regions(source, &s);
	user_regions(&user);
	for (int i = 0; i < c.n; i++) {
		for (int k = 0; k < s.n; k++) if (!strcmp(c.r[i], s.r[k])) same = 1;
		for (int k = 0; k < user.n; k++) if (!strcmp(c.r[i], user.r[k]) && (pref < 0 || k < pref)) pref = k;
	}
	if (same) sc += 100;
	if (pref >= 0) sc += (user.n - pref) * 10;
	while (scrape_tag_next(&p, tag, sizeof(tag))) {
		struct scrape_regions in = { .n = 0 };
		int has = scrape_tag_has(source, tag);
		extra++;
		/* never a beta's, demo's or hack's picture for another dump */
		if (unwanted(tag) && !has) sc -= 1000;
		tag_regions(tag, &in);
		/* disc 1's is the game's own too */
		if (!strncasecmp(tag, "Disc ", 5) && isdigit((unsigned char)tag[5])) sc += has ? 50 : strcmp(tag + 5, "1") ? -30 : 0;
		else if (!in.n && has) sc += 5;
	}
	while (scrape_tag_next(&q, tag, sizeof(tag))) extra--;
	return sc - (extra > 0 ? extra : 0);
}

int scrape_list_find(const char *list, char (*names)[512], int n, char *out, size_t max)
{
	char thumb[SCRAPE_NAMES][512], key[SCRAPE_NAMES][512], line[1024], k[512];
	int best = 2 * n, score = 0;
	FILE *f = fopen(list, "r");

	if (!f) return 0;
	for (int i = 0; i < n; i++) {
		scrape_thumb_name(names[i], thumb[i], sizeof(thumb[0]));
		scrape_title_key(names[i], key[i], sizeof(key[0]));
	}
	/* the place of a line: under 0 to n-1 it is that name, under n and
	 * on it has the title of that name less n */
	while (best && fgets(line, sizeof(line), f)) {
		int at = 0, sc = 0;
		line[strcspn(line, "\r\n")] = 0;
		while (at < n && strcmp(line, thumb[at])) at++;
		if (at == n && best >= n) {
			scrape_title_key(line, k, sizeof(k));
			while (at < 2 * n && (!k[0] || strcmp(k, key[at - n]))) at++;
			if (at < 2 * n && (sc = name_score(line, names[at - n])) <= -100) continue;
		} else if (at == n) continue;
		if (at == 2 * n || at > best) continue;
		/* of one title: the better one, then the shorter name */
		if (at == best && (sc < score || (sc == score && strlen(line) >= strlen(out)))) continue;
		best = at; score = sc;
		snprintf(out, max, "%s", line);
	}
	fclose(f);
	return best < 2 * n;
}
