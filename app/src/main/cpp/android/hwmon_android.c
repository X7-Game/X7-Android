// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * hwmon_android - x7-hwmon's battery side on Android. There is no daemon
 * here: the app itself writes the files the Battery page reads, in the
 * formats batlog.h contracts (display_android.c does the same for the
 * display). The state file (every 10 s) holds percent, charging,
 * charger, minutes_left, minutes_to_full (from the percent's pace over
 * the last half hour to hour, -1 before that), full_at (0: none) and
 * warn_seq; cycles is unknown, so the key is left out. The log holds a
 * sample every 300 s of ON time, which is CLOCK_BOOTTIME (it runs while
 * the device suspends, the battery drains then too), one seg= line per
 * run of the app; the file is read back at start and samples within the
 * last 24 h of ON time stay (a reboot restarts the clock, so an older
 * boot's samples sit past the new now, where prune() drops them). The
 * apps file gives each interval's percent drop (thousandths) and seconds
 * to whoever hwmon_android_front() named when it ended, or to "standby
 * standby" when the screen was not interactive; charged intervals add
 * seconds only, the biggest drop first, 24 h kept like the log.
 *
 * warn_seq counts the percent's falls to 20 and then to 10 while
 * discharging; it has to climb back (with a margin, the percent is
 * noisy) or the charger has to come before either counts again.
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "games.h"
#include "jnu.h"
#include "plat.h"

#include "hwmon_android.h"

#define STATE_FILE	"/run/x7-battery.state"
#define LOG_FILE	"/run/x7-battery.log"
#define APPS_FILE	"/run/x7-battery.apps"

#define INTERVAL	300		/* the sample interval, ON s */
#define SPAN		(24 * 3600)	/* what is kept, ON s */
#define MAX_SAMP	(SPAN / INTERVAL)
#define MAX_SEG		8		/* runs of the app in the span */
#define MAX_APP		24		/* entries in the apps file */
#define STATE_EVERY	10		/* the battery read, s */
#define EST_WIN		3600		/* the pace looks back this far */
#define EST_NEED	1800		/* and needs at least this much */
#define MAX_HIST	(EST_WIN / STATE_EVERY + 2)
#define EST_CAP		(48 * 60)	/* minutes: absurd paces capped */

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

/* CLOCK_BOOTTIME: the ON seconds, suspend included (the battery drains
 * while the screen is dark; the ON timeline of the files is this) */
static long long on_now(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_BOOTTIME, &ts);
	return ts.tv_sec;
}

/* PowerManager.isInteractive(): 1, 0, -1 it cannot be asked */
static int screen_interactive(void)
{
	JNIEnv *e = jnu_env();
	jclass pc;
	jobject pm;
	jmethodID m;
	int on = -1;

	if (!e || jnu_frame(e, 8))
		return -1;
	pc = jnu_class(e, "android/os/PowerManager");
	pm = pc ? jnu_service(e, "power") : NULL;
	m = pc ? jnu_method(e, pc, "isInteractive", "()Z") : NULL;
	if (pc && pm && m) {
		on = (*e)->CallBooleanMethod(e, pm, m) ? 1 : 0;
		if (jnu_fail(e, "isInteractive"))
			on = -1;
	}
	jnu_unframe(e);
	return on;
}

/* 'o' interactive, 's' not: Android's own word for it, the visibility
 * as the fallback when the power service cannot be asked */
static char screen_letter(void)
{
	int on = screen_interactive();

	if (on < 0)
		on = plat_visible() ? 1 : 0;
	return on ? 'o' : 's';
}

struct hist { long long on; short pct; char chg; };
static struct hist hist[MAX_HIST];
static int nhist;

static long warn_seq;
static int warn20, warn10;	/* the fall they belong to was counted */

/* the battery read: the state file's sources of the moment */
static struct plat_battery last_b;
static long last_left = -1, last_full = -1;
static int have_b;

/* minutes until empty (chg 0) or full (1) from the percent's pace over
 * its unbroken run of history: -1 until that run covers EST_NEED and the
 * percent moved the right way over it */
static long est(int pct, int chg)
{
	int j, dp;
	long long dt, min;

	if (nhist < 2 || hist[nhist - 1].chg != chg)
		return -1;
	for (j = nhist - 1; j > 0 && hist[j - 1].chg == chg; j--)
		;
	dt = hist[nhist - 1].on - hist[j].on;
	dp = chg ? hist[nhist - 1].pct - hist[j].pct
		 : hist[j].pct - hist[nhist - 1].pct;
	if (dt < EST_NEED || dp <= 0)
		return -1;
	min = (chg ? 100 - pct : pct) * dt / ((long long)dp * 60);
	return min > EST_CAP ? EST_CAP : (long)min;
}

static void warn_check(int pct, int chg)
{
	if (pct < 0)
		return;
	if (chg) {
		warn20 = warn10 = 0;
		return;
	}
	if (pct > 25)
		warn20 = 0;
	if (pct > 15)
		warn10 = 0;
	if (pct <= 20 && !warn20) {
		warn20 = 1;
		warn_seq++;
	}
	if (pct <= 10 && !warn10) {
		warn10 = 1;
		warn_seq++;
	}
}

/* key=value lines, only what changed written (the pages read the file
 * again when it changed); a failed write is tried again next time */
static void state_write(const struct plat_battery *b, long left, long full)
{
	static char last[256];
	char buf[256];

	snprintf(buf, sizeof(buf),
		 "percent=%d\ncharging=%d\ncharger=%d\n"
		 "minutes_left=%ld\nminutes_to_full=%ld\n"
		 "full_at=0\nwarn_seq=%ld\n",
		 b->pct, b->charging > 0 ? 1 : 0, b->plugged > 0 ? 1 : 0,
		 left, full, warn_seq);
	if (!strcmp(buf, last))
		return;
	if (!write_file(STATE_FILE, buf))
		snprintf(last, sizeof(last), "%s", buf);
}

static void state_tick(long long now)
{
	struct plat_battery b;
	int chg, pct;
	long left = -1, full = -1;

	if (plat_battery(&b) < 0)
		return;		/* Android would not say: again in 10 s */
	chg = b.charging > 0;
	pct = b.pct >= 0 && b.pct <= 100 ? b.pct : -1;
	/* the 10 s reading, what the minutes estimate looks back over */
	if (pct >= 0) {
		if (nhist >= MAX_HIST) {
			memmove(hist, hist + 1,
				sizeof(hist[0]) * (size_t)(nhist - 1));
			nhist--;
		}
		hist[nhist].on = now;
		hist[nhist].pct = (short)pct;
		hist[nhist].chg = (char)chg;
		nhist++;
	}
	warn_check(pct, chg);
	if (pct >= 0)
		full = chg ? est(pct, 1) : -1;
	if (pct >= 0 && !chg)
		left = est(pct, 0);
	last_b = b;
	last_left = left;
	last_full = full;
	have_b = 1;
	state_write(&b, left, full);
}

struct samp { long long on; short pct; char pl, sl; };
static struct samp sm[MAX_SAMP];
static int nsm;

struct seg { long long on0, wall; int first, n; };
static struct seg sg[MAX_SEG];
static int nsg;

/* the oldest segment goes, its samples with it */
static void drop_oldest(void)
{
	int n = sg[0].n, i, k;

	for (i = n, k = 0; i < nsm; i++)
		sm[k++] = sm[i];
	nsm = k;
	for (i = 1, k = 0; i < nsg; i++) {
		sg[i].first -= n;
		sg[k++] = sg[i];
	}
	nsg = k;
}

/* samples older than the span go, and any past the now (an older boot's
 * clock ran further: the device was rebooted); the segments go with
 * their samples, and more boots than segments keep drop the oldest */
static void prune(long long now)
{
	int old = nsm, i, k, cut;

	for (cut = 0; cut < old && (sm[cut].on > now ||
				    now - sm[cut].on >= SPAN); cut++)
		;
	if (cut) {
		for (i = cut, k = 0; i < old; i++)
			sm[k++] = sm[i];
		nsm = k;
		for (i = k = 0; i < nsg; i++) {
			struct seg *s = &sg[i];
			int a = s->first >= cut ? s->first : cut;
			int z = s->first + s->n < old ? s->first + s->n : old;

			if (z - a <= 0)
				continue;	/* the segment is all gone */
			sg[k] = *s;
			sg[k].first = a - cut;
			sg[k].n = z - a;
			k++;
		}
		nsg = k;
	}
	while (nsg > MAX_SEG)
		drop_oldest();
}

/* the log a previous run of the app wrote: its samples still within the
 * span stay, each at <seg on> + i * <the file's interval>; an older
 * boot's sample sits past this boot's now, prune() takes it */
static void log_read(long long now)
{
	char path[600], line[8192];
	long long interval = INTERVAL, on0, v;
	struct seg *s = NULL;
	FILE *f;
	int i;

	nsm = nsg = 0;
	path_of(path, sizeof(path), LOG_FILE);
	f = fopen(path, "re");
	if (!f)
		return;
	while (fgets(line, sizeof(line), f)) {
		char *tok, *save;

		line[strcspn(line, "\r\n")] = 0;
		if (!strncmp(line, "interval=", 9) &&
		    (v = strtoll(line + 9, NULL, 10)) > 0)
			interval = v;
		else if (!strncmp(line, "seg=", 4) && nsg < MAX_SEG &&
			   nsm < MAX_SAMP) {
			tok = strtok_r(line + 4, " \t", &save);
			if (!tok)
				continue;
			s = &sg[nsg++];
			on0 = strtoll(tok, NULL, 10);
			s->on0 = on0;
			s->first = nsm;
			s->n = 0;
			tok = strtok_r(NULL, " \t", &save);	/* wall */
			s->wall = tok ? strtoll(tok, NULL, 10) : 0;
			for (i = 0; nsm < MAX_SAMP &&
			     (tok = strtok_r(NULL, " \t", &save)); i++) {
				char *end;
				long v = strtol(tok, &end, 10);

				/* "87bo": 0..100 and the two letters */
				if (end == tok || v < 0 || v > 100 ||
				    !end[0] || !end[1] || end[2] ||
				    !strchr("bcf", end[0]) ||
				    !strchr("ods", end[1]))
					continue;
				sm[nsm].on = on0 + (long long)i * interval;
				sm[nsm].pct = (short)v;
				sm[nsm].pl = end[0];
				sm[nsm].sl = end[1];
				nsm++;
				s->n++;
			}
		}
		/* v=, span=, end=, anything else: skipped */
	}
	fclose(f);
	prune(now);
}

/* the log: the header, then one seg= line per run, oldest first */
static void log_write(void)
{
	static char buf[4096];
	size_t o = 0;
	int i, j;

	o += (size_t)snprintf(buf + o, sizeof(buf) - o,
			"v=1\ninterval=%d\nspan=%d\nend=%lld\n",
			INTERVAL, SPAN, nsm ? (long long)sm[nsm - 1].on : 0LL);
	for (i = 0; i < nsg; i++) {
		if (!sg[i].n)
			continue;	/* nothing of it kept */
		/* snprintf counts what did not fit too: o stays inside buf */
		if (o >= sizeof(buf) - 64)
			break;
		o += (size_t)snprintf(buf + o, sizeof(buf) - o,
				"seg=%lld %lld", sg[i].on0, sg[i].wall);
		for (j = 0; j < sg[i].n && o < sizeof(buf) - 16; j++) {
			struct samp *s = &sm[sg[i].first + j];

			o += (size_t)snprintf(buf + o, sizeof(buf) - o,
					" %d%c%c", s->pct, s->pl, s->sl);
		}
		if (o < sizeof(buf) - 2)
			buf[o++] = '\n';
	}
	write_file(LOG_FILE, buf);
}

struct app { char kind[8], name[32]; long long act, drop, seen; };
static struct app apps[MAX_APP];
static int napp;
static int cur = -1;		/* the front's entry, -1 none */
static char cur_kind[8] = "menu", cur_name[32] = "menu";

/* the entry for kind/name, made when first seen; when there is no room
 * the longest idle entry goes */
static int app_get(const char *kind, const char *name)
{
	int i, old = 0;

	for (i = 0; i < napp; i++)
		if (!strcmp(apps[i].kind, kind) && !strcmp(apps[i].name, name))
			return i;
	if (napp >= MAX_APP) {
		for (i = 1; i < napp; i++)
			if (apps[i].seen < apps[old].seen)
				old = i;
		if (old == cur)
			cur = -1;
		i = old;
	} else
		i = napp++;
	snprintf(apps[i].kind, sizeof(apps[i].kind), "%s", kind);
	snprintf(apps[i].name, sizeof(apps[i].name), "%s", name);
	apps[i].act = apps[i].drop = apps[i].seen = 0;
	return i;
}

/* the interval that ended at now, prev its sample before: the seconds to
 * whoever was in front (standby with the screen dark), the drop to the
 * same when it was on the battery; a gap longer than two intervals (a
 * restart says nothing about who was in front) says nothing */
static void attribute(const struct samp *prev, long long now, int pct,
		      char pl, char sl)
{
	long long secs;
	int drop = 0, i;

	if (!prev || now - prev->on > 2 * INTERVAL || now <= prev->on)
		return;
	secs = now - prev->on;
	if (pl == 'b' && prev->pct >= 0 && pct >= 0) {
		drop = (prev->pct - pct) * 1000;
		if (drop < 0)
			drop = 0;	/* a rise is no use */
	}
	if (sl == 's')
		i = app_get("standby", "standby");
	else
		i = cur >= 0 ? cur : app_get(cur_kind, cur_name);
	apps[i].act += secs;
	apps[i].drop += drop;
	apps[i].seen = now;
}

/* /run/x7-battery.apps: the header, then kind name active_s drop_m
 * share_pct10 ago_s, the biggest drop first */
static void apps_write(long long now, int screen_on)
{
	static int ord[MAX_APP];
	char buf[2048];
	size_t o = 0;
	long long total = 0;
	int i, j, k, n = 0;

	/* idle past the span is not written (dead entries stay until
	 * app_get needs their room); whoever is in front now stays too */
	for (i = 0; i < napp; i++)
		if ((i == cur && screen_on) ||
		    (!screen_on && !strcmp(apps[i].kind, "standby")) ||
		    now - apps[i].seen <= SPAN) {
			ord[n++] = i;
			total += apps[i].drop;
		}
	/* the order batlog.c reads the lines in: biggest drop first, the
	 * name breaks the ties */
	for (i = 0; i < n - 1; i++)
		for (j = i + 1; j < n; j++)
			if (apps[ord[j]].drop > apps[ord[i]].drop ||
			    (apps[ord[j]].drop == apps[ord[i]].drop &&
			     strcmp(apps[ord[j]].name,
				    apps[ord[i]].name) < 0)) {
				k = ord[i];
				ord[i] = ord[j];
				ord[j] = k;
			}
	o += (size_t)snprintf(buf + o, sizeof(buf) - o,
			"v=1\nspan=%d\ntotal_m=%lld\n", SPAN, total);
	/* a line is at most 7 + 31 + 4 numbers of 11 + 6: 128 left is room */
	for (i = 0; i < n && o < sizeof(buf) - 128; i++) {
		struct app *a = &apps[ord[i]];
		long long ago = now - a->seen;
		int act, dr, sh;

		if ((ord[i] == cur && screen_on) ||
		    (!screen_on && !strcmp(a->kind, "standby")))
			ago = 0;	/* in front now */
		else if (ago < 0)
			ago = 0;
		act = a->act > 0x7fffffff ? 0x7fffffff : (int)a->act;
		dr = a->drop > 0x7fffffff ? 0x7fffffff : (int)a->drop;
		sh = total > 0 ? (int)(a->drop * 1000 / total) : 0;
		o += (size_t)snprintf(buf + o, sizeof(buf) - o,
				"%s %s %d %d %d %d\n", a->kind, a->name,
				act, dr, sh > 1000 ? 1000 : sh, (int)ago);
	}
	write_file(APPS_FILE, buf);
}

/* a sample and, with it, the interval before it to the apps file */
static void log_tick(long long now)
{
	struct plat_battery b;
	struct samp *prev;
	char pl, sl;

	if (plat_battery(&b) < 0 || b.pct < 0 || b.pct > 100)
		return;		/* no percent, no sample: again in 300 s */
	pl = b.charging > 0 ? 'c' : b.plugged > 0 && b.pct >= 99 ? 'f' : 'b';
	sl = screen_letter();
	prune(now);
	if (nsm >= MAX_SAMP)
		return;		/* cannot be after a prune, but stay sane */
	prev = nsm ? &sm[nsm - 1] : NULL;	/* after the prune: it moves */
	attribute(prev, now, b.pct, pl, sl);
	sm[nsm].on = now;
	sm[nsm].pct = (short)b.pct;
	sm[nsm].pl = pl;
	sm[nsm].sl = sl;
	nsm++;
	if (nsg)
		sg[nsg - 1].n++;
	log_write();
	apps_write(now, sl == 'o');
}

/* ------------------------------------------------------------ the API */

void hwmon_android_tick(void)
{
	static long long next_state, next_log;
	static int started;
	long long now = on_now();

	if (!started) {
		started = 1;
		next_state = next_log = now;
		log_read(now);		/* the run before keeps what it may */
		/* this run's segment: the ON time now, the wall clock only
		 * labels it */
		prune(now);
		/* room for this run's segment: a full log loses its oldest
		 * (sg[MAX_SEG] would land on nsg itself) */
		while (nsg >= MAX_SEG)
			drop_oldest();
		sg[nsg].on0 = now;
		sg[nsg].wall = (long long)time(NULL);
		sg[nsg].first = nsm;
		sg[nsg].n = 0;
		nsg++;
	}
	if (now < next_state && now < next_log)
		return;		/* nothing due: the cheap way out */
	if (now >= next_state) {
		next_state = now + STATE_EVERY;
		state_tick(now);
	}
	if (now >= next_log) {
		next_log = now + INTERVAL;
		log_tick(now);
	}
}

void hwmon_android_front(const char *kind, const char *name)
{
	int i;

	snprintf(cur_kind, sizeof(cur_kind), "%s", kind ? kind : "menu");
	snprintf(cur_name, sizeof(cur_name), "%s", name ? name : "menu");
	i = app_get(cur_kind, cur_name);
	cur = i;
	if (i >= 0)
		apps[i].seen = on_now();
}

void hwmon_android_flush(void)
{
	if (!have_b && !nsm)
		return;
	if (have_b)
		state_write(&last_b, last_left, last_full);
	if (nsm)
		log_write();
	apps_write(on_now(), screen_letter() == 'o');
}
