// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef X7_SCRAPER_H
#define X7_SCRAPER_H
#include <stdint.h>
#include <stddef.h>
/* The scraper's state: settings the page edits and the worker reads, and
 * the live progress the page draws (single worker thread, lock-free
 * fields: ints and NUL-terminated strings). */
struct scrape {
	volatile int running, cancel;
	int priority[5];	/* SS, libretro, TheGamesDB, GameTDB, LaunchBox */
	int only_missing;
	int all_systems;
	unsigned char systems[160];
	char user[128], password[128], soft[128], regions[128];
	volatile int total, done, found, missing, skipped, errors;
	char current[256], message[512], status[256];
};
extern struct scrape scraper;
struct page_def;
extern const struct page_def pd_scraper, pd_scraper_systems, pd_scraper_edit;
void scraper_start(void);
void scraper_cancel(void);
void scraper_tick(void);
void scraper_log(const char *fmt, ...);
/* settings and the optional ScreenScraper account, in the app's private
 * files (scraper.conf, mode 0600) */
void scraper_settings_load(void);
void scraper_settings_save(void);
/* a path under the app cache's scraper folder, and mkdir -p */
void scraper_cache_path(char *dst, size_t n, const char *rel);
void scraper_mkdirs(const char *path);
#endif
