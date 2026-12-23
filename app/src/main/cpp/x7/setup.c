// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * setup - the permissions screen of X7 Android, see setup.h.
 *
 * Every permission the manifest asks for is one row of the same list
 * (wlist.c): what it is for, whether it is granted, and A (or a tap) on
 * the row opens the Android settings page that grants it. The list is
 * looked at again whenever the activity comes back to the front (the user
 * may have changed something in Android's settings) and, on the Settings
 * page, on a beat while it is up (the storage permission's dialog before
 * Android 11 does not pause the activity).
 *
 * The gate draws the whole frame itself (as the lock screen does): it is
 * up before the Games page is, so the frontend's frame pipeline has
 * nothing of it to draw.
 */
#ifdef X7_ANDROID

#include <stdio.h>
#include <string.h>

#include "app.h"
#include "bootfile.h"
#include "fb.h"
#include "frame.h"
#include "gfx.h"
#include "i18n.h"
#include "input.h"
#include "main.h"
#include "perm_android.h"
#include "plat.h"
#include "setup.h"
#include "standby.h"
#include "toast.h"
#include "touch.h"
#include "ui.h"
#include "wlist.h"

#define SETUP_FLAG	"/boot/x7game/setup-done"
#define GATE_TOP	56	/* the list under the gate's heading */
#define GATE_POLL_MS	40	/* how long the gate waits between checks */

/* the permissions, in the order they are listed */
enum { SP_STORAGE, SP_SETTINGS, SP_PACKAGES, SP_HOME, SP_N };

/* the rows' ids: the permission rows from SU_PERM up, and Continue */
enum { SU_PERM = 1, SU_CONTINUE = 10 };

/* the permissions granted when the list was last filled */
static int built_mask;

static int perm_ok(int i)
{
	switch (i) {
	case SP_STORAGE:
		return plat_storage_ok();
	case SP_SETTINGS:
		return perm_write_settings_ok();
	case SP_PACKAGES:
		return perm_query_packages_ok();
	case SP_HOME:
		return plat_is_home();
	}
	return 0;
}

static int perm_mask(void)
{
	int i, m = 0;

	for (i = 0; i < SP_N; i++)
		if (perm_ok(i))
			m |= 1 << i;
	return m;
}

int setup_required_ok(void)
{
	return perm_ok(SP_STORAGE);
}

/* the flag the first start writes once Continue was pressed */
static int flag_done(void)
{
	char buf[16];

	return bootfile_read(SETUP_FLAG, buf, sizeof(buf)) >= 0;
}

int setup_needed(void)
{
	if (!setup_required_ok())
		return 1;
	return !flag_done();
}

static const char *const titles[SP_N] = {
	N_("All files access"),
	N_("Modify system settings"),
	N_("Installed apps"),
	N_("Home screen")
};

/* what each is for, and whether it is required */
static const char *const purposes[SP_N] = {
	N_("Required: games, artwork and saves on the storage"),
	N_("Optional: brightness and screen timeout in Display"),
	N_("Built in: to see the emulators and apps installed"),
	N_("Optional: open X7 Game with the home button")
};

/* the Android settings page that grants permission i; 0 ok, -1 failed */
static int open_page(int i)
{
	switch (i) {
	case SP_STORAGE:
		/* All files access for this app (Android 11+), its fallback,
		 * or the storage permission's dialog before */
		plat_storage_ask();
		return 0;
	case SP_SETTINGS:
		/* Modify system settings, this app's page */
		if (!plat_open_settings(
			    "android.settings.action.MANAGE_WRITE_SETTINGS", 1))
			return 0;
		break;
	case SP_PACKAGES:
		/* install-time: this app's info page shows it */
		if (!plat_open_settings(
			    "android.settings.APPLICATION_DETAILS_SETTINGS", 1))
			return 0;
		break;
	case SP_HOME:
		/* Android's Default home app page */
		if (!plat_open_settings("android.settings.HOME_SETTINGS", 0))
			return 0;
		break;
	}
	return plat_open_settings("android.settings.SETTINGS", 0);
}

static void list_build(struct wlist *l, int gate)
{
	int i, m = perm_mask();

	built_mask = m;
	wl_begin(l, l->view_top);
	if (!gate)	/* the gate's heading says it already */
		wl_para(l, T("Select a permission to open Android's settings."));
	for (i = 0; i < SP_N; i++)
		wl_row(l, SU_PERM + i, T(titles[i]), T(purposes[i]),
		       (m & (1 << i)) ? T("Allowed") : T("Not allowed"),
		       WF_CHEVRON);
	if (gate) {
		int can = m & (1 << SP_STORAGE);

		wl_row(l, SU_CONTINUE, T("Continue"),
		       can ? T("Start X7 Game") :
			     T("Allow the required permissions first"),
		       NULL, can ? 0 : WF_DISABLED);
	}
	wl_end(l);
}

/* ------------------------------------------------------------- the gate */

static struct wlist gate_wl;
static int gate_dirty;

static void text_fit_center(int y, int size, uint16_t c, const char *s,
			    int maxw)
{
	char buf[200];

	gfx_text_fit(buf, sizeof(buf), size, maxw, s);
	gfx_text_center(320, y, size, c, buf);
}

static void gate_hints(void)
{
	static const char *const la[] = { "A" };
	static const char *const lop[] = { N_("OPEN") };
	static const char *const lco[] = { N_("CONTINUE") };
	const struct wrow *r = wl_focused(&gate_wl);

	if (r && r->id == SU_CONTINUE) {
		if (r->flags & WF_DISABLED)
			return;		/* nothing A does yet */
		draw_hints(la, lco, 1);
	} else {
		draw_hints(la, lop, 1);
	}
}

static void gate_draw(void)
{
	touch_clear();
	/* the whole canvas: the hints stand at a taller screen's foot */
	gfx_set_clip(GFX_X0, GFX_Y0, GFX_X1, GFX_Y1);
	gfx_fill(GFX_X0, GFX_Y0, gfx_cw, gfx_ch, C_BG);
	gfx_set_clip(0, 0, 640, 480);
	text_fit_center(8, 20, C_INK, T("X7 Game setup"), 600);
	text_fit_center(32, 15, C_INK2,
		T("Allow the permissions X7 Game needs. "
		  "Select one to open Android's settings."), 600);
	wl_draw(&gate_wl);
	gate_hints();
	gfx_set_clip(0, 0, 640, 480);
}

static void gate_show(void)
{
	gate_draw();
	fb_present(gfx_hi[0], 0, 480);
	prev_hy0 = 0;
	prev_hy1 = 480;
	force_next_full = 1;
	ui_seq++;
	gate_dirty = 0;
}

static void gate_finish(void)
{
	plat_share_dirs();	/* X7Game/system, now that the access is there */
	if (bootfile_write(SETUP_FLAG, "done\n"))
		plat_log("setup: could not write %s", SETUP_FLAG);
}

void setup_gate(void)
{
	long long last, checked;

	memset(&gate_wl, 0, sizeof(gate_wl));
	gate_wl.view_top = GATE_TOP;
	gate_wl.focus = -1;
	list_build(&gate_wl, 1);
	gate_show();
	last = checked = now_ms();
	while (!quit_sig) {
		int k, ev, wake;

		/* the activity in the background (Android's settings are in
		 * front): wait here until it is back */
		wake = standby_hold();
		if (wake == 1 || quit_sig)
			break;
		if (wake == 2) {
			/* back from Android's settings: what is granted now */
			list_build(&gate_wl, 1);
			gate_dirty = 1;
			checked = now_ms();
		}
		k = input_poll(GATE_POLL_MS);
		if (k >= 0) {
			ev = wl_key(&gate_wl, k);
			if (ev == WL_MOVED) {
				gate_dirty = 1;
			} else if (ev == WL_ACTIVATE) {
				int id = gate_wl.ev_id;

				if (id == SU_CONTINUE) {
					if (setup_required_ok()) {
						gate_finish();
						break;
					}
				} else if (id >= SU_PERM &&
					   id < SU_PERM + SP_N) {
					open_page(id - SU_PERM);
				}
			}
		}
		/* the permission dialog before Android 11 does not pause the
		 * activity: look again every so often */
		if (now_ms() - checked >= 250) {
			checked = now_ms();
			if (perm_mask() != built_mask) {
				list_build(&gate_wl, 1);
				gate_dirty = 1;
			}
		}
		{
			double dt = (double)(now_ms() - last) / 1000.0;

			if (dt > 0.1)
				dt = 0.1;
			last = now_ms();
			if (wl_tick(&gate_wl, dt))
				gate_dirty = 1;
		}
		if (gate_dirty)
			gate_show();
	}
}

/* ------------------------------------------- Settings > System > Permissions */

static void setup_page_build(struct page *p)
{
	list_build(&p->wl, 0);
}

static void setup_page_act(struct page *p, int ev, int id)
{
	(void)p;
	if (ev != WL_ACTIVATE)
		return;
	if (id >= SU_PERM && id < SU_PERM + SP_N &&
	    open_page(id - SU_PERM) < 0)
		set_toast(T("Could not open Android's settings"));
}

static int setup_page_poll(struct page *p)
{
	(void)p;
	return perm_mask() != built_mask;
}

static int setup_page_hints(struct page *p, const char *const **letters,
			    const char *const **labels)
{
	static const char *const l[] = { "B", "A" };
	static const char *const n[] = { N_("BACK"), N_("OPEN") };

	(void)p;
	*letters = l;
	*labels = n;
	return 2;
}

const struct page_def pd_setup = {
	.name = N_("Permissions"),
	.build = setup_page_build,
	.act = setup_page_act,
	.hints = setup_page_hints,
	.tick_ms = 500,
	.poll = setup_page_poll,
};

#endif /* X7_ANDROID */
