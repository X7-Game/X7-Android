// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * sndpage - Settings › Sound, see sndpage.h.
 */
#include <stdio.h>
#include <string.h>

#ifndef X7_ANDROID
#include "audiomono.h"
#endif
#include "i18n.h"
#include "icons.h"
#include "nav.h"
#include "radio.h"
#include "sfx.h"
#include "sndpage.h"
#include "toast.h"
#include "wlist.h"
#ifdef X7_ANDROID
#include "plat.h"
#endif

#define N(a)		((int)(sizeof(a) / sizeof((a)[0])))
#define VOL_STEP	10
#define POLL_MS		250	/* how often the console's volume is looked
				   at (the "silent" line follows it) */

#ifdef X7_ANDROID
/* the rows' ids: the volume, then 3 + an action's number (Android mixes the
 * sound for its speakers itself: no output row) */
enum { S_VOL = 1, S_ACT = 3, S_MEDIA = 1000 };
#else
/* the rows' ids: the volume, the sound output, then 3 + an action's number */
enum { S_VOL = 1, S_MODE, S_ACT = 3 };

static const char *const mode_opts[] = { N_("Mono"), N_("Stereo") };
#endif

static int was_silent = -1;
#ifdef X7_ANDROID
static int was_media = -1;	/* Android's media volume as shown */
#endif

static void sound_build(struct page *p)
{
	struct wlist *l = &p->wl;
	struct wrow *r;
	const char *group = NULL;
	int id, vol = sfx_volume();

	was_silent = sfx_silent();
	wl_begin(l, l->view_top);
#ifdef X7_ANDROID
	/* Android's own volume, the games' too (the volume keys move it) */
	was_media = plat_volume_pct();
	r = wl_slider(l, S_MEDIA, T("Media volume"), ICON_VOL3, 0, 100,
		      VOL_STEP, was_media < 0 ? 0 : was_media);
	snprintf(r->value, sizeof(r->value), "%d%%", was_media < 0 ? 0 :
		 was_media);
#endif
	r = wl_slider(l, S_VOL, T("UI sounds"), ICON_VOL3, 0, 100, VOL_STEP,
		      vol);
	snprintf(r->value, sizeof(r->value), "%d%%", vol);
#ifndef X7_ANDROID
	/* MONO is the default: the console has one speaker. Stereo is for
	 * headphones; the change also reaches /run at once (audiomono.c). */
	wl_choice(l, S_MODE, T("Sound output"), mode_opts, N(mode_opts),
		  audio_mono_get() ? 0 : 1);
#endif
	/* the buttons' volume is not the console's: say why nothing plays */
#ifdef X7_ANDROID
	if (was_silent)
		wl_text(l, T("Silent while the media volume is 0"));
#else
	if (was_silent)
		wl_text(l, T("Silent while the console's volume is 0"));
#endif
	for (id = 0; id < SFX_COUNT; id++) {
		const char *const *opts;
		int n;

		if (!group || strcmp(group, sfx_group(id))) {
			group = sfx_group(id);
			wl_section(l, T(group));
		}
		opts = sfx_options(id, &n);
		wl_choice(l, S_ACT + id, T(sfx_label(id)), opts, n,
			  sfx_choice(id));
	}
	wl_end(l);
}

static void choose(int id, int i)
{
	if (sfx_set_choice(id, i))
		set_toast(T("Could not save the setting"));
	sfx_preview(id);	/* Off plays nothing */
}

/* what a radio list chose */
static void picked(int idx, void *ctx)
{
	choose(*(const int *)ctx, idx);
}

#ifndef X7_ANDROID
static void set_mode(int idx)
{
	if (audio_mono_set(idx == 0))
		set_toast(T("Could not save the setting"));
}

/* what the Sound output radio list chose */
static void picked_mode(int idx, void *ctx)
{
	(void)ctx;
	set_mode(idx);
}
#endif

static void sound_act(struct page *p, int ev, int id)
{
	static int which[SFX_COUNT];
	const struct wrow *r = &p->wl.rows[p->wl.focus];
	const char *const *opts;
	int a = id - S_ACT, n;

#ifdef X7_ANDROID
	if (id == S_MEDIA) {
		plat_set_volume_pct(r->pos);
		was_media = r->pos;
		sfx_preview(SFX_MOVE);	/* how loud it is now */
		return;
	}
#endif
	if (id == S_VOL) {
		if (sfx_set_volume(r->pos))
			set_toast(T("Could not save the setting"));
		sfx_preview(SFX_MOVE);	/* how loud it is now */
		return;
	}
#ifndef X7_ANDROID
	if (id == S_MODE) {
		if (ev == WL_ACTIVATE)
			radio_open(T("Sound output"), mode_opts, N(mode_opts),
				   r->pos, picked_mode, NULL);
		else
			set_mode(r->pos);
		return;
	}
#endif
	if (a < 0 || a >= SFX_COUNT)
		return;
	if (ev == WL_ACTIVATE) {
		which[a] = a;
		opts = sfx_options(a, &n);
		radio_open(sfx_label(a), opts, n, r->pos, picked, &which[a]);
	} else {
		choose(a, r->pos);
	}
}

/* the console's volume went to 0 or came back: the page says so */
static int sound_poll(struct page *p)
{
#ifdef X7_ANDROID
	/* the volume keys moved Android's volume: the slider follows */
	if (plat_volume_pct() != was_media)
		return 1;
#endif
	return sfx_silent() != was_silent;
}

const struct page_def pd_sound = {
	.name = N_("Sound"),
	.build = sound_build,
	.act = sound_act,
	.tick_ms = POLL_MS,
	.poll = sound_poll,
};
