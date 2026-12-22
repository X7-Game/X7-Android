// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef X7_SCRAPER_MATCH_H
#define X7_SCRAPER_MATCH_H
#include <stddef.h>
/*
 * Telling a game by its name, X7 Scraper's way (the desktop scraper's
 * boxart_match.rs): the same title, never a guess, and among pictures or
 * games of one title the ones the rest of the dump's name means.
 */

/* what two names of one title have in common: no (tags), case, accents,
 * signs, spaces or leading or trailing article. "Legend of Zelda, The - A
 * Link to the Past (USA)" = "The Legend of Zelda: A Link to the Past" */
void scrape_title_key(const char *in, char *out, size_t n);
/* the same, but signs and other scripts count: "Chrono Trigger+" is not
 * "Chrono Trigger" */
void scrape_title_close(const char *in, char *out, size_t n);
/* the name libretro files a picture under: & * / : ` < > ? \ | are _ */
void scrape_thumb_name(const char *in, char *out, size_t n);

/* the most names a game is looked up by */
#define SCRAPE_NAMES 6
/* <name> into the list of names to look a game up by, then each of its
 * titles if it has several: "Slot Machine ~ Slots (USA)", "Blue's Journey /
 * Raguy (ALM-001 ~ ALH-001)". The list's new length, <max> at most */
int scrape_names_add(char (*names)[512], int n, int max, const char *name);

/* the next (tag) of a name from *p on, 0 when there is none left */
int scrape_tag_next(const char **p, char *tag, size_t n);
/* does the name have that tag? */
int scrape_tag_has(const char *name, const char *tag);

/* regions as No-Intro says them ("USA"), the best first, each once */
struct scrape_regions { const char *r[24]; int n; };
/* where a dump is from: the ones its name says (the user's order), then
 * their wider ones; when it says none or World, the user's first too */
void scrape_regions_from(const char *name, struct scrape_regions *w);
/* what to look for: the same, then the user's, World */
void scrape_regions_wanted(const char *name, struct scrape_regions *w);
/* the wider region ("Europe" for "France"), NULL: none */
const char *scrape_region_wider(const char *region);

/* The regions a tag of a LaunchBox or TheGamesDB name says, the ways their
 * users write them: "(Japan)", "(US Version)", "(NA/Europe)", "(Famicom
 * Version)"; "(Telegames USA)" is a publisher. 1: one of <w>, -1: others,
 * 0: none */
int scrape_tag_region(const char *tag, const struct scrape_regions *w);
/* is it an edition of its own: "Zero Wing (Collector's Edition)", "Sonic
 * Heroes [Player's Choice]", but not "R.C. Grand Prix (USA)"? */
int scrape_special(const char *name);

/* The picture of a game in a list of libretro's (a file, a name a line): the
 * one of the first of its <n> names that is there, else of one of the same
 * title, the one the rest of that name means; a beta's, demo's or hack's only
 * for such a dump. 0: none */
int scrape_list_find(const char *list, char (*names)[512], int n, char *out, size_t max);
#endif
