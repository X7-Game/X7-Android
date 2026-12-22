// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef X7_SCRAPER_DB_H
#define X7_SCRAPER_DB_H
#include <stddef.h>
#include <stdio.h>
struct scrape;
struct scrape_source { const char *id, *dir, *dat, *thumbs; };
/* every <system> here is a model id */
const struct scrape_source *scrape_sources(const char *system, int *n);
/* ScreenScraper's i-th id of the system (0, 1); 0: none */
int scrape_ss_system(const char *system, int i);
int scrape_lb_platform(const char *system, char *dst, size_t n);
int scrape_tgdb_platform(const char *system);
int scrape_tgdb_wanted(int id);
/* the kind of a system's picture area, by model id */
enum { KIND_LABEL, KIND_COMPUTER, KIND_SCREEN, KIND_BOARD, KIND_OWN };
int scrape_kind(const char *model);
/* the title of a laserdisc game by Daphne's name for it, NULL: none of its */
const char *scrape_daphne(const char *name);
/* "&amp;", "&#039;" ... of LaunchBox's and TheGamesDB's names, in place */
void scrape_unescape(char *s);
int scrape_dat_find(const char *system, const char *crc, const char *serial,
                    const char *file, char *name, size_t n);
/* a LaunchBox game's pictures: "region=file|..." (boxes, photos of the
 * medium) and "file|..." (title screens, gameplay); NULL: none */
struct scrape_lb_game { char *boxes, *titles, *photos, *plays; };
/* the file index/<name>, whole or not at all */
FILE *scrape_index_open(const char *name);
int scrape_index_close(FILE *f, const char *name);
/* LaunchBox's list, made anew once a month. -1: there is none, not even an
 * old one; as scrape_tgdb_index(). -2: nor the room to unpack it (MB) */
#define SCRAPE_LB_ROOM	650
int scrape_lb_build(struct scrape *s);
/* what <g> has none of yet is filled in from the game of that title, if it
 * can be told which: call it with each of the names a game may go by */
void scrape_lb_find(const char *system, const char *title, struct scrape_lb_game *g);
void scrape_lb_free(struct scrape_lb_game *g);
int scrape_lb_best(const char *list, const char *file, const char *model,
                   char (*out)[512], int max);
int scrape_tgdb_find(const char *system, const char *serial, const char *title,
                     char *box, size_t n);
int scrape_prepare(const char *system, struct scrape *s);
#endif
