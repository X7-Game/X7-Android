// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * The BIOS Checklist as X7 Android has it (bioscheck.c): its table
 * (tools/android/bios.tsv) against systems.txt, and the rules of its own:
 * the rows of the emulator in use, RetroArch's folder before the games'
 * storage, a system's folder under another name. Built and run by
 * bios_test.sh on a PC.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "bioscheck.h"
#include "games.h"
#include "main.h"
#include "plat.h"
#include "settings.h"

static char dir[] = "/tmp/x7bios.XXXXXX";
static int failed;

static void check(int ok, const char *what)
{
	printf("%s %s\n", ok ? "PASS" : "FAIL", what);
	failed += !ok;
}

/* ------------------------------------------------- what the app has */

static struct gsystem sys[G_MAX_SYSTEMS];
static char ids[G_MAX_SYSTEMS][96];	/* "a,b": the folder's names */
static int nsys;
static const char *chosen_sys, *chosen;	/* the emulator the user chose */

const struct gsystem *games_sys_folder(const char *folder)
{
	int i;

	for (i = 0; i < nsys; i++)
		if (!strcmp(sys[i].folder, folder))
			return &sys[i];
	return NULL;
}

const char *settings_get(const char *s, const char *entry, const char *key)
{
	(void)entry;
	(void)key;
	return chosen && !strcmp(s, chosen_sys) ? chosen : NULL;
}

/* /share is <dir>/card, the internal storage <dir>/internal */
void path_of(char *dst, size_t n, const char *path)
{
	snprintf(dst, n, "%s/card%s", dir, path + strlen("/share"));
}

int plat_volumes(char paths[][128], int max)
{
	(void)max;
	snprintf(paths[0], 128, "%s/internal", dir);
	return 1;
}

long long now_ms(void)
{
	struct timespec t;

	clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec * 1000LL + t.tv_nsec / 1000000;
}

/* systems.txt as games_init() reads it, every emulator installed */
static void read_systems(const char *path)
{
	char line[512], names[96], emus[256], *t, *save;
	int used, i;
	FILE *f = fopen(path, "r");

	if (!f)
		exit(2);
	while (fgets(line, sizeof(line), f) && nsys < G_MAX_SYSTEMS) {
		struct gsystem *s = &sys[nsys];

		if (line[0] == '#' ||
		    sscanf(line, "%95s %255s %n", names, emus, &used) < 2)
			continue;
		line[strcspn(line, "\n")] = 0;
		names[strcspn(names, "@")] = 0;
		for (i = 0; names[i]; i++)
			ids[nsys][i] = names[i] == '|' ? ',' : names[i];
		names[strcspn(names, "|")] = 0;
		snprintf(s->folder, sizeof(s->folder), "%.31s", names);
		snprintf(s->name, sizeof(s->name), "%.63s", line + used);
		for (t = strtok_r(emus, ",", &save); t && s->nemu < G_MAX_EMU;
		     t = strtok_r(NULL, ",", &save))
			snprintf(s->emu[s->nemu++], sizeof(s->emu[0]), "%.31s", t);
		nsys++;
	}
	fclose(f);
}

static int has_core(const struct gsystem *s, const char *core)
{
	int i;

	for (i = 0; i < s->nemu; i++)
		if (!strncmp(s->emu[i], "ra:", 3) && !strcmp(s->emu[i] + 3, core))
			return 1;
	return 0;
}

/* ------------------------------------------------------- the table */

/* every row: ten columns that fit, a system and cores of systems.txt; a
 * system's rows together */
static void check_table(const char *path)
{
	static const int room[9] = { BIOS_GROUP_MAX, BIOS_NAME_MAX,
		BIOS_PATH_MAX, 16, BIOS_GROUP_MAX, 33, BIOS_LABEL_MAX,
		BIOS_SOURCE_MAX, BIOS_NOTE_MAX };
	char line[1024], *col[10], *p, *save, done[G_MAX_SYSTEMS] = "";
	int n = 0, rows = 0, bad = 0, last = -1, i, k;
	FILE *f = fopen(path, "r");

	if (!f)
		exit(2);
	while (fgets(line, sizeof(line), f)) {
		int wrong = !strchr(line, '\n');

		n++;
		line[strcspn(line, "\n")] = 0;
		if (line[0] == '#' || !line[0])
			continue;
		rows++;
		for (k = 0, p = line; p && k < 10; k++) {
			col[k] = p;
			p = strchr(p, '\t');
			if (p)
				*p++ = 0;
		}
		if (k != 10 || p || wrong) {
			printf("     line %d: %d columns\n", n, k);
			bad++;
			continue;
		}
		for (k = 0; k < 9; k++)
			wrong |= !col[k][0] || strlen(col[k]) >= (size_t)room[k];
		for (i = 0; i < nsys; i++)
			if (!strcmp(ids[i], col[0]))
				break;
		wrong |= i == nsys || strcmp(sys[i].name, col[1]) ||
			 (i != last && done[i]++);
		last = i;
		wrong |= strncmp(col[2], "bios/", 5) && strncmp(col[2], "roms/", 5);
		wrong |= strcmp(col[3], "required") && strcmp(col[3], "optional") &&
			 strcmp(col[3], "option-only");
		wrong |= strcmp(col[5], "-") &&
			 (strlen(col[5]) != 32 ||
			  strspn(col[5], "0123456789abcdef") != 32);
		for (p = strtok_r(col[9], ",", &save); p && i < nsys;
		     p = strtok_r(NULL, ",", &save))
			wrong |= !has_core(&sys[i], p);
		if (wrong)
			printf("     line %d: %s %s\n", n, col[0], col[2]);
		bad += wrong;
	}
	fclose(f);
	printf("     %d rows\n", rows);
	check(rows > 200 && !bad, "every row fits systems.txt");
}

/* No row is lost to a full table, whichever core the systems use: the
 * k-th core of every system at once, the rest without rows */
static void check_room(const char *path)
{
	static struct bios b;
	int i, k, most_sys = 0, most_files = 0, most_dumps = 0, none = 0;
	char was[G_MAX_SYSTEMS][32];

	for (i = 0; i < nsys; i++)
		snprintf(was[i], sizeof(was[i]), "%s", sys[i].emu[0]);
	for (k = 0; k < G_MAX_EMU; k++) {
		for (i = 0; i < nsys; i++)
			snprintf(sys[i].emu[0], sizeof(sys[i].emu[0]), "%s",
				 k == 0 ? was[i] : k < sys[i].nemu ?
				 sys[i].emu[k] : "sa:none");
		if (bios_load(&b, path))
			exit(2);
		most_sys = b.nsys > most_sys ? b.nsys : most_sys;
		most_files = b.nfiles > most_files ? b.nfiles : most_files;
		most_dumps = b.ndumps > most_dumps ? b.ndumps : most_dumps;
		for (i = 0; i < b.nsys; i++)
			none += !b.sys[i].nfiles;
	}
	for (i = 0; i < nsys; i++)
		snprintf(sys[i].emu[0], sizeof(sys[i].emu[0]), "%s", was[i]);
	printf("     at most %d systems, %d files, %d dumps\n", most_sys,
	       most_files, most_dumps);
	check(!none && most_sys < BIOS_MAX_SYS && most_files < BIOS_MAX_FILES &&
	      most_dumps < BIOS_MAX_DUMPS, "the table has room for them all");
}

/* ------------------------------------------------------- the rules */

static void put(const char *rel, const char *text)
{
	char path[600], *p;
	FILE *f;

	snprintf(path, sizeof(path), "%s/%s", dir, rel);
	for (p = path + strlen(dir) + 1; (p = strchr(p, '/')); p++) {
		*p = 0;
		mkdir(path, 0700);
		*p = '/';
	}
	f = fopen(path, "w");
	if (!f || fputs(text, f) < 0 || fclose(f))
		exit(2);
}

/* "hello" and "world" */
#define HELLO	"5d41402abc4b2a76b9719d911017c592"
#define WORLD	"7d793037a0760186574b0282f2f435e7"

static const char table[] =
	"# a comment\n"
	"nes,famicom\tNES\tbios/a.rom\trequired\t-\t" HELLO "\tA\tme\t-\tfceumm\n"
	"nes,famicom\tNES\tbios/a.rom\trequired\t-\t" WORLD "\tB\tme\t-\tfceumm\n"
	"nes,famicom\tNES\tbios/sub/c.rom\toptional\t-\t-\tC\tme\t-\tfceumm,mesen\n"
	"nes,famicom\tNES\tbios/m.rom\trequired\t-\t" HELLO "\tM\tme\t-\tmesen\n"
	"mame,arcade\tArcade\troms/mame/z.zip\trequired\tz\t-\tZ\tme\t-\tfbneo\n"
	"mame,arcade\tArcade\tbios/z.zip\trequired\tz\t-\tZ\tme\t-\tfbneo\n"
	"saturn\tSaturn\tbios/us.bin\trequired\tregion:USA,Europe\t" HELLO
		"\tU\tme\t-\tbeetle\n"
	"saturn\tSaturn\tbios/jp.bin\trequired\tregion:Japan\t" HELLO
		"\tJ\tme\t-\tbeetle\n"
	"psx\tPlayStation\tbios/p.bin\trequired\t-\t" HELLO "\tP\tme\t-\tswan\n"
	"ps\tMinis\tbios/p.bin\trequired\t-\t" HELLO "\tP\tme\t-\tswan\n"
	"gone\tNot here\tbios/g.bin\trequired\t-\t-\tG\tme\t-\tfceumm\n";

static const struct bios_file *file(const struct bios *b, const char *path)
{
	int i;

	for (i = 0; i < b->nfiles; i++)
		if (!strcmp(b->files[i].path, path))
			return &b->files[i];
	return NULL;
}

static int shown(const struct bios *b, const char *path, const char *want)
{
	const struct bios_file *f = file(b, path);
	char buf[BIOS_PATH_MAX + 20];

	return f && !strcmp(bios_shown_path(f, buf, sizeof(buf)), want);
}

static int state(const struct bios *b, const char *path)
{
	const struct bios_file *f = file(b, path);

	return f ? f->state : -1;
}

static void look(struct bios *b, const char *path)
{
	if (bios_load(b, path) || bios_scan(b))
		exit(2);
	while (bios_step(b, 5))
		;
}

static void one(const char *folder, const char *emus)
{
	struct gsystem *s = &sys[nsys++];
	char list[128], *t, *save;

	memset(s, 0, sizeof(*s));
	snprintf(s->folder, sizeof(s->folder), "%s", folder);
	snprintf(list, sizeof(list), "%s", emus);
	for (t = strtok_r(list, ",", &save); t; t = strtok_r(NULL, ",", &save))
		snprintf(s->emu[s->nemu++], sizeof(s->emu[0]), "%.31s", t);
	s->ngames = 1;
}

static void check_rules(void)
{
	static struct bios b;
	char tsv[600], regions[64];
	int s;

	nsys = 0;
	one("famicom", "ra:fceumm,ra:mesen");	/* the second of its names */
	one("arcade", "ra:fbneo");
	one("saturn", "ra:beetle");
	one("psx", "sa:duckstation,ra:swan");
	one("ps", "sa:duckstation,ra:swan");
	put("table.tsv", table);
	snprintf(tsv, sizeof(tsv), "%s/table.tsv", dir);

	look(&b, tsv);
	check(b.nsys == 3 && b.nfiles == 6, "only the emulators in use have rows");
	check(file(&b, "bios/m.rom") == NULL && file(&b, "bios/p.bin") == NULL,
	      "another core's file, a standalone emulator's: left out");
	check(b.files[0].ndumps == 2 && b.sys[0].nfiles == 2,
	      "a system with two folder names is one system");
	check(state(&b, "bios/a.rom") == BIOS_MISSING &&
	      shown(&b, "bios/a.rom", "RetroArch/system/a.rom"),
	      "a missing file: where RetroArch looks for it");
	check(bios_has_games(&b, 0), "its games are found by any of its names");
	s = bios_system_uncovered(&b, 2, regions, sizeof(regions));
	check(s && !strcmp(regions, "USA,Europe,Japan"), "regions not covered");

	put("card/bios/a.rom", "hello");
	put("card/bios/Sub/C.ROM", "anything");
	put("card/roms/arcade/z.zip", "PK");
	put("internal/RetroArch/system/us.bin", "hello");
	look(&b, tsv);
	check(state(&b, "bios/a.rom") == BIOS_OK &&
	      shown(&b, "bios/a.rom", "bios/a.rom"),
	      "beside the games: found there");
	check(state(&b, "bios/sub/c.rom") == BIOS_FOUND_UNCHECKED,
	      "in a sub-folder, another case");
	check(bios_system_status(&b, 0) == BIOS_SUM_GOOD, "that system is good");
	check(state(&b, "roms/arcade/z.zip") == BIOS_FOUND_UNCHECKED &&
	      bios_system_status(&b, 1) == BIOS_SUM_GOOD,
	      "beside the games, the folder's own name; one of two is enough");
	s = bios_system_uncovered(&b, 2, regions, sizeof(regions));
	check(state(&b, "bios/us.bin") == BIOS_OK &&
	      bios_system_status(&b, 2) == BIOS_SUM_GOOD && s &&
	      !strcmp(regions, "Japan"), "one file for two regions");

	put("internal/RetroArch/system/a.rom", "damaged");
	look(&b, tsv);
	check(state(&b, "bios/a.rom") == BIOS_WRONG &&
	      shown(&b, "bios/a.rom", "RetroArch/system/a.rom"),
	      "RetroArch's own folder comes first, right or wrong");
	put("internal/RetroArch/system/a.rom", "world");
	look(&b, tsv);
	check(state(&b, "bios/a.rom") == BIOS_OK &&
	      !strcmp(file(&b, "bios/a.rom")->matched, "B"), "the second dump");
	put("card/roms/bios/jp.bin", "hello");
	look(&b, tsv);
	check(state(&b, "bios/jp.bin") == BIOS_OK &&
	      shown(&b, "bios/jp.bin", "roms/bios/jp.bin"),
	      "in the games' folder: found there");

	if (bios_load(&b, tsv) || bios_scan(&b))
		exit(2);
	check(!bios_busy(&b) && state(&b, "bios/a.rom") == BIOS_OK,
	      "read again: nothing is hashed twice");

	chosen_sys = "famicom";
	chosen = "ra:mesen";
	look(&b, tsv);
	check(state(&b, "bios/m.rom") == BIOS_MISSING && !file(&b, "bios/a.rom") &&
	      state(&b, "bios/sub/c.rom") == BIOS_FOUND_UNCHECKED,
	      "another core chosen: its files");
	chosen = "ra:gone";
	look(&b, tsv);
	check(file(&b, "bios/a.rom") != NULL,
	      "a core that is not there any more: the first one's");
	chosen_sys = "psx";
	chosen = "ra:swan";
	look(&b, tsv);
	check(b.nsys == 4 && state(&b, "bios/p.bin") == BIOS_MISSING,
	      "RetroArch chosen over a standalone emulator");
	chosen = NULL;
	snprintf(sys[3].emu[0], sizeof(sys[3].emu[0]), "ra:swan");
	snprintf(sys[4].emu[0], sizeof(sys[4].emu[0]), "ra:swan");
	look(&b, tsv);
	check(b.nsys == 5 && b.sys[3].nfiles == 1 && b.sys[4].nfiles == 1,
	      "two systems with the same file have a row each");
}

int main(int argc, char **argv)
{
	if (argc != 3 || !mkdtemp(dir))
		return 2;
	read_systems(argv[1]);
	check_table(argv[2]);
	check_room(argv[2]);
	check_rules();
	printf("%d failed\n", failed);
	return failed ? 1 : 0;
}
