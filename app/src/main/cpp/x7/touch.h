// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * touch - the touch screen (X7 Android): touches become the buttons the
 * pages already know.
 *
 * What is drawn says what a tap on it does: a page that draws something
 * tappable adds a region (touch_add) with the key a tap gives, pressed
 * count times (a tab three tabs away is three R1 presses). The regions
 * follow the frame's dirty rows: a band of rows drawn again loses its
 * regions first (touch_clear_rows), and what is drawn there adds them
 * again, so the regions are always the ones of the picture on screen.
 *
 * Without a region: a swipe moves (Left/Right sideways - the finger
 * going left shows what is on the right -, Up/Down along a list, a long
 * swipe several steps), a long press is X (the options, as a long press
 * is on Android), a tap does nothing.
 *
 * The coordinates are the page's (gfx.h): the canvas's pixels, x from
 * GFX_X0. Touches come from the platform (input_android.c) or, in the
 * test build, from the script.
 */
#ifndef X7_TOUCH_H
#define X7_TOUCH_H

/* regions: a tap in x,y,w,h gives key count times */
void touch_add(int x, int y, int w, int h, int key, int count);
/* the same with a sequence: kc holds n (key, count) pairs, played in
 * order (Down 3 times, then A: the row three below is opened). At most
 * TOUCH_SEQ pairs; a pair with count 0 is skipped */
#define TOUCH_SEQ	4
void touch_add_keys(int x, int y, int w, int h, const int *kc, int n);
void touch_clear_rows(int y0, int y1);	/* the rows y0..y1 are redrawn */
void touch_clear(void);			/* the whole screen is */

/* the finger (one: the first; the others are ignored) */
void touch_down(float x, float y, long long ms);
void touch_move(float x, float y, long long ms);
void touch_up(float x, float y, long long ms);
void touch_cancel(void);
/* a long press is due by now (call with the time; it fires once) */
void touch_tick(long long ms);
/* ms until the long press is due, -1 when none can be */
int  touch_wait_ms(long long ms);

/* the next key the touches made, -1 none */
int  touch_key(void);

#endif
