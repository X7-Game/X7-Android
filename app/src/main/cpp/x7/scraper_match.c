// SPDX-License-Identifier: GPL-3.0-or-later
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <stdio.h>
#include "scraper.h"

static int region(const char *tag, char *out, size_t n)
{
	static const char *names[] = {"USA","Europe","Japan","World","Asia","Korea","China","Taiwan","Hong Kong","Brazil","Australia","Canada","France","Germany","Spain","Italy","Netherlands","Sweden","UK","Russia","Scandinavia","Denmark","Finland","Norway","Portugal","Greece","Poland","Mexico","Latin America",NULL};
	for (int i = 0; names[i]; i++) if (!strcasecmp(tag, names[i])) { snprintf(out, n, "%s", names[i]); return 1; }
	return 0;
}
void scrape_title_key(const char *in, char *out, size_t n)
{
	char s[512]; size_t k = 0;
	snprintf(s, sizeof(s), "%s", in);
	char *cut = strstr(s, " ("); if (!cut) cut = strstr(s, " ["); if (cut) *cut = 0;
	for (size_t i = 0; s[i] && k + 2 < n; i++) {
		unsigned char c = (unsigned char)s[i];
		if (c >= 0xc3 && c <= 0xc3 && (s[i+1] & 0xc0) == 0x80) {
			/* Latin-1 supplement: enough for Pokémon / Zelda style accents. */
			c = (unsigned char)s[++i] & 0x3f; c |= 0x40;
		}
		if (isalnum(c)) out[k++] = (char)tolower(c);
		else if (c == '&') { if (k + 5 < n) { memcpy(out + k, " and ", 5); k += 5; } }
		else if (c == '\'' || c == 0xe2 || c == 0x80 || c == 0x99) { }
		else out[k++] = ' ';
	}
	out[k] = 0;
	char *a = out;
	if (!strncmp(a, "the ", 4)) a += 4; else if (!strncmp(a, "a ", 2)) a += 2; else if (!strncmp(a, "an ", 3)) a += 3;
	if (a != out) memmove(out, a, strlen(a) + 1);
	size_t len = strlen(out); while (len && out[len-1] == ' ') out[--len] = 0;
	if (len > 4 && !strcmp(out + len - 5, " the")) out[len - 4] = 0;
	else if (len > 2 && !strcmp(out + len - 2, " a")) out[len - 1] = 0;
	else if (len > 3 && !strcmp(out + len - 3, " an")) out[len - 2] = 0;
	/* Compare without whitespace too: Pokemon - Fire Red / Pokemon FireRed. */
	k = 0; for (size_t i = 0; out[i]; i++) if (out[i] != ' ') out[k++] = out[i]; out[k] = 0;
}
void scrape_thumb_name(const char *in, char *out, size_t n)
{
	size_t k = 0;
	for (; *in && k + 1 < n; in++) out[k++] = strchr("&*/:`<>?\\|", *in) ? '_' : *in;
	out[k] = 0;
}
int scrape_box_choose(const char *candidate, const char *source, const char *prefs, int *score)
{
	char cs[512], ss[512], *ctx = NULL, *p, *tag[32]; int nc = 0, ns = 0, own = 0, sc = 0;
	snprintf(cs, sizeof(cs), "%s", candidate); snprintf(ss, sizeof(ss), "%s", source);
	for (p = strtok_r(cs, "()", &ctx); p; p = strtok_r(NULL, "()", &ctx)) if (nc < 32) tag[nc++] = p;
	for (p = strtok_r(ss, "()", &ctx); p; p = strtok_r(NULL, "()", &ctx)) if (ns < 32) { char r[32]; (void)ns; ns++; if (region(p, r, sizeof(r))) own++; }
	for (int i = 0; i < nc; i++) {
		char r[32];
		if (!strncasecmp(tag[i], "beta", 4) || !strncasecmp(tag[i], "proto", 5) || !strncasecmp(tag[i], "demo", 4) || !strncasecmp(tag[i], "hack", 4)) sc -= 1000;
		if (region(tag[i], r, sizeof(r)) && own) sc += 100;
	}
	*score = sc;
	return sc > -100;
}
