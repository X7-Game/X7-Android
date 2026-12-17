// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * fb_android - fb.h on Android: the activity's window.
 *
 * The window's buffers are the canvas's size (gfx.h: 480 rows, as wide as
 * the screen's shape asks, or 640 wide and taller on a screen narrower
 * than 4:3) in RGB565, and the system's compositor stretches them to the
 * screen: the frontend's low-resolution look, at the cost of a copy of
 * the canvas per presented frame (about 1 MB, a fraction of a
 * millisecond). The window's buffers come round in turn with old
 * contents, so a present copies every row, not only the changed ones;
 * a frame with no changed row presents nothing, as on the console.
 *
 * There is no game screen to draw over (the emulators are other apps):
 * the overlay of fb.h is never available.
 */
#include <android/native_window.h>
#include <string.h>

#include "fb.h"
#include "frame.h"
#include "gfx.h"
#include "plat.h"
#include "slide.h"
#include "theme.h"

extern int ui_seq;

static ANativeWindow *win;

/* the canvas for a w x h screen: 480 rows and the width its shape asks,
 * or, narrower than 4:3, 640 columns and the height */
static void canvas_for(int w, int h)
{
	if (w <= 0 || h <= 0)
		return;
	if ((long)w * 3 >= (long)h * 4)
		gfx_canvas((int)((long)w * 480 / h), 480);
	else
		gfx_canvas(640, (int)((long)h * 640 / w));
}

void fb_android_window(ANativeWindow *w)
{
	int cw = gfx_cw, ch = gfx_ch;

	win = w;
	if (!w)
		return;
	canvas_for(ANativeWindow_getWidth(w), ANativeWindow_getHeight(w));
	ANativeWindow_setBuffersGeometry(w, gfx_cw, gfx_ch,
					 WINDOW_FORMAT_RGB_565);
	if (cw != gfx_cw || ch != gfx_ch) {
		/* new buffers (gfx_canvas() made them): a slide's pictures
		 * are the old width */
		slide_end();
		plat_log("canvas %dx%d for a %dx%d screen", gfx_cw, gfx_ch,
			 ANativeWindow_getWidth(w), ANativeWindow_getHeight(w));
	}
	/* the next frame is a whole one, presented whole */
	force_next_full = 1;
	prev_hy0 = 0;
	prev_hy1 = 480;
	ui_seq++;
}

int fb_open(void)
{
	/* the platform waited for the window before the frontend started */
	if (win)
		canvas_for(ANativeWindow_getWidth(win),
			   ANativeWindow_getHeight(win));
	return 0;
}

void fb_close(void)
{
}

void fb_release(void)
{
}

/* the bars of a screen narrower than 4:3: the page's colour */
static void fill_bars(void)
{
	uint16_t c = pal ? C_BG : 0;
	int y, x;

	for (y = GFX_Y0; y < GFX_Y1; y++) {
		uint16_t *r;

		if (y >= 0 && y < 480)
			continue;
		r = gfx_canvas_row(y);
		if (r[0] == c && r[gfx_cw - 1] == c)
			continue;
		for (x = 0; x < gfx_cw; x++)
			r[x] = c;
	}
}

void fb_present(const uint16_t *hi, int y0, int y1)
{
	ANativeWindow_Buffer buf;
	int y, h, w;

	(void)hi;
	if (!win || !gfx_hi || y0 >= y1)
		return;		/* no row changed: no new frame */
	if (gfx_oy)
		fill_bars();
	if (ANativeWindow_lock(win, &buf, NULL))
		return;
	w = buf.width < gfx_cw ? buf.width : gfx_cw;
	h = buf.height < gfx_ch ? buf.height : gfx_ch;
	if (buf.format == WINDOW_FORMAT_RGB_565) {
		for (y = 0; y < h; y++)
			memcpy((uint16_t *)buf.bits + (size_t)y * buf.stride,
			       gfx_canvas_row(GFX_Y0 + y),
			       (size_t)w * sizeof(uint16_t));
	} else {
		/* a window that kept 32 bits: RGBA / RGBX 8888 */
		for (y = 0; y < h; y++) {
			const uint16_t *s = gfx_canvas_row(GFX_Y0 + y);
			uint32_t *d = (uint32_t *)buf.bits + (size_t)y * buf.stride;
			int x;

			for (x = 0; x < w; x++) {
				uint32_t c = s[x];
				uint32_t r = (c >> 11) & 31, g = (c >> 5) & 63,
					 b = c & 31;

				d[x] = 0xFF000000u |
				       ((b << 3 | b >> 2) << 16) |
				       ((g << 2 | g >> 4) << 8) |
				       (r << 3 | r >> 2);
			}
		}
	}
	ANativeWindow_unlockAndPost(win);
}

void fb_snapshot(const char *name)
{
	(void)name;
}

/* ------------------------------------------- no game screen to draw over */

int fb_overlay_open(void)
{
	return -1;
}

const uint16_t *fb_overlay_page(void)
{
	return NULL;
}

const struct fb_scale *fb_overlay_scale(void)
{
	static const struct fb_scale none;

	return &none;
}

void fb_overlay_show(const uint16_t *hi)
{
	(void)hi;
}

void fb_overlay_close(int pixels, int scale)
{
	(void)pixels;
	(void)scale;
}

void fb_overlay_scale_back(void)
{
}
