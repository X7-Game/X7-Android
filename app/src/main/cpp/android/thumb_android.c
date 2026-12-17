// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * thumb_android - thumb.h on Android: the small pictures of Storage >
 * Photos, the Ports' art and the game panel's picture, without the
 * console's x7-thumb program (which is not there: the console's decoder
 * runs in a process of its own because the console's frontend is root;
 * on Android the app is its own sandbox).
 *
 * Android decodes (BitmapFactory, image_android.c) on a worker thread of
 * this file's, so the frame loop never waits: thumb_start() hands it the
 * file and returns, thumb_poll() takes the answer when it is there. One
 * picture at a time, as thumb.h says: a new start drops the one being
 * made (its answer is thrown away when it comes). The picture is cropped
 * to the frame's shape (THUMB_W x THUMB_H), a transparent one laid over
 * the colour thumb_start_bg() was given.
 */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "image_android.h"
#include "thumb.h"

static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cv = PTHREAD_COND_INITIALIZER;
static int worker_up;

/* the request waiting for the worker */
static int want;
static char want_path[1024];
static uint16_t want_bg;
static unsigned want_job;

/* the picture the pages wait for (0 none), and the last answer */
static unsigned jobs, cur_job, done_job;
static int done_ok;
static struct thumb done_t;

static void *worker(void *arg)
{
	(void)arg;
	for (;;) {
		char path[sizeof(want_path)];
		uint16_t bg, *px = NULL;
		unsigned job;
		int w = 0, h = 0, ok;

		pthread_mutex_lock(&mu);
		while (!want)
			pthread_cond_wait(&cv, &mu);
		want = 0;
		memcpy(path, want_path, sizeof(path));
		bg = want_bg;
		job = want_job;
		pthread_mutex_unlock(&mu);

		ok = image_android_label(path, (float)THUMB_W / THUMB_H, bg, 0,
					 &px, &w, &h) == 0 && px &&
		     w > 0 && h > 0 && w <= THUMB_W && h <= THUMB_H;

		pthread_mutex_lock(&mu);
		if (job == cur_job) {	/* still wanted */
			done_job = job;
			done_ok = ok;
			if (ok) {
				done_t.w = w;
				done_t.h = h;
				memcpy(done_t.px, px,
				       (size_t)w * h * sizeof(uint16_t));
			}
		}
		pthread_mutex_unlock(&mu);
		free(px);
	}
	return NULL;
}

int thumb_start_bg(const char *helper, const char *root, const char *rel,
		   int bg)
{
	char path[sizeof(want_path)];
	struct stat st;

	(void)helper;
	if (!root || !rel || !rel[0] || rel[0] == '/' || strstr(rel, ".."))
		return -1;
	if (snprintf(path, sizeof(path), "%s/%s", root, rel) >=
	    (int)sizeof(path))
		return -1;
	if (stat(path, &st) || !S_ISREG(st.st_mode) || st.st_size <= 0 ||
	    (unsigned long long)st.st_size > THUMB_FILE_MAX)
		return -1;
	pthread_mutex_lock(&mu);
	if (!worker_up) {
		pthread_t t;

		if (pthread_create(&t, NULL, worker, NULL)) {
			pthread_mutex_unlock(&mu);
			return -1;
		}
		pthread_detach(t);
		worker_up = 1;
	}
	cur_job = ++jobs ? jobs : ++jobs;	/* never 0 */
	memcpy(want_path, path, sizeof(want_path));
	want_bg = bg < 0 ? 0 :
		  (uint16_t)((((bg >> 16) & 0xF8) << 8) |
			     (((bg >> 8) & 0xFC) << 3) | ((bg & 0xFF) >> 3));
	want_job = cur_job;
	want = 1;
	pthread_cond_signal(&cv);
	pthread_mutex_unlock(&mu);
	return 0;
}

int thumb_start(const char *helper, const char *root, const char *rel)
{
	return thumb_start_bg(helper, root, rel, -1);
}

int thumb_poll(struct thumb *out)
{
	int rc = THUMB_WAIT;

	pthread_mutex_lock(&mu);
	if (!cur_job) {
		rc = THUMB_FAIL;
	} else if (done_job == cur_job) {
		rc = done_ok ? THUMB_DONE : THUMB_FAIL;
		if (rc == THUMB_DONE && out) {
			out->w = done_t.w;
			out->h = done_t.h;
			memcpy(out->px, done_t.px,
			       (size_t)done_t.w * done_t.h * sizeof(uint16_t));
		}
		cur_job = 0;
	}
	pthread_mutex_unlock(&mu);
	return rc;
}

void thumb_cancel(void)
{
	pthread_mutex_lock(&mu);
	cur_job = 0;
	want = 0;
	pthread_mutex_unlock(&mu);
}

int thumb_busy(void)
{
	int b;

	pthread_mutex_lock(&mu);
	b = cur_job != 0;
	pthread_mutex_unlock(&mu);
	return b;
}

unsigned thumb_job(void)
{
	unsigned j;

	pthread_mutex_lock(&mu);
	j = cur_job;
	pthread_mutex_unlock(&mu);
	return j;
}

void thumb_reap(int wait)
{
	(void)wait;	/* no processes here */
}
