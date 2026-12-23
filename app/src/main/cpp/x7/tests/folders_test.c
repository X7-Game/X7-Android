// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * What X7 Android makes of folders, and what Delete takes with them: the
 * folders of a program's own files (games.c dir_start()), a folder the scan
 * did not see all of, and the photos and videos in Android's own folders
 * (storscan.c). The real games.c on a made-up card; what it asks of the rest
 * of the app is answered below. Built and run by folders_test.sh on a PC.
 */
#include "../games.c"

#include "../storscan.h"

static char dir[] = "/tmp/x7folders.XXXXXX";
static int failed;

static void check(int ok, const char *what)
{
	printf("%s %s\n", ok ? "PASS" : "FAIL", what);
	failed += !ok;
}

/* ------------------------------------------------- the rest of the app */

struct label_slot lslot[LABELS];

void plat_path(char *dst, size_t n, const char *path)
{
	snprintf(dst, n, "%s%s", dir, path);
}

int emu_android_installed(const char *token) { (void)token; return 1; }
int arcadedb_apply_folder(const char *f, struct ggame *g, int n) { (void)f; (void)g; (void)n; return 0; }
void colors_invalidate(void) { }
void x7f_free(struct x7_folder *f) { (void)f; }
int x7f_load(const char *p, struct x7_folder *f) { (void)p; (void)f; return -1; }
void x7s_free(struct x7_system *s) { (void)s; }
int x7s_load(const char *p, struct x7_system *s) { (void)p; (void)s; return -1; }
void apply_gamelist(const char *b, struct ggame *g, int n) { (void)b; (void)g; (void)n; }
int gamelist_remove_entry(const char *f, const char *e) { (void)f; (void)e; return 0; }
int gamelist_remove_exact(const char *f, const char *e) { (void)f; (void)e; return 0; }
int gamelist_set_name(const char *f, const char *e, const char *r, const char *n) { (void)f; (void)e; (void)r; (void)n; return 0; }
char *gl_squeeze(char *s) { return s; }
char *gl_trim(char *s) { return s; }
void set_name(struct ggame *g, const char *name) { snprintf(g->name, sizeof(g->name), "%s", name); }
void gmeta_clear(struct gmeta *m) { (void)m; }
int gmeta_hiding(void) { return 0; }
int gmeta_keep_shown(struct ggame *g, int n) { (void)g; return n; }
int i18n_current(void) { return 0; }
const char *i18n_tr(const char *key) { return key; }
void labels_preview_drop(int si) { (void)si; }
int ports_is(const char *folder) { (void)folder; return 0; }
int ports_scan(const char *base, struct ggame **out) { (void)base; (void)out; return 0; }
int positions_clear(const char *f, const char *e) { (void)f; (void)e; return 0; }
int sec_child_on(void) { return 0; }
int sec_game_visible(const char *f, const char *e) { (void)f; (void)e; return 1; }
int settings_drop_entry(const char *s, const char *e) { (void)s; (void)e; return 0; }
const char *settings_get_own(const char *s, const char *e, const char *k) { (void)s; (void)e; (void)k; return NULL; }
int settings_set(const char *s, const char *e, const char *k, const char *v) { (void)s; (void)e; (void)k; (void)v; return 0; }
void set_toast(const char *msg) { (void)msg; }

/* -------------------------------------------------------- the made-up card */

/* a file of the card, and the folders it is in. A sheet names the track, a
 * playlist the two discs, that are called as it is: D.cue D.bin, D.m3u D1.cue
 * and D2.cue */
static void put(const char *path)
{
	const char *b = strrchr(path, '/') + 1;
	int l = (int)strcspn(b, ".");
	char full[700], *p;
	FILE *f;

	snprintf(full, sizeof(full), "%s/share/%s", dir, path);
	for (p = full + strlen(dir) + 1; (p = strchr(p, '/')); *p++ = '/') {
		*p = 0;
		mkdir(full, 0755);
	}
	f = fopen(full, "w");
	if (!f) {
		perror(full);
		exit(2);
	}
	if (ext_is(path, "cue"))
		fprintf(f, "FILE \"%.*s.bin\" BINARY\r\n", l, b);
	else if (ext_is(path, "m3u"))
		fprintf(f, "%.*s1.cue\r\n%.*s2.cue\r\n", l, b, l, b);
	else
		fputs("x", f);
	fclose(f);
}

static int there(const char *path)
{
	char full[700];
	struct stat st;

	snprintf(full, sizeof(full), "%s/share/%s", dir, path);
	return !lstat(full, &st);
}

static int sys_of(const char *folder)
{
	int i;

	for (i = 0; i < games_nshown(); i++)
		if (!strcmp(games_get(i)->folder, folder))
			return i;
	return -1;
}

static int entry_of(const char *folder, const char *name)
{
	int i = sys_of(folder), n = 0, g;
	const struct ggame *l = i < 0 ? NULL : games_list(i, &n);

	for (g = 0; l && g < n; g++)
		if (!strcmp(l[g].name, name))
			return g;
	return -1;
}

/* the entries on the system's page: "Action/ Keen", folders with a slash */
static void lists_as(const char *folder, const char *in, const char *want)
{
	char got[600] = "", what[1400];
	int i = sys_of(folder), n = 0, g;
	const struct ggame *l;

	if (i >= 0) {
		games_dir_top(i);
		if (*in)
			games_dir_open(i, entry_of(folder, in));
	}
	l = i < 0 ? NULL : games_list(i, &n);
	for (g = 0; l && g < n; g++)
		snprintf(got + strlen(got), sizeof(got) - strlen(got),
			 "%s%s%s", g ? ", " : "", l[g].name,
			 l[g].dir ? "/" : "");
	snprintf(what, sizeof(what), "%s%s%s: %s", folder, *in ? "/" : "", in,
		 got);
	check(!strcmp(got, want), what);
	if (strcmp(got, want))
		printf("     wanted: %s\n", want);
}

/* the file that starts the game <name> of the page as it is */
static void starts_by(const char *folder, const char *name, const char *want)
{
	int i = sys_of(folder), g = entry_of(folder, name), n;
	const char *f = g < 0 ? "(no such game)" : games_list(i, &n)[g].file;
	size_t l = strlen(f), w = strlen(want);
	char what[1400];

	snprintf(what, sizeof(what), "%s starts by %s", name, want);
	check(l >= w && !strcmp(f + l - w, want), what);
	if (l < w || strcmp(f + l - w, want))
		printf("     it is %s\n", f);
}

/* Delete on the game <name>: kind, what games_delete_game() says */
static void deletes(const char *folder, const char *name, int kind, int rc)
{
	struct games_del d = { .i = sys_of(folder), .name = name };
	char what[400];
	int k, r;

	d.g = entry_of(folder, name);
	k = games_delete_kind(d.i, d.g);
	r = games_delete_game(&d);
	snprintf(what, sizeof(what), "delete %s: kind %d, result %d", name, k, r);
	check(d.g >= 0 && k == kind && r == rc, what);
}

static void systems(const char *from)
{
	char full[400], line[512];
	FILE *a = fopen(from, "r"), *b;

	snprintf(full, sizeof(full), "%s/usr", dir);
	mkdir(full, 0755);
	strcat(full, "/share");
	mkdir(full, 0755);
	strcat(full, "/x7game");
	mkdir(full, 0755);
	strcat(full, "/systems.txt");
	b = fopen(full, "w");
	if (!a || !b)
		exit(2);
	while (fgets(line, sizeof(line), a))
		fputs(line, b);
	fclose(a);
	fclose(b);
}

/* ------------------------------------------------------------- the tests */

static void test_programs(void)
{
	static const char *const files[] = {
		/* a DOS game, with folders of its own */
		"Keen/KEEN4E.EXE", "Keen/README.TXT", "Keen/GFX/A.DAT",
		"Disc/game.cue", "Disc/game.bin", "Disc/dosbox.conf",
		/* nothing tells what starts it: still one game */
		"Data/GAME.DAT", "Data/GFX/A.DAT",
		/* archives with a program are the program's */
		"Doom/DOOM.EXE", "Doom/maps1.zip", "Doom/maps2.zip",
		"One/A.zip", "One/notes.doc",
		/* folders that sort games, a stray file beside them */
		"Action/notes.doc", "Action/Quake/QUAKE.EXE",
		"Action/Rise of the Triad/ROTT.EXE",
		"Packs/A.zip", "Packs/B.zip", "Packs/C.rar",
		"Mixed/A.zip", "Mixed/B.zip", "Mixed/notes.doc",
		"Both/A.zip", "Both/notes.doc", "Both/Blood/BLOOD.EXE",
	};
	char path[200];
	size_t i;

	for (i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
		snprintf(path, sizeof(path), "roms/dos/%s", files[i]);
		put(path);
	}
	put("roms/ps3/Demon.ps3/PS3_DISC.SFB");
	put("roms/ps3/Demon.ps3/PS3_GAME/PARAM.SFO");
	put("roms/ps3/Demon.ps3/PS3_GAME/USRDIR/EBOOT.BIN");
	put("roms/ps3/Demon.ps3/PS3_UPDATE/PS3UPDAT.PUP");
	/* a DOS program there is nothing ScummVM starts */
	put("roms/scummvm/Riven/a_data.mhk");
	put("roms/scummvm/Riven/CD1/RIVEN.EXE");
	put("roms/scummvm/Riven/CD2/SETUP.EXE");
	put("roms/scummvm/Lucas/info.doc");
	put("roms/scummvm/Lucas/Loom/loom.scummvm");
	put("roms/scummvm/Lucas/Loom/000.LFL");
	put("roms/scummvm/Lucas/Tentacle/tentacle.svm");
	put("roms/easyrpg/Yume/RPG_RT.ldb");
	put("roms/easyrpg/Yume/RPG_RT.exe");
	put("roms/easyrpg/Yume/Map/m.lmu");
	put("roms/easyrpg/Fan games/list.doc");
	put("roms/easyrpg/Fan games/A/RPG_RT.ldb");
	put("roms/easyrpg/Fan games/B/RPG_RT.ldb");
	games_init();

	lists_as("dos", "", "Action/, Both/, Mixed/, Packs/, "
		 "Data, Disc, Doom, Keen, One");
	starts_by("dos", "Keen", "/Keen/KEEN4E.EXE");
	starts_by("dos", "Disc", "/Disc/game.cue");
	starts_by("dos", "Data", "/Data/GAME.DAT");
	starts_by("dos", "Doom", "/Doom/DOOM.EXE");
	starts_by("dos", "One", "/One/A.zip");
	lists_as("dos", "Packs", "A, B, C");
	lists_as("dos", "Mixed", "A, B, notes");
	lists_as("dos", "Both", "A, Blood, notes");
	lists_as("dos", "Action", "notes, Quake, Rise of the Triad");
	starts_by("dos", "Quake", "/Action/Quake/QUAKE.EXE");
	check(games_own_folders(sys_of("dos")) &&
	      games_own_folders(sys_of("ps3")), "games_own_folders: dos, ps3");

	/* one game of a category goes, its neighbours stay */
	deletes("dos", "Quake", 1, 0);
	check(!there("roms/dos/Action/Quake") &&
	      there("roms/dos/Action/Rise of the Triad/ROTT.EXE") &&
	      there("roms/dos/Action/notes.doc"), "only Quake went");
	lists_as("dos", "", "Action/, Both/, Mixed/, Packs/, "
		 "Data, Disc, Doom, Keen, One");
	check(games_delete_kind(sys_of("dos"), entry_of("dos", "Action")) == -1,
	      "a category has no delete");
	deletes("dos", "Keen", 1, 0);
	check(!there("roms/dos/Keen") && there("roms/dos/Doom/DOOM.EXE"),
	      "a program's folder goes whole");

	lists_as("ps3", "", "Demon");
	lists_as("scummvm", "", "Lucas/, Riven");
	lists_as("scummvm", "Lucas", "info, Loom, Tentacle");
	lists_as("easyrpg", "", "Fan games/, Yume");
	starts_by("easyrpg", "Yume", "/Yume/RPG_RT.ldb");
}

/* A folder of a program's files is one game on its page, but Delete takes the
 * whole folder: only when it is surely one */
enum { ASKS, ONE, CATEGORY };

static const struct fold {
	const char *sys, *name;
	int is;			/* ONE Delete takes it, ASKS it does not */
	const char *files;
} folds[] = {
	/* one game: folders and programs of its own, its CD, its saves */
	{ "dos", "Fallout", ONE, "FALLOUT.EXE,DATA/MASTER.DAT,SETUP/SETUP.EXE" },
	{ "dos", "Drive", ONE, "dosbox.conf,C/KEEN.EXE,C/EGA.CK4" },
	{ "dos", "Saved", ONE, "GAME.EXE,GAME1.SAV,SUB/CARD.MC" },
	{ "dos", "Discs", ONE, "D.m3u,D1.cue,D1.bin,D2.cue,D2.bin,dosbox.conf" },
	{ "dos", "Its CD", ONE, "GAME.EXE,game.cue,game.bin,README.1ST" },
	{ "dos", "A CD apart", ASKS, "dosbox.conf,C/GAME.EXE,CD/game.iso" },
	{ "dos", "Floppy", ONE, "GAME.IMA,dosbox.conf,READ.ME" },
	{ "dos", "Named.pc", ONE, "A.DAT,B.DAT,C/D.DAT" },
	{ "dos", "Tools", ONE, "DOOM.EXE,SETUP.EXE,DOS4GW.EXE,IPXSETUP.EXE,DOOM.WAD,LEVELS/E1M1.LMP" },
	/* several: a stray file, one folder with no program */
	{ "dos", "Sorted", ASKS, "notes.doc,Quake/QUAKE.EXE,Blood/BLOOD.EXE,Manuals/quake.txt" },
	{ "dos", "Mixed kinds", ASKS, "A.zip,notes.doc,Blood/BLOOD.EXE,Manuals/blood.txt" },
	{ "dos", "Settings", ASKS, "dosbox.conf,Keen.zip,Doom/DOOM.EXE" },
	/* the games one folder deeper */
	{ "dos", "Deep", ASKS, "notes.doc,Shooters/Quake/QUAKE.EXE,Shooters/Blood/BLOOD.EXE" },
	{ "dos", "Deeper", ASKS, "MENU.EXE,Shooters/Quake/QUAKE.EXE,Shooters/Blood/BLOOD.EXE" },
	{ "dos", "Deep zips", ASKS, "MENU.BAT,Games/A.zip,Games/B.zip" },
	{ "dos", "Deep zip", ASKS, "MENU.EXE,Games/A.zip" },
	/* a menu, or DOSBox's settings, beside the games */
	{ "dos", "Menu", ASKS, "MENU.BAT,Quake/QUAKE.EXE,Blood/BLOOD.EXE" },
	{ "dos", "Conf", ASKS, "A.zip,B.zip,dosbox.conf" },
	{ "dos", "Lists", ASKS, "A.m3u,A.cue,B.m3u,B.cue,dosbox.conf" },
	{ "dos", "Maps", ASKS, "DOOM.EXE,a.zip,b.zip" },
	{ "dos", "Disks", ASKS, "KEEN.IMA,DOOM.IMA" },
	{ "dos", "Images", ASKS, "MENU.EXE,KEEN.IMG,DOOM.IMG" },
	{ "dos", "Old packs", ASKS, "MENU.BAT,KEEN.ARJ,DOOM.ARJ" },
	/* a playlist speaks for its discs only */
	{ "dos", "A list and more", ASKS, "D.m3u,D1.cue,D1.bin,D2.cue,D2.bin,B.iso,dosbox.conf" },
	{ "dos", "A lone track", ASKS, "game.cue,game.bin,other.bin,dosbox.conf" },
	/* nothing says what it is */
	{ "dos", "Loose", ASKS, "GAME.DAT,GFX/A.DAT" },
	{ "dos", "Batch", ASKS, "RUN.BAT,notes.doc" },
	{ "dos", "Installer", ASKS, "INSTALL.EXE,DATA.1,DATA.2" },
	/* games of one file, and packed ones */
	{ "dos", "Arcade", ASKS, "dosbox.conf,C/DIGDUG.COM,C/PACMAN.EXE,C/PARATROO.COM" },
	{ "dos", "Arcade 2", ASKS, "DIGDUG.COM,PACMAN.EXE" },
	{ "dos", "Shareware", ASKS, "ARJ.EXE,KEEN.ARJ,DOOM.ARJ" },
	{ "dos", "To install", ASKS, "MENU.EXE,Doom/INSTALL.EXE,Doom/DOOM.1,Quake/INSTALL.EXE,Quake/QUAKE.1" },
	{ "easyrpg", "Packed", ASKS, "RPG_RT.ldb,Map0001.lmu,Ib.lzh" },
	{ "ps3", "PSN", ASKS, "Flower.pkg,Journey.pkg" },
	{ "scummvm", "Adventures", ASKS, "list.doc,Full Throttle/FT.LA0,The Dig/DIG.LA0" },
	{ "scummvm", "Batch", ASKS, "play.bat,Full Throttle/FT.LA0,The Dig/DIG.LA0" },
	{ "scummvm", "Isles", ASKS, "MONKEY.000,MONKEY.001,MONKEY2.000,MONKEY2.001" },
	{ "scummvm", "Beside", ASKS, "monkey.svm,Monkey/MONKEY.000,Dig/DIG.LA0" },
	{ "scummvm", "Beside 2", ASKS, "monkey.svm,start.sh,Monkey/MONKEY.000,Dig/DIG.LA0" },
	{ "scummvm", "With video", ASKS, "dig.scummvm,DIG.LA0,VIDEO/SQ1.SAN" },
	{ "scummvm", "Monkey", ASKS, "one.scummvm,two.scummvm,monkey.000" },
	/* a system's own mark */
	{ "scummvm", "Loom", ONE, "loom.scummvm,000.LFL,DISK01.LEC,manual.pdf" },
	{ "scummvm", "Only the mark", ONE, "dott.svm" },
	{ "easyrpg", "Ib", ONE, "RPG_RT.ldb,RPG_RT.exe,Map0001.lmu,Music/a.mid" },
	{ "easyrpg", "Ib and more", ASKS, "RPG_RT.ldb,Map0001.lmu,Two/RPG_RT.ldb" },
	{ "onscripter", "Tsuki", ONE, "nscript.dat,arc.nsa,bgm/a.dat" },
	{ "onscripter", "Plain", ONE, "0.txt,arc.nsa,bgm/a.dat" },
	{ "onscripter", "Two parts", ASKS, "nscript.dat,arc.nsa,Two/0.txt,Two/arc.nsa" },
	{ "onscripter", "Zip and more", ASKS, "Two.zip,One/0.txt,One/bg01.jpg,One/bgm01.ogg" },
	{ "cavestory", "Cave", ONE, "Doukutsu.exe,DoConfig.exe,data/npc.tbl" },
	{ "cavestory", "Caves", CATEGORY, "launcher.exe,A/Doukutsu.exe,B/Doukutsu.exe" },
	{ "cavestory", "Fan made", ASKS, "Doukutsu.exe,data/npc.tbl,Jenka/Jenka.exe,Jenka/data/npc.tbl" },
	{ "wolf", "Wolf", ONE, "VSWAP.WL6,GAMEMAPS.WL6,mod.pk3" },
	{ "wolf", "Wolves", ASKS, "VSWAP.WL6,GAMEMAPS.WL6,VSWAP.SOD,GAMEMAPS.SOD" },
	{ "daphne", "lair.daphne", ONE, "lair.txt,lair.m2v,lair.dat" },
	{ "daphne", "Two", ASKS, "lair.m2v,ace.m2v" },
	/* judged by the OS's rule: no file of a program's own in it */
	{ "dos", "One zip", ONE, "A.zip" },
	{ "dos", "Zips", CATEGORY, "A.zip,B.zip" },
	{ "dos", "List", CATEGORY, "D.m3u,D1.cue,D1.bin,D2.cue,D2.bin,CD/D1.bin" },
	{ "scummvm", "Far", ASKS, "far.scummvm,a.dat,1/2/3/4/5/b.dat" },
};

/* the i-th file of the list, as its path below roms/; 0 there is none */
static int fold_file(const struct fold *f, int i, char *path, size_t n)
{
	const char *p = f->files;

	for (; i; i--) {
		p = strchr(p, ',');
		if (!p++)
			return 0;
	}
	return snprintf(path, n, "roms/%s/%s/%.*s", f->sys, f->name,
			(int)strcspn(p, ","), p) > 0;
}

static void test_sure(void)
{
	char path[300], what[400];
	size_t k;
	int i;

	for (k = 0; k < sizeof(folds) / sizeof(folds[0]); k++)
		for (i = 0; fold_file(&folds[k], i, path, sizeof(path)); i++)
			put(path);
	put("roms/ps3/RPG/list.url");
	put("roms/ps3/RPG/Folklore.ps3/PS3_DISC.SFB");
	put("roms/ps3/RPG/Folklore.ps3/PS3_GAME/USRDIR/EBOOT.BIN");
	put("roms/ps3/RPG/Eternal.ps3/PS3_DISC.SFB");
	put("roms/nes/Zelda/zelda.nes");
	put("roms/nes/Zelda/zelda.sav");
	/* (test_programs() has looked at these pages already) */
	for (i = 0; i < games_nshown(); i++)
		games_reload(i);
	games_init();

	for (k = 0; k < sizeof(folds) / sizeof(folds[0]); k++) {
		const struct fold *f = &folds[k];
		int s = sys_of(f->sys), n, left = 0, all = 0;
		char name[100];

		snprintf(name, sizeof(name), "%.*s",
			 (int)strcspn(f->name, "."), f->name);
		if (s < 0) {
			check(0, f->sys);
			continue;
		}
		games_dir_top(s);
		i = entry_of(f->sys, name);
		if (f->is == CATEGORY) {
			snprintf(what, sizeof(what), "%s is a category", name);
			check(i >= 0 && games_list(s, &n)[i].dir, what);
		} else {
			deletes(f->sys, name, f->is == ONE ? 1 : -1,
				f->is == ONE ? 0 : -2);
		}
		for (i = 0; fold_file(f, i, path, sizeof(path)); i++) {
			all++;
			left += there(path);
		}
		snprintf(what, sizeof(what), "%s/%s: %d of %d files left",
			 f->sys, f->name, left, all);
		check(left == (f->is == ONE ? 0 : all), what);
		snprintf(path, sizeof(path), "roms/%s/%s", f->sys, f->name);
		if (f->is == ONE && there(path))
			check(0, "... and its folder is still there");
	}

	/* PlayStation 3: a disc says what it is, a folder of them too */
	games_dir_top(sys_of("ps3"));
	lists_as("ps3", "", "RPG/, Demon, PSN");
	lists_as("ps3", "RPG", "Eternal, Folklore, list");
	deletes("ps3", "Eternal", 1, 0);
	check(!there("roms/ps3/RPG/Eternal.ps3") &&
	      there("roms/ps3/RPG/Folklore.ps3/PS3_DISC.SFB"),
	      "only Eternal went");
	lists_as("ps3", "", "RPG/, Demon, PSN");
	deletes("ps3", "Demon", 1, 0);
	check(!there("roms/ps3/Demon.ps3"), "a disc's folder goes whole");
	/* any other system: the saves in the folder stay, as Delete says */
	games_dir_top(sys_of("nes"));
	deletes("nes", "Zelda", 1, 0);
	check(!there("roms/nes/Zelda/zelda.nes") &&
	      there("roms/nes/Zelda/zelda.sav"), "a save beside a rom stays");
}

/* Two games in one folder, every two kinds in every way, with something beside
 * them: no Delete may take both. (%c is A for the first and B for the second.)
 * In the same folder names cannot tell a DOS program's own disc (DISK) from
 * another game's, nor the files of a game that has no name of its own (DATA)
 * from its neighbour's */
enum { WHOLE, PROGRAM, DISK, DATA };

static const struct kind {
	const char *sys;
	int is;
	const char *files;
} kinds[] = {
	{ "dos", PROGRAM, "KEEN%c.EXE,EGA.CK%c" },
	{ "dos", PROGRAM, "DIG%c.COM" },
	{ "dos", PROGRAM, "RUN%c.EXE,SETUP.EXE,DATA%c/A.DAT" },
	{ "dos", WHOLE, "G%c.zip" },
	{ "dos", WHOLE, "G%c.dosz" },
	{ "dos", WHOLE, "G%c.arj" },
	{ "dos", WHOLE, "G%c.lzh" },
	{ "dos", WHOLE, "G%c.arc" },
	{ "dos", DATA, "INSTALL.EXE,G%c.1,G%c.2" },
	{ "dos", DISK, "G%c.iso" },
	{ "dos", DISK, "G%c.cue,G%c.bin" },
	{ "dos", DISK, "G%c.m3u,G%c1.cue,G%c1.bin,G%c2.cue,G%c2.bin" },
	{ "dos", DISK, "G%c.IMA" },
	{ "dos", DISK, "G%c.IMG" },
	{ "dos", DISK, "G%c.dsk" },
	{ "scummvm", WHOLE, "g%c.scummvm,DATA%c.000" },
	{ "scummvm", WHOLE, "g%c.svm" },
	{ "scummvm", DATA, "MONKEY%c.000,MONKEY%c.001" },
	{ "scummvm", DATA, "DIG%c.LA0,VIDEO%c/A.SAN" },
	{ "scummvm", WHOLE, "G%c.zip" },
	{ "scummvm", WHOLE, "G%c.iso" },
	{ "easyrpg", WHOLE, "RPG_RT.ldb,Map%c.lmu,Music/a.mid" },
	{ "easyrpg", WHOLE, "G%c.lzh" },
	{ "easyrpg", WHOLE, "G%c.zip" },
	{ "onscripter", WHOLE, "nscript.dat,arc%c.nsa" },
	{ "onscripter", WHOLE, "0.txt,arc%c.nsa,bgm/a.dat" },
	{ "onscripter", WHOLE, "00.txt,arc%c.nsa" },
	{ "onscripter", WHOLE, "0.txt,p%c.jpg,m%c.ogg" },
	{ "onscripter", WHOLE, "G%c.zip" },
	{ "cavestory", WHOLE, "Doukutsu.exe,data/npc%c.tbl" },
	{ "cavestory", DATA, "Mod%c.exe,data/npc%c.tbl" },
	{ "cavestory", WHOLE, "G%c.zip" },
	{ "wolf", WHOLE, "VSWAP.WL%c,GAMEMAPS.WL%c" },
	{ "wolf", WHOLE, "VSWAP.SOD,MOD%c.pk3" },
	{ "daphne", DATA, "g%c.m2v,g%c.dat" },
	{ "daphne", WHOLE, "G%c.zip" },
	{ "alg", DATA, "g%c.m2v,g%c.dat" },
	{ "ps3", DATA, "G%c.pkg" },
	{ "ps3", WHOLE, "G%c.iso" },
};

/* the files of a kind (which: 'A' or 'B') into the folder <at>, or only their
 * first one's path */
static void lay(const char *at, const char *files, int which, char *first,
		size_t n)
{
	char list[300], path[600], *p = list, *e;
	size_t i;

	snprintf(list, sizeof(list), "%s", files);
	for (; (p = strstr(p, "%c")); p[0] = (char)which)
		memmove(p + 1, p + 2, strlen(p + 2) + 1);
	for (p = list, i = 0; p; p = e, i++) {
		e = strchr(p, ',');
		if (e)
			*e++ = 0;
		snprintf(path, sizeof(path), "%s%s", at, p);
		if (!i)
			snprintf(first, n, "%s/share/%s", dir, path);
		put(path);
	}
}

static void test_pairs(void)
{
	/* the folders of the first and of the second */
	static const char *const where[][2] = {
		{ "", "" }, { "", "Two/" }, { "One/", "Two/" }, { "S/", "S/" },
		{ "One/", "Two/Deep/" }, { "S/One/", "S/Two/" },
		{ "", "S/Two/" },
	};
	static const char *const stray[] = {
		"", "notes.doc", "MENU.BAT", "dosbox.conf", "cover.webp",
		"start.sh", "SETUP.EXE", "MENU.EXE", "Manuals/readme.txt",
		"Empty/notes.doc", "music.ogg", "x.dat",
	};
	const int nk = sizeof(kinds) / sizeof(kinds[0]);
	int a, b, w, s, i, tried = 0, own = 0, wrong = 0;
	char base[300], top[400], one[700], two[700], rel[100];
	struct stat st;

	for (a = 0; a < nk; a++)
	for (b = 0; b < nk; b++)
	for (w = 0; w < (int)(sizeof(where) / sizeof(where[0])); w++)
	for (s = (a + b + w) % 6; s < (int)(sizeof(stray) / sizeof(stray[0]));
	     s += 6) {
		const struct kind *ka = &kinds[a], *kb = &kinds[b];
		int md = md_roms(ka->sys);
		struct sctx c = { .md = md, .collect = 1, .base = base };

		if (strcmp(ka->sys, kb->sys))
			continue;
		snprintf(base, sizeof(base), "%s/share/roms/%s", dir, ka->sys);
		snprintf(rel, sizeof(rel), "roms/%s/T/%s", ka->sys, where[w][0]);
		lay(rel, ka->files, 'A', one, sizeof(one));
		snprintf(rel, sizeof(rel), "roms/%s/T/%s", ka->sys, where[w][1]);
		lay(rel, kb->files, 'B', two, sizeof(two));
		snprintf(rel, sizeof(rel), "roms/%s/T/%s", ka->sys, stray[s]);
		if (stray[s][0])
			put(rel);
		tried++;
		analyze_folder(&c, (snprintf(top, sizeof(top), "%s/T", base), top),
			       "T", 1, 0, NULL);
		/* (one file with the name of both: it is one game) */
		for (i = 0; i < c.n && strcmp(one, two); i++) {
			char full[1400], start[256], key[G_ENTRY_MAX];
			const struct ggame *g = &c.g[i];
			size_t l;

			snprintf(key, sizeof(key), "%.*s", (int)g->klen,
				 g->file + strlen(base) + 1);
			l = (size_t)snprintf(full, sizeof(full), "%s/%s", base, key);
			if (stat(full, &st) || !S_ISDIR(st.st_mode) ||
			    strncmp(one, full, l) || one[l] != '/' ||
			    strncmp(two, full, l) || two[l] != '/' ||
			    folder_kind(full, md, key, start, sizeof(start)) != 1)
				continue;
			if (!strcmp(where[w][0], where[w][1]) &&
			    ((ka->is == PROGRAM && kb->is == DISK) ||
			     (ka->is == DISK && kb->is == PROGRAM) ||
			     (ka->is == DATA) != (kb->is == DATA))) {
				own++;
				continue;
			}
			if (!wrong++ || wrong < 20)
				printf("     %s takes %s and %s, in \"%s\" and "
				       "\"%s\", beside \"%s\"\n", key, ka->files,
				       kb->files, where[w][0], where[w][1], stray[s]);
		}
		free(c.g);
		if (stat(top, &st) || rm_tree(top, st.st_dev, 1)) {
			check(0, "the folder could not be cleared");
			return;
		}
	}
	printf("     %d folders with two games, %d that nobody can tell\n",
	       tried, own);
	check(!wrong && tried > 4000, "no Delete takes two games");
}

/* Delete does not take what the scan did not look at */
static void test_unseen(void)
{
	char full[400];

	put("roms/nes/A/B/C/D/one.nes");
	put("roms/nes/A/B/C/D/E/two.nes");
	put("roms/nes/Kirby/kirby.nes");
	put("roms/nes/Shut/shut.nes");
	put("roms/nes/Shut/inside/x.nes");
	snprintf(full, sizeof(full), "%s/share/roms/nes/Shut/inside", dir);
	chmod(full, 0);
	games_init();
	games_dir_top(sys_of("nes"));
	deletes("nes", "Kirby", 1, 0);
	check(!there("roms/nes/Kirby"), "a folder that is one game goes");
	if (geteuid()) {	/* (root reads it all the same) */
		games_dir_top(sys_of("nes"));
		deletes("nes", "Shut", -1, -2);
		check(there("roms/nes/Shut/shut.nes"),
		      "with a folder in it that cannot be read: it stays");
	}
	chmod(full, 0755);
	games_dir_goto(sys_of("nes"), "A/B/C");
	deletes("nes", "D", -1, -2);
	check(there("roms/nes/A/B/C/D/one.nes") &&
	      there("roms/nes/A/B/C/D/E/two.nes"),
	      "with a folder too deep to be listed: it stays");
}

static int item(struct storscan *s, int cat, const char *rel)
{
	struct stors_free f;

	return storscan_delete_item(s, cat, rel, 0, &f);
}

static void test_photos(void)
{
	char root[300];
	struct storscan *s;

	put("DCIM/Camera/a.jpg");
	put("DCIM/b.jpg");
	put("Pictures/Screenshots/c.png");
	put("screenshots/d.png");
	put("Movies/e.mp4");
	put("Music/f.mp3");
	snprintf(root, sizeof(root), "%s/share", dir);
	s = storscan_open(root);
	if (!s)
		exit(2);
	check(!item(s, STORS_PHOTOS, "DCIM/Camera/a.jpg") &&
	      !there("DCIM/Camera/a.jpg"), "a photo of the camera goes");
	check(!item(s, STORS_PHOTOS, "Pictures/Screenshots/c.png") &&
	      !there("Pictures/Screenshots/c.png"), "one of Pictures goes");
	check(!item(s, STORS_PHOTOS, "screenshots/d.png") &&
	      !there("screenshots/d.png"), "one of screenshots goes");
	check(!item(s, STORS_VIDEO, "Movies/e.mp4") && !there("Movies/e.mp4"),
	      "a video of Movies goes");
	check(item(s, STORS_VIDEO, "DCIM/b.jpg") &&
	      item(s, STORS_PHOTOS, "Music/f.mp3") &&
	      item(s, STORS_OTHER, "DCIM/b.jpg") &&
	      item(s, STORS_PHOTOS, "roms/dos/Doom/DOOM.EXE") &&
	      item(s, STORS_PHOTOS, "DCIM") &&
	      item(s, STORS_PHOTOS, "DCIM/../Music/f.mp3") &&
	      there("DCIM/b.jpg") && there("Music/f.mp3") &&
	      there("roms/dos/Doom/DOOM.EXE"),
	      "no other category's file does");
	storscan_close(s);
}

int main(int argc, char **argv)
{
	if (argc < 2 || !mkdtemp(dir))
		return 2;
	systems(argv[1]);
	test_programs();
	test_sure();
	test_pairs();
	test_unseen();
	test_photos();
	games_lists_free(-1);
	printf("%s\n", failed ? "FAILED" : "all passed");
	return !!failed;
}
