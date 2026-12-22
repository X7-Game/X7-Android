// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * display_android - x7-hwmon's display side on Android (display.h is the
 * contract): the frontend's requests (/run/x7-display.req) are applied
 * through Android, and /run/x7-display.state says what is.
 *
 *   brightness    Android's screen brightness (manual from then on)
 *   off_after_s   Android's screen timeout ("Auto-sleep": the screen goes
 *                 off; 0, never, as far as Android allows)
 *   dim_after_s   kept and reported: Android dims by itself just before
 *                 the timeout, there is no dimming of the frontend's own
 *   use_standby, off_after_standby_s, low_warn_pct: kept for the Battery
 *                 page, in /boot/x7game/display (x7-hwmon's file)
 *
 * Android's own values win: the state is read from Android again (every
 * 2 s while the frontend is in front), so a change in Android's quick
 * settings shows on the page. Never dimmed, never in standby.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "display.h"
#include "games.h"
#include "plat.h"
#include "scraper.h"

#define REQ_FILE	"/run/x7-display.req"
#define STATE_FILE	"/run/x7-display.state"
#define KEPT_FILE	"/boot/x7game/display"

enum { K_BRIGHT, K_DIM, K_OFF, K_USE_STBY, K_OFF_STBY, K_LOW_WARN, K_N };
static const char *const kname[K_N] = { "brightness", "dim_after_s",
	"off_after_s", "use_standby", "off_after_standby_s", "low_warn_pct" };
static int kept[K_N] = { DISP_BRIGHT_DEFAULT, DISP_DIM_DEFAULT,
	DISP_OFF_DEFAULT, DISP_USE_STANDBY_DEFAULT, DISP_OFF_STANDBY_DEFAULT,
	DISP_LOW_WARN_DEFAULT };
static int kept_read;
static char last_state[256];

static long long mono_ms(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec * 1000LL + ts.tv_nsec / 1000000;
}

/* key=value lines into v (K_*), the keys found; -1 no file */
static int read_kv(const char *logical, int v[K_N])
{
	char path[600], line[96];
	FILE *f;
	int k, n = 0;

	path_of(path, sizeof(path), logical);
	f = fopen(path, "re");
	if (!f)
		return -1;
	while (fgets(line, sizeof(line), f))
		for (k = 0; k < K_N; k++) {
			size_t l = strlen(kname[k]);

			if (!strncmp(line, kname[k], l) && line[l] == '=') {
				v[k] = atoi(line + l + 1);
				n++;
			}
		}
	fclose(f);
	return n;
}

/* text as the file, whole (a temporary file and a rename) */
static int write_file(const char *logical, const char *text)
{
	char path[600], tmp[620];
	FILE *f;
	int ok;

	path_of(path, sizeof(path), logical);
	snprintf(tmp, sizeof(tmp), "%s.tmp", path);
	f = fopen(tmp, "we");
	if (!f)
		return -1;
	ok = fputs(text, f) >= 0;
	ok = (fclose(f) == 0) && ok;
	if (!ok || rename(tmp, path)) {
		unlink(tmp);
		return -1;
	}
	return 0;
}

static void kept_write(void)
{
	char buf[256];
	size_t o = 0;
	int k;

	for (k = 0; k < K_N; k++)
		o += (size_t)snprintf(buf + o, sizeof(buf) - o, "%s=%d\n",
				      kname[k], kept[k]);
	write_file(KEPT_FILE, buf);
}

/* a waiting request applied and taken away; 1 when there was one */
static int take_request(void)
{
	int v[K_N], k, n;
	char path[600];

	for (k = 0; k < K_N; k++)
		v[k] = -1;
	n = read_kv(REQ_FILE, v);
	if (n < 0)
		return 0;
	path_of(path, sizeof(path), REQ_FILE);
	unlink(path);
	if (v[K_BRIGHT] >= 0) {
		kept[K_BRIGHT] = v[K_BRIGHT];
		plat_set_brightness_pct(display_pct_of_level(v[K_BRIGHT]));
	}
	if (v[K_OFF] >= 0) {
		kept[K_OFF] = v[K_OFF];
		plat_set_screen_timeout_s(v[K_OFF]);
	}
	for (k = K_DIM; k < K_N; k++)
		if (k != K_OFF && v[k] >= 0)
			kept[k] = v[k];
	kept_write();
	return 1;
}

static void state_write(void)
{
	char buf[256];
	int pct = plat_brightness_pct(), off = plat_screen_timeout_s();
	int bright = pct >= 0 ? display_level_of_pct(pct) : kept[K_BRIGHT];

	snprintf(buf, sizeof(buf),
		 "brightness=%d\ndim_after_s=%d\noff_after_s=%d\n"
		 "use_standby=%d\noff_after_standby_s=%d\nlow_warn_pct=%d\n"
		 "standby=0\ndimmed=0\ndim_visible=1\n",
		 bright, kept[K_DIM], off >= 0 ? off : kept[K_OFF],
		 kept[K_USE_STBY], kept[K_OFF_STBY], kept[K_LOW_WARN]);
	/* the file is rewritten only when it says something new: the pages
	 * read it again when it changed */
	if (!strcmp(buf, last_state))
		return;
	if (!write_file(STATE_FILE, buf))
		snprintf(last_state, sizeof(last_state), "%s", buf);
}

void display_android_tick(void)
{
	static long long next, req_at;
	static int awake;
	long long now = mono_ms();
	int took = 0, busy = scraper.running;

	if (!kept_read) {
		kept_read = 1;
		read_kv(KEPT_FILE, kept);
	}
	/* asleep, the device would stop the scraper too */
	if (busy != awake) {
		awake = busy;
		plat_keep_screen_on(busy);
	}
	/* a request is looked for 10 times a second at most */
	if (now - req_at >= 100) {
		req_at = now;
		took = take_request();
	}
	if (!took && now < next)
		return;
	/* Android's values: often while the page can show them */
	next = now + (plat_visible() ? 2000 : 60000);
	state_write();
}
