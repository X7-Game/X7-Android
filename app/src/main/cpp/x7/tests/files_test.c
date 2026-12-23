// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * The File Manager's moves and copies (fileops.c) while somebody else writes:
 * on a phone the camera and the downloads go on. A move takes away only what
 * it has copied, and no file that came meanwhile is written over. Built and
 * run by files_test.sh on a PC.
 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "../fileops.h"

static int failed;

static void check(int ok, const char *what)
{
	printf("%s %s\n", ok ? "PASS" : "FAIL", what);
	failed += !ok;
}

static void put(const char *path, const char *text, const char *mode)
{
	FILE *f = fopen(path, mode);

	if (!f) {
		perror(path);
		exit(2);
	}
	fputs(text, f);
	fclose(f);
}

static int is(const char *path, const char *want)
{
	char b[200];
	FILE *f = fopen(path, "r");
	size_t n;

	if (!f)
		return 0;
	n = fread(b, 1, sizeof(b) - 1, f);
	b[n] = 0;
	fclose(f);
	return !strcmp(b, want);
}

/* ---------------------------------------------------- the other program */

static const char *when;	/* does its work while this is copied */
static void (*work)(void);
static int steps, errors, last;

static int step(void *ctx, const char *name, unsigned long long done,
		unsigned long long total)
{
	(void)ctx;
	(void)done;
	/* (total 0: it is counted. The first step of a file is before it is
	 * looked for in the destination, the second when its bytes are read) */
	if (total && work && !strcmp(name, when) && ++steps == 2) {
		void (*w)(void) = work;

		work = NULL;
		w();
	}
	return 0;
}

static int merge(void *ctx, const char *path, int is_dir)
{
	(void)ctx;
	(void)path;
	return is_dir ? FO_REPLACE : FO_SKIP;
}

static int error(void *ctx, const char *path, int err)
{
	(void)ctx;
	printf("     %s: %d\n", path, err);
	errors++;
	last = err;
	return FO_SKIP;
}

static const struct fo_hooks hooks = { step, merge, error, NULL };

/* from/Tree with a/1, a/2 and b/3; to/Tree is there already, so a move
 * copies and then deletes, as it does from the storage to a card */
static void tree(void)
{
	if (system("rm -rf from to && mkdir -p from/Tree/a from/Tree/b to/Tree"))
		exit(2);
	put("from/Tree/a/1", "one", "w");
	put("from/Tree/a/2", "two", "w");
	put("from/Tree/b/3", "three", "w");
	steps = errors = last = 0;
	when = NULL;
	work = NULL;
}

static int move(const char *at, void (*w)(void))
{
	struct fo_stats st;

	when = at;
	work = w;
	return fo_move("from", "Tree", "to", &hooks, &st);
}

static void adds(void) { put("from/Tree/a/new", "a photo", "w"); }
static void grows(void) { put("from/Tree/a/1", " and more", "a"); }
static void adds_dir(void)
{
	mkdir("from/Tree/later", 0755);
	put("from/Tree/later/4", "four", "w");
}

/* as long as it was, another time */
static void rewrites(void)
{
	struct timespec ts[2] = { { 0, UTIME_OMIT }, { 1700000000, 0 } };

	put("from/Tree/a/1", "ONE", "w");
	utimensat(AT_FDCWD, "from/Tree/a/1", ts, 0);
}

static void theirs(void) { put("to/big", "theirs", "w"); }
static void theirs_in(void) { put("to/Tree/big", "theirs", "w"); }

static void test_move(void)
{
	tree();
	check(move(NULL, NULL) == FO_DONE && !errors &&
	      access("from/Tree", F_OK) && is("to/Tree/a/1", "one") &&
	      is("to/Tree/a/2", "two") && is("to/Tree/b/3", "three"),
	      "a move of a folder: all of it there, nothing left");

	tree();
	check(move("Tree/b/3", adds) == FO_PARTLY && errors == 1,
	      "a file is added to a folder that is copied already: told");
	check(is("from/Tree/a/new", "a photo"), "... it stays");
	check(access("from/Tree/a/1", F_OK) && access("from/Tree/a/2", F_OK) &&
	      access("from/Tree/b", F_OK) && is("to/Tree/b/3", "three"),
	      "... what was copied went");

	tree();
	check(move("Tree/b/3", adds_dir) == FO_PARTLY,
	      "a folder is added: told");
	check(is("from/Tree/later/4", "four"), "... it stays");

	tree();
	check(move("Tree/b/3", grows) == FO_PARTLY && errors == 1,
	      "a file grows after it was copied: told");
	check(is("from/Tree/a/1", "one and more"), "... all of it stays");

	tree();
	check(move("Tree/b/3", rewrites) == FO_PARTLY && errors == 1,
	      "a file is written anew, as long as it was: told");
	check(is("from/Tree/a/1", "ONE"), "... the new one stays");
}

/* a name that comes into the destination while the file is on its way */
static void test_name(void)
{
	struct fo_stats st;

	tree();
	put("from/big", "ours", "w");
	when = "big";
	work = theirs;
	check(fo_copy("from", "big", "to", &hooks, &st) == FO_PARTLY &&
	      last == EEXIST, "a copy meets a new file of its name: told");
	check(is("to/big", "theirs"), "... it is not written over");

	tree();
	put("from/Tree/big", "ours", "w");
	when = "Tree/big";
	work = theirs_in;
	check(fo_move("from", "Tree", "to", &hooks, &st) == FO_PARTLY &&
	      last == EEXIST && is("to/Tree/big", "theirs"),
	      "a move meets one: told, and not written over");
	check(is("from/Tree/big", "ours") && is("from/Tree/a/1", "one"),
	      "... nothing of the source goes");

	tree();
	put("from/Tree/big", "ours", "w");
	check(fo_move("from", "Tree", "to", &hooks, &st) == FO_DONE &&
	      is("to/Tree/big", "ours"), "without one it goes as ever");
}

int main(int argc, char **argv)
{
	setvbuf(stdout, NULL, _IONBF, 0);
	if (argc < 2 || chdir(argv[1]))
		return 2;
	test_move();
	test_name();
	printf("%s\n", failed ? "FAILED" : "all passed");
	return !!failed;
}