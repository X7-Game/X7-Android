// SPDX-License-Identifier: GPL-3.0-or-later
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "scraper_stream.h"

static int fill(struct jstream *j)
{
	if (j->pos < j->lim) return 1;
	j->lim = fread(j->buf, 1, sizeof(j->buf), j->f);
	j->pos = 0; j->read += (long long)j->lim;
	return j->lim != 0;
}
void js_open(struct jstream *j, FILE *f)
{
	memset(j, 0, sizeof(*j)); j->f = f; j->cap = 256; j->s = malloc(j->cap);
}
void js_close(struct jstream *j) { free(j->s); j->s = NULL; }
static int put(struct jstream *j, unsigned char c)
{
	size_t n = strlen(j->s);
	if (n + 2 > j->cap) {
		char *s = realloc(j->s, j->cap * 2); if (!s) return -1;
		j->s = s; j->cap *= 2;
	}
	j->s[n] = (char)c; j->s[n + 1] = 0; return 0;
}
static int readstr(struct jstream *j)
{
	j->s[0] = 0;
	while (fill(j)) {
		unsigned char c = j->buf[j->pos++];
		if (c == '"') return 0;
		if (c == '\\') {
			if (!fill(j)) break;
			c = j->buf[j->pos++];
			if (c == 'u') {
				unsigned v = 0;
				for (int k = 0; k < 4; k++) {
					unsigned char h; int d;
					if (!fill(j)) return -1;
					h = j->buf[j->pos++]; d = isdigit(h) ? h - '0' : tolower(h) - 'a' + 10;
					if (d < 0 || d > 15) return -1;
					v = v * 16 + (unsigned)d;
				}
				if (v < 0x80) { if (put(j, (unsigned char)v)) return -1; }
				else if (v < 0x800) { if (put(j, 0xc0 | (v >> 6)) || put(j, 0x80 | (v & 63))) return -1; }
				else { if (put(j, 0xe0 | (v >> 12)) || put(j, 0x80 | ((v >> 6) & 63)) || put(j, 0x80 | (v & 63))) return -1; }
				continue;
			}
			if (c == 'n') c = '\n'; else if (c == 'r') c = '\r'; else if (c == 't') c = '\t';
		}
		if (put(j, c)) return -1;
	}
	return -1;
}
int js_next(struct jstream *j)
{
	for (;;) {
		unsigned char c;
		if (!fill(j)) return j->depth ? JT_BAD : JT_END;
		c = j->buf[j->pos];
		if (strchr(" \r\n\t,:", c)) { j->pos++; continue; }
		j->pos++;
		if (c == '{') { if (j->depth >= 128) return JT_BAD; j->stack[j->depth++] = 1; return JT_OBJ; }
		if (c == '[') { if (j->depth >= 128) return JT_BAD; j->stack[j->depth++] = 2; return JT_ARR; }
		if (c == '}') { if (!j->depth) return JT_BAD; j->depth--; return JT_END_OBJ; }
		if (c == ']') { if (!j->depth) return JT_BAD; j->depth--; return JT_END_ARR; }
		if (c == '"') {
			if (readstr(j)) return JT_BAD;
			/* A string followed by ':' is an object member name. This
			 * works after primitive values as well as after containers,
			 * and across a buffer refill. */
			for (;;) {
				if (!fill(j)) return JT_BAD;
				c = j->buf[j->pos];
				if (strchr(" \r\n\t", c)) { j->pos++; continue; }
				break;
			}
			if (c == ':') { j->pos++; return JT_NAME; }
			return JT_STR;
		}
		j->pos--; j->s[0] = 0;
		while (fill(j) && !strchr(" \r\n\t,]}", j->buf[j->pos])) {
			if (put(j, j->buf[j->pos++])) return JT_BAD;
		}
		if (j->depth && j->stack[j->depth - 1] == 3) j->stack[j->depth - 1] = 1;
		if (!strcmp(j->s, "null")) return JT_NULL;
		if (!strcmp(j->s, "true") || !strcmp(j->s, "false")) return JT_BOOL;
		return *j->s ? JT_NUM : JT_BAD;
	}
}
int js_skip(struct jstream *j, int t)
{
	if (t != JT_OBJ && t != JT_ARR) return 0;
	int depth = 1;
	while (depth) {
		t = js_next(j);
		if (t == JT_BAD || t == JT_END) return -1;
		if (t == JT_OBJ || t == JT_ARR) depth++;
		else if (t == JT_END_OBJ || t == JT_END_ARR) depth--;
	}
	return 0;
}
