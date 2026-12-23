// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * input_android - input.h on Android: the gamepad, the keyboard and the
 * touch screen of the activity's input queue.
 *
 * The buttons become the console's K_* keys with its auto-repeat (300 ms,
 * then every 90 ms, for the D-pad and L2/R2). A gamepad's A (Android's
 * confirm button, KEYCODE_BUTTON_A) is K_A and B is K_B; "Swap A and B"
 * (sysconf android_swap_ab=1) turns them round for pads labelled the
 * other way. The left stick and the hat are the D-pad, analog triggers
 * L2/R2, the guide button FN (the Game Switcher's hold). Back is B; the
 * volume keys stay Android's.
 *
 * The touch screen goes to touch.c in the page's coordinates.
 *
 * input_poll() is where the frontend waits: it takes in Android's events
 * (plat_pump) until a key comes or the time is up.
 */
#include <android/input.h>
#include <android/keycodes.h>
#include <android_native_app_glue.h>
#include <math.h>
#include <string.h>
#include <time.h>

#include "gfx.h"
#include "input.h"
#include "plat.h"
#include "sysconf.h"
#include "touch.h"

#define REP_FIRST	300
#define REP_NEXT	90
#define AXIS_ON		0.5f	/* a stick or trigger past this presses */
#define AXIS_OFF	0.35f	/* ... and lets go under this */

extern void sec_press(long long mono_ms) __attribute__((weak));

static int held[K_COUNT];
static int queue[32], qh, qt;
static int rep_key = -1;
static long long rep_at;
static int fn_held;
/* what the axes hold down: a bit per K_* (the stick, the hat and the
 * analog triggers each say for themselves) */
static unsigned axis_stick, axis_hat, axis_trig;
static int touch_id = -1;	/* the finger touch.c follows */

static long long mono_ms(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec * 1000LL + ts.tv_nsec / 1000000;
}

static void key_change(int k, int down)
{
	if (k < 0 || held[k] == down)
		return;
	held[k] = down;
	if (down) {
		if ((qt + 1) % 32 != qh) {
			queue[qt] = k;
			qt = (qt + 1) % 32;
		}
		if (sec_press)
			sec_press(mono_ms());
		if (k <= K_RIGHT || k == K_L2 || k == K_R2) {
			rep_key = k;
			rep_at = mono_ms() + REP_FIRST;
		}
	} else if (rep_key == k) {
		rep_key = -1;
	}
}

static int swap_ab(void)
{
	return sysconf_get_int("android_swap_ab", 0) == 1;
}

/* Android's key code -> K_*, -1 not ours */
static int key_of(int code)
{
	switch (code) {
	case AKEYCODE_DPAD_UP:		return K_UP;
	case AKEYCODE_DPAD_DOWN:	return K_DOWN;
	case AKEYCODE_DPAD_LEFT:	return K_LEFT;
	case AKEYCODE_DPAD_RIGHT:	return K_RIGHT;
	case AKEYCODE_BUTTON_A:		return swap_ab() ? K_B : K_A;
	case AKEYCODE_BUTTON_B:		return swap_ab() ? K_A : K_B;
	case AKEYCODE_DPAD_CENTER:
	case AKEYCODE_ENTER:
	case AKEYCODE_NUMPAD_ENTER:
	case AKEYCODE_SPACE:		return K_A;
	case AKEYCODE_BACK:
	case AKEYCODE_ESCAPE:
	case AKEYCODE_DEL:		return K_B;
	case AKEYCODE_BUTTON_X:		return K_X;
	case AKEYCODE_BUTTON_Y:		return K_Y;
	case AKEYCODE_BUTTON_L1:	return K_L1;
	case AKEYCODE_BUTTON_R1:	return K_R1;
	case AKEYCODE_BUTTON_L2:
	case AKEYCODE_PAGE_UP:		return K_L2;
	case AKEYCODE_BUTTON_R2:
	case AKEYCODE_PAGE_DOWN:	return K_R2;
	case AKEYCODE_BUTTON_START:
	case AKEYCODE_MENU:		return K_START;
	case AKEYCODE_BUTTON_SELECT:
	case AKEYCODE_TAB:		return K_SELECT;
	}
	return -1;
}

/* an axis group's keys: the bits now down, against what it held */
static void axis_keys(unsigned *had, unsigned now)
{
	/* a key stays down while another group holds it */
	unsigned others = (had != &axis_stick ? axis_stick : 0) |
			  (had != &axis_hat ? axis_hat : 0) |
			  (had != &axis_trig ? axis_trig : 0);
	int k;

	for (k = 0; k < K_COUNT; k++) {
		unsigned b = 1u << k;

		if ((now & b) && !(*had & b))
			key_change(k, 1);
		else if (!(now & b) && (*had & b) && !(others & b))
			key_change(k, 0);
	}
	*had = now;
}

/* a direction pair from one axis value, with the hysteresis */
static unsigned dir_bits(float v, unsigned had, int neg, int pos)
{
	unsigned r = 0;

	if (v <= -AXIS_ON || (v < -AXIS_OFF && (had & 1u << neg)))
		r |= 1u << neg;
	if (v >= AXIS_ON || (v > AXIS_OFF && (had & 1u << pos)))
		r |= 1u << pos;
	return r;
}

static int joystick_event(const AInputEvent *ev)
{
	float sx = AMotionEvent_getAxisValue(ev, AMOTION_EVENT_AXIS_X, 0);
	float sy = AMotionEvent_getAxisValue(ev, AMOTION_EVENT_AXIS_Y, 0);
	float hx = AMotionEvent_getAxisValue(ev, AMOTION_EVENT_AXIS_HAT_X, 0);
	float hy = AMotionEvent_getAxisValue(ev, AMOTION_EVENT_AXIS_HAT_Y, 0);
	float lt = fmaxf(AMotionEvent_getAxisValue(ev,
			 AMOTION_EVENT_AXIS_LTRIGGER, 0),
			 AMotionEvent_getAxisValue(ev, AMOTION_EVENT_AXIS_BRAKE, 0));
	float rt = fmaxf(AMotionEvent_getAxisValue(ev,
			 AMOTION_EVENT_AXIS_RTRIGGER, 0),
			 AMotionEvent_getAxisValue(ev, AMOTION_EVENT_AXIS_GAS, 0));
	unsigned trig = 0;

	axis_keys(&axis_stick, dir_bits(sx, axis_stick, K_LEFT, K_RIGHT) |
			       dir_bits(sy, axis_stick, K_UP, K_DOWN));
	axis_keys(&axis_hat, dir_bits(hx, axis_hat, K_LEFT, K_RIGHT) |
			     dir_bits(hy, axis_hat, K_UP, K_DOWN));
	if (lt >= AXIS_ON || (lt > AXIS_OFF && (axis_trig & 1u << K_L2)))
		trig |= 1u << K_L2;
	if (rt >= AXIS_ON || (rt > AXIS_OFF && (axis_trig & 1u << K_R2)))
		trig |= 1u << K_R2;
	axis_keys(&axis_trig, trig);
	return 1;
}

/* the window's pixels -> the page's coordinates (gfx.h) */
static void to_page(float wx, float wy, float *px, float *py)
{
	int w, h;

	plat_window_size(&w, &h);
	if (w <= 0 || h <= 0) {
		*px = *py = -1000;
		return;
	}
	*px = wx * (float)gfx_cw / (float)w - (float)gfx_ox;
	*py = wy * (float)gfx_ch / (float)h - (float)gfx_oy;
}

static int touch_event(const AInputEvent *ev)
{
	int32_t a = AMotionEvent_getAction(ev);
	int act = a & AMOTION_EVENT_ACTION_MASK;
	size_t idx = (size_t)((a & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >>
			      AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT);
	long long ms = AMotionEvent_getEventTime(ev) / 1000000;
	float x, y;
	size_t i, n = AMotionEvent_getPointerCount(ev);

	switch (act) {
	case AMOTION_EVENT_ACTION_DOWN:
		touch_id = AMotionEvent_getPointerId(ev, 0);
		to_page(AMotionEvent_getX(ev, 0), AMotionEvent_getY(ev, 0),
			&x, &y);
		touch_down(x, y, ms);
		break;
	case AMOTION_EVENT_ACTION_MOVE:
		for (i = 0; i < n; i++)
			if (AMotionEvent_getPointerId(ev, i) == touch_id) {
				to_page(AMotionEvent_getX(ev, i),
					AMotionEvent_getY(ev, i), &x, &y);
				touch_move(x, y, ms);
			}
		break;
	case AMOTION_EVENT_ACTION_UP:
	case AMOTION_EVENT_ACTION_POINTER_UP:
		if (AMotionEvent_getPointerId(ev, idx) == touch_id) {
			to_page(AMotionEvent_getX(ev, idx),
				AMotionEvent_getY(ev, idx), &x, &y);
			touch_up(x, y, ms);
			touch_id = -1;
		}
		break;
	case AMOTION_EVENT_ACTION_CANCEL:
		touch_cancel();
		touch_id = -1;
		break;
	default:
		break;
	}
	return 1;
}

int32_t input_android_event(struct android_app *app, AInputEvent *ev)
{
	int32_t type = AInputEvent_getType(ev);
	int32_t src = AInputEvent_getSource(ev);

	(void)app;
	if (type == AINPUT_EVENT_TYPE_KEY) {
		int code = AKeyEvent_getKeyCode(ev);
		int act = AKeyEvent_getAction(ev);
		int k;

		if (code == AKEYCODE_BUTTON_MODE) {
			if (act != AKEY_EVENT_ACTION_MULTIPLE)
				fn_held = act == AKEY_EVENT_ACTION_DOWN;
			return 1;
		}
		k = key_of(code);
		if (k < 0)
			/* the volume keys and the rest: Android's. Back is
			 * always ours: unhandled, it would close the home
			 * screen */
			return code == AKEYCODE_BACK;
		/* Android's own key repeat is not used: ours is the
		 * console's */
		if (act == AKEY_EVENT_ACTION_DOWN &&
		    AKeyEvent_getRepeatCount(ev) == 0)
			key_change(k, 1);
		else if (act == AKEY_EVENT_ACTION_UP)
			key_change(k, 0);
		return 1;
	}
	if (type == AINPUT_EVENT_TYPE_MOTION) {
		if ((src & AINPUT_SOURCE_JOYSTICK) == AINPUT_SOURCE_JOYSTICK ||
		    (src & AINPUT_SOURCE_GAMEPAD) == AINPUT_SOURCE_GAMEPAD)
			return joystick_event(ev);
		if ((src & AINPUT_SOURCE_TOUCHSCREEN) ==
		    AINPUT_SOURCE_TOUCHSCREEN ||
		    (src & AINPUT_SOURCE_MOUSE) == AINPUT_SOURCE_MOUSE)
			return touch_event(ev);
	}
	return 0;
}

/* the activity lost the focus or went to the back: nothing stays held */
void input_android_reset(void)
{
	input_release_all();
	touch_cancel();
	touch_id = -1;
}

/* ------------------------------------------------------------- input.h */

void input_open(int wait_ms)
{
	(void)wait_ms;
}

void input_open_raw(void)
{
}

int input_ndev(void)
{
	return 1;
}

void input_close(void)
{
}

void pad_poll(int ms)
{
	(void)ms;
}

void input_release_all(void)
{
	memset(held, 0, sizeof(held));
	qh = qt = 0;
	rep_key = -1;
	fn_held = 0;
	axis_stick = axis_hat = axis_trig = 0;
}

int input_fn_held(void)
{
	return fn_held;
}

int input_poll(int timeout_ms)
{
	long long end = timeout_ms < 0 ? -1 : mono_ms() + timeout_ms;
	int fresh = 0;

	for (;;) {
		long long t = mono_ms();
		int wait, k, tw;

		touch_tick(t);
		k = touch_key();
		if (k >= 0)
			return k;
		if (qh != qt) {
			k = queue[qh];
			qh = (qh + 1) % 32;
			return k;
		}
		if (rep_key >= 0 && t >= rep_at) {
			/* a slow frame: take in what is pending first, or a
			 * key let go keeps repeating */
			if (!fresh) {
				fresh = 1;
				plat_pump(0);
				continue;
			}
			rep_at = t + REP_NEXT;
			return rep_key;
		}
		if (end >= 0 && t >= end) {
			if (!fresh) {
				fresh = 1;
				plat_pump(0);
				continue;
			}
			return -1;
		}
		wait = -1;
		if (rep_key >= 0)
			wait = (int)(rep_at - t);
		if (end >= 0 && (wait < 0 || end - t < wait))
			wait = (int)(end - t);
		tw = touch_wait_ms(t);
		if (tw >= 0 && (wait < 0 || tw < wait))
			wait = tw;
		plat_pump(wait);
		fresh = 1;
	}
}

/* ----------------------------------------- while a game runs: never here */

/* The games are other apps: the frontend is in the background while one
 * runs and sees none of its buttons. */
void watch_open(void)
{
}

void watch_close(void)
{
}

int watch_fds(struct pollfd *fds, int max)
{
	(void)fds;
	(void)max;
	return 0;
}

int watch_read(void)
{
	return 0;
}

void watch_fn_info(int *down, int *other, long long *since_ms, int *code,
		   const char **dev)
{
	*down = *other = 0;
	*since_ms = 0;
	*code = 0;
	*dev = "";
}

void watch_set_tap_ms(int hold_ms)
{
	(void)hold_ms;
}

int watch_raw_grab(void)
{
	return 0;
}

void watch_menu(int on)
{
	(void)on;
}

int watch_key(void)
{
	return -1;
}

int watch_wait_ms(void)
{
	return -1;
}
