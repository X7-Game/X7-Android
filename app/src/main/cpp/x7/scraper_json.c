// SPDX-License-Identifier: GPL-3.0-or-later
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "scraper_json.h"

struct parser { const char *p, *end; int depth; };
static void ws(struct parser *j) { while (j->p < j->end && strchr(" \r\n\t", *j->p)) j->p++; }
static int hex(char c) { if (c >= '0' && c <= '9') return c - '0'; c = tolower((unsigned char)c); return c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; }
static char *string(struct parser *j)
{
	char *s, *o;
	size_t cap = 64, used = 0;
	if (j->p >= j->end || *j->p++ != '"') return NULL;
	s = malloc(cap); o = s;
	if (!s) return NULL;
#define PUT(ch) do { \
		if (used + 8 >= cap) { \
			char *ns = realloc(s, cap * 2); \
			if (!ns) { free(s); return NULL; } \
			o = ns + used; s = ns; cap *= 2; \
		} \
		*o++ = (char)(ch); used++; \
	} while (0)
	while (j->p < j->end && *j->p != '"') {
		unsigned char c = (unsigned char)*j->p++;
		if (c == '\\') {
			if (j->p >= j->end) break;
			c = (unsigned char)*j->p++;
			if (c == 'u') {
				unsigned v = 0; int k;
				for (k = 0; k < 4 && j->p < j->end; k++) { int h = hex(*j->p++); if (h < 0) { v = 0xfffd; break; } v = v * 16 + (unsigned)h; }
				if (v >= 0xd800 && v <= 0xdbff && j->p + 6 <= j->end && j->p[0] == '\\' && j->p[1] == 'u') {
					unsigned lo = 0; int ok = 1;
					for (k = 0; k < 4; k++) { int h = hex(j->p[2 + k]); if (h < 0) { ok = 0; break; } lo = lo * 16 + (unsigned)h; }
					if (ok && lo >= 0xdc00 && lo <= 0xdfff) { v = 0x10000 + ((v - 0xd800) << 10) + lo - 0xdc00; j->p += 6; }
				}
				if (v < 0x80) PUT(v);
				else if (v < 0x800) { PUT(0xc0 | (v >> 6)); PUT(0x80 | (v & 63)); }
				else if (v < 0x10000) { PUT(0xe0 | (v >> 12)); PUT(0x80 | ((v >> 6) & 63)); PUT(0x80 | (v & 63)); }
				else { PUT(0xf0 | (v >> 18)); PUT(0x80 | ((v >> 12) & 63)); PUT(0x80 | ((v >> 6) & 63)); PUT(0x80 | (v & 63)); }
				continue;
			}
			switch (c) { case 'n': c = '\n'; break; case 'r': c = '\r'; break; case 't': c = '\t'; break; case 'b': c = '\b'; break; case 'f': c = '\f'; break; default: break; }
		}
		PUT(c);
	}
#undef PUT
	if (j->p >= j->end) { free(s); return NULL; }
	j->p++; *o = 0; return s;
}
static struct jval *value(struct parser *j);
static struct jval *one(int type)
{
	struct jval *v = calloc(1, sizeof(*v));
	if (v) v->type = type;
	return v;
}
static struct jval *object(struct parser *j)
{
	struct jval *o = one(3), **tail = NULL;
	if (!o) return NULL;
	j->p++; ws(j);
	if (j->p < j->end && *j->p == '}') { j->p++; return o; }
	while (j->p < j->end) {
		char *key = string(j); struct jval *v;
		ws(j); if (!key || j->p >= j->end || *j->p++ != ':') { free(key); goto bad; }
		v = value(j); if (!v) { free(key); goto bad; }
		v->key = key;
		if (tail) *tail = v; else o->items = v;
		tail = &v->next; ws(j);
		if (j->p >= j->end) goto bad;
		if (*j->p == '}') { j->p++; return o; }
		if (*j->p++ != ',') goto bad;
		ws(j);
	}
bad: json_free(o); return NULL;
}
static struct jval *array(struct parser *j)
{
	struct jval *a = one(4), **tail = NULL;
	if (!a) return NULL;
	j->p++; ws(j);
	if (j->p < j->end && *j->p == ']') { j->p++; return a; }
	while (j->p < j->end) {
		struct jval *v = value(j);
		if (!v) goto bad;
		if (tail) *tail = v; else a->items = v;
		tail = &v->next; ws(j);
		if (j->p >= j->end) goto bad;
		if (*j->p == ']') { j->p++; return a; }
		if (*j->p++ != ',') goto bad;
		ws(j);
	}
bad: json_free(a); return NULL;
}
static struct jval *value(struct parser *j)
{
	struct jval *v;
	ws(j); if (j->p >= j->end || j->depth > 64) return NULL;
	j->depth++;
	if (*j->p == '{') v = object(j);
	else if (*j->p == '[') v = array(j);
	else if (*j->p == '"') { v = one(1); if (v) v->s = string(j); }
	else {
		const char *s = j->p;
		while (j->p < j->end && !strchr(" \r\n\t,]}", *j->p)) j->p++;
		if (j->p == s) v = NULL;
		else if (j->p - s == 4 && !memcmp(s, "null", 4)) v = one(0);
		else if (j->p - s == 4 && !memcmp(s, "true", 4)) v = one(5);
		else if (j->p - s == 5 && !memcmp(s, "false", 5)) v = one(5);
		else { v = one(2); if (v) { size_t n = (size_t)(j->p - s); v->s = malloc(n + 1); if (v->s) { memcpy(v->s, s, n); v->s[n] = 0; } } }
	}
	j->depth--; return v;
}
struct jval *json_parse(const char *text, size_t n)
{
	struct parser j = { text, text + n, 0 };
	struct jval *v;
	if (!text || !n) return NULL;
	v = value(&j); ws(&j);
	if (j.p != j.end) { json_free(v); return NULL; }
	return v;
}
void json_free(struct jval *v)
{
	while (v) { struct jval *next = v->next; json_free(v->items); free(v->key); free(v->s); free(v); v = next; }
}
struct jval *json_get(struct jval *o, const char *key)
{
	struct jval *v;
	if (!o || o->type != 3) return NULL;
	for (v = o->items; v; v = v->next) if (v->key && !strcmp(v->key, key)) return v;
	return NULL;
}
size_t json_len(struct jval *a)
{
	size_t n = 0; struct jval *v;
	if (!a || a->type != 4) return 0;
	for (v = a->items; v; v = v->next) n++;
	return n;
}
struct jval *json_at(struct jval *a, size_t i)
{
	struct jval *v;
	if (!a || a->type != 4) return NULL;
	for (v = a->items; v && i; v = v->next) i--;
	return v;
}
