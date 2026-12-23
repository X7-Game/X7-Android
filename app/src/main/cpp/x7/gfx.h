// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * gfx - the 2D side: the composed 640x480 frame (hi) and the 320x240 3D
 * buffers (lo, zb), clipping, rects, circles, text (Roboto), the 2x blit
 * and the CRT turn-off/on effect.
 */
#ifndef X7_GFX_H
#define X7_GFX_H

#include <stddef.h>
#include <stdint.h>

/*
 * The canvas (X7 Android): the screen may be wider than 4:3, or taller.
 * The 640x480 page every module lays out sits in the canvas's middle:
 * gfx_hi[y][x] with 0 <= x < 640, 0 <= y < 480 is that page, exactly as
 * before, and a module that knows the canvas reaches the margins with x
 * from GFX_X0 (< 0 on a wide screen) to GFX_X1 (> 640), y from GFX_Y0 to
 * GFX_Y1. gfx_lo / gfx_zb are the same at half size (GFX_LX0..GFX_LX1).
 * The rows are GFX_STRIDE pixels apart whatever the canvas is, so a row
 * of the page is still gfx_hi[y], but never a flat 640-pixel array.
 * gfx_canvas() sets the size before gfx_alloc(); 640x480 is the
 * handheld's, and has no margins.
 */
#define GFX_STRIDE	1280		/* the widest canvas, hi pixels */
#define GFX_MAXH	720		/* the tallest */
#define GFX_LSTRIDE	(GFX_STRIDE / 2)
extern int gfx_cw, gfx_ch;		/* the canvas, hi pixels */
extern int gfx_ox, gfx_oy;		/* the page's place in it */
extern int gfx_yo;			/* the canvas row of the anchor's row 0 */
#define GFX_X0		(-gfx_ox)
#define GFX_X1		(640 + gfx_ox)
#define GFX_Y0		(-gfx_yo)
#define GFX_Y1		(gfx_ch - gfx_yo)
/* the rows a taller screen adds to the page's 480 (0 up to 4:3) */
#define GFX_EXTRA	(gfx_ch - 480)
#define GFX_LX0		(-gfx_ox / 2)
#define GFX_LX1		(320 + gfx_ox / 2)
/* Where row 0 of what is drawn next lands on a taller screen (it is the
 * page's row 0 at GFX_MID, the default, which is what every module lays
 * out for). The chrome anchors itself: the header and the page's list at
 * GFX_TOP (row 0 is the canvas's first row), the hints and the dots at
 * GFX_BOTTOM (row 480 is the canvas's end), so a taller screen has them at
 * its edges and the page's content between, centred. The clip follows:
 * one that covered the page's rows covers the canvas's, any other keeps
 * its rows on the screen. Returns the anchor it left (to give back). */
enum { GFX_MID, GFX_TOP, GFX_BOTTOM };
int gfx_anchor(int a);
/* w x h, made a multiple of 4 and clamped to 640..GFX_STRIDE x
 * 480..GFX_MAXH; before gfx_alloc() (a later call reallocates) */
void gfx_canvas(int w, int h);
/* the start of canvas row y (y from GFX_Y0), GFX_X0's pixel */
uint16_t *gfx_canvas_row(int y);
/* An off-screen 3D canvas (made gfx_lo / gfx_zb while r3d draws a picture
 * of its own): 240 rows, zeroed, as wide as the widest canvas, pointing at
 * the page's x = 0 so that r3d's clip to GFX_LX0..GFX_LX1 stays inside.
 * NULL out of memory; gfx_lo_free() / gfx_zb_free() take what they gave
 * (NULL too). */
uint16_t (*gfx_lo_new(void))[GFX_LSTRIDE];
float (*gfx_zb_new(void))[GFX_LSTRIDE];
void gfx_lo_free(uint16_t (*lo)[GFX_LSTRIDE]);
void gfx_zb_free(float (*zb)[GFX_LSTRIDE]);

/* The big buffers are malloc'd (gfx_alloc/gfx_release) so that nearly all
 * of the memory can be given back before a game is launched (the
 * emulators need nearly all of the ~114 MiB). gfx_lo[y][x] and gfx_zb[y][x]
 * still index like 2D arrays. */
extern uint16_t (*gfx_hi)[GFX_STRIDE];	/* the page's rows, RGB565 */
extern uint16_t (*gfx_lo)[GFX_LSTRIDE];	/* 240 rows of 320, RGB565 */
extern float (*gfx_zb)[GFX_LSTRIDE];	/* 240 rows of 320, 1/distance */

#define RGB(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))

int  gfx_alloc(void);		/* 0 ok, -1 out of memory */
void gfx_release(void);

void gfx_set_clip(int x0, int y0, int x1, int y1);
void gfx_get_clip(int *x0, int *y0, int *x1, int *y1);
void gfx_fill(int x, int y, int w, int h, uint16_t c);
void gfx_round_rect(int x, int y, int w, int h, int r, uint16_t c);
void gfx_circle(float cx, float cy, float r, uint16_t c);
void gfx_ring(float cx, float cy, float r, float width, uint16_t c);
/* an anti-aliased line through n points (x, y pairs), round ends */
void gfx_stroke(const float *p, int n, float width, uint16_t c);
/* an 8-bit coverage mask, w*h bytes row by row, blended and clipped like text */
void gfx_mask(int x, int y, int w, int h, uint16_t c, const uint8_t *mask);
/* a triangle (x0, y0, x1, y1, x2, y2) at most 16 px across, anti-aliased */
void gfx_triangle(const float p[6], uint16_t c);
int  gfx_text_width(int size, const char *utf8);
/* the baseline's distance below a text's top (gfx_text()'s top) */
int  gfx_text_ascent(int size);
void gfx_text(int x, int top, int size, uint16_t c, const char *utf8);
void gfx_text_center(int cx, int top, int size, uint16_t c, const char *utf8);
void gfx_text_right(int right, int top, int size, uint16_t c, const char *utf8);
void gfx_text_fit(char *dst, size_t n, int size, int maxw, const char *utf8);
/* Text turned a quarter turn clockwise, as a book's spine has it: it reads
 * from the top down, its letters' tops toward the right. The box x, y, w, h
 * is the spine (up to 640 px a side): the line starts pad px below its top
 * and is centred across it, over what the box already shows; cut to h - 2
 * pad first (gfx_text_fit()). The clip applies. */
void gfx_text_turned(int x, int y, int w, int h, int pad, int size,
		     uint16_t c, const char *utf8);
/* every character of the text has a glyph at size (else it shows '?') */
int gfx_text_has(int size, const char *utf8);

/* Right-to-left text (Arabic) is shaped and drawn in bidi order by every
 * text function here, measured as it is drawn. The UI's direction (set
 * by i18n.c with the language) is the direction of a line with no strong
 * character, and in a right-to-left UI every line goes through the bidi
 * order. */
void gfx_text_set_rtl(int rtl);
#ifdef X7_HEADLESS
/* the test build: the width the last gfx_text() drew (its pen's travel),
 * to hold it to gfx_text_width() to the pixel */
int  gfx_text_drawn_width(void);
#endif
/* a paragraph of this text reads right to left (its first strong
 * character, else the UI's direction): to align it to its start */
int  gfx_text_is_rtl(const char *utf8);
#ifdef X7_HEADLESS
/* the test build: the characters looked up that no table had (drawn,
 * measured or tested as '?'), counted between two snapshots */
extern int gfx_missing;
/* The test build's draw log (docs/RTL-PLAN.md 4.2), with X7FE_DRAWLOG=1:
 * every text line, icon, rect, circle and shape drawn in the last whole
 * frame (the log starts again with each frame's gfx_double_rows(0, 240):
 * run with X7FE_FULLDIRTY=1 so that every frame is whole), with its box
 * and a tag (the text, the icon's id, the colour). fb_snapshot() writes
 * it beside the picture as <name>.draw; rtlcheck.py reads it. */
int  gfx_drawlog_on(void);
void gfx_drawlog_icon(int id, int x, int y, int w, int h, int flipped);
void gfx_drawlog_write(const char *path);
/* a whole frame drawn outside draw_frame() starts (the FN menu, an x7ui
 * dialog): the log of the one before goes */
void gfx_drawlog_frame(void);
#endif
/* One line of s that fits maxw px at size: its length in bytes (the
 * spaces at its end left out); *next is where the next line starts. It
 * breaks after the last space that fits, or between two CJK characters
 * (not before a closing mark); a word wider than the line is cut at a
 * character. At least one character when s is not empty. */
size_t gfx_text_line(int size, int maxw, const char *s, const char **next);
/* the lines gfx_text_para() makes of s */
int gfx_text_nlines(int size, int maxw, const char *s);
/* the paragraph s in lines of at most maxw px, the first at top y, one
 * every lh px; the y under the last line */
int gfx_text_para(int x, int y, int size, int lh, int maxw, uint16_t c,
		  const char *s);
void gfx_double_rows(int ly0, int ly1);		/* lo rows -> hi 2*ly0..2*ly1 */
/* the same for the lo columns lx0..lx1 only (the rest of hi stays) */
void gfx_double_rows_x(int ly0, int ly1, int lx0, int lx1);
void gfx_crt_begin(void);			/* copy hi once, at effect start */
void gfx_crt(float t, int off);		/* CRT effect on that copy */

#endif