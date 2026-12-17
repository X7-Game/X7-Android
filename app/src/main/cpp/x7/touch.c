// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * touch - see touch.h.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "gfx.h"
#include "input.h"
#include "touch.h"

#define REGIONS		96
#define TAP_SLOP	14.0f	/* page px a tap may wander */
#define LONG_MS		550	/* a press held this long is a long press */
#define SWIPE_MIN	40.0f	/* page px of a swipe */
#define STEP_X		160.0f	/* a sideways swipe: one more step per */
#define STEP_Y		56.0f	/* an up/down swipe: one more row per */
#define STEPS_MAX	10

static struct region {
	int x0, y0, x1, y1;
	int kc[2 * TOUCH_SEQ];	/* (key, count) pairs */
	int n;
} reg[REGIONS];
static int nreg;

static int queue[64], qh, qt;

/* the finger */
static int down, moved, long_done;
static float sx, sy, lx, ly;	/* where it went down, where it is */
static long long t0;

void touch_add_keys(int x, int y, int w, int h, const int *kc, int n)
{
	struct region *r;
	int i;

	struct region nr;

	if (w <= 0 || h <= 0 || n <= 0)
		return;
	if (n > TOUCH_SEQ)
		n = TOUCH_SEQ;
	memset(&nr, 0, sizeof(nr));
	/* rows are the drawing's (gfx_anchor()): kept as the page's */
	y += gfx_yo - gfx_oy;
	nr.x0 = x;
	nr.y0 = y;
	nr.x1 = x + w;
	nr.y1 = y + h;
	for (i = 0; i < n; i++)
		if (kc[2 * i] >= 0 && kc[2 * i + 1] > 0) {
			nr.kc[2 * nr.n] = kc[2 * i];
			nr.kc[2 * nr.n + 1] = kc[2 * i + 1];
			nr.n++;
		}
	if (!nr.n)
		return;		/* nothing to press: no region */
	/* drawn again over rows that kept their region: once is enough */
	for (i = nreg - 1; i >= 0; i--)
		if (!memcmp(&reg[i], &nr, sizeof(nr)))
			return;
	if (nreg == REGIONS) {	/* full: the oldest goes */
		memmove(reg, reg + 1, sizeof(reg[0]) * (REGIONS - 1));
		nreg--;
	}
	r = &reg[nreg++];
	*r = nr;
}

void touch_add(int x, int y, int w, int h, int key, int count)
{
	int kc[2] = { key, count };

	touch_add_keys(x, y, w, h, kc, 1);
}

void touch_clear_rows(int ya, int yb)
{
	int i, n = 0;

	ya += gfx_yo - gfx_oy;
	yb += gfx_yo - gfx_oy;
	for (i = 0; i < nreg; i++)
		if (reg[i].y1 <= ya || reg[i].y0 >= yb)
			reg[n++] = reg[i];
	nreg = n;
}

void touch_clear(void)
{
	nreg = 0;
}

static void push(int key, int count)
{
	while (count-- > 0) {
		if ((qt + 1) % 64 == qh)
			return;
		queue[qt] = key;
		qt = (qt + 1) % 64;
	}
}

/* a region's keys, in order */
static void push_region(const struct region *r)
{
	int i;

	for (i = 0; i < r->n; i++)
		push(r->kc[2 * i], r->kc[2 * i + 1]);
}

int touch_key(void)
{
	int k;

	if (qh == qt)
		return -1;
	k = queue[qh];
	qh = (qh + 1) % 64;
	return k;
}

/* the region under x,y: the last added is on top */
static const struct region *hit(float x, float y)
{
	int i;

	for (i = nreg - 1; i >= 0; i--)
		if (x >= reg[i].x0 && x < reg[i].x1 &&
		    y >= reg[i].y0 && y < reg[i].y1)
			return &reg[i];
	return NULL;
}

void touch_down(float x, float y, long long ms)
{
	down = 1;
	moved = long_done = 0;
	sx = lx = x;
	sy = ly = y;
	t0 = ms;
}

void touch_move(float x, float y, long long ms)
{
	(void)ms;
	if (!down)
		return;
	lx = x;
	ly = y;
	if (fabsf(x - sx) > TAP_SLOP || fabsf(y - sy) > TAP_SLOP)
		moved = 1;
}

void touch_tick(long long ms)
{
	if (down && !moved && !long_done && ms - t0 >= LONG_MS) {
		const struct region *r = hit(sx, sy);

		long_done = 1;
		/* on a region the press is its key (held: once); elsewhere
		 * the options */
		if (r)
			push_region(r);
		else
			push(K_X, 1);
	}
}

int touch_wait_ms(long long ms)
{
	long long left;

	if (!down || moved || long_done)
		return -1;
	left = t0 + LONG_MS - ms;
	return left > 0 ? (int)left : 0;
}

void touch_up(float x, float y, long long ms)
{
	float dx, dy;

	if (!down)
		return;
	touch_move(x, y, ms);
	down = 0;
	if (long_done)
		return;
	dx = lx - sx;
	dy = ly - sy;
	if (!moved) {
		const struct region *r = hit(sx, sy);

		if (r)
			push_region(r);
		return;
	}
	if (fabsf(dx) >= SWIPE_MIN && fabsf(dx) > fabsf(dy) * 1.2f) {
		int n = 1 + (int)((fabsf(dx) - SWIPE_MIN) / STEP_X);

		push(dx < 0 ? K_RIGHT : K_LEFT, n > STEPS_MAX ? STEPS_MAX : n);
	} else if (fabsf(dy) >= SWIPE_MIN && fabsf(dy) > fabsf(dx) * 1.2f) {
		int n = 1 + (int)((fabsf(dy) - SWIPE_MIN) / STEP_Y);

		push(dy < 0 ? K_DOWN : K_UP, n > STEPS_MAX ? STEPS_MAX : n);
	}
}

void touch_cancel(void)
{
	down = 0;
}
