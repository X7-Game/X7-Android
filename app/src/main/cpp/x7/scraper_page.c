// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Settings > Scraper: fetches a picture for every game and writes it to
 * the cartridge label the frontend draws (roms/<system>/media/x7/
 * <key>.x7l). The worker is scraper.c; these pages edit its settings,
 * pick the systems, and show the progress with a cancel. They are the
 * Settings pages' own lists (wlist), so they look and move as the rest
 * of Settings, on any screen; the account fields are the frontend's
 * keyboard page, as the device name's.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app.h"
#include "gfx.h"
#include "i18n.h"
#include "input.h"
#include "kbd.h"
#include "mirror.h"
#include "nav.h"
#include "scraper.h"
#include "scraper_credentials.h"
#include "ui.h"
#include "wlist.h"

enum {
	R_SYSTEMS = 1, R_MISSING, R_SRC,	/* R_SRC .. R_SRC + 4 */
	R_USER = R_SRC + 5, R_PASS, R_START, R_CANCEL,
	R_PROGRESS, R_COUNTS, R_CURRENT, R_MESSAGE,
	R_ALL = 100, R_SYS = 101		/* the systems page */
};

static const char *const srcnames[5] = {
	"ScreenScraper", "libretro", "TheGamesDB", "GameTDB", "LaunchBox"
};

static int loaded;

static void ensure_loaded(void)
{
	if (loaded)
		return;
	loaded = 1;
	scraper_settings_load();
}

static int nsys(void)
{
	int n = games_nshown();

	return n < 160 ? n : 160;
}

static int active_systems(void)
{
	int i, n = 0;

	for (i = 0; i < nsys(); i++)
		n += scraper_chosen(games_get(i)->folder);
	return n;
}

static int have_dev_key(void)
{
	return SS_DEV_ID[0] && SS_DEV_PASSWORD[0];
}

/* source row r now shows source s: the row that had s takes r's old one,
 * so each source stays in the order once */
static void set_source(int r, int s)
{
	int i, old = scraper.priority[r];

	if (s < 0 || s > 4 || s == old)
		return;
	for (i = 0; i < 5; i++)
		if (i != r && scraper.priority[i] == s)
			scraper.priority[i] = old;
	scraper.priority[r] = s;
	scraper_settings_save();
}

/* ------------------------------------------------------- the main page */

/* what the user should know of the run */
static void say_status(struct wlist *l, struct scrape_snapshot *snap)
{
	char *line, *save = NULL;

	for (line = strtok_r(snap->status, "\n", &save); line;
	     line = strtok_r(NULL, "\n", &save))
		wl_para(l, line);
}

static void main_build(struct page *p)
{
	struct wlist *l = &p->wl;
	struct scrape_snapshot snap;
	char v[96];
	int i;

	ensure_loaded();
	scraper_snapshot(&snap);
	wl_begin(l, l->view_top);
	if (snap.running) {
		wl_section(l, T("Scraping game media"));
		snprintf(v, sizeof(v), "%d / %d", snap.done, snap.total);
		wl_info(l, R_PROGRESS, T("Games"), v);
		snprintf(v, sizeof(v), "%d", snap.found);
		wl_info(l, R_COUNTS, T("Found"), v);
		if (snap.current[0])
			wl_info(l, R_CURRENT, T("Now"), snap.current);
		if (snap.message[0])
			wl_para(l, snap.message);
		say_status(l, &snap);
		wl_row(l, R_CANCEL, T("Cancel"), NULL, NULL, 0);
		wl_end(l);
		return;
	}
	if (snap.total || snap.message[0]) {
		wl_section(l, T("Last run"));
		snprintf(v, sizeof(v), T("%d found, %d missing, %d skipped"),
			 snap.found, snap.missing, snap.skipped);
		wl_para(l, snap.total ? v : snap.message);
		say_status(l, &snap);
	}
	wl_section(l, T("Games"));
	if (scraper.all_systems)
		snprintf(v, sizeof(v), "%s", T("All systems"));
	else
		snprintf(v, sizeof(v), T("%d chosen"), active_systems());
	wl_row(l, R_SYSTEMS, T("Systems"), NULL, v, WF_CHEVRON);
	wl_toggle(l, R_MISSING, T("Missing pictures only"),
		  T("Keep the pictures games already have"),
		  scraper.only_missing);
	wl_section(l, T("Sources, in order"));
	for (i = 0; i < 5; i++) {
		static char titles[5][32];
		int s = scraper.priority[i];

		snprintf(titles[i], sizeof(titles[i]), T("Source %d"), i + 1);
		wl_choice(l, R_SRC + i, titles[i], srcnames, 5,
			  s >= 0 && s <= 4 ? s : 0);
	}
	wl_section(l, T("ScreenScraper account"));
	if (!have_dev_key())
		wl_para(l, T("ScreenScraper is off in this build: the other "
			     "sources still work."));
	wl_row(l, R_USER, T("User"), T("Optional: more pictures a day"),
	       scraper.user[0] ? scraper.user : T("Not set"), WF_CHEVRON);
	wl_row(l, R_PASS, T("Password"), NULL,
	       scraper.password[0] ? "\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2"
				     "\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2" :
				     T("Not set"), WF_CHEVRON);
	wl_spacer(l, 8, 0);
	wl_row(l, R_START, T("Start scraping"),
	       scraper.all_systems || active_systems() ? NULL :
		       T("Choose the systems first"),
	       NULL, scraper.all_systems || active_systems() ? 0 :
		       WF_DISABLED);
	wl_end(l);
}

static void edit_open(int which);

static void main_act(struct page *p, int ev, int id)
{
	const struct wrow *r = wl_focused(&p->wl);

	if (ev == WL_CHANGED && r) {
		if (id == R_MISSING) {
			scraper.only_missing = r->on;
			scraper_settings_save();
		} else if (id >= R_SRC && id < R_SRC + 5) {
			set_source(id - R_SRC, r->pos);
		}
		return;
	}
	if (ev != WL_ACTIVATE)
		return;
	switch (id) {
	case R_SYSTEMS:
		nav_push(&pd_scraper_systems, NULL);
		break;
	case R_USER:
	case R_PASS:
		edit_open(id);
		break;
	case R_START:
		if (!scraper.running)
			scraper_start();
		break;
	case R_CANCEL:
		scraper_cancel();
		break;
	}
}

/* what the page last showed: a beat rebuilds it only when this moved */
static int last_running = -1, last_done = -1, last_found = -1;
static char last_msg[64], last_cur[64];

static int main_poll(struct page *p)
{
	struct scrape_snapshot snap;
	int ch = 0;

	(void)p;
	ensure_loaded();
	scraper_tick();
	scraper_snapshot(&snap);
	if (last_running == 1 && !snap.running) {
		int i;

		/* the new pictures: the labels are read again, those in the
		 * place of an old one too */
		games_label_free();
		for (i = 0; i < games_nshown(); i++)
			games_label_forget(i);
	}
	if (snap.running != last_running || snap.done != last_done ||
	    snap.found != last_found ||
	    strncmp(snap.message, last_msg, sizeof(last_msg) - 1) ||
	    strncmp(snap.current, last_cur, sizeof(last_cur) - 1)) {
		last_running = snap.running;
		last_done = snap.done;
		last_found = snap.found;
		snprintf(last_msg, sizeof(last_msg), "%s", snap.message);
		snprintf(last_cur, sizeof(last_cur), "%s", snap.current);
		ch = 1;
	}
	return ch;
}

static int main_key(struct page *p, int k)
{
	(void)p;
	/* B while it runs cancels it (the page stays: the counts); again, it
	 * goes back, as a server that hangs can hold the end up */
	if (scraper.running && !scraper.cancel && k == K_B) {
		scraper_cancel();
		return 1;
	}
	return 0;
}

const struct page_def pd_scraper = {
	.name = N_("Scraper"),
	.build = main_build,
	.act = main_act,
	.key = main_key,
	.tick_ms = 250,
	.poll = main_poll,
};

/* ---------------------------------------------------- the systems page */

static void sys_build(struct page *p)
{
	struct wlist *l = &p->wl;
	int i;

	wl_begin(l, l->view_top);
	wl_toggle(l, R_ALL, T("All systems"), NULL, scraper.all_systems);
	if (!scraper.all_systems)
		for (i = 0; i < nsys(); i++)
			wl_toggle(l, R_SYS + i, games_get(i)->name, NULL,
				  scraper_chosen(games_get(i)->folder));
	wl_end(l);
}

static void sys_act(struct page *p, int ev, int id)
{
	const struct wrow *r = wl_focused(&p->wl);

	if (ev != WL_CHANGED || !r)
		return;
	if (id == R_ALL)
		scraper.all_systems = r->on;
	else if (id >= R_SYS && id < R_SYS + nsys())
		scraper_choose(games_get(id - R_SYS)->folder, r->on);
	scraper_settings_save();
}

const struct page_def pd_scraper_systems = {
	.name = N_("Systems"),
	.build = sys_build,
	.act = sys_act,
};

/* -------------------------------------------- the account's two fields */

static int editing;		/* R_USER or R_PASS */
static char edit_buf[128];

static void edit_open(int which)
{
	editing = which;
	snprintf(edit_buf, sizeof(edit_buf), "%s",
		 which == R_USER ? scraper.user : scraper.password);
	kbd_open(0, edit_buf);
	nav_push(&pd_scraper_edit, NULL);
}

static void edit_save(void)
{
	if (editing == R_USER)
		snprintf(scraper.user, sizeof(scraper.user), "%s", edit_buf);
	else
		snprintf(scraper.password, sizeof(scraper.password), "%s",
			 edit_buf);
	scraper_settings_save();
	nav_pop();
}

static int edit_key(struct page *p, int k)
{
	(void)p;
	/* SELECT cancels; B on an empty field closes, as the device name */
	if (k == K_SELECT || (k == K_B && !edit_buf[0])) {
		nav_pop();
		return 1;
	}
	if (kbd_key(k, edit_buf, sizeof(edit_buf), sizeof(edit_buf) - 1))
		edit_save();
	return 1;
}

/* the field as the device name's page has it, then the keyboard; the
 * password shows as dots */
static void edit_draw(struct page *p)
{
	char shown[sizeof(edit_buf) * 3];
	int tw;

	(void)p;
	rtl_text_start(40, 70, 15, C_INK2, editing == R_USER ?
		       T("ScreenScraper user") : T("ScreenScraper password"));
	gfx_round_rect(40, 96, 560, 40, 10, C_BORDER);
	gfx_round_rect(42, 98, 556, 36, 8, C_PANEL);
	if (editing == R_PASS) {
		size_t i, n = strlen(edit_buf);

		shown[0] = 0;
		for (i = 0; i < n && i < sizeof(edit_buf); i++)
			strcat(shown, "\xE2\x80\xA2");
	} else {
		snprintf(shown, sizeof(shown), "%s", edit_buf);
	}
	if (shown[0]) {
		tw = gfx_text_width(20, shown);
		gfx_set_clip(42, 98, 598, 134);
		gfx_text(52, 106, 20, C_INK, shown);
		gfx_fill(52 + tw + 2, 104, 2, 24, C_ACCENT);
		gfx_set_clip(0, 0, 640, 480);
	} else {
		rtl_text_start(52, 106, 20, C_INK2, editing == R_USER ?
			       T("Type the user name") :
			       T("Type the password"));
	}
	kbd_draw();
}

static int edit_hints(struct page *p, const char *const **letters,
		      const char *const **labels)
{
	static const char *const l[] = { "SELECT", "X", "Y", "B", "START",
					 "A" };
	static const char *n[] = { N_("CANCEL"), N_("SHIFT"), N_("SPACE"),
				   N_("DELETE"), N_("SAVE"), N_("TYPE") };

	(void)p;
	n[3] = edit_buf[0] ? N_("DELETE") : N_("CLOSE");
	*letters = l;
	*labels = n;
	return 6;
}

const struct page_def pd_scraper_edit = {
	.name = N_("ScreenScraper account"),
	.key = edit_key,
	.draw = edit_draw,
	.hints = edit_hints,
	.flags = PF_KEYBOARD,
};
