// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef X7_SCRAPER_JSON_H
#define X7_SCRAPER_JSON_H
#include <stddef.h>
/* Small recursive JSON parser for API replies. Pointers live in text. */
struct jval {
	int type; /* 0 null, 1 string, 2 number, 3 object, 4 array, 5 bool */
	char *s;
	struct jval *items, *next;
	char *key;
};
struct jval *json_parse(const char *text, size_t n);
void json_free(struct jval *v);
struct jval *json_get(struct jval *o, const char *key);
size_t json_len(struct jval *a);
struct jval *json_at(struct jval *a, size_t i);
#endif
