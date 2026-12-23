// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * appsdroid - the Apps tab on Android, see appsdroid.h.
 *
 * The page keeps no list of its own: the apps are apps_android's, sorted
 * by name; vis[] are the indexes the chip and child mode's rules let
 * through. Icons are 56 px RGB565 with a 0..32 alpha plane; a small least
 * recently used set (SLOTS) holds the visible ones, and what is missing is
 * loaded by the tick, a few a frame (the disk cache first, Android's
 * drawing second), so the tab never stalls on a first start.
 *
 * One app among them is X7 Game's own, the File Manager (FILES).
 *
 * Right to left: the chips and the grid's columns are mirrored (the first
 * tile at the top right), the icons are not flipped.
 */
/* rtl: mirrored */
#ifdef X7_ANDROID
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "app.h"
#include "appsdroid.h"
#include "apps_android.h"
#include "blend.h"
#include "dialog.h"
#include "ease.h"
#include "emu_android.h"
#include "gfx.h"
#include "i18n.h"
#include "icons.h"
#include "input.h"
#include "launch.h"
#include "lift.h"
#include "main.h"
#include "mirror.h"
#include "motion.h"
#include "plat.h"
#include "security.h"
#include "touch.h"
#include "ui.h"

#define TITLE_Y		60
#define DIVIDER_Y	96
#define CHIP_Y		104
#define CHIP_H		26
#define CHIP_GAP	8
#define CHIP_PAD	12
#define GRID_Y0		138
/* the grid ends over the hints: lower by the rows a taller screen adds
 * (the page is drawn anchored to the top, gfx_anchor) */
#define GRID_Y1		(446 + GFX_EXTRA)
#define ROW_H		102
#define COL_W		150
#define ICON		AAPP_ICON
#define SLOTS		36
#define NEED_MAX	SLOTS
#define VIS_MAX		600
#define DISK_PER_TICK	8	/* icons read from the cache a frame */
#define DRAW_PER_TICK	2	/* icons Android draws a frame */

/* "All" first, then the categories in apps_android.h's order */
static const char *const cat_names[AC_COUNT] = {
	N_("Emulators"), N_("Games"), N_("Audio"), N_("Video"), N_("Images"),
	N_("Social"), N_("News"), N_("Maps"), N_("Productivity"),
	N_("Accessibility"), N_("System"), N_("Other"),
};

static int dirty = 1;		/* look at the apps again */
static int vis_dirty = 1;	/* make vis[] again */
static unsigned seen_gen;	/* plat_window_gen at the last look */
static int sel_cat = -1;	/* -1 All, else an AC_* */
static int chips[AC_COUNT + 1], nchips;
static int vis[VIS_MAX], nvis, nshown;	/* nshown: apps child mode allows */
static int focus, chips_focus;	/* a position in vis[]; the chip row has it */
static float scr, target;
static int last_cols;
static int panel_on, psel;
static long long panel_t0;

/* ------------------------------------------------------------- icons */

struct slot {
	int app;		/* apps_android index */
	int state;		/* 0 free, 1 loaded, 2 no icon */
	unsigned used;		/* the draw that last wanted it */
	uint16_t *rgb;
	uint8_t *a32;
};

static struct slot slots[SLOTS];
static int need[NEED_MAX], nneed;
static unsigned draw_no;

static void icons_reset(void)
{
	int i;

	for (i = 0; i < SLOTS; i++) {
		free(slots[i].rgb);
		free(slots[i].a32);
		memset(&slots[i], 0, sizeof(slots[i]));
	}
	nneed = 0;
}

static struct slot *slot_find(int app)
{
	int i;

	for (i = 0; i < SLOTS; i++)
		if (slots[i].state && slots[i].app == app) {
			slots[i].used = draw_no;
			return &slots[i];
		}
	return NULL;
}

/* a free slot, else the one not wanted for the longest */
static struct slot *slot_take(void)
{
	struct slot *best = &slots[0];
	int i;

	for (i = 0; i < SLOTS; i++) {
		if (!slots[i].state)
			return &slots[i];
		if (slots[i].used < best->used)
			best = &slots[i];
	}
	return best;
}

static void need_add(int app)
{
	int i;

	for (i = 0; i < nneed; i++)
		if (need[i] == app)
			return;
	if (nneed < NEED_MAX)
		need[nneed++] = app;
}

/* load what the last draw wanted: 1 while something is still to do or
 * came in (the page is drawn again) */
static int icons_load(void)
{
	int i, disk = 0, drawn = 0, left = 0, got = 0;

	for (i = 0; i < nneed; i++) {
		struct slot *s;
		int r;

		if (slot_find(need[i]))
			continue;
		if (disk >= DISK_PER_TICK) {
			left = 1;
			continue;
		}
		s = slot_take();
		if (!s->rgb)
			s->rgb = malloc(ICON * ICON * sizeof(uint16_t));
		if (!s->a32)
			s->a32 = malloc(ICON * ICON);
		if (!s->rgb || !s->a32)
			return 0;
		disk++;
		r = apps_android_icon(need[i], s->rgb, s->a32, 0);
		if (r == 1) {
			if (drawn >= DRAW_PER_TICK) {
				/* the slot was taken but cannot finish this tick:
				 * give it back so it keeps no app attached to a
				 * half-loaded icon; need[] stays, redraw later */
				s->state = 0;
				left = 1;
				continue;
			}
			drawn++;
			r = apps_android_icon(need[i], s->rgb, s->a32, 1);
		}
		s->app = need[i];
		s->used = draw_no;
		s->state = r == 0 ? 1 : 2;
		got = 1;
	}
	/* what is loaded now is not asked for again */
	if (!left)
		nneed = 0;
	return left || got;
}

/* the icon over what is drawn (the alpha is 0..32) */
static void blit(int x, int y, const struct slot *s)
{
	int cx0, cy0, cx1, cy1, r, c;

	gfx_get_clip(&cx0, &cy0, &cx1, &cy1);
	for (r = 0; r < ICON; r++) {
		uint16_t *row;
		int yy = y + r;

		if (yy < cy0 || yy >= cy1)
			continue;
		row = gfx_hi[yy];
		for (c = 0; c < ICON; c++) {
			int xx = x + c, a = s->a32[r * ICON + c];
			uint16_t px = s->rgb[r * ICON + c];

			if (xx < cx0 || xx >= cx1 || !a)
				continue;
			row[xx] = a >= 32 ? px : mix565(row[xx], px, (uint32_t)a);
		}
	}
}

/* ------------------------------------------------------------- the list */

/* the File Manager's index in vis[]: apps_android's list has none like it */
#define FILES	(-2)

static const struct aapp *app_get(int i)
{
	/* (the id is the console's: security.c keeps it out of child mode) */
	static struct aapp files = { .pkg = (char *)"files", .cls = (char *)"",
				     .cat = AC_SYSTEM, .system = 1, .key = 1 };

	if (i != FILES)
		return apps_android_get(i);
	snprintf(files.label, sizeof(files.label), "%s", T("File Manager"));
	return &files;
}

static const struct aapp *focused(void)
{
	return focus >= 0 && focus < nvis ? app_get(vis[focus]) : NULL;
}

/* Child mode's rules name an app by its id: here that id is the package
 * name (Settings > Apps toggles "Show in child mode" with it), so the
 * tab shows the device's apps the parent allowed and hides the rest */
static int allowed(const struct aapp *a)
{
	return a && sec_app_visible(a->pkg);
}

static int cols(void)
{
	int c = (GFX_X1 - GFX_X0 - 20) / COL_W;

	return c < 4 ? 4 : c > 8 ? 8 : c;
}

/* the chips, and the grid's apps: the category's, the ones child mode's
 * rules let through; the focus stays on the same app when it can */
static void rebuild(void)
{
	const struct aapp *f = focused(), *own = app_get(FILES);
	uint64_t keep = f ? f->key : 0;
	int cat_n[AC_COUNT] = { 0 };
	int i, n = apps_android_count(), ok = 0, put;

	nvis = nshown = 0;
	if (allowed(own)) {
		cat_n[own->cat]++;
		nshown++;
	}
	for (i = 0; i < n; i++) {
		const struct aapp *a = apps_android_get(i);

		if (!allowed(a))
			continue;
		cat_n[a->cat]++;
		nshown++;
	}
	nchips = 0;
	chips[nchips++] = -1;
	for (i = 0; i < AC_COUNT; i++)
		if (cat_n[i])
			chips[nchips++] = i;
	if (sel_cat >= 0 && !cat_n[sel_cat])
		sel_cat = -1;
	put = allowed(own) && (sel_cat < 0 || own->cat == sel_cat);
	for (i = 0; i < n && nvis < VIS_MAX - 1; i++) {
		const struct aapp *a = apps_android_get(i);

		if ((sel_cat >= 0 && a->cat != sel_cat) || !allowed(a))
			continue;
		/* by its name among the others */
		if (put && strcasecmp(own->label, a->label) < 0) {
			vis[nvis++] = FILES;
			put = 0;
		}
		vis[nvis++] = i;
	}
	if (put)
		vis[nvis++] = FILES;
	focus = 0;
	for (i = 0; keep && i < nvis; i++)
		if (app_get(vis[i])->key == keep) {
			focus = i;
			ok = 1;
			break;
		}
	if (!ok) {
		scr = target = 0;
	}
	if (!nvis)
		chips_focus = 1;
	vis_dirty = 0;
}

/* look at the apps when asked, and after the window came back (an app
 * may have been installed or removed meanwhile): one cheap query when
 * nothing changed */
static void sync(void)
{
	if (!dirty && seen_gen == plat_window_gen)
		return;
	dirty = 0;
	seen_gen = plat_window_gen;
	if (apps_android_scan()) {
		icons_reset();
		vis_dirty = 1;
	}
	if (vis_dirty)
		rebuild();
}

void droid_apps_refresh(void)
{
	dirty = 1;
	vis_dirty = 1;	/* child mode may have gone on or off */
}

void droid_apps_vis_changed(void)
{
	vis_dirty = 1;
	dirty = 1;
}

int droid_apps_any_visible(void)
{
	sync();
	return nshown > 0;
}

/* ------------------------------------------------------------- drawing */

#define MARK_W	19
static void drawer_mark(int x, int y)
{
	int i;

	for (i = 0; i < 4; i++)
		gfx_round_rect(x + (i % 2) * 11, y + (i / 2) * 11, 8, 8, 3,
			       C_ACCENT);
}

static int chip_of(int cat)
{
	int i;

	for (i = 0; i < nchips; i++)
		if (chips[i] == cat)
			return i;
	return 0;
}

static const char *chip_name(int i)
{
	return chips[i] < 0 ? T("All") : T(cat_names[chips[i]]);
}

/* the chips' keys: L2 / R2 move the category one step (the sides swap
 * right to left) */
static void chip_touch(int ci, int cur, int x, int w)
{
	int d = ci - cur;

	if (d)
		touch_add(x, CHIP_Y - 4, w, CHIP_H + 8,
			  (d > 0) != rtl_on() ? K_R2 : K_L2, d > 0 ? d : -d);
}

static void draw_chips(void)
{
	int w[AC_COUNT + 1], i, total = 0, x0, cur = chip_of(sel_cat), cx;

	for (i = 0; i < nchips; i++) {
		w[i] = gfx_text_width(15, chip_name(i)) + 2 * CHIP_PAD;
		total += w[i] + (i ? CHIP_GAP : 0);
	}
	/* wider than the page: the chosen chip stays in view */
	x0 = 20;
	if (total > 600) {
		int at = 0;

		for (i = 0; i < cur; i++)
			at += w[i] + CHIP_GAP;
		cx = at + w[cur] / 2;
		x0 = 320 - cx;
		if (x0 > 20)
			x0 = 20;
		if (x0 < 620 - total)
			x0 = 620 - total;
	}
	gfx_set_clip(12, CHIP_Y - 4, 628, CHIP_Y + CHIP_H + 4);
	for (i = 0; i < nchips; i++) {
		int x = rtl_x(x0, w[i]);
		const char *nm = chip_name(i);
		int on = i == cur;

		if (on && chips_focus)
			gfx_round_rect(x - 3, CHIP_Y - 3, w[i] + 6, CHIP_H + 6,
				       CHIP_H / 2 + 3, C_ACCENT);
		gfx_round_rect(x, CHIP_Y, w[i], CHIP_H, CHIP_H / 2,
			       on ? C_FILL : C_SURFACE);
		gfx_text_center(x + w[i] / 2, CHIP_Y + 4, 15,
				on ? C_ONACC : C_INK, nm);
		chip_touch(i, cur, x, w[i]);
		x0 += w[i] + CHIP_GAP;
	}
	gfx_set_clip(0, 0, 640, 480);
}

static void first_letter(char *dst, const char *name)
{
	unsigned char c = (unsigned char)name[0];
	size_t k = c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 :
		   c >= 0xC0 ? 2 : 1, j;

	for (j = 1; j < k; j++)
		if (((unsigned char)name[j] & 0xC0) != 0x80) {
			k = 1;
			break;
		}
	memcpy(dst, name, k);
	dst[k] = 0;
}

/* what a tap on tile position pos presses: the focus is moved there, then
 * A. From the chips: Down first. A row down is reached along the row we
 * are in, a row up along the row we go to, so a short last row is never
 * walked through. */
static void tile_touch(int pos, int x, int y, int w, int h)
{
	int kc[2 * TOUCH_SEQ], n = 0, nc = cols();
	int r0 = focus / nc, c0 = focus % nc, r1 = pos / nc, c1 = pos % nc;
	int next = rtl_on() ? K_LEFT : K_RIGHT, prev = rtl_on() ? K_RIGHT : K_LEFT;
	int y0 = y > GRID_Y0 ? y : GRID_Y0, y1 = y + h < GRID_Y1 ? y + h : GRID_Y1;
	int pass;

	if (y1 <= y0)
		return;
	if (chips_focus) {	/* back onto the grid, where the focus was */
		kc[2 * n] = K_DOWN;
		kc[2 * n++ + 1] = 1;
	}
	/* vertical first when going up, else horizontal first */
	for (pass = 0; pass < 2; pass++) {
		int vert = (r1 < r0) == !pass;

		if (vert && r1 != r0) {
			kc[2 * n] = r1 > r0 ? K_DOWN : K_UP;
			kc[2 * n++ + 1] = r1 > r0 ? r1 - r0 : r0 - r1;
		} else if (!vert && c1 != c0) {
			kc[2 * n] = c1 > c0 ? next : prev;
			kc[2 * n++ + 1] = c1 > c0 ? c1 - c0 : c0 - c1;
		}
	}
	if (n >= TOUCH_SEQ)
		return;
	kc[2 * n] = K_A;
	kc[2 * n++ + 1] = 1;
	touch_add_keys(x, y0, w, y1 - y0, kc, n);
}

/* the name under a tile: one line, or for a long one two smaller ones */
#define NAME_W	130
static void tile_name(int cx, int y, uint16_t c, const char *s)
{
	char a[96], b[96];
	const char *rest = "";
	size_t n = 0;

	/* rtl: placed - cx is the tile's middle, already mirrored */
	if (gfx_text_width(15, s) > NAME_W)
		n = gfx_text_line(12, NAME_W, s, &rest);
	if (!n || n >= sizeof(a)) {
		gfx_text_fit(a, sizeof(a), 15, NAME_W, s);
		gfx_text_center(cx, y, 15, c, a);
		return;
	}
	snprintf(a, sizeof(a), "%.*s", (int)n, s);
	gfx_text_center(cx, *rest ? y - 4 : y + 2, 12, c, a);
	if (*rest) {
		gfx_text_fit(b, sizeof(b), 12, NAME_W, rest);
		gfx_text_center(cx, y + 11, 12, c, b);
	}
}

static void draw_tile(int pos, int cx, int top, int focus_here, float lift)
{
	int app = vis[pos];
	const struct aapp *a = app_get(app);
	struct slot *s;

	tile_touch(pos, cx - 68, top + 2, 136, 98);
	if (focus_here) {
		/* the focused tile stands up from the page */
		lift_shadow(cx - 68, top + 2, 136, 98, 16, lift);
		top -= lift_dy(lift);
		gfx_round_rect(cx - 68, top + 2, 136, 98, 16, C_SEL);
	}
	s = slot_find(app);
	if (app == FILES) {
		gfx_round_rect(cx - 26, top + 10, 52, 52, 12, C_SURFACE);
		icon_draw_fit(ICON_APP_FILES, cx - 17, top + 19, 34, 34,
			      C_ACCENT);
	} else if (s && s->state == 1) {
		blit(cx - ICON / 2, top + 8, s);
	} else {
		char l[5];

		/* not loaded yet (or none): the first letter on a square */
		gfx_round_rect(cx - 26, top + 10, 52, 52, 12, C_SURFACE);
		first_letter(l, a->label);
		gfx_text_center(cx, top + 22, 24, C_ACCENT, l);
		if (!s)
			need_add(app);
	}
	tile_name(cx, top + 70, focus_here ? C_ACCENT : C_INK, a->label);
}

static void draw_panel(void);

int droid_apps_draw(void)
{
	static const char *const l[] = { "X", "A" };
	static const char *const n[] = { N_("OPTIONS"), N_("OPEN") };
	int i, nc, off = (int)(scr + 0.5f), x0, pa;
	char num[16];

	sync();
	if (!nshown)
		return 0;
	draw_no++;
	nneed = 0;
	nc = cols();
	last_cols = nc;
	/* under the header on any screen: the title, the chips and the grid
	 * from the top, the grid down to the hints */
	pa = gfx_anchor(GFX_TOP);
	drawer_mark(rtl_x(GFX_X0 + 22, MARK_W), TITLE_Y + 8);
	rtl_text_start(GFX_X0 + 52, TITLE_Y + 4, 20, C_INK, T("Applications"));
	snprintf(num, sizeof(num), "%d", nvis);
	rtl_text_end(GFX_X1 - 20, TITLE_Y + 8, 15, C_INK2, num);
	gfx_fill(GFX_X0 + 20, DIVIDER_Y, GFX_X1 - GFX_X0 - 40, 1, C_SURFACE);
	draw_chips();
	/* the page's focus is on the chips: no tile is lifted */
	if (chips_focus)
		lift_amount(LIFT_NONE);
	gfx_set_clip(GFX_X0, GRID_Y0, GFX_X1, GRID_Y1);
	x0 = 320 - nc * COL_W / 2;
	for (i = 0; i < nvis; i++) {
		int top = GRID_Y0 + (i / nc) * ROW_H - off;
		int here = !chips_focus && i == focus;
		const struct aapp *a;

		if (top + ROW_H <= GRID_Y0 || top >= GRID_Y1)
			continue;
		a = app_get(vis[i]);
		draw_tile(i, rtl_px(x0 + COL_W / 2 + (i % nc) * COL_W), top,
			  here, here ? lift_amount(LIFT_APP((unsigned)a->key)) :
				       0.0f);
	}
	gfx_anchor(pa);
	gfx_set_clip(0, 0, 640, 480);	/* after the anchor: the page's whole rows */
	if (panel_on)
		draw_panel();
	else
		draw_hints(l, n, 2);
	return 1;
}

/* ---------------------------------------------------------- the moves */

/* the focused row in view: the scroll heads there */
static void follow(void)
{
	float top = (float)((focus / cols()) * ROW_H);
	float vh = (float)(GRID_Y1 - GRID_Y0);

	if (top < target)
		target = top;
	if (top + ROW_H > target + vh)
		target = top + ROW_H - vh;
	if (target < 0)
		target = 0;
}

int droid_apps_tick(double dt)
{
	static struct glide g;
	int moved, loaded;

	sync();
	if (cols() != last_cols) {
		last_cols = cols();
		follow();
	}
	loaded = icons_load();
	if (motion_level() == MOTION_MAX) {
		moved = scr != target;
		scr = target;
	} else {
		moved = glide_step(&g, &scr, target, dt, EASE_SCROLL);
	}
	return moved || loaded;
}

/* the chip n steps on: the grid is made again from its first app */
static void chip_move(int d)
{
	int ci = chip_of(sel_cat) + d;

	if (ci < 0 || ci >= nchips)
		return;
	sel_cat = chips[ci];
	rebuild();
	focus = 0;
	scr = target = 0;
	ui_seq++;
}

/* ------------------------------------------------------------- options */

enum { P_OPEN, P_INFO, P_UNINSTALL, P_COUNT };

static const char *const panel_names[P_COUNT] = {
	N_("Open"), N_("App Info"), N_("Uninstall"),
};

/* the rows the focused app has: a system app cannot be uninstalled, and
 * Android has no page of the File Manager */
static int panel_rows(void)
{
	const struct aapp *a = focused();

	if (a && vis[focus] == FILES)
		return P_INFO;
	return a && !a->system ? P_COUNT : P_UNINSTALL;
}

static void panel_dlg(struct dlg *d)
{
	const struct aapp *a = focused();
	int i;

	dlg_begin(d, a ? a->label : "", NULL, 0);
	for (i = 0; i < panel_rows(); i++)
		dlg_row(d, T(panel_names[i]), NULL, 0);
	d->t0 = panel_t0;
	dlg_focus(d, psel);
}

static void draw_panel(void)
{
	const char *const *l, *const *n;
	static struct dlg d;
	int k;

	panel_dlg(&d);
	/* the scrim covers the canvas, as that of nav.c's dialogs (gfx.h) */
	gfx_set_clip(GFX_X0, GFX_Y0, GFX_X1, GFX_Y1);
	dlg_draw(&d);
	gfx_set_clip(0, 0, 640, 480);
	k = dlg_hints(&d, &l, &n);
	draw_hints(l, n, k);
}

/* the app starts; the frontend waits in the background until it is in
 * front again (as for a game), the time counts as play time */
static void launch(int app)
{
	const struct aapp *a = app_get(app);
	char why[160];

	if (!a)
		return;
	if (app == FILES) {
		start_app("--app files", a->pkg);
		return;
	}
	if (sec_limit_locked()) {
		set_toast(T("Play time is over for today"));
		return;
	}
	if (!allowed(a))
		return;
	input_release_all();
	sec_play_start(now_ms());
	if (apps_android_launch(app, why, sizeof(why))) {
		fprintf(stderr, "x7fe: app launch failed: %s\n", why);
		set_toast(T("Could not start the app"));
	} else if (emu_android_wait()) {
		set_toast(T("The app did not start"));
	}
	sec_play_stop(now_ms());
	dirty = 1;
	ui_seq++;
}

static int panel_key(int k)
{
	struct dlg d;

	panel_dlg(&d);
	if (k == K_X) {		/* closes the options, as B */
		panel_on = 0;
		ui_seq++;
		return 1;
	}
	switch (dlg_key(&d, k)) {
	case DLG_MOVED:
		psel = d.focus;
		break;
	case DLG_CANCEL:
		panel_on = 0;
		break;
	case DLG_SELECT:
		psel = d.pick;
		panel_on = 0;
		if (d.pick == P_OPEN) {
			if (focused())
				launch(vis[focus]);
		} else if (d.pick == P_INFO) {
			if (focused() && apps_android_info(vis[focus]))
				set_toast(T("Could not start the app"));
		} else if (d.pick == P_UNINSTALL) {
			/* Android asks; the list follows on resume */
			if (focused() && apps_android_uninstall(vis[focus]))
				set_toast(T("Could not start the app"));
		}
		break;
	}
	ui_seq++;
	return 1;
}

void droid_apps_close(void)
{
	panel_on = 0;
	psel = 0;
}

int droid_apps_modal(void)
{
	return panel_on;
}

int droid_apps_mode(void)
{
	return panel_on ? 1 : 0;
}

/* ---------------------------------------------------------------- keys */

int droid_apps_key(int k)
{
	int nc, v = focus;

	sync();
	if (!nshown)
		return 0;
	if (panel_on)
		return panel_key(k);
	/* L2 and R2 pick the category from anywhere (the sides swap right to
	 * left, as the chips do) */
	if (k == K_L2 || k == K_R2) {
		chip_move((k == K_R2) != rtl_on() ? 1 : -1);
		return 1;
	}
	if (chips_focus) {
		switch (rtl_key(k)) {
		case K_LEFT:
			chip_move(-1);
			return 1;
		case K_RIGHT:
			chip_move(1);
			return 1;
		case K_DOWN:
		case K_A:
			if (nvis) {
				chips_focus = 0;
				follow();
				ui_seq++;
			}
			return 1;
		case K_UP:
			return 1;
		default:
			return 0;
		}
	}
	nc = cols();
	/* screen directions: right to left the columns are mirrored, so Left
	 * goes to the next tile in the row */
	switch (rtl_key(k)) {
	case K_LEFT:
		if (v % nc)
			v--;
		break;
	case K_RIGHT:
		if (v % nc < nc - 1 && v + 1 < nvis)
			v++;
		break;
	case K_UP:
		if (v >= nc) {
			v -= nc;
		} else {
			chips_focus = 1;	/* up from the first row */
			ui_seq++;
			return 1;
		}
		break;
	case K_DOWN:
		if (v + nc < nvis)
			v += nc;
		else if (v / nc < (nvis - 1) / nc)
			v = nvis - 1;	/* the last row is shorter */
		break;
	case K_A:
		if (focused())
			launch(vis[focus]);
		return 1;
	case K_X:
		if (focused()) {
			panel_on = 1;
			psel = 0;
			panel_t0 = now_ms();
			ui_seq++;
		}
		return 1;
	default:
		return 0;
	}
	if (focus != v) {
		focus = v;
		follow();
		ui_seq++;
	}
	return 1;
}

#endif /* X7_ANDROID */
