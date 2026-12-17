// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef X7_SCRAPER_STREAM_H
#define X7_SCRAPER_STREAM_H
#include <stdio.h>
#include <stddef.h>
enum { JT_OBJ, JT_END_OBJ, JT_ARR, JT_END_ARR, JT_NAME, JT_STR, JT_NUM, JT_BOOL, JT_NULL, JT_END, JT_BAD };
struct jstream { FILE *f; size_t pos, lim; unsigned char buf[65536]; char *s; size_t cap; int stack[128], depth; long long read; };
void js_open(struct jstream *j, FILE *f);
void js_close(struct jstream *j);
int js_next(struct jstream *j);
int js_skip(struct jstream *j, int first);
#endif
