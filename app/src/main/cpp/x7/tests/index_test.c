// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Names, and the lists of TheGamesDB and LaunchBox: short ones in the shape
 * the sites send them, read into the index and looked up (scraper_match.c,
 * scraper_tgdb.c, scraper_db.c). Built and run by index_test.sh on a PC;
 * index_test <database-latest.json> reads the real TheGamesDB list instead.
 */
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <time.h>
#include <unistd.h>

#include "scraper.h"
#include "scraper_db.h"
#include "scraper_match.h"
#include "http_android.h"

struct scrape scraper;
int scrape_tgdb_index(struct scrape *s);
static const char *tgdb_is;	/* what TheGamesDB sends; NULL: nothing */
static int lb_fails;		/* so many times */
static int fetched;		/* lists asked for */
static unsigned room = 4096;	/* MB free */

static char dir[] = "/tmp/x7index.XXXXXX";
static const char *real;	/* the real list, not the short one */
static int failed;

static void check(int ok, const char *what)
{
	printf("%s %s\n", ok ? "PASS" : "FAIL", what);
	failed += !ok;
}

/* ------------------------------------------------- what the app has */

void scraper_log(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	printf("     log: ");
	vprintf(fmt, ap);
	putchar('\n');
	va_end(ap);
}

void scraper_cache_path(char *dst, size_t n, const char *rel)
{
	snprintf(dst, n, "%s/%s", dir, rel);
}

void scraper_mkdirs(const char *path)
{
	mkdir(path, 0700);
}

int __wrap_statvfs(const char *path, struct statvfs *fs)
{
	(void)path;
	memset(fs, 0, sizeof(*fs));
	fs->f_frsize = 1 << 20;
	fs->f_bavail = room;
	return 0;
}

static int put_file(const char *path, const char *text)
{
	FILE *f = fopen(path, "w");

	if (!f)
		return -1;
	fputs(text, f);
	return fclose(f) ? -1 : 0;
}

#define FRONT(id) "\"" #id "\":[{\"id\":" #id "0,\"type\":\"boxart\",\"side\":\"front\",\"filename\":\"boxart\\/front\\/" #id "-1.jpg\",\"resolution\":null}]"
/* the pictures are under include.boxart.data; a name has entities, a text
 * brackets and quotes */
static const char tgdb[] =
	"{\"code\":200,\"status\":\"Success\",\"last_edit_id\":9,\"data\":{\"count\":4,\"games\":["
	"{\"id\":11,\"game_title\":\"Rosie&#039;s Island\",\"release_date\":\"1995-10-04\",\"platform\":6,"
	"\"region_id\":1,\"country_id\":0,\"overview\":\"It&#039;s \\\"big\\\" {and} [round]\\r\\n\",\"youtube\":\"\","
	"\"players\":1,\"developers\":[1,2],\"alternates\":[\"Rosie &amp; Friends\",\"R\\u00e9sie\"],\"uids\":null,\"hashes\":null},"
	"{\"id\":12,\"game_title\":\"Of No Use\",\"platform\":1,\"region_id\":1,\"country_id\":0,\"alternates\":null,\"uids\":null},"
	"{\"id\":13,\"game_title\":\"Rock Digger\",\"platform\":40,\"region_id\":0,\"country_id\":50,\"alternates\":null,"
	"\"uids\":[{\"uid\":\"ABCD-123\",\"games_uids_patterns_id\":2}]},"
	"{\"id\":14,\"game_title\":\"No Picture\",\"platform\":40,\"region_id\":0,\"country_id\":50,\"alternates\":null,\"uids\":null},"
	/* one title, five games; and two of one country */
	"{\"id\":15,\"game_title\":\"Zero Kite [Player's Choice]\",\"platform\":3,\"region_id\":1,\"country_id\":50,\"alternates\":null,\"uids\":null},"
	"{\"id\":16,\"game_title\":\"Zero Kite\",\"platform\":3,\"region_id\":0,\"country_id\":0,\"alternates\":null,\"uids\":null},"
	"{\"id\":17,\"game_title\":\"Zero Kite\",\"platform\":3,\"region_id\":6,\"country_id\":18,\"alternates\":null,\"uids\":null},"
	"{\"id\":18,\"game_title\":\"Rei Tako\",\"platform\":3,\"region_id\":4,\"country_id\":28,\"alternates\":[\"Zero Kite\"],\"uids\":null},"
	"{\"id\":19,\"game_title\":\"Other Game\",\"platform\":3,\"region_id\":1,\"country_id\":50,\"alternates\":[\"Zero Kite (Hack)\"],\"uids\":null},"
	"{\"id\":20,\"game_title\":\"Blocks\",\"platform\":3,\"region_id\":1,\"country_id\":0,\"alternates\":null,\"uids\":null},"
	"{\"id\":21,\"game_title\":\"Blocks\",\"platform\":3,\"region_id\":2,\"country_id\":0,\"alternates\":null,\"uids\":null}]},"
	"\"include\":{\"boxart\":{\"base_url\":{\"original\":\"https:\\/\\/cdn.example\\/original\\/\",\"medium\":\"https:\\/\\/cdn.example\\/medium\\/\"},"
	"\"data\":{\"11\":[{\"id\":1,\"type\":\"fanart\",\"side\":null,\"filename\":\"fanart\\/11-1.jpg\",\"resolution\":\"1920x1080\"},"
	"{\"id\":2,\"type\":\"boxart\",\"side\":\"back\",\"filename\":\"boxart\\/back\\/11-1.jpg\",\"resolution\":null},"
	"{\"id\":3,\"type\":\"boxart\",\"side\":\"front\",\"filename\":\"boxart\\/front\\/11-1.jpg\",\"resolution\":null}],"
	"\"12\":[{\"id\":4,\"type\":\"boxart\",\"side\":\"front\",\"filename\":\"boxart\\/front\\/12-1.jpg\",\"resolution\":null}],"
	FRONT(15) "," FRONT(16) "," FRONT(17) "," FRONT(18) "," FRONT(19) "," FRONT(20) "," FRONT(21) ","
	"\"13\":[{\"id\":5,\"type\":\"boxart\",\"side\":\"front\",\"filename\":\"boxart\\/front\\/13-1.jpg\",\"resolution\":null}]}},"
	"\"platform\":{\"data\":{\"6\":{\"id\":6,\"name\":\"Super Nintendo (SNES)\",\"alias\":\"snes\"}}}},\"pages\":null}";

#define GAME(id, name, platform) "  <Game>\n    <Name>" name "</Name>\n    <DatabaseID>" #id "</DatabaseID>\n    <Platform>" platform "</Platform>\n  </Game>\n"
#define ALSO(id, name) "  <GameAlternateName>\n    <AlternateName>" name "</AlternateName>\n    <DatabaseID>" #id "</DatabaseID>\n    <Region />\n  </GameAlternateName>\n"
#define PICTURE(id, file, type, region) "  <GameImage>\n    <DatabaseID>" #id "</DatabaseID>\n    <FileName>" file "</FileName>\n    <Type>" type "</Type>\n    <Region>" region "</Region>\n  </GameImage>\n"
static const char launchbox[] =
	"<?xml version=\"1.0\" standalone=\"yes\"?>\n<LaunchBox>\n"
	/* a hack that also goes by the famous game's name, and a publisher's */
	GAME(31, "Kite Quest", "Nintendo Entertainment System") GAME(32, "Kite Quest+", "Nintendo Entertainment System")
	GAME(33, "Bad Kite", "Nintendo Entertainment System") GAME(34, "Kite Quest (Tengen)", "Nintendo Entertainment System")
	ALSO(33, "Kite Quest (Emu Edition)")
	PICTURE(31, "ca.png", "Box - Front", "Canada") PICTURE(31, "na.png", "Box - Front", "North America")
	PICTURE(32, "plus.png", "Box - Front", "North America") PICTURE(33, "hack.png", "Box - Front", "North America")
	PICTURE(34, "tengen.png", "Box - Front", "North America")
	/* two nobody can tell apart */
	GAME(41, "Twin", "Nintendo Entertainment System") GAME(42, "Twin", "Nintendo Entertainment System")
	PICTURE(41, "one.png", "Box - Front", "North America") PICTURE(42, "two.png", "Box - Front", "North America")
	/* on the Neo Geo's second platform; a disc as LaunchBox has it */
	GAME(51, "Arcade Only", "SNK Neo Geo MVS") PICTURE(51, "mvs.png", "Cart - Front", "World")
	GAME(61, "Handheld", "Sony PSP") PICTURE(61, "umd.png", "Disc", "North America")
	"  <Game>\n    <Name>Rosie &amp; the Island</Name>\n    <DatabaseID>21</DatabaseID>\n    <Platform>Nintendo Game Boy</Platform>\n  </Game>\n"
	"  <Game>\n    <Name>Elsewhere</Name>\n    <DatabaseID>22</DatabaseID>\n    <Platform>No Such Platform</Platform>\n  </Game>\n"
	"  <GameAlternateName>\n    <AlternateName>Rosie Land</AlternateName>\n    <DatabaseID>21</DatabaseID>\n    <Region>Japan</Region>\n  </GameAlternateName>\n"
	"  <GameImage>\n    <DatabaseID>21</DatabaseID>\n    <FileName>jp-box.png</FileName>\n    <Type>Box - Front</Type>\n    <Region>Japan</Region>\n  </GameImage>\n"
	"  <GameImage>\n    <DatabaseID>21</DatabaseID>\n    <FileName>us-box.png</FileName>\n    <Type>Box - Front</Type>\n    <Region>North America</Region>\n  </GameImage>\n"
	"  <GameImage>\n    <DatabaseID>21</DatabaseID>\n    <FileName>us-cart.png</FileName>\n    <Type>Cart - Front</Type>\n    <Region>North America</Region>\n  </GameImage>\n"
	"  <GameImage>\n    <DatabaseID>21</DatabaseID>\n    <FileName>title.png</FileName>\n    <Type>Screenshot - Game Title</Type>\n  </GameImage>\n"
	"</LaunchBox>\n";

int scraper_download(const char *url, const char *path, int timeout_ms)
{
	(void)url; (void)timeout_ms;
	fetched++;
	return real ? symlink(real, path) : tgdb_is ? put_file(path, tgdb_is) : -1;
}

int http_android_zip_url_entry(const char *url, const char *entry,
			       const char *dest, volatile int *cancel,
			       int timeout_ms)
{
	(void)url; (void)entry; (void)cancel; (void)timeout_ms;
	fetched++;
	return lb_fails && lb_fails-- ? -1 : put_file(dest, launchbox);
}

/* ------------------------------------------------------------- tests */

static int is_there(const char *rel)
{
	char p[1200];

	scraper_cache_path(p, sizeof(p), rel);
	return !access(p, F_OK);
}

/* as if the list was made two months ago */
static void age(const char *stamp)
{
	char p[1200];
	struct timespec t[2] = {{ .tv_sec = time(NULL) - 60 * 86400 }, { .tv_sec = time(NULL) - 60 * 86400 }};

	scraper_cache_path(p, sizeof(p), stamp);
	utimensat(AT_FDCWD, p, t, 0);
}

/* as if the disk gets full while that file is written */
static int full(const char *rel)
{
	char p[1200];

	scraper_cache_path(p, sizeof(p), rel);
	return symlink("/dev/full", p);
}

static void test_tgdb(void)
{
	static char cut[] = "{\"data\":{\"games\":[{\"id\":11,\"game_title\":\"Rosie\",\"platform\":6},{\"id\":";
	char box[512];

	tgdb_is = NULL;
	check(scrape_tgdb_index(&scraper) == -1, "TheGamesDB: no list, and no old one");
	tgdb_is = tgdb;
	check(!scrape_tgdb_index(&scraper), "TheGamesDB: the list is read");
	fetched = 0;
	check(!scrape_tgdb_index(&scraper) && !fetched, "TheGamesDB: it is not fetched again");
	check(!is_there("index/1.tsv"), "TheGamesDB: a platform no system has is left out");
	check(scrape_tgdb_find("snes", NULL, "Rosie's Island (USA)", box, sizeof(box)) &&
	      !strcmp(box, "boxart/front/11-1.jpg"), "TheGamesDB: a name with an apostrophe");
	check(scrape_tgdb_find("snes", NULL, "Rosie & Friends", box, sizeof(box)) &&
	      !strcmp(box, "boxart/front/11-1.jpg"), "TheGamesDB: another name of the game");
	check(scrape_tgdb_find("c64", NULL, "Rock Digger", box, sizeof(box)) &&
	      !strcmp(box, "boxart/front/13-1.jpg"), "TheGamesDB: a Commodore 64 game");
	check(scrape_tgdb_find("c64", "ABCD123", "Not Its Name", box, sizeof(box)) &&
	      !strcmp(box, "boxart/front/13-1.jpg"), "TheGamesDB: by the serial");
	check(!scrape_tgdb_find("c64", NULL, "No Picture", box, sizeof(box)),
	      "TheGamesDB: a game with no box front");
	check(scrape_tgdb_find("n64", NULL, "Zero Kite (USA)", box, sizeof(box)) &&
	      !strcmp(box, "boxart/front/16-1.jpg"), "TheGamesDB: the plain game, not a special edition or a hack");
	check(scrape_tgdb_find("n64", NULL, "Zero Kite (Europe)", box, sizeof(box)) &&
	      !strcmp(box, "boxart/front/17-1.jpg"), "TheGamesDB: a country of the dump's region");
	check(scrape_tgdb_find("n64", NULL, "Zero Kite (Japan)", box, sizeof(box)) &&
	      !strcmp(box, "boxart/front/18-1.jpg"), "TheGamesDB: the dump's region under another name");
	check(!scrape_tgdb_find("n64", NULL, "Blocks (USA)", box, sizeof(box)), "TheGamesDB: no guess between two");
	age("index/.thegamesdb-2");
	tgdb_is = NULL;
	check(!scrape_tgdb_index(&scraper), "TheGamesDB: the old list when there is no new one");
	tgdb_is = cut;
	check(!scrape_tgdb_index(&scraper) && scrape_tgdb_find("snes", NULL, "Rosie & Friends", box, sizeof(box)),
	      "TheGamesDB: the old list when the new one is cut short");
	tgdb_is = tgdb;
	fetched = full("index/6.tsv.tmp");
	check(!scrape_tgdb_index(&scraper) && fetched == 1 && scrape_tgdb_find("snes", NULL, "Rosie & Friends", box, sizeof(box)) &&
	      !is_there("index/6.tsv.tmp"), "TheGamesDB: the old list when the disk is full");
	check(!scrape_tgdb_index(&scraper) && fetched == 2 && !scrape_tgdb_index(&scraper) && fetched == 2, "TheGamesDB: and the new one the next time");
}

/* the first box front (or photo) of the game that goes by that name */
static const char *lb(const char *sys, const char *name, int photo)
{
	static char file[1][512];
	struct scrape_lb_game g = { 0 };
	int n;

	scrape_lb_find(sys, name, &g);
	n = scrape_lb_best(photo ? g.photos : g.boxes, name, photo ? sys : NULL, file, 1);
	scrape_lb_free(&g);
	return n ? file[0] : "-";
}

static void test_launchbox(void)
{
	struct scrape_lb_game g = { 0 };
	char file[3][512];

	fetched = 0;
	room = SCRAPE_LB_ROOM - 1;
	check(scrape_lb_build(&scraper) == -2 && !fetched, "LaunchBox: not fetched when there is no room for it");
	room = SCRAPE_LB_ROOM;
	lb_fails = 2;
	check(scrape_lb_build(&scraper) == -1, "LaunchBox: no list, and no old one");
	check(!full("index/Nintendo_Entertainment_System.tsv.tmp") && scrape_lb_build(&scraper) == -1, "LaunchBox: a list that can't be written is none");
	lb_fails = 1;
	check(!scrape_lb_build(&scraper), "LaunchBox: the list is read, at the second try");
	fetched = 0;
	check(!scrape_lb_build(&scraper) && !fetched, "LaunchBox: it is not fetched again");
	scrape_lb_find("gb", "Rosie & the Island (USA)", &g);
	check(g.boxes != NULL, "LaunchBox: the game");
	check(scrape_lb_best(g.boxes, "Rosie & the Island (USA)", NULL, file, 3) == 2 &&
	      !strcmp(file[0], "us-box.png"), "LaunchBox: the dump's region first");
	check(scrape_lb_best(g.boxes, "Rosie & the Island (Japan)", NULL, file, 3) == 2 &&
	      !strcmp(file[0], "jp-box.png"), "LaunchBox: a Japanese dump's");
	check(scrape_lb_best(g.boxes, "Rosie & the Island (Japan, USA)", NULL, file, 3) == 2 &&
	      !strcmp(file[0], "us-box.png"), "LaunchBox: of two regions the user's");
	check(scrape_lb_best(g.photos, "Rosie & the Island (USA)", "gb", file, 3) == 1 &&
	      !strcmp(file[0], "us-cart.png"), "LaunchBox: the cartridge's photo");
	check(!g.titles, "LaunchBox: no screens for a cartridge system");
	scrape_lb_free(&g);
	check(!strcmp(lb("gb", "Rosie Land", 0), "us-box.png"), "LaunchBox: another name of the game");
	check(!strcmp(lb("nes", "Kite Quest (USA)", 0), "na.png"), "LaunchBox: the known game, not a hack's; the USA's box, not Canada's");
	check(!strcmp(lb("nes", "Kite Quest (Tengen) (USA)", 0), "tengen.png"), "LaunchBox: the publisher's the name says");
	check(!strcmp(lb("nes", "Twin (USA)", 0), "-"), "LaunchBox: no guess between two");
	check(!strcmp(lb("neogeo", "Arcade Only", 1), "mvs.png"), "LaunchBox: the Neo Geo's second platform");
	check(!strcmp(lb("psp", "Handheld (USA)", 1), "umd.png"), "LaunchBox: a PSP disc's photo");
	/* no region is after the wanted ones, any other the last */
	check(scrape_lb_best("Korea=kr.png|=none.png|Europe=eu.png", "Kite (USA)", NULL, file, 3) == 3 &&
	      !strcmp(file[0], "eu.png") && !strcmp(file[1], "none.png") && !strcmp(file[2], "kr.png"),
	      "LaunchBox: the regions' order");
	age("index/.launchbox-5");
	lb_fails = 2;
	check(!scrape_lb_build(&scraper) && !strcmp(lb("psp", "Handheld (USA)", 1), "umd.png"), "LaunchBox: the old list when there is no new one");
	room = 0;
	fetched = 0;
	check(!scrape_lb_build(&scraper) && !fetched, "LaunchBox: or no room for it");
	room = 4096;
	check(!full("index/Sony_PSP.tsv.tmp") && !scrape_lb_build(&scraper) && fetched == 1 && !strcmp(lb("psp", "Handheld (USA)", 1), "umd.png"),
	      "LaunchBox: or the disk is full");
	check(!scrape_lb_build(&scraper) && fetched == 2 && !scrape_lb_build(&scraper) && fetched == 2, "LaunchBox: and the new one the next time");
}

static int same_key(const char *a, const char *b)
{
	char x[512], y[512];

	scrape_title_key(a, x, sizeof(x));
	scrape_title_key(b, y, sizeof(y));
	return x[0] && !strcmp(x, y);
}

/* the name found in a list of libretro's for a game that goes by <name> */
static const char *listed(const char *list, const char *name)
{
	static char out[512];
	char names[SCRAPE_NAMES][512], p[1200];

	scraper_cache_path(p, sizeof(p), "list.txt");
	if (put_file(p, list))
		return "?";
	return scrape_list_find(p, names, scrape_names_add(names, 0, SCRAPE_NAMES, name), out, sizeof(out)) ? out : "-";
}

static void test_names(void)
{
	static const char list[] = "Super Kite Bros. (World)\nSuper Kite Bros. 3 (USA)\nBlocks (Japan)\nBlocks (USA) (Beta)\nBlocks (Europe)\n"
		"Legend of Kite, The - A Link to the Past (USA)\nTrack _ Field\nSaga VII (USA) (Sampler CD)\nSaga VII (USA) (Disc 2)\nSaga VII (USA) (Disc 1)\n"
		"Slots (USA)\n3 Count Bout _ Fire Suplex (NGM-043)\n";
	char a[512], b[512], names[SCRAPE_NAMES][512];
	struct scrape_regions w;

	check(same_key("Legend of Zelda, The - A Link to the Past (USA)", "The Legend of Zelda: A Link to the Past"), "names: articles and signs don't count");
	check(same_key("Simpsons, The (USA)", "Simpsons"), "names: an article at the end");
	check(same_key("Pok\xc3\xa9mon - Blue Version (USA, Europe)", "Pokemon Blue Version"), "names: accents don't count");
	check(same_key("Track _ Field", "Track & Field [a1]") && same_key("Track & Field", "Track and Field"), "names: \"&\" as libretro writes it");
	check(!same_key("Super Mario Bros. (World)", "Super Mario Bros. 3 (USA)"), "names: a number is another game");
	check(!same_key("Theme Park", "me Park") && !same_key("A-Train", "Train"), "names: no article is cut out of a word");
	scrape_title_close("Chrono Trigger+", a, sizeof(a));
	scrape_title_close("Chrono Trigger", b, sizeof(b));
	check(strcmp(a, b) != 0, "names: signs count when two are compared closely");
	check(scrape_names_add(names, 0, SCRAPE_NAMES, "Slot Machine ~ Slots (USA)") == 3 && !strcmp(names[1], "Slot Machine (USA)") &&
	      !strcmp(names[2], "Slots (USA)"), "names: each title of a game with two");
	check(scrape_names_add(names, 0, SCRAPE_NAMES, "Bout / Suplex (NGM-043 ~ NGH-043)") == 3 && !strcmp(names[2], "Suplex (NGM-043 ~ NGH-043)"),
	      "names: none in the tags");
	scrape_regions_wanted("Kite (Japan, USA) (En)", &w);
	check(w.n == 4 && !strcmp(w.r[0], "USA") && !strcmp(w.r[1], "Japan"), "regions: of the dump's own the user's first");
	scrape_regions_wanted("Kite (Germany)", &w);
	check(!strcmp(w.r[0], "Germany") && !strcmp(w.r[1], "Europe") && !strcmp(w.r[2], "USA"), "regions: then the wider one, then the user's");
	check(scrape_special("Kite [Player's Choice]") && scrape_special("Kite (Hack)") && !scrape_special("Kite (USA)") && !scrape_special("Kite"),
	      "names: a special edition");

	check(!strcmp(listed(list, "Blocks (Japan)"), "Blocks (Japan)"), "libretro: the very name");
	check(!strcmp(listed(list, "Blocks"), "Blocks (Europe)"), "libretro: the user's region, never a beta");
	check(!strcmp(listed(list, "Super Kite Bros. 2 (USA)"), "-"), "libretro: never a game with a longer title");
	check(!strcmp(listed(list, "The Legend of Kite - A Link to the Past"), "Legend of Kite, The - A Link to the Past (USA)"), "libretro: the same title");
	check(!strcmp(listed(list, "Track & Field (set 1)"), "Track _ Field"), "libretro: a title with \"&\"");
	check(!strcmp(listed(list, "Saga VII (USA)"), "Saga VII (USA) (Disc 1)"), "libretro: disc 1 of a game with more");
	check(!strcmp(listed(list, "Saga VII (USA) (Disc 2)"), "Saga VII (USA) (Disc 2)"), "libretro: the disc the name says");
	check(!strcmp(listed(list, "Slot Machine ~ Slots (USA)"), "Slots (USA)"), "libretro: by the game's second title");
	check(!strcmp(listed("Blocks (USA) (Beta)\n", "Blocks (USA)"), "-") && !strcmp(listed("Blocks (USA) (Beta)\n", "Blocks (USA) (Beta)"), "Blocks (USA) (Beta)"),
	      "libretro: a beta's only for the beta");
}

/* the systems that got TheGamesDB as one more source */
static void test_platforms(void)
{
	static const struct { const char *sys; int id; } p[] = {
		{ "c64", 40 }, { "vic20", 4945 }, { "amiga600", 4911 }, { "atari800", 4943 },
		{ "atarist", 4937 }, { "zx81", 5010 }, { "x1", 4977 }, { "pc88", 4933 },
	};
	int ok = 1;

	for (size_t i = 0; i < sizeof(p) / sizeof(p[0]); i++)
		ok &= scrape_tgdb_platform(p[i].sys) == p[i].id;
	check(ok, "TheGamesDB: the home computers' platforms");
}

/* the real list: how many games with a box front each platform got */
static void real_list(void)
{
	static const char *const sys[] = { "nes", "snes", "n64", "gb", "gba", "nds", "megadrive", "psx", "ps2", "psp",
		"xbox", "wii", "c64", "vic20", "amiga600", "atari800", "atarist", "zx81", "x1", "pc88", "dragon" };

	check(!scrape_tgdb_index(&scraper), "the real list is read");
	for (size_t i = 0; i < sizeof(sys) / sizeof(sys[0]); i++) {
		char p[1200], rel[64];
		int c, n = 0;
		FILE *f;

		snprintf(rel, sizeof(rel), "index/%d.tsv", scrape_tgdb_platform(sys[i]));
		scraper_cache_path(p, sizeof(p), rel);
		if ((f = fopen(p, "r"))) {
			while ((c = fgetc(f)) != EOF)
				n += c == '\n';
			fclose(f);
		}
		printf("     %-10s %5d games\n", sys[i], n);
	}
}

static void clean(void)
{
	char cmd[128];

	snprintf(cmd, sizeof(cmd), "rm -rf '%s'", dir);
	if (system(cmd))
		printf("left behind: %s\n", dir);
}

int main(int argc, char **argv)
{
	char p[1200];

	if (!mkdtemp(dir))
		return 2;
	scraper_cache_path(p, sizeof(p), "tmp");
	scraper_mkdirs(p);
	snprintf(scraper.regions, sizeof(scraper.regions), "us,wor,eu,jp");
	if (argc > 1) {
		real = argv[1];
		real_list();
	} else {
		test_names();
		test_platforms();
		test_tgdb();
		test_launchbox();
	}
	clean();
	printf("%d failed\n", failed);
	return failed != 0;
}
