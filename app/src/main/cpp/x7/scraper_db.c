// SPDX-License-Identifier: GPL-3.0-or-later
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include "scraper.h"
#include "scraper_db.h"
#include "scraper_match.h"
#include "http_android.h"

struct src { const char *sys, *dir, *dat, *thumbs; };
#define NI(a,b,c) { a, "no-intro", b, c }
#define RD(a,b,c) { a, "redump", b, c }
#define TS(a,b) { a, "tosec", b, b }
/* a DAT libretro keeps itself: libretro-database/dat, not metadat/ */
#define OW(a,b) { a, "dat", b, b }
/* by model id (mame's is arcade), as every table here */
static const struct src srcs[] = {
 NI("nes","Nintendo - Nintendo Entertainment System","Nintendo - Nintendo Entertainment System"),
 NI("fds","Nintendo - Family Computer Disk System","Nintendo - Family Computer Disk System"),
 NI("snes","Nintendo - Super Nintendo Entertainment System","Nintendo - Super Nintendo Entertainment System"),
 NI("gb","Nintendo - Game Boy","Nintendo - Game Boy"), NI("gbc","Nintendo - Game Boy Color","Nintendo - Game Boy Color"),
 NI("gba","Nintendo - Game Boy Advance","Nintendo - Game Boy Advance"), NI("n64","Nintendo - Nintendo 64","Nintendo - Nintendo 64"),
 NI("nds","Nintendo - Nintendo DS","Nintendo - Nintendo DS"), NI("virtualboy","Nintendo - Virtual Boy","Nintendo - Virtual Boy"),
 NI("pokemini","Nintendo - Pokemon Mini","Nintendo - Pokemon Mini"),
 NI("megadrive","Sega - Mega Drive - Genesis","Sega - Mega Drive - Genesis"), NI("mastersystem","Sega - Master System - Mark III","Sega - Master System - Mark III"),
 NI("gamegear","Sega - Game Gear","Sega - Game Gear"), NI("sg1000","Sega - SG-1000","Sega - SG-1000"), NI("sega32x","Sega - 32X","Sega - 32X"),
 NI("pico","Sega - PICO","Sega - PICO"), RD("segacd","Sega - Mega-CD - Sega CD","Sega - Mega-CD - Sega CD"),
 RD("psx","Sony - PlayStation","Sony - PlayStation"), RD("ps2","Sony - PlayStation 2","Sony - PlayStation 2"), RD("psp","Sony - PlayStation Portable","Sony - PlayStation Portable"),
 NI("pcengine","NEC - PC Engine - TurboGrafx 16","NEC - PC Engine - TurboGrafx 16"), RD("pcenginecd","NEC - PC Engine CD - TurboGrafx-CD","NEC - PC Engine CD - TurboGrafx-CD"),
 NI("atari2600","Atari - 2600","Atari - 2600"), NI("atari5200","Atari - 5200","Atari - 5200"), NI("atari7800","Atari - 7800","Atari - 7800"),
 NI("lynx","Atari - Lynx","Atari - Lynx"), NI("colecovision","Coleco - ColecoVision","Coleco - ColecoVision"), NI("intellivision","Mattel - Intellivision","Mattel - Intellivision"),
 NI("vectrex","GCE - Vectrex","GCE - Vectrex"), NI("o2em","Magnavox - Odyssey2","Magnavox - Odyssey2"),
 NI("ngp","SNK - Neo Geo Pocket","SNK - Neo Geo Pocket"), NI("ngpc","SNK - Neo Geo Pocket Color","SNK - Neo Geo Pocket Color"),
 NI("wswan","Bandai - WonderSwan","Bandai - WonderSwan"), NI("wswanc","Bandai - WonderSwan Color","Bandai - WonderSwan Color"),
 NI("msx1","Microsoft - MSX","Microsoft - MSX"), NI("msx2","Microsoft - MSX2","Microsoft - MSX2"), NI("zxspectrum","Sinclair - ZX Spectrum +3","Sinclair - ZX Spectrum"),
 {"neogeo","fbneo-split","FBNeo - Arcade Games","FBNeo - Arcade Games"}, {"arcade","mame","MAME","MAME"}, {"fbneo","fbneo-split","FBNeo - Arcade Games","FBNeo - Arcade Games"},
 TS("amstradcpc","Amstrad - CPC"),
 /* computers and screens; PICO-8, Java ME and OpenBOR have no thumbnails */
 NI("c64","Commodore - 64","Commodore - 64"), NI("vic20","Commodore - VIC-20","Commodore - VIC-20"), NI("amiga600","Commodore - Amiga","Commodore - Amiga"),
 NI("atari800","Atari - 8-bit Family","Atari - 8-bit Family"), NI("atarist","Atari - ST","Atari - ST"), NI("x1","Sharp - X1","Sharp - X1"),
 TS("thomson","Thomson - MOTO"), TS("pc88","NEC - PC-88"), OW("zx81","Sinclair - ZX 81"), OW("dos","DOS"), OW("scummvm","ScummVM"),
 OW("gw","Handheld Electronic Game"), NI("arduboy","Arduboy Inc - Arduboy","Arduboy Inc - Arduboy"), OW("tic80","TIC-80"), OW("lowresnx","LowRes NX"),
 NI("supergrafx","NEC - PC Engine SuperGrafx","NEC - PC Engine SuperGrafx"), RD("pcfx","NEC - PC-FX","NEC - PC-FX"),
 NI("channelf","Fairchild - Channel F","Fairchild - Channel F"), NI("supervision","Watara - Supervision","Watara - Supervision"),
 NI("3ds","Nintendo - Nintendo 3DS","Nintendo - Nintendo 3DS"), RD("saturn","Sega - Saturn","Sega - Saturn"), RD("dreamcast","Sega - Dreamcast","Sega - Dreamcast"),
 RD("gamecube","Nintendo - GameCube","Nintendo - GameCube"), RD("wii","Nintendo - Wii","Nintendo - Wii"), RD("neogeocd","SNK - Neo Geo CD","SNK - Neo Geo CD"),
 RD("ps3","Sony - PlayStation 3","Sony - PlayStation 3"), NI("psvita","Sony - PlayStation Vita","Sony - PlayStation Vita"), RD("xbox","Microsoft - Xbox","Microsoft - Xbox"),
 NI("atarixegs","Atari - 8-bit Family","Atari - 8-bit Family"), NI("jaguar","Atari - Jaguar","Atari - Jaguar"),
 NI("advision","Entex - Adventure Vision","Entex - Adventure Vision"), NI("scv","Epoch - Super Cassette Vision","Epoch - Super Cassette Vision"),
 OW("tigerlcd","Handheld Electronic Game"), TS("gx4000","Amstrad - GX4000"), RD("cdimono1","Philips - CD-i","Philips - CD-i"),
 RD("3do","The 3DO Company - 3DO","The 3DO Company - 3DO"), NI("c16","Commodore - Plus-4","Commodore - Plus-4"),
 RD("amigacd32","Commodore - CD32","Commodore - CD32"), RD("pc98","NEC - PC-98","NEC - PC-98"), NI("x68000","Sharp - X68000","Sharp - X68000"),
 OW("wasm4","WASM-4"), OW("vircon32","Vircon32"), OW("easyrpg","RPG Maker"), OW("puzzlescript","PuzzleScript"), OW("cavestory","Cave Story"),
 OW("doom","DOOM"), OW("wolf","Wolfenstein 3D"),
 /* systems on a parent's model that are platforms of their own */
 NI("satellaview","Nintendo - Satellaview","Nintendo - Satellaview"), NI("sufami","Nintendo - Sufami Turbo","Nintendo - Sufami Turbo"),
 NI("64dd","Nintendo - Nintendo 64DD","Nintendo - Nintendo 64DD"), {"videopacplus","no-intro","Philips - Videopac+","Philips - Videopac"},
 /* arcade boards: the sets are MAME's, the pictures the board's own */
 {"naomi","mame","MAME","Sega - Naomi"}, {"atomiswave","mame","MAME","Atomiswave"},
};
static const struct src extra_srcs[] = {
 {"arcade","fbneo-split","FBNeo - Arcade Games","FBNeo - Arcade Games"}, {"neogeo","mame","MAME","MAME"}, {"fbneo","mame","MAME","MAME"},
 {"naomi","mame","MAME","MAME"}, {"atomiswave","mame","MAME","MAME"},
};
const struct scrape_source *scrape_sources(const char *system, int *n)
{
	static struct scrape_source out[2];
	int k = 0;
	for (size_t i = 0; i < sizeof(srcs) / sizeof(srcs[0]); i++)
		if (!strcmp(system, srcs[i].sys)) { out[k++] = (struct scrape_source){srcs[i].sys, srcs[i].dir, srcs[i].dat, srcs[i].thumbs}; break; }
	for (size_t i = 0; i < sizeof(extra_srcs) / sizeof(extra_srcs[0]); i++)
		if (!strcmp(system, extra_srcs[i].sys)) out[k++] = (struct scrape_source){extra_srcs[i].sys, extra_srcs[i].dir, extra_srcs[i].dat, extra_srcs[i].thumbs};
	*n = k; return out;
}

/* ScreenScraper's system ids (X7 Scraper's systems.rs), the main one first:
 * the second is asked when the first does not know the game. A system not
 * listed is not asked: no system is better than a wrong one */
struct ssmap { const char *sys; int id[2]; };
static const struct ssmap ssids[] = {
 {"n64",{14}},{"nds",{15}},{"ps2",{58}},{"psp",{61}},
 {"nes",{3}},{"fds",{106}},{"snes",{4}},{"gb",{9}},{"gbc",{10}},{"gba",{12}},{"pokemini",{211}},{"virtualboy",{11}},
 {"mastersystem",{2}},{"megadrive",{1}},{"gamegear",{21}},{"sg1000",{109}},{"segacd",{20}},{"sega32x",{19}},{"pico",{250}},
 {"pcengine",{31}},{"pcenginecd",{114}},{"supergrafx",{105}},{"pcfx",{72}},{"ngp",{25}},{"ngpc",{82}},{"wswan",{45}},{"wswanc",{46}},
 {"atari2600",{26}},{"atari5200",{40}},{"atari7800",{41}},{"lynx",{28}},{"colecovision",{48}},{"intellivision",{115}},
 {"vectrex",{102}},{"o2em",{104}},{"channelf",{80}},{"supervision",{207}},{"msx1",{113}},{"msx2",{116,113}},
 {"zxspectrum",{76}},{"amstradcpc",{65}},{"psx",{57}},{"neogeo",{142,75}},{"arcade",{75}},{"fbneo",{75,142}},
 {"gw",{52}},{"arduboy",{263}},{"c64",{66}},{"vic20",{73}},{"amiga600",{64,111}},{"atari800",{43}},{"atarist",{42}},
 {"zx81",{77}},{"thomson",{141}},{"pc88",{221}},{"x1",{220}},{"dos",{135}},{"j2me",{302}},{"scummvm",{123}},
 {"openbor",{214}},{"tic80",{222}},{"lowresnx",{244}},{"pico8",{234}},
 {"switch",{225}},{"3ds",{17}},{"saturn",{22}},{"dreamcast",{23}},{"gamecube",{13}},{"wii",{16}},{"neogeocd",{70}},
 {"ps3",{59}},{"psvita",{62}},{"xbox",{32}},{"atarixegs",{43}},{"jaguar",{27}},{"advision",{78}},{"astrocde",{44}},
 {"scv",{67}},{"megaduck",{90}},{"gx4000",{87}},{"cdimono1",{133}},{"3do",{29}},{"c16",{99}},{"amigacd32",{130}},
 {"macintosh",{146}},{"apple2",{86}},{"pc98",{208}},{"x68000",{79}},{"trs80coco",{144}},{"dragon",{91}},{"bbcmicro",{37}},
 {"ti994a",{205}},{"palm",{219}},{"wasm4",{262}},{"uzebox",{216}},{"vircon32",{272}},{"easyrpg",{231}},{"solarus",{223}},{"doom",{290}},
 /* on a parent's model; the second id is the parent's */
 {"sgb",{127,9}},{"snesmsu1",{210,4}},{"satellaview",{107}},{"sufami",{108}},{"64dd",{122}},{"msumd",{301,1}},
 {"pspminis",{172,61}},{"naomi",{56,75}},{"atomiswave",{53,75}},{"cps1",{6,75}},{"cps2",{7,75}},{"cps3",{8,75}},{"daphne",{49,75}},
};
int scrape_ss_system(const char *system, int i)
{
	if (i < 0 || i > 1) return 0;
	for (size_t k = 0; k < sizeof(ssids) / sizeof(ssids[0]); k++) if (!strcmp(system, ssids[k].sys)) return ssids[k].id[i];
	return 0;
}

struct platform { const char *sys, *lb; int tgdb; };
static const struct platform platforms[] = {
 {"nes","Nintendo Entertainment System",7},{"fds","Nintendo Famicom Disk System",4936},{"snes","Super Nintendo Entertainment System",6},
 {"gb","Nintendo Game Boy",4},{"gbc","Nintendo Game Boy Color",41},{"gba","Nintendo Game Boy Advance",5},{"n64","Nintendo 64",3},{"nds","Nintendo DS",8},{"virtualboy","Nintendo Virtual Boy",4918},{"pokemini","Nintendo Pokemon Mini",4957},
 {"megadrive","Sega Genesis",18},{"mastersystem","Sega Master System",35},{"gamegear","Sega Game Gear",20},{"sg1000","Sega SG-1000",4949},{"sega32x","Sega 32X",33},{"pico","Sega Pico",4958},{"segacd","Sega CD",21},{"psx","Sony Playstation",10},{"ps2","Sony Playstation 2",11},{"psp","Sony PSP",13},
 {"pcengine","NEC TurboGrafx-16",34},{"pcenginecd","NEC TurboGrafx-CD",4955},{"atari2600","Atari 2600",22},{"atari5200","Atari 5200",26},{"atari7800","Atari 7800",27},{"lynx","Atari Lynx",4924},
 {"colecovision","ColecoVision",31},{"intellivision","Mattel Intellivision",32},{"vectrex","GCE Vectrex",4939},{"o2em","Magnavox Odyssey 2",4927},
 {"ngp","SNK Neo Geo Pocket",4922},{"ngpc","SNK Neo Geo Pocket Color",4923},{"neogeo","SNK Neo Geo AES",24},{"neogeomvs","SNK Neo Geo MVS",0},{"wswan","WonderSwan",4925},{"wswanc","WonderSwan Color",4926},
 {"msx1","Microsoft MSX",4929},{"msx2","Microsoft MSX2",4929},{"zxspectrum","Sinclair ZX Spectrum",4913},{"amstradcpc","Amstrad CPC",4914},{"arcade","Arcade",23},{"fbneo","Arcade",23},
 /* "": no LaunchBox platform; 0: no TheGamesDB one */
 {"pico8","PICO-8",0},{"gw","Nintendo Game & Watch",4950},{"arduboy","Arduboy",0},{"pocketstation","Sony PocketStation",0},
 {"c64","Commodore 64",40},{"vic20","Commodore VIC-20",4945},{"amiga600","Commodore Amiga",4911},{"atari800","Atari 800",4943},{"atarist","Atari ST",4937},
 {"zx81","Sinclair ZX-81",5010},{"pc88","NEC PC-8801",4933},{"x1","Sharp X1",4977},{"dos","MS-DOS",0},{"scummvm","ScummVM",0},{"openbor","OpenBOR",0},
 {"supergrafx","PC Engine SuperGrafx",0},{"pcfx","NEC PC-FX",4930},{"channelf","Fairchild Channel F",4928},{"supervision","Watara Supervision",4959},
 {"switch","Nintendo Switch",4971},{"3ds","Nintendo 3DS",4912},{"saturn","Sega Saturn",17},{"dreamcast","Sega Dreamcast",16},{"vmu","Sega Dreamcast VMU",0},
 {"gamecube","Nintendo GameCube",2},{"wii","Nintendo Wii",9},{"neogeocd","SNK Neo Geo CD",4956},{"ps3","Sony Playstation 3",12},
 {"psvita","Sony Playstation Vita",39},{"xbox","Microsoft Xbox",14},{"atarixegs","Atari XEGS",30},{"jaguar","Atari Jaguar",28},
 {"advision","Entex Adventure Vision",4974},{"astrocde","Bally Astrocade",4968},{"mv","",4972},{"scv","Epoch Super Cassette Vision",4966},
 {"megaduck","Mega Duck",4948},{"tigerlcd","",4951},{"gx4000","Amstrad GX4000",4999},{"cdimono1","Philips CD-i",4917},
 {"3do","3DO Interactive Multiplayer",25},{"c128","Commodore 128",4946},{"c16","Commodore Plus 4",5006},{"amigacd32","Commodore Amiga CD32",4947},
 {"macintosh","Apple Mac OS",37},{"apple2","Apple II",4942},{"pc98","NEC PC-9801",4934},{"x68000","Sharp X68000",4931},
 {"trs80coco","TRS-80 Color Computer",4941},{"dragon","Dragon 32/64",4952},{"bbcmicro","BBC Microcomputer System",5013},
 {"ti994a","Texas Instruments TI 99/4A",4953},{"enterprise","Enterprise",0},{"wasm4","WASM-4",0},{"uzebox","Uzebox",0},
 {"j2me","",5018},{"thomson","",5022},
 {"satellaview","Nintendo Satellaview",0},{"64dd","Nintendo 64DD",0},{"pspminis","Sony PSP Minis",0},{"videopacplus","Philips Videopac+",0},
 {"naomi","Sega Naomi",0},{"atomiswave","Sammy Atomiswave",0},
};
#define NPLATFORMS (sizeof(platforms) / sizeof(platforms[0]))
int scrape_lb_platform(const char *system, char *dst, size_t n)
{
	for (size_t i = 0; i < NPLATFORMS; i++) if (!strcmp(system, platforms[i].sys) && platforms[i].lb[0]) { snprintf(dst, n, "%s", platforms[i].lb); return 0; }
	return -1;
}
/* some systems' games are on two of LaunchBox's platforms */
static const char *lb_second(const char *system)
{
	return !strcmp(system, "neogeo") ? "neogeomvs" : !strcmp(system, "o2em") ? "videopacplus" : NULL;
}
int scrape_tgdb_platform(const char *system)
{
	for (size_t i = 0; i < NPLATFORMS; i++) if (!strcmp(system, platforms[i].sys)) return platforms[i].tgdb;
	return 0;
}
int scrape_tgdb_wanted(int id)
{
	for (size_t i = 0; i < NPLATFORMS; i++) if (platforms[i].tgdb == id) return 1;
	return 0;
}

/* What the picture area of a system's 3D medium is (X7 Scraper's Face),
 * by model id (the folder's first name in systems.txt, or the one after its
 * '@'; mame's is arcade). Every model not here is a Label: a console's
 * cartridge, card or disc. */
static const struct { const char *model; int kind; } kinds[] = {
 /* home computers' disks, cassettes and cartridges; the game engines */
 {"atari800",KIND_COMPUTER},{"atarist",KIND_COMPUTER},{"zx81",KIND_COMPUTER},{"c64",KIND_COMPUTER},{"c128",KIND_COMPUTER},
 {"vic20",KIND_COMPUTER},{"amiga600",KIND_COMPUTER},{"macintosh",KIND_COMPUTER},{"apple2",KIND_COMPUTER},{"dos",KIND_COMPUTER},
 {"pc88",KIND_COMPUTER},{"pc98",KIND_COMPUTER},{"x1",KIND_COMPUTER},{"x68000",KIND_COMPUTER},{"thomson",KIND_COMPUTER},
 {"bbcmicro",KIND_COMPUTER},{"enterprise",KIND_COMPUTER},{"tvc",KIND_COMPUTER},{"scummvm",KIND_COMPUTER},{"easyrpg",KIND_COMPUTER},
 {"solarus",KIND_COMPUTER},{"puzzlescript",KIND_COMPUTER},{"onscripter",KIND_COMPUTER},{"cavestory",KIND_COMPUTER},
 {"doom",KIND_COMPUTER},{"wolf",KIND_COMPUTER},
 /* the sticker is a screen */
 {"gw",KIND_SCREEN},{"vmu",KIND_SCREEN},{"tigerlcd",KIND_SCREEN},{"palm",KIND_SCREEN},{"j2me",KIND_SCREEN},{"piece",KIND_SCREEN},
 {"tic80",KIND_SCREEN},{"lowresnx",KIND_SCREEN},{"wasm4",KIND_SCREEN},{"arduboy",KIND_SCREEN},{"uzebox",KIND_SCREEN},
 {"vircon32",KIND_SCREEN},{"pocketstation",KIND_SCREEN},{"chip8",KIND_SCREEN},{"vaporspec",KIND_SCREEN},
 /* arcade boards */
 {"arcade",KIND_BOARD},{"fbneo",KIND_BOARD},{"openbor",KIND_BOARD},
 /* not models: sources of their own on the fbneo one */
 {"naomi",KIND_BOARD},{"atomiswave",KIND_BOARD},
 /* the game file is its own picture (.p8.png) */
 {"pico8",KIND_OWN},
};
int scrape_kind(const char *model)
{
	for (size_t i = 0; i < sizeof(kinds) / sizeof(kinds[0]); i++) if (!strcmp(model, kinds[i].model)) return kinds[i].kind;
	return KIND_LABEL;
}

/* Daphne has several names for most games (lair, lair_f, laireuro), and ace,
 * badlands, blazer and gtg are other games in MAME's list */
const char *scrape_daphne(const char *name)
{
	static const char *const games[][2] = {
	 {"lair2","Dragon's Lair II: Time Warp"},{"lair","Dragon's Lair"},{"dle","Dragon's Lair"},{"ace","Space Ace"},{"sae","Space Ace"},
	 {"astron","Astron Belt"},{"badland","Badlands (Konami)"},{"bega","Bega's Battle"},{"blazer","Star Blazer"},{"cliff","Cliff Hanger"},
	 {"cobra","Cobra Command"},{"esh","Esh's Aurunmilla"},{"ffr","Freedom Fighter"},{"galaxy","Galaxy Ranger"},{"gtg","Goal to Go"},
	 {"interstellar","Interstellar Laser Fantasy"},{"lgp","Laser Grand Prix"},{"roadblaster","Road Blaster"},{"sdq","Super Don Quix-ote"},
	 {"superdon","Super Don Quix-ote"},{"timetrav","Time Traveler"},{"tq","Thayer's Quest"},{"uvt","Us Vs. Them"},
	};
	for (size_t i = 0; i < sizeof(games) / sizeof(games[0]); i++) if (!strncmp(name, games[i][0], strlen(games[i][0]))) return games[i][1];
	return NULL;
}

static void safe_name(char *dst, size_t n, const char *s)
{
	size_t k = 0;
	for (; *s && k + 1 < n; s++) dst[k++] = (*s == '/' || *s == '\\' || *s == ':') ? '_' : *s;
	dst[k] = 0;
}
static int fresh(const char *path, int days)
{
	struct stat st;
	return !stat(path, &st) && time(NULL) - st.st_mtime < days * 86400;
}

/* ------------------------------------------- libretro DATs (CRC/serial/name) */

struct entry { char *key, *name; struct entry *next; };
#define HB 131072
static struct entry *tab[HB];
static char dat_system[32];
static int dat_loaded;
/* a key is the same in capitals */
static unsigned hash(const char *s) { unsigned h = 2166136261u; while (*s) h = (h ^ (unsigned)tolower((unsigned char)*s++)) * 16777619u; return h; }
static void free_dat(void)
{
	for (int i = 0; i < HB; i++) {
		struct entry *e = tab[i];
		while (e) { struct entry *nx = e->next; free(e->key); free(e->name); free(e); e = nx; }
		tab[i] = NULL;
	}
}
static void addkey(const char *key, const char *name)
{
	unsigned h; struct entry *e;
	if (!key || !*key || !name || !*name) return;
	h = hash(key) & (HB - 1);
	for (e = tab[h]; e; e = e->next) if (!strcasecmp(e->key, key)) return;
	e = malloc(sizeof(*e)); if (!e) return;
	e->key = strdup(key); e->name = strdup(name);
	if (!e->key || !e->name) { free(e->key); free(e->name); free(e); return; }
	e->next = tab[h]; tab[h] = e;
}
static void serialkeys(const char *in, char *out, size_t n)
{
	char plain[128]; size_t k = 0, p = 0;
	for (size_t i = 0; in[i] && p + 1 < sizeof(plain); i++) if (isalnum((unsigned char)in[i])) plain[p++] = in[i];
	plain[p] = 0;
	for (size_t i = 0; plain[i] && k + 1 < n; i++) out[k++] = (char)toupper((unsigned char)plain[i]);
	out[k] = 0;
}
/* whitespace-delimited word <key> then its value (quoted or bare) */
static const char *attr(const char *line, const char *key, char *out, size_t n)
{
	size_t kl = strlen(key);
	const char *p = line;
	out[0] = 0;
	while ((p = strstr(p, key))) {
		int before = p == line || p[-1] == ' ' || p[-1] == '\t' || p[-1] == '(';
		int after = p[kl] == ' ' || p[kl] == '\t' || p[kl] == '"';
		if (before && after) {
			const char *q = p + kl;
			while (*q == ' ' || *q == '\t') q++;
			size_t z = 0;
			if (*q == '"') { q++; while (*q && *q != '"' && z + 1 < n) out[z++] = *q++; }
			else while (*q && !strchr(" )\t\r\n", *q) && z + 1 < n) out[z++] = *q++;
			out[z] = 0;
			return out;
		}
		p++;
	}
	return NULL;
}
static void parse_dat(const char *path)
{
	FILE *f = fopen(path, "r"); char *line = NULL; size_t cap = 0; ssize_t n;
	char *game = NULL; char v[512], ser[512];
	if (!f) return;
	while ((n = getline(&line, &cap, f)) >= 0) {
		char *p = line;
		while (*p == ' ' || *p == '\t') p++;
		if (!strncmp(p, "game (", 6) || !strncmp(p, "machine (", 9)) { free(game); game = NULL; }
		else if (!strncmp(p, "clrmamepro", 10)) { free(game); game = NULL; }
		if (game && !strncmp(p, "rom (", 5)) {
			const char *s = p + 5;
			if (attr(s, "crc", v, sizeof(v))) {
				unsigned crc;
				if (sscanf(v, "%x", &crc) == 1) { char k[16]; snprintf(k, sizeof(k), "C%08X", crc); addkey(k, game); }
			}
			if (attr(s, "serial", v, sizeof(v))) { char k[128]; serialkeys(v, k, sizeof(k)); addkey(k, game); }
			if (attr(s, "name", v, sizeof(v))) {
				char low[512]; size_t z = 0;
				for (; v[z] && z + 1 < sizeof(low); z++) low[z] = (char)tolower((unsigned char)v[z]);
				low[z] = 0;
				addkey(low, game);
				char *dot = strrchr(low, '.'); if (dot) { *dot = 0; addkey(low, game); }
			}
		} else if (game && !strncmp(p, "serial ", 7)) {
			if (attr(p, "serial", ser, sizeof(ser))) { char k[128]; serialkeys(ser, k, sizeof(k)); addkey(k, game); }
		} else if (!strncmp(p, "name ", 5) && attr(p, "name", v, sizeof(v))) {
			free(game); game = strdup(v);
		}
		if (game == NULL && (p[0] == '}')) continue;
	}
	free(game); free(line); fclose(f);
}
static void ensure_dat(const char *system)
{
	if (dat_loaded && !strcmp(dat_system, system)) return;
	free_dat();
	snprintf(dat_system, sizeof(dat_system), "%s", system);
	dat_loaded = 1;
	{
		int ns; const struct scrape_source *src = scrape_sources(system, &ns);
		for (int i = 0; i < ns; i++) {
			char safe[600], full[1200];
			if (i && !strcmp(src[i].dat, src[i - 1].dat)) continue;
			safe_name(safe, sizeof(safe), src[i].dat);
			scraper_cache_path(full, sizeof(full), "dat/");
			strncat(full, safe, sizeof(full) - strlen(full) - 1);
			strncat(full, ".dat", sizeof(full) - strlen(full) - 1);
			parse_dat(full);
		}
	}
}
static const char *lookup(const char *key)
{
	struct entry *e; unsigned h;
	if (!key || !*key) return NULL;
	h = hash(key) & (HB - 1);
	for (e = tab[h]; e; e = e->next) if (!strcasecmp(e->key, key)) return e->name;
	return NULL;
}
int scrape_dat_find(const char *system, const char *crc, const char *serial, const char *file, char *name, size_t n)
{
	const char *found = NULL;
	char crc_key[32] = "", serial_key[128] = "", lower[512];
	ensure_dat(system);
	if (crc && crc[0]) snprintf(crc_key, sizeof(crc_key), "C%s", crc);
	if (serial && serial[0]) serialkeys(serial, serial_key, sizeof(serial_key));
	snprintf(lower, sizeof(lower), "%s", file);
	for (size_t i = 0; lower[i]; i++) lower[i] = (char)tolower((unsigned char)lower[i]);
	found = lookup(crc_key); if (!found && serial_key[0]) found = lookup(serial_key);
	if (!found) found = lookup(lower);
	if (!found) { char *dot = strrchr(lower, '.'); if (dot) { *dot = 0; found = lookup(lower); } }
	if (found) { snprintf(name, n, "%s", found); return 1; }
	return 0;
}
int scrape_prepare(const char *system, struct scrape *s)
{
	int ns; const struct scrape_source *src = scrape_sources(system, &ns);
	char dir[1200];
	scraper_cache_path(dir, sizeof(dir), "dat"); scraper_mkdirs(dir);
	for (int i = 0; i < ns; i++) {
		char safe[600], full[1200], url[2048];
		safe_name(safe, sizeof(safe), src[i].dat);
		scraper_cache_path(full, sizeof(full), "dat/");
		strncat(full, safe, sizeof(full) - strlen(full) - 1);
		strncat(full, ".dat", sizeof(full) - strlen(full) - 1);
		if (fresh(full, 30)) continue;
		if (s->cancel) break;
		char enc[1024];
		/* encode spaces and odd characters in the DAT name */
		{
			size_t k = 0;
			for (const char *p = src[i].dat; *p && k + 4 < sizeof(enc); p++) {
				unsigned char c = (unsigned char)*p;
				if (isalnum(c) || c == '-' || c == '_' || c == '.' ) enc[k++] = (char)c;
				else k += (size_t)snprintf(enc + k, sizeof(enc) - k, "%%%02X", c);
			}
			enc[k] = 0;
		}
		snprintf(url, sizeof(url), "https://raw.githubusercontent.com/libretro/libretro-database/master/%s%s/%s.dat",
			 strcmp(src[i].dir, "dat") ? "metadat/" : "", src[i].dir, enc);
		scraper_download(url, full, 60000);	/* else the old one is used */
	}
	return 0;
}

/* A file of an index is written beside the old one, and takes its place once
 * it is whole. 0: it has */
static void index_path(char *dst, size_t n, const char *name, const char *end)
{
	char rel[600];
	snprintf(rel, sizeof(rel), "index/%s%s", name, end);
	scraper_cache_path(dst, n, rel);
}
FILE *scrape_index_open(const char *name)
{
	char tmp[1200];
	index_path(tmp, sizeof(tmp), name, ".tmp");
	return fopen(tmp, "w");
}
int scrape_index_close(FILE *f, const char *name)
{
	char path[1200], tmp[1200];
	int bad = ferror(f) || fflush(f) || fsync(fileno(f));
	index_path(path, sizeof(path), name, "");
	index_path(tmp, sizeof(tmp), name, ".tmp");
	if (fclose(f) || bad || rename(tmp, path)) { unlink(tmp); return -1; }
	return 0;
}

/* ------------------------------------------------------ LaunchBox index */

static int lb_platform_idx(const char *name)
{
	for (size_t i = 0; i < NPLATFORMS; i++) if (!strcmp(name, platforms[i].lb)) return (int)i;
	return -1;
}
/* the place of LaunchBox's region among those that are <want>, -1: it is not */
static int region_at(const char *region, const char *want)
{
	static const char *const us[] = {"North America","United States","Canada",NULL};
	static const char *const eu[] = {"Europe","United Kingdom","Germany","France","Spain","Italy","Netherlands","Sweden","Scandinavia","Australia","Greece","Portugal","Finland","Norway","Denmark","Russia","Poland",NULL};
	const char *const *list = !strcmp(want, "USA") ? us : !strcmp(want, "Europe") ? eu : NULL;
	for (int i = 0; list && list[i]; i++) if (!strcmp(region, list[i])) return i;
	return strcmp(region, strcmp(want, "UK") ? want : "United Kingdom") ? -1 : 0;
}
/* The files of a list of the index ("region=file|..." or "file|..."), at
 * most <max>, the best region first (within one, the list's order). <model>
 * not NULL: the list is photos of the medium, and only the regions whose
 * cartridge is the 3D model's count. */
int scrape_lb_best(const char *list, const char *file, const char *model, char (*out)[512], int max)
{
	struct scrape_regions w;
	int n = 0, rank[16];

	if (!list) return 0;
	if (max > 16) max = 16;
	scrape_regions_wanted(file, &w);
	while (*list) {
		size_t len = strcspn(list, "|");
		const char *p = list, *eq = memchr(p, '=', len), *f = eq ? eq + 1 : p;
		char region[64] = "";
		int r, i, at = -1, flen = (int)(len - (size_t)(f - p));

		if (eq) snprintf(region, sizeof(region), "%.*s", (int)(eq - p), p);
		list += len; if (*list) list++;
		if (flen <= 0) continue;
		/* a Famicom cartridge is not a Game Pak; the disk cards
		 * came out in Japan only: the others are cartridges */
		if (model && !strcmp(model, "nes") && !strcmp(region, "Japan")) continue;
		if (model && !strcmp(model, "fds") && region[0] && strcmp(region, "Japan")) continue;
		for (r = 0; r < w.n; r++) if ((at = region_at(region, w.r[r])) >= 0) break;
		/* after those: no region, then any. Photos of one region stay
		 * in order: a real one is before a fan's remake */
		if (at < 0 && region[0]) r++;
		r = r * 32 + (at > 0 && !model ? at : 0);
		for (i = n; i > 0 && rank[i - 1] > r; i--) ;
		if (i == max) continue;
		if (n < max) n++;
		memmove(out + i + 1, out + i, (size_t)(n - 1 - i) * sizeof(out[0]));
		memmove(rank + i + 1, rank + i, (size_t)(n - 1 - i) * sizeof(rank[0]));
		snprintf(out[i], sizeof(out[0]), "%.*s", flen, f);
		rank[i] = r;
	}
	return n;
}

void scrape_lb_free(struct scrape_lb_game *g)
{
	free(g->boxes); free(g->titles); free(g->photos); free(g->plays);
	memset(g, 0, sizeof(*g));
}

/* a line of a platform's index, cut into its columns */
enum { COL_ID, COL_NAMES, COL_BOXES, COL_TITLES, COL_PHOTOS, COL_PLAYS, COLS };
struct lbline { char *line; const char *col[COLS]; };

/* the games of a platform with that title (a key), in *out; their number */
static int lb_called(const char *system, const char *key, struct lbline **out)
{
	char plat[128], full[1200], *line = NULL;
	size_t cap = 0;
	int n = 0;
	FILE *f;

	*out = NULL;
	if (scrape_lb_platform(system, plat, sizeof(plat))) return 0;
	for (size_t i = 0; plat[i]; i++) if (!isalnum((unsigned char)plat[i])) plat[i] = '_';
	scraper_cache_path(full, sizeof(full), "index/");
	strncat(full, plat, sizeof(full) - strlen(full) - 1);
	strncat(full, ".tsv", sizeof(full) - strlen(full) - 1);
	if (!(f = fopen(full, "r"))) return 0;
	while (getline(&line, &cap, f) >= 0) {
		char *names, *save = NULL, *p = line;
		struct lbline l = { NULL, {"", "", "", "", "", ""} }, *more;
		int hit = 0;

		line[strcspn(line, "\r\n")] = 0;
		for (int c = 0; c < COLS && p; c++) {
			l.col[c] = p;
			if ((p = strchr(p, '\t'))) *p++ = 0;
		}
		if (!(names = strdup(l.col[COL_NAMES]))) break;
		for (char *t = strtok_r(names, "|", &save); t && !hit; t = strtok_r(NULL, "|", &save)) {
			char k[512]; scrape_title_key(t, k, sizeof(k));
			hit = !strcmp(k, key);
		}
		free(names);
		if (!hit) continue;
		if (!(more = realloc(*out, (size_t)(n + 1) * sizeof(**out)))) break;
		*out = more;
		/* the line is kept: the next one gets a buffer of its own */
		l.line = line; line = NULL; cap = 0;
		more[n++] = l;
	}
	free(line); fclose(f);
	return n;
}

/* how well a game with the dump's title (<key>, <close>) fits it: a tag of
 * its name counts most, then the region, then how the title is spelled, as
 * the game's main name (the first) or another */
static int lb_score(const struct lbline *g, const char *source, const char *key, const char *close, const struct scrape_regions *from)
{
	char *names = strdup(g->col[COL_NAMES]), *save = NULL;
	int tagged = 0, ours = 0, said = 0, plain = 0, spelled = 0, main = 1;

	for (char *t = names ? strtok_r(names, "|", &save) : NULL; t; t = strtok_r(NULL, "|", &save), main = 0) {
		char k[512], tag[256];
		const char *p = t;
		int tags = 0, same = 0, sp;
		scrape_title_key(t, k, sizeof(k));
		if (strcmp(k, key)) continue;
		for (; scrape_tag_next(&p, tag, sizeof(tag)); tags = 1) {
			int r = scrape_tag_region(tag, from);
			if (scrape_tag_has(source, tag)) tagged = 1;
			if (r) said = 1;
			if (r > 0) ours = 1;
		}
		if (!tags) { plain = 1; scrape_title_close(t, k, sizeof(k)); same = !strcmp(k, close); }
		sp = main ? 2 + same : same;
		if (sp > spelled) spelled = sp;
	}
	free(names);
	return tagged * 100 + (ours ? 20 : !said || plain ? 10 : 0) + spelled;
}

static int listed(const char *list)
{
	int n = *list != 0;
	for (; *list; list++) n += *list == '|';
	return n;
}

/* Of games of one title, the one the dump's name means (X7 Scraper's
 * which()): LaunchBox has hacks, prototypes and other publishers' games under
 * the title of a famous one. Between equals, one with many times the pictures
 * is the known one; else -1: they can't be told apart */
static int which(const struct lbline *g, int n, const char *source)
{
	struct scrape_regions from;
	char key[512], close[512];
	int best = -1, at = -1, most = 0, next = -1;

	if (n < 2) return n - 1;
	scrape_title_key(source, key, sizeof(key));
	scrape_title_close(source, close, sizeof(close));
	scrape_regions_from(source, &from);
	for (int i = 0; i < n; i++) {
		int sc = lb_score(&g[i], source, key, close, &from);
		int pics = listed(g[i].col[COL_BOXES]) + listed(g[i].col[COL_PHOTOS]);
		if (sc < best) continue;
		if (sc > best) { best = sc; at = i; most = pics; next = -1; }
		else if (pics > most) { at = i; next = most; most = pics; }
		else if (pics > next) next = pics;
	}
	return next >= 0 && most < 4 * (next > 1 ? next : 1) ? -1 : at;
}

static void lb_keep(char **dst, const char *list)
{
	if (!*dst && *list) *dst = strdup(list);
}

/* The pictures of the game called <title>, of the kinds <g> has none of yet.
 * The photos are of the game meant among all of that title: they may be of
 * another publisher's. The box fronts and screens are of the one meant among
 * those that have any */
void scrape_lb_find(const char *system, const char *title, struct scrape_lb_game *g)
{
	int photos = 0, fronts = 0;	/* a platform had the say */
	char key[512];

	scrape_title_key(title, key, sizeof(key));
	for (const char *sys = system, *next; key[0] && sys && !(photos && fronts); sys = next) {
		struct lbline *l;
		int n = lb_called(sys, key, &l), i, k = 0;

		next = sys == system ? lb_second(system) : NULL;
		if (n && !photos) {
			i = which(l, n, title);
			if (i >= 0) lb_keep(&g->photos, l[i].col[COL_PHOTOS]);
			photos = i < 0 || l[i].col[COL_PHOTOS][0];
		}
		for (i = 0; i < n; i++)
			if (l[i].col[COL_BOXES][0] || l[i].col[COL_TITLES][0] || l[i].col[COL_PLAYS][0]) { struct lbline t = l[k]; l[k++] = l[i]; l[i] = t; }
		if (k && !fronts) {
			fronts = 1;
			if ((i = which(l, k, title)) >= 0) {
				lb_keep(&g->boxes, l[i].col[COL_BOXES]);
				lb_keep(&g->titles, l[i].col[COL_TITLES]);
				lb_keep(&g->plays, l[i].col[COL_PLAYS]);
			}
		}
		for (i = 0; i < n; i++) free(l[i].line);
		free(l);
	}
}

/* LaunchBox Metadata.xml: compact in-memory games of the platforms we use.
 * col: front boxes, title screens, gameplay pictures, then the photos of
 * the medium by type (a photo before a fan's remake of one) */
enum { LB_BOX, LB_TITLE, LB_PLAY, LB_PHOTO, LB_NCOL = LB_PHOTO + 4 };
static const char *const lb_media[] = {"Cart - Front","Fanart - Cart - Front","Disc","Fanart - Disc"};
struct lbg { char *id, *names, *col[LB_NCOL]; int plat; int next; };
/* which of lb_media show what a platform's games came on (bits) */
static int media_types(const char *platform)
{
	static const char *const none[] = {"Arcade","OpenBOR","Nintendo Game & Watch","Arduboy","Sony PocketStation",
		"Sega Naomi","Sammy Atomiswave","Sega Dreamcast VMU","WASM-4","Uzebox",NULL};
	static const char *const cd[] = {"Sega CD","NEC TurboGrafx-CD","Sony Playstation","Sony Playstation 2","NEC PC-FX","ScummVM",
		"Sony Playstation 3","Sony PSP","Sony PSP Minis","Sega Saturn","Sega Dreamcast","Nintendo GameCube","Nintendo Wii","Microsoft Xbox",
		"SNK Neo Geo CD","Philips CD-i","3DO Interactive Multiplayer","Commodore Amiga CD32",NULL};
	static const char *const floppy[] = {"Commodore Amiga","Atari ST","MS-DOS","NEC PC-8801","Sharp X1",
		"Commodore 128","Apple II","Apple Mac OS","NEC PC-9801","Sharp X68000","BBC Microcomputer System",NULL};
	for (int i = 0; none[i]; i++) if (!strcmp(platform, none[i])) return 0;
	for (int i = 0; cd[i]; i++) if (!strcmp(platform, cd[i])) return 4 | 8;
	for (int i = 0; floppy[i]; i++) if (!strcmp(platform, floppy[i])) return 1 | 2 | 4 | 8;
	return 1 | 2;
}
/* can a sticker of a system of that platform be a screen? */
static int keeps_screens(const char *lb)
{
	for (size_t i = 0; i < NPLATFORMS; i++) {
		int kind;
		if (strcmp(platforms[i].lb, lb)) continue;
		kind = scrape_kind(platforms[i].sys);
		if (kind == KIND_BOARD || kind == KIND_SCREEN || kind == KIND_COMPUTER) return 1;
	}
	return 0;
}
static struct lbg *lb_games;
static int lb_n, lb_cap;
#define LB_HB 131072
static int *lb_buckets;
static unsigned strhash(const char *s) { unsigned h = 2166136261u; while (*s) h = (h ^ (unsigned char)*s++) * 16777619u; return h; }
static int lb_add(const char *id, const char *name, int plat)
{
	if (lb_n == lb_cap) {
		int nc = lb_cap ? lb_cap * 2 : 4096;
		struct lbg *p = realloc(lb_games, (size_t)nc * sizeof(*lb_games));
		if (!p) return -1;
		lb_games = p; lb_cap = nc;
	}
	struct lbg *g = &lb_games[lb_n];
	memset(g, 0, sizeof(*g));
	g->id = strdup(id); g->names = strdup(name); g->plat = plat;
	if (!g->id || !g->names) { free(g->id); free(g->names); return -1; }
	unsigned h = strhash(id) & (LB_HB - 1);
	g->next = lb_buckets[h];
	lb_buckets[h] = lb_n;
	return lb_n++;
}
static int lb_find(const char *id)
{
	unsigned h = strhash(id) & (LB_HB - 1);
	for (int i = lb_buckets[h]; i >= 0; i = lb_games[i].next) if (!strcmp(lb_games[i].id, id)) return i;
	return -1;
}
static void lb_append(char **dst, const char *s, char sep)
{
	if (!s || !*s) return;
	size_t a = *dst ? strlen(*dst) : 0, b = strlen(s);
	char *p = malloc(a + b + 2);
	if (!p) return;
	size_t k = 0;
	if (a) { memcpy(p, *dst, a); p[a] = sep; k = a + 1; }
	for (size_t i = 0; i < b && s[i]; i++) {
		char c = s[i];
		if (c == '\n' || c == '\r' || c == '\t' || c == '|') c = ' ';
		p[k++] = c;
	}
	p[k] = 0;
	free(*dst); *dst = p;
}
void scrape_unescape(char *s)
{
	char *r = s, *w = s;
	while (*r) {
		if (*r == '&') {
			char *semi = strchr(r, ';');
			if (semi && semi - r < 10) {
				int n = (int)(semi - r - 1);
				const char *e = r + 1;
				if (n == 3 && !strncmp(e, "amp", 3)) { *w++ = '&'; r = semi + 1; continue; }
				if (n == 2 && !strncmp(e, "lt", 2)) { *w++ = '<'; r = semi + 1; continue; }
				if (n == 2 && !strncmp(e, "gt", 2)) { *w++ = '>'; r = semi + 1; continue; }
				if (n == 4 && !strncmp(e, "quot", 4)) { *w++ = '"'; r = semi + 1; continue; }
				if (n == 4 && !strncmp(e, "apos", 4)) { *w++ = '\''; r = semi + 1; continue; }
				if (n > 1 && e[0] == '#') {
					unsigned cp = 0;
					if (e[1] == 'x' || e[1] == 'X') cp = (unsigned)strtoul(e + 2, NULL, 16);
					else cp = (unsigned)strtoul(e + 1, NULL, 10);
					if (cp >= 32 && cp < 0x80) { *w++ = (char)cp; r = semi + 1; continue; }
					/* as UTF-8: never longer than "&#" and its digits */
					if (cp >= 0xa0 && cp < 0x800) { *w++ = (char)(0xc0 | cp >> 6); *w++ = (char)(0x80 | (cp & 63)); r = semi + 1; continue; }
				}
			}
		}
		*w++ = *r++;
	}
	*w = 0;
}
int scrape_lb_build(struct scrape *s)
{
	char dir[1200], stamp[1200], xml[1300];
	struct statvfs fs;
	char *line = NULL; size_t cap = 0;
	int section = 0, none; /* 1 Game, 2 AlternateName, 3 Image */
	char id[64] = "", plat[256] = "", name[1024] = "", alt[1024] = "", file[512] = "", type[64] = "", reg[128] = "";
	scraper_cache_path(dir, sizeof(dir), "index"); scraper_mkdirs(dir);
	/* the mark's name says the index's layout: one of an older layout
	 * has none, and is built again */
	scraper_cache_path(stamp, sizeof(stamp), "index/.launchbox-5");
	if (fresh(stamp, 30)) return 0;
	/* without a new list the old one is used, if there is one */
	none = access(stamp, F_OK) ? -1 : 0;
	scraper_cache_path(xml, sizeof(xml), "Metadata.xml");
	unlink(xml);
	if (!statvfs(dir, &fs) && (unsigned long long)fs.f_bavail * fs.f_frsize < (unsigned long long)SCRAPE_LB_ROOM << 20) {
		scraper_log("LaunchBox list: no room for it");
		return none ? -2 : 0;
	}
	/* 100 MB: a connection that broke gets a second try */
	for (int n = 0; http_android_zip_url_entry("https://gamesdb.launchbox-app.com/Metadata.zip", "Metadata.xml", xml, &s->cancel, 60000); n++) {
		unlink(xml);
		if (n || s->cancel) { scraper_log("LaunchBox list: not downloaded"); return none; }
	}
	FILE *f = fopen(xml, "r");
	if (!f) { unlink(xml); return none; }
	lb_buckets = malloc(LB_HB * sizeof(int)); if (!lb_buckets) { fclose(f); unlink(xml); return none; }
	for (int i = 0; i < LB_HB; i++) lb_buckets[i] = -1;
	lb_n = lb_cap = 0;
	while (getline(&line, &cap, f) >= 0 && !s->cancel) {
		char *p = line;
		while (*p == ' ' || *p == '\t') p++;
		char *e = p + strlen(p);
		while (e > p && (e[-1] == '\r' || e[-1] == '\n' || e[-1] == ' ' || e[-1] == '\t')) *--e = 0;
		if (!strcmp(p, "<Game>")) { section = 1; id[0] = plat[0] = name[0] = 0; continue; }
		if (!strcmp(p, "<GameAlternateName>")) { section = 2; id[0] = alt[0] = 0; continue; }
		if (!strcmp(p, "<GameImage>")) { section = 3; id[0] = file[0] = type[0] = reg[0] = 0; continue; }
		if (!strcmp(p, "</Game>")) {
			if (id[0] && name[0] && plat[0]) {
				int pi = lb_platform_idx(plat);
				if (pi >= 0) lb_add(id, name, pi);
			}
			section = 0; continue;
		}
		if (!strcmp(p, "</GameAlternateName>")) {
			if (id[0] && alt[0]) { int gi = lb_find(id); if (gi >= 0) lb_append(&lb_games[gi].names, alt, '|'); }
			section = 0; continue;
		}
		if (!strcmp(p, "</GameImage>")) {
			int gi = id[0] && file[0] ? lb_find(id) : -1;
			if (gi >= 0) {
				const struct platform *pl = &platforms[lb_games[gi].plat];
				int col = -1, region = 0;
				/* screens only where a sticker can be one */
				int screens = keeps_screens(pl->lb);
				if (!strcmp(type, "Box - Front")) { col = LB_BOX; region = 1; }
				else if (!strcmp(type, "Screenshot - Game Title")) { if (screens) col = LB_TITLE; }
				else if (!strcmp(type, "Screenshot - Gameplay")) { if (screens) col = LB_PLAY; }
				else for (int m = 0; m < 4; m++)
					if (!strcmp(type, lb_media[m]) && (media_types(pl->lb) & (1 << m))) { col = LB_PHOTO + m; region = 1; }
				if (col >= 0) {
					char ent[700];
					if (region) snprintf(ent, sizeof(ent), "%s=%s", reg, file);
					else snprintf(ent, sizeof(ent), "%s", file);
					lb_append(&lb_games[gi].col[col], ent, '|');
				}
			}
			section = 0; continue;
		}
		if (section && *p == '<') {
			char k[64] = "", v[2048] = "";
			if (sscanf(p, "<%63[^>]>%2047[^<]", k, v) == 2) {
				scrape_unescape(v);
				if (!strcmp(k, "DatabaseID")) snprintf(id, sizeof(id), "%s", v);
				else if (!strcmp(k, "Platform")) snprintf(plat, sizeof(plat), "%s", v);
				else if (!strcmp(k, "Name")) snprintf(name, sizeof(name), "%s", v);
				else if (!strcmp(k, "AlternateName")) snprintf(alt, sizeof(alt), "%s", v);
				else if (!strcmp(k, "FileName")) snprintf(file, sizeof(file), "%s", v);
				else if (!strcmp(k, "Type")) snprintf(type, sizeof(type), "%s", v);
				else if (!strcmp(k, "Region")) snprintf(reg, sizeof(reg), "%s", v);
			}
		}
	}
	free(line); fclose(f);
	int ok = 0;
	scraper_log("LaunchBox list: %d games", lb_n);
	if (!s->cancel && lb_games) {
		/* one file per platform, one game per line:
		 * id \t names \t boxes \t titles \t photos \t gameplay */
		ok = 1;
		for (size_t pi = 0; pi < NPLATFORMS; pi++) {
			FILE *w = NULL;
			char fn[512]; snprintf(fn, sizeof(fn), "%s", platforms[pi].lb);
			for (size_t j = 0; fn[j]; j++) if (!isalnum((unsigned char)fn[j])) fn[j] = '_';
			strncat(fn, ".tsv", sizeof(fn) - strlen(fn) - 1);
			for (int i = 0; i < lb_n; i++) {
				const struct lbg *g = &lb_games[i];
				int any = 0, photos = 0;
				if (g->plat != (int)pi) continue;
				for (int c = 0; c < LB_NCOL; c++) if (g->col[c]) any = 1;
				if (!any) continue;
				if (!w && !(w = scrape_index_open(fn))) { ok = 0; break; }
				fprintf(w, "%s\t%s\t%s\t%s\t", g->id, g->names,
					g->col[LB_BOX] ? g->col[LB_BOX] : "", g->col[LB_TITLE] ? g->col[LB_TITLE] : "");
				for (int c = LB_PHOTO; c < LB_NCOL; c++)
					if (g->col[c]) fprintf(w, "%s%s", photos++ ? "|" : "", g->col[c]);
				fprintf(w, "\t%s\n", g->col[LB_PLAY] ? g->col[LB_PLAY] : "");
			}
			if (w && scrape_index_close(w, fn)) ok = 0;
		}
	}
	for (int i = 0; i < lb_n; i++) {
		free(lb_games[i].id); free(lb_games[i].names);
		for (int c = 0; c < LB_NCOL; c++) free(lb_games[i].col[c]);
	}
	free(lb_games); lb_games = NULL; lb_n = lb_cap = 0;
	free(lb_buckets); lb_buckets = NULL;
	unlink(xml);
	if (ok) { FILE *st = fopen(stamp, "w"); if (st) fclose(st); }
	return ok ? 0 : none;
}
