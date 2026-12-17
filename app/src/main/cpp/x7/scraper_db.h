// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef X7_SCRAPER_DB_H
#define X7_SCRAPER_DB_H
#include <stddef.h>
struct scrape;
struct scrape_source { const char *id, *dir, *dat, *thumbs; };
const struct scrape_source *scrape_sources(const char *system, int *n);
int scrape_ss_system(const char *system);
int scrape_lb_platform(const char *system, char *dst, size_t n);
int scrape_tgdb_platform(const char *system);
int scrape_tgdb_wanted(int id);
int scrape_dat_find(const char *system, const char *crc, const char *serial,
                    const char *file, char *name, size_t n);
int scrape_lb_find(const char *system, const char *title, char *box, size_t n);
int scrape_tgdb_find(const char *system, const char *serial, const char *title,
                     char *box, size_t n);
int scrape_prepare(const char *system, struct scrape *s);
#endif
