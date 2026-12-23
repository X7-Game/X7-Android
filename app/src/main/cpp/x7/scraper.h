// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef X7_SCRAPER_H
#define X7_SCRAPER_H
#include <stdint.h>
#include <stddef.h>
/* The scraper's state: settings the page edits and the worker reads, and
 * the live progress the page draws. The progress fields (the counters and
 * the current/message/status strings) are written by the worker and read
 * by the page: the worker writes them under a lock and the page copies
 * them out with scraper_snapshot() instead of reading them directly. */
struct scrape {
	volatile int running, cancel;
	int priority[5];	/* SS, libretro, TheGamesDB, GameTDB, LaunchBox */
	int only_missing;
	int all_systems;
	char systems[4096];	/* the chosen ones' folders: "gb,nes," */
	char user[128], password[128], soft[128], regions[128];
	volatile int total, done, found, missing, skipped, errors;
	/* status: of the last run, what the user should know, a line each (up
	 * to six; a Thai letter is three bytes) */
	char current[256], message[512], status[1536];
};
extern struct scrape scraper;
/* a copy of the live progress, taken under the lock: the page reads this */
struct scrape_snapshot {
	char current[256], message[512], status[1536];
	int running, total, done, found, missing, skipped, errors;
};
void scraper_snapshot(struct scrape_snapshot *out);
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
/* the systems chosen when it is not all of them: by folder, as a system's
 * place in the list changes with what is on the card */
int scraper_chosen(const char *folder);
void scraper_choose(const char *folder, int on);
/* a path under the app cache's scraper folder, and mkdir -p */
void scraper_cache_path(char *dst, size_t n, const char *rel);
void scraper_mkdirs(const char *path);
/* Worker thread: <url> into the file <path>, whole or not at all. 0, else less:
 * the HTTP status (-404) or -1. A busy server is asked again, and left alone
 * for a while when it goes on failing */
int scraper_download(const char *url, const char *path, int timeout_ms);
#endif
