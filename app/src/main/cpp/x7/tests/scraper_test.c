// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * A game's whole search (scraper.c's art_for()) with a pretend network: what
 * each source is asked, in what order, and which picture wins. Built and run
 * by scraper_test.sh on a PC.
 *
 * A picture here is a text, "IMG <width> <height> <loss>": the loss is what
 * the pretend scraper_fit() says of it.
 */
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
/* pretend time: only the pauses and the pages that are slow take any */
static long long passed;		/* microseconds */
static int stop_asleep;			/* Cancel is pressed during a pause */
#define usleep(us) ((void)(passed += (us), scraper.cancel |= stop_asleep))
#define clock_gettime(id, t) ((void)((t)->tv_sec = 1000 + (time_t)(passed / 1000000), (t)->tv_nsec = (long)(passed % 1000000) * 1000))
#include "../scraper.c"

static char dir[] = "/tmp/x7scrape.XXXXXX";
static int failed;

static void check(int ok, const char *what)
{
	printf("%s %s\n", ok ? "PASS" : "FAIL", what);
	failed += !ok;
}

/* ------------------------------------------------- what the app has */

const char *plat_cache_dir(void) { return dir; }
const char *plat_files_dir(void) { return dir; }
void path_of(char *dst, size_t n, const char *path) { snprintf(dst, n, "%s%s", dir, path); }
static const struct gsystem card[] = { { .folder = "gb" }, { .folder = "gbc" }, { .folder = "arcade" } };
int games_nshown(void) { return 3; }
const struct gsystem *games_get(int i) { return &card[i]; }
const char *i18n_tr(const char *key) { return key; }
/* two games: one in a folder, one that is its folder's only one */
static struct ggame both[2];
const struct ggame *games_all(int i, int *n) { *n = i ? 0 : 2; return i ? NULL : both; }
int games_key_of(const char *folder, const struct ggame *g, char *dst, size_t n)
{
	(void)folder;
	return snprintf(dst, n, "%s", g == both ? "Action/A (USA).gb" : "B") >= (int)n ? -1 : 0;
}
struct x7_system *games_model(int i) { (void)i; return NULL; }

int image_android_rgba(const char *file, uint8_t **rgba, int *w, int *h)
{
	FILE *f = fopen(file, "r");
	int loss, ok = f && fscanf(f, "IMG %d %d 0.%d", w, h, &loss) == 3;

	if (f)
		fclose(f);
	if (!ok)
		return -1;
	*rgba = malloc((size_t)*w * *h * 4);
	(*rgba)[0] = (uint8_t)loss;
	return 0;
}

int scraper_fit(const struct fit_image *img, const char *model, float aspect,
		enum fit_shows shows, uint16_t **px, int *w, int *h, float *loss)
{
	(void)model; (void)aspect; (void)shows;
	*loss = img->rgba[0] / 100.0f;
	*w = *h = 8;
	*px = calloc(64, sizeof(**px));
	return 0;
}

int scraper_fit_has_shell(const char *model) { return strcmp(model, "mv") != 0; }

/* the pretend network: the first page whose part is in the address answers,
 * after <secs> seconds, but only as many <times> (0: always). Code 0: none */
struct page { const char *part; int code; const char *body; int times, secs; };
static const struct page *net;
static char asked[64][1024];
static long long when[64];	/* it was asked, in us */
static char told[64][sizeof(scraper.status)];	/* what the user was told then */
static int nasked, served[16];

static const struct page *serve(const char *url)
{
	static const struct page none = { "", 404, "" };
	const struct page *p = net;

	if (nasked < 64) {
		when[nasked] = passed;
		snprintf(told[nasked], sizeof(told[0]), "%s", scraper.status);
		snprintf(asked[nasked++], sizeof(asked[0]), "%s", url);
	}
	while (p && p->part && (!strstr(url, p->part) || (p->times && served[p - net] >= p->times)))
		p++;
	if (!p || !p->part)
		return &none;
	served[p - net]++;
	passed += p->secs * 1000000LL;
	return p;
}

static void go(const struct page *pages)
{
	net = pages;
	nasked = 0;
	memset(served, 0, sizeof(served));
	memset(rests, 0, sizeof(rests));
	ss_why = NULL; ss_bad_login = 0; lr_off = 0; no_list = 0;
	no_write = 0;
}

int http_android_get(const char *url, const char *const *headers,
		     unsigned char **out, size_t *n, int timeout_ms)
{
	const struct page *p = serve(url);

	(void)headers; (void)timeout_ms;
	*out = (unsigned char *)strdup(p->body);
	*n = strlen(p->body);
	return p->code ? p->code : -1;
}

int http_android_download(const char *url, const char *dest,
			  const char *const *headers, volatile int *cancel, int timeout_ms)
{
	const struct page *p = serve(url);
	FILE *f;

	(void)headers; (void)cancel; (void)timeout_ms;
	if (p->code != 200)
		return p->code ? -p->code : -1;
	if (!(f = fopen(dest, "w")))
		return -1;
	fputs(p->body, f);
	return fclose(f) ? -1 : 0;
}

int http_android_zip_url_entry(const char *url, const char *entry, const char *dest, volatile int *cancel, int timeout_ms)
{
	(void)url; (void)entry; (void)dest; (void)cancel; (void)timeout_ms;
	return -1;
}

/* how many requests had <part> in their address; the place of the first */
static int times(const char *part)
{
	int n = 0;

	for (int i = 0; i < nasked; i++)
		n += strstr(asked[i], part) != NULL;
	return n;
}

static int place(const char *part)
{
	for (int i = 0; i < nasked; i++)
		if (strstr(asked[i], part))
			return i;
	return -1;
}

/* ------------------------------------------------------------- files */

static const char fox[] = "The quick brown fox jumps over the lazy dog";	/* CRC 414FA339 */

static const char *put(const char *rel, const void *data, size_t n)
{
	static char path[4][600];
	static int k;
	char *p = path[k++ & 3], up[600];
	FILE *f;

	snprintf(p, sizeof(path[0]), "%s/%s", dir, rel);
	snprintf(up, sizeof(up), "%s", p);
	*strrchr(up, '/') = 0;
	scraper_mkdirs(up);
	if ((f = fopen(p, "wb"))) {
		fwrite(data, 1, n, f);
		fclose(f);
	}
	return p;
}

static const char *text(const char *rel, const char *s) { return put(rel, s, strlen(s)); }

static unsigned char *num(unsigned char *p, unsigned v, int n)
{
	while (n--) {
		*p++ = (unsigned char)v;
		v >>= 8;
	}
	return p;
}

/* a zip of files that all hold the fox, not packed */
static const char *zip(const char *rel, const char *const *names)
{
	unsigned char b[4096], *p = b, *start;
	unsigned at[8], len = sizeof(fox) - 1;
	int n;

	for (n = 0; names[n]; n++) {
		at[n] = (unsigned)(p - b);
		memcpy(p, "PK\3\4", 4);
		p = num(num(num(num(num(num(p + 4, 20, 2), 0, 8), 0x414FA339, 4), len, 4), len, 4), (unsigned)strlen(names[n]), 2);
		p = num(p, 0, 2);
		memcpy(p, names[n], strlen(names[n]));
		p += strlen(names[n]);
		memcpy(p, fox, len);
		p += len;
	}
	start = p;
	for (int i = 0; i < n; i++) {
		memcpy(p, "PK\1\2", 4);
		p = num(num(num(num(num(p + 4, 20, 2), 20, 2), 0, 8), 0x414FA339, 4), len, 4);
		p = num(num(num(num(num(p, len, 4), (unsigned)strlen(names[i]), 2), 0, 4), 0, 8), at[i], 4);
		memcpy(p, names[i], strlen(names[i]));
		p += strlen(names[i]);
	}
	memcpy(p, "PK\5\6", 4);
	p = num(num(num(p + 4, 0, 4), (unsigned)n, 2), (unsigned)n, 2);
	p = num(num(num(p, 0, 4), (unsigned)(start - b), 4), 0, 2);
	return put(rel, b, (size_t)(p - b));
}

/* --------------------------------------------------------- the search */

static struct art got;	/* what the last run chose: want, src, loss */
static char sticker[600];

static int run_as(const char *file, const char *system, const char *model, const struct page *pages)
{
	static char key[5][32];		/* got's, afterwards */
	struct art a = { .file = file, .model = model, .key = (const char (*)[32])key, .aspect = 1, .kind = scrape_kind(model) };
	int rc;

	go(pages);
	source_keys(system, model, key);
	snprintf(sticker, sizeof(sticker), "%s/sticker.x7l", dir);
	unlink(sticker);
	rc = art_for(&a, sticker);
	got = a;
	return rc;
}

static int run(const char *file, const char *system, const struct page *pages) { return run_as(file, system, system, pages); }

static int won(enum want want, int src) { return (int)got.want == (int)want && got.src == src; }

#define PIC(loss) "IMG 300 300 0." #loss

static void test_screenscraper(void)
{
	static const char *const one[] = { "docs/", "docs/readme.txt", "Fox (USA).gb", NULL }, *const two[] = { "a.rom", "b.rom", NULL };
	/* (with a comma too many, as it sends now and then) */
	static const char game[] = "{\"response\":{\"jeu\":{\"id\":\"1\",\"medias\":["
		"{\"type\":\"box-2D\",\"region\":\"us\",\"url\":\"https://ss.example/box\"},"
		"{\"type\":\"support-texture\",\"region\":\"jp\",\"url\":\"https://ss.example/label-jp\"},"
		"{\"type\":\"support-texture\",\"region\":\"us\",\"url\":\"http://ss.example/label-us\"},\n],\n}}}";
	const struct page ok[] = { { "jeuInfos", 200, game }, { "label-us", 200, PIC(10) }, { "label-jp", 200, PIC(10) }, { "box", 200, PIC(10) }, { NULL, 0, NULL } };
	const struct page poor[] = { { "jeuInfos", 200, game }, { "label-us", 200, PIC(60) }, { "label-jp", 200, PIC(50) }, { "/box", 200, PIC(20) }, { NULL, 0, NULL } };
	const struct page no_game[] = { { "jeuInfos", 200, "{\"response\":{\"jeu\":{\"id\":\"1\",\"notgame\":\"true\",\"medias\":[{\"type\":\"support-texture\",\"region\":\"us\",\"url\":\"https://ss.example/label-us\"}]}}}" },
		{ "label-us", 200, PIC(10) }, { NULL, 0, NULL } };
	const struct page quota[] = { { "jeuInfos", 430, "" }, { NULL, 0, NULL } };
	const struct page key[] = { { "jeuInfos", 403, "Erreur de login : V\xc3\xa9rifier vos identifiants d\xc3\xa9veloppeur !" }, { NULL, 0, NULL } };
	const struct page unknown[] = { { "jeuInfos", 431, "Faite du tri dans vos fichiers roms et repassez demain !" }, { NULL, 0, NULL } };
	const struct page msx[] = { { "systemeid=116&", 431, "" }, { "systemeid=113&", 200, game }, { "label-us", 200, PIC(10) }, { NULL, 0, NULL } };
	const struct page name[] = { { "jeuInfos", 400, "Probl\xc3\xa8me dans le nom du fichier rom" }, { NULL, 0, NULL } };
	const struct page closed[] = { { "jeuInfos", 200, "API totalement ferm\xc3\xa9" }, { NULL, 0, NULL } };
	const struct page busy[] = { { "jeuInfos", 429, "", 2 }, { "jeuInfos", 200, game }, { "label-us", 200, PIC(10) }, { NULL, 0, NULL } };
	const struct page down[] = { { "jeuInfos", 503, "" }, { NULL, 0, NULL } };
	const struct page full[] = { { "jeuInfos", 200, game }, { "label-us", 430, "" }, { NULL, 0, NULL } };
	const struct page garbled[] = { { "jeuInfos", 200, "<br />Warning: mysql_connect()" }, { NULL, 0, NULL } };
	const struct page cut[] = { { "jeuInfos", 200, "{\"response\":{\"ssuser\":{\"quotarefu\":\"0\"" }, { NULL, 0, NULL } };
	const char *file = zip("roms/gb/fox.zip", one), *big;
	long long first;
	FILE *f;

	check(run(file, "gb", ok) == 1 && won(WANT_LABEL, SRC_SS) && !times("label-jp"), "ScreenScraper: the label of the user's region");
	check(times("&romnom=Fox%20%28USA%29.gb&romtaille=43&crc=414FA339") == 1 && !times("md5="), "ScreenScraper: a zip is the game in it");
	check(times("systemeid=9&") == 1 && times("jeuInfos") == 1, "ScreenScraper: asked once");
	check(!access(sticker, F_OK), "the sticker is written");
	check(run(file, "gb", poor) == 1 && won(WANT_BOX, SRC_SS), "a box front that suits beats two poor labels");
	run(text("roms/gb/Fox (USA).gb", fox), "gb", ok);
	check(times("crc=414FA339&md5=9e107d9d372bb6826bd81d3542a419d6&sha1=2fd4e1c67a2d28fced849ee1bb76e7391b93eb12") == 1, "ScreenScraper: a file with its sums");
	run(zip("roms/mame/two.zip", two), "arcade", ok);
	check(times("&romnom=two.zip&") == 1 && !times("support-texture"), "ScreenScraper: an arcade set is its zip");
	big = zip("roms/ps2/big.zip", (const char *const[]){ "Big (USA).iso", NULL });
	if ((f = fopen(big, "r+"))) {	/* the size in the directory: not there */
		fseek(f, -22 - 13 - 46 + 24, SEEK_END);
		fputs("\xff\xff\xff\xff", f);
		fclose(f);
	}
	run(big, "ps2", ok);
	check(times("&romnom=big.zip&") == 1, "ScreenScraper: a zip of 4 GB or more is only itself");
	text("roms/psx/Game/Game (Disc 1).cue", "FILE");
	run(text("roms/psx/Game/Game.m3u", "\xef\xbb\xbf#EXTM3U\nmissing.cue\r\nGame (Disc 1).cue\r\n"), "psx", ok);
	check(times("&romnom=Game%20%28Disc%201%29.cue&") == 1, "ScreenScraper: an .m3u is its first disc");
	check(run(file, "gb", no_game) == 0 && !times("label-us"), "ScreenScraper: what is no game has no label");
	run(file, "gb", quota);
	check(ss_why && strstr(ss_why, "quota") && rest_of(SS_API)->until == uptime() + 300 && got.silent == 1u << SRC_SS, "ScreenScraper: left alone for 5 minutes once the quota is used up");
	run(file, "gb", full);
	check(ss_why && strstr(ss_why, "quota") && times("ss.example") == 1 && got.silent == 1u << SRC_SS, "ScreenScraper: when it is a picture that is refused too");
	run(file, "gb", key);
	check(ss_why && strstr(ss_why, "build's key"), "ScreenScraper: a key it does not know is told");
	run(file, "gb", closed);
	check(ss_why && strstr(ss_why, "closed") && ss_rests(), "ScreenScraper: a refusal in words only");
	run(file, "gb", unknown);
	check(!ss_why && !ss_rests() && !got.silent, "ScreenScraper: too many games it does not know is one it does not know");
	check(run(file, "msx2", msx) == 1 && won(WANT_LABEL, SRC_SS) && times("jeuInfos") == 2, "ScreenScraper: a game it does not know as an MSX 2's may be an MSX's");
	run(file, "gb", name);
	check(!ss_why && !ss_rests() && !got.silent, "ScreenScraper: a file's name it does not take neither");
	check(run(file, "gb", busy) == 1 && won(WANT_LABEL, SRC_SS) && times("jeuInfos") == 3 && !ss_why && !got.silent,
	      "ScreenScraper: too many requests at once is waited out");
	run(file, "gb", garbled);
	check(!ss_why && got.silent == 1u << SRC_SS, "ScreenScraper: an answer that is neither a game nor a refusal is none");
	run(file, "gb", cut);
	check(!ss_why && got.silent == 1u << SRC_SS, "ScreenScraper: nor is a game's that is cut short");
	run(text("roms/gb/github.gb", fox), "gb", key);
	check(ss_why && strstr(ss_why, "build's key") && times("jeuInfos") == 1, "ScreenScraper: refused is refused, whatever the game's name");
	run(file, "gb", down);
	check(times("jeuInfos") == 4 && !ss_why && got.silent == 1u << SRC_SS, "ScreenScraper: down is not a refusal");
	check(run(file, "gb", ok) == 1 && times("https://ss.example/label-us?maxwidth=480&maxheight=480&outputformat=png") == 1,
	      "ScreenScraper: a picture no bigger than needed");
	first = when[0];
	run(file, "gb", ok);
	check(when[0] - first == 1200000 && when[1] == when[0], "ScreenScraper: lookups are 1.2 s apart, a picture follows at once");
}

/* it may take a game of a series for another, by the file's name */
static void test_screenscraper_titles(void)
{
#define NAMED(name) "\"noms\":[{\"region\":\"jp\",\"text\":\"\xe7\x8b\x90\"},{\"region\":\"us\",\"text\":\"" name "\"}]"
#define LABEL(url) "\"medias\":[{\"type\":\"support-texture\",\"region\":\"us\",\"url\":\"https://ss.example/" url "\"}]"
	static const char fox4[] = "{\"response\":{\"jeu\":{\"id\":\"4\"," NAMED("Fox 4") "," LABEL("plain") "}}}";
	static const char evo[] = "{\"response\":{\"jeu\":{\"id\":\"5\"," NAMED("Fox 4: Evolution") "," LABEL("evo") "}}}";
	static const char both[] = "{\"response\":{\"jeux\":[{\"id\":\"4\"," NAMED("Fox 4") "," LABEL("plain") "},"
		"{\"id\":\"6\",\"systeme\":{\"id\":\"75\"}," NAMED("Fox 4 Evolution") "," LABEL("arcade") "},"
		"{\"id\":\"5\",\"systeme\":{\"id\":\"9\"}," NAMED("Fox 4 : Evolution") "," LABEL("evo") "}]}}";
	static const char other[] = "{\"response\":{\"jeux\":[{}]}}";
	const struct page wrong[] = { { "jeuInfos", 200, fox4 }, { "jeuRecherche", 200, both }, { "/evo", 200, PIC(10) }, { "/plain", 200, PIC(10) }, { "/arcade", 200, PIC(10) }, { NULL, 0, NULL } };
	const struct page shorter[] = { { "jeuInfos", 200, fox4 }, { "jeuRecherche", 200, other }, { "/plain", 200, PIC(10) }, { NULL, 0, NULL } };
	const struct page none[] = { { "jeuInfos", 200, fox4 }, { "/plain", 200, PIC(10) }, { NULL, 0, NULL } };
	const struct page right[] = { { "jeuInfos", 200, evo }, { "/evo", 200, PIC(10) }, { NULL, 0, NULL } };
	const struct page down[] = { { "jeuInfos", 200, fox4 }, { "jeuRecherche", 503, "" }, { "/plain", 200, PIC(10) }, { NULL, 0, NULL } };
	const char *file = text("roms/gb/Fox 4 - Evolution (USA) (Rev 1).gb", fox);

	check(run(file, "gb", wrong) == 1 && times("/evo") == 1 && !times("/plain"), "ScreenScraper: another game of the series is not taken");
	check(!times("/arcade"), "ScreenScraper: nor the game on another system");
	check(times("jeuRecherche") == 1 && times("&recherche=Fox%204%20-%20Evolution&") == 1 && times("systemeid=9&") == 2, "ScreenScraper: the right one is looked for by its title");
	check(run(file, "gb", shorter) == 1 && times("/plain") == 1 && !got.silent, "ScreenScraper: a game it has under a shorter name stays");
	check(run(file, "gb", none) == 1 && times("/plain") == 1 && !got.silent, "ScreenScraper: also when it finds nothing at all");
	check(run(file, "gb", right) == 1 && times("/evo") == 1 && !times("jeuRecherche"), "ScreenScraper: the right game needs no second look");
	check(run(file, "gb", down) == 1 && got.silent == 1u << SRC_SS, "ScreenScraper: no second look is a picture for now");
	run(text("roms/gb/Fox 4 (USA).gb", fox), "gb", wrong);
	check(times("/plain") == 1 && !times("jeuRecherche"), "ScreenScraper: a title without an end needs none either");
#undef NAMED
#undef LABEL
}

static void test_libretro(void)
{
	static const char tree[] = "{\"sha\":\"x\",\"tree\":[{\"path\":\"Named_Boxarts\",\"type\":\"tree\"},"
		"{\"path\":\"Named_Boxarts/Fox _ Hound (USA) (Beta).png\",\"mode\":\"100644\"},{\"path\":\"Named_Boxarts/Fox _ Hound (USA).png\",\"mode\":\"120000\"},"
		"{\"path\":\"Named_Snaps/Fox _ Hound (USA).png\"},{\"path\":\"README.md\"}],\"truncated\":false}";
	const struct page github[] = {
		{ "git/trees", 200, tree },
		{ "githubusercontent.com/libretro-thumbnails/Atari_-_7800/HEAD/Named_Boxarts/Fox%20_%20Hound%20%28USA%29.png", 200, "../Named_Snaps/The other.png" },
		{ "HEAD/Named_Snaps/The%20other.png", 200, PIC(10) }, { NULL, 0, NULL } };
	const struct page full[] = { { "git/trees", 200, tree }, { "raw.githubusercontent", 429, "" }, { NULL, 0, NULL } };
	const struct page later[] = { { "raw.githubusercontent", 429, "", 1 }, { "raw.githubusercontent", 200, PIC(10) }, { NULL, 0, NULL } };
	struct timespec old[2] = {{ .tv_sec = time(NULL) - 30 * 86400 }, { .tv_sec = time(NULL) - 30 * 86400 }};
	struct stat st;
	const struct page cut[] = { { "git/trees", 200, "{\"tree\":[{\"path\":\"Named_Boxarts/Fox" }, { NULL, 0, NULL } };
	const struct page hourly[] = { { "git/trees", 403, "" }, { NULL, 0, NULL } };
	const char *file = text("roms/atari7800/Fox & Hound (USA).a78", fox);
	char list[1200];

	/* what is wrong first: these leave no list behind */
	list_path("Atari - 7800", "Named_Boxarts", list, sizeof(list));
	run(file, "atari7800", cut);
	check(access(list, F_OK), "libretro: a list cut short is not kept");
	run(file, "atari7800", hourly);
	check(times("git/trees") == 1 && got.silent == 1u << SRC_LIBRETRO && access(list, F_OK), "libretro: GitHub's hourly limit is no reason to wait");
	names(&got);
	libretro_offer(&got, WANT_TITLE);
	check(times("git/trees") == 1, "libretro: nor is GitHub asked again at once");

	check(run(file, "atari7800", github) == 1 && won(WANT_BOX, SRC_LIBRETRO), "libretro: GitHub's link to another picture is followed");
	check(times("git/trees") == 1 && lr_off == 1 && !got.silent, "libretro: its own server is given up when it has nothing");
	list_path("Atari - 7800", "Named_Titles", list, sizeof(list));
	check(!access(list, F_OK), "libretro: an empty list is kept too");
	run(file, "atari7800", full);
	check(got.silent == 1u << SRC_LIBRETRO && times("raw.githubusercontent") == 4 && !times("git/trees"), "libretro: the list is not fetched again");
	check(run(file, "atari7800", later) == 1 && times("raw.githubusercontent") == 2 && !got.silent, "libretro: GitHub is asked again when it was busy");
	list_path("Atari - 7800", "Named_Boxarts", list, sizeof(list));
	utimensat(AT_FDCWD, list, old, 0);
	run(file, "atari7800", hourly);
	check(times("Named_Boxarts/Fox") == 2 && !stat(list, &st) && time(NULL) - st.st_mtime < 7 * 86400, "libretro: an old list is better than none");
}

/* whole runs of the worker over four games: what a server that is down does */
static const char *const four[] = { "A (USA).gb", "B (USA).gb", "C (USA).gb", "D (USA).gb" };

static void work(const struct page *pages, int only_missing)
{
	struct scrape_plan *plan = calloc(1, sizeof(*plan));
	struct scrape_syscopy *sys = calloc(1, sizeof(*sys));

	*sys = (struct scrape_syscopy){ .folder = "gb", .name = "Game Boy", .model = "gb", .aspect = 1, .ng = 4 };
	source_keys("gb", "gb", sys->key);
	sys->games = calloc(4, sizeof(*sys->games));
	for (int i = 0; i < 4; i++) {
		snprintf(sys->games[i].name, sizeof(sys->games[i].name), "%s", four[i]);
		snprintf(sys->games[i].file, sizeof(sys->games[i].file), "%s%s/gb/%s", dir, ROMS, four[i]);
		sys->games[i].klen = (int)strlen(four[i]);
	}
	*plan = (struct scrape_plan){ .sys = sys, .nsys = 1, .total = 4 };
	go(pages);
	scraper.cancel = 0;
	scraper.only_missing = only_missing;
	scraper.done = scraper.found = scraper.missing = scraper.skipped = 0;
	worker(plan);
}

static const char *sticker_of(int i)
{
	static char p[600];

	snprintf(p, sizeof(p), "%s%s/gb/media/x7/%s.x7l", dir, ROMS, four[i]);
	return p;
}

static int counts(int found, int missing, int skipped)
{
	return scraper.found == found && scraper.missing == missing && scraper.skipped == skipped && scraper.done == 4;
}

static void test_outage(void)
{
	/* LaunchBox has the label's photos, TheGamesDB a box front */
	#define REST { "jeuInfos", 404, "" }, { "git/trees", 200, "{\"tree\":[]}" }, { "cdn.thegamesdb.net/images", 200, PIC(20) }, { NULL, 0, NULL }
	const struct page up[] = { { "launchbox-app.com", 200, PIC(5) }, REST };
	const struct page down[] = { { "launchbox-app.com", 503, "" }, REST };
	const struct page blip[] = { { "launchbox-app.com/B.png", 503, "", 2 }, { "launchbox-app.com", 200, PIC(5) }, REST };
	const struct page offline[] = { { "/", 0, "" }, { NULL, 0, NULL } };
	char p[600], rel[600];
	struct reply r = {0};
	struct stat a, b;
	int second = 0;

	for (int i = 0; i < 4; i++) {
		snprintf(rel, sizeof(rel), "%s/gb/%s", ROMS + 1, four[i]);
		text(rel, four[i]);
	}
	text("scraper/index/Nintendo_Game_Boy.tsv", "1\tA\t\t\tNorth America=A.png\t\n2\tB\t\t\tNorth America=B.png\t\n"
	     "3\tC\t\t\tNorth America=C.png\t\n4\tD\t\t\t\t\n");
	text("scraper/index/4.tsv", "1\tA\t\tUSA\tA.jpg\n2\tB\t\tUSA\tB.jpg\n3\tC\t\tUSA\tC.jpg\n4\tD\t\tUSA\tD.jpg\n");
	text("scraper/index/.launchbox-5", "");
	text("scraper/index/.thegamesdb-2", "");
	scrape_tgdb_index(&scraper);

	work(blip, 1);
	check(counts(4, 0, 0) && times("launchbox-app.com/B.png") == 3 && !is_second(sticker_of(1)) && !scraper.status[0],
	      "outage: a short one is waited out");
	for (int i = 0; i < 4; i++)
		unlink(sticker_of(i));

	work(down, 1);
	for (int i = 0; i < 4; i++)
		second += is_second(sticker_of(i)) << i;
	check(counts(4, 0, 0) && second == 7, "outage: a box front for now, but not for the game that has no more");
	check(times("launchbox-app.com") == 4, "outage: the server is left alone");
	check(strstr(scraper.status, "No answer from LaunchBox\n") && strstr(scraper.status, "3 of the games"), "outage: the user is told");

	work(down, 1);
	check(counts(0, 0, 4) && times("launchbox-app.com") == 4 && !times("thegamesdb") && strstr(scraper.status, "3 of the games") && is_second(sticker_of(0)),
	      "outage: it still lasts, and nothing is done again for it");
	work(up, 1);
	check(counts(3, 0, 1) && !is_second(sticker_of(0)) && !is_second(sticker_of(2)) && !scraper.status[0], "outage: over, and \"missing only\" gets the better pictures");
	stat(sticker_of(0), &a);
	work(up, 1);
	check(counts(0, 0, 4) && !times("launchbox") && !times("jeuInfos") && !times("thegamesdb"), "outage: and is done with them");
	work(down, 0);
	check(stat(sticker_of(0), &b) == 0 && a.st_ino == b.st_ino && counts(1, 0, 3) && times("thegamesdb") == 1, "outage: a sticker is not replaced by a second choice");

	/* it is back before the run ends */
	for (int i = 0; i < 4; i++)
		unlink(sticker_of(i));
	{
		const struct page back[] = { { "launchbox-app.com", 503, "", 4 }, { "launchbox-app.com", 200, PIC(5) }, { "medium/D.jpg", 200, PIC(20), 0, 400 }, REST };
		work(back, 1);
	}
	check(counts(4, 0, 0) && !is_second(sticker_of(0)) && !is_second(sticker_of(1)) && !scraper.status[0], "outage: the games are done again at the end of the run");

	for (int i = 0; i < 4; i++)
		unlink(sticker_of(i));
	snprintf(p, sizeof(p), "%s", sticker_of(0));
	work(offline, 1);
	check(counts(0, 4, 0) && access(p, F_OK) && nasked < 40 && strstr(scraper.status, "4 of the games"), "outage: no network at all");
	{
		const struct page hangs[] = { { "launchbox-app.com", 0, "", 0, 60 }, REST };
		work(hangs, 1);
	}
	check(counts(4, 0, 0) && times("launchbox-app.com") == 2, "outage: a server that hangs gets one more try");
	for (int i = 0; i < 4; i++)
		unlink(sticker_of(i));
	{
		const struct page hung[] = { { "launchbox-app.com", 0, "", 1, 60 }, { "launchbox-app.com", 503, "" }, REST };
		work(hung, 1);
	}
	check(counts(4, 0, 0) && times("launchbox-app.com") == 2, "outage: also when it fails at once after that");
	go(up);
	scraper.cancel = 1;
	check(request("https://images.launchbox-app.com/A.png", sticker, NULL, 1000) == -1 && !nasked, "stopped, it asks nobody any more");
	scraper.cancel = 0;
	request(SS_API "jeuInfos.php?", NULL, &r, 1000);
	stop_asleep = 1;
	check(request(SS_API "jeuInfos.php?", NULL, &r, 1000) == -1 && nasked == 1, "nor when it is stopped while it waits for its turn");
	scraper.cancel = 0;
	check(request("https://images.launchbox-app.com/A.png", sticker, NULL, 1000) == 0 && nasked == 2, "and without a wait it is not stopped");
	stop_asleep = 0;
	free(r.data);

	/* the card gets full at the second game; /dev/full takes nothing */
	for (int i = 0; i < 4; i++)
		unlink(sticker_of(i));
	snprintf(p, sizeof(p), "%s.tmp", sticker_of(1));
	if (symlink("/dev/full", p))
		perror(p);
	work(up, 1);
	check(scraper.found == 1 && scraper.missing == 1 && scraper.done == 2 && access(sticker_of(1), F_OK) && access(p, F_OK) &&
	      !times("C.png") && strstr(scraper.status, "can't be saved: No space left"), "a full card ends the run, and the user is told");
	work(up, 1);
	check(counts(3, 0, 1) && !scraper.status[0], "and the next one goes on from there");
}

/* games in folders: the picture is where the frontend looks for it, under the
 * game's key (labels.c) */
static void test_folders(void)
{
	const struct page up[] = { { "launchbox-app.com", 200, PIC(5) }, REST };
	const int want[5] = { 0, 1, 1, 1, 1 };
	struct scrape_plan *plan;
	char p[2][600];

	snprintf(both[0].file, sizeof(both[0].file), "%s%s/gb/Action/A (USA).gb", dir, ROMS);
	snprintf(both[1].file, sizeof(both[1].file), "%s%s/gb/B/B (USA).gb", dir, ROMS);
	text("share/roms/gb/Action/A (USA).gb", "a");
	text("share/roms/gb/B/B (USA).gb", "b");
	snprintf(p[0], sizeof(p[0]), "%s%s/gb/media/x7/Action/A (USA).gb.x7l", dir, ROMS);
	snprintf(p[1], sizeof(p[1]), "%s%s/gb/media/x7/B.x7l", dir, ROMS);
	go(up);
	scraper.all_systems = 1;
	scraper.only_missing = 1;
	scraper.done = scraper.found = scraper.missing = scraper.skipped = 0;
	plan = plan_build(want);
	check(plan && plan->nsys == 1 && plan->total == 2, "folders: every game is in the plan");
	worker(plan);
	check(scraper.found == 2 && !access(p[0], F_OK) && !access(p[1], F_OK), "folders: each picture is under its game's key");
	scraper.done = scraper.found = scraper.missing = scraper.skipped = 0;
	worker(plan_build(want));
	check(scraper.skipped == 2 && !scraper.found, "folders: and is not missing any more");
}

/* whole runs in which ScreenScraper refuses (LaunchBox has A, B and C's) */
static void test_refusals(void)
{
	#define GAME "{\"response\":{\"jeu\":{\"id\":\"1\",\"medias\":[{\"type\":\"support-texture\",\"region\":\"us\",\"url\":\"https://ss.example/label\"}]}}}"
	const struct page all[] = { { "jeuInfos", 200, GAME }, { "ss.example", 200, PIC(5) }, { NULL, 0, NULL } };
	const struct page quota[] = { { "jeuInfos", 200, GAME, 1 }, { "jeuInfos", 430, "" }, { "ss.example", 200, PIC(5) }, { "launchbox-app.com", 200, PIC(5) }, REST };
	const struct page back[] = { { "jeuInfos", 401, "", 1 }, { "jeuInfos", 200, GAME }, { "ss.example", 200, PIC(5) },
		{ "launchbox-app.com", 200, PIC(5) }, { "medium/D.jpg", 200, PIC(20), 0, 400 }, REST };
	const struct page many[] = { { "jeuInfos", 431, "", 2 }, { "jeuInfos", 200, GAME }, { "ss.example", 200, PIC(5) }, { "launchbox-app.com", 200, PIC(5) }, REST };
	const struct page login[] = { { "ssuserInfos", 403, "Erreur de login : V\xc3\xa9rifier les identifiants utilisateurs !" }, { "jeuInfos", 200, GAME }, { "ss.example", 200, PIC(5) }, { NULL, 0, NULL } };
	int second = 0;

	for (int i = 0; i < 4; i++)
		unlink(sticker_of(i));
	work(quota, 1);
	for (int i = 0; i < 4; i++)
		second += is_second(sticker_of(i)) << i;
	check(counts(4, 0, 0) && times("jeuInfos") == 2 && second == 14, "quota: the games after it get a picture for now");
	check(strstr(scraper.status, "No answer from ScreenScraper\n") && strstr(scraper.status, "3 of the games") && strstr(scraper.status, "today's quota is used up"),
	      "quota: the user is told");
	check(!told[0][0] && strstr(told[place("C.png")], "No answer from ScreenScraper\n") && strstr(told[place("C.png")], "today's quota is used up") &&
	      !strstr(told[place("C.png")], "run it again"), "quota: while it runs too");
	work(quota + 1, 1);
	check(counts(0, 0, 4) && times("jeuInfos") == 1 && !times("launchbox") && strstr(scraper.status, "3 of the games"), "quota: the same day, nothing is done again");
	work(all, 1);
	check(counts(3, 0, 1) && !is_second(sticker_of(1)) && !is_second(sticker_of(3)) && !scraper.status[0], "quota: the next day \"missing only\" gets the better ones");
	for (int i = 0; i < 4; i++)
		unlink(sticker_of(i));
	work(back, 1);
	check(counts(4, 0, 0) && !is_second(sticker_of(0)) && !is_second(sticker_of(3)) && times("ss.example") == 4 && !scraper.status[0],
	      "closed for some minutes: the games are done again at the end of the run");
	for (int i = 0; i < 4; i++)
		unlink(sticker_of(i));
	work(many, 1);
	check(counts(4, 0, 0) && times("jeuInfos") == 4 && times("ss.example") == 2 && !is_second(sticker_of(0)) && !scraper.status[0],
	      "too many unknown games: the others are still found");
	work(login, 0);
	check(counts(4, 0, 0) && times("ssuserInfos") == 1 && times("ss.example") == 4 && !strcmp(scraper.status, "ScreenScraper: the user name or the password is wrong\n"),
	      "a wrong password is told, and the games come all the same");
	check(!strcmp(told[place("jeuInfos")], scraper.status), "a wrong password: before the first game");
	scraper.user[0] = 0;
	work(login, 0);
	check(counts(4, 0, 0) && !times("ssuserInfos") && !times("&ss") && !scraper.status[0], "a visitor has no login to check");
	snprintf(scraper.user, sizeof(scraper.user), "me");
}

/* a disc's id, and what is asked in which order */
static void test_discs(void)
{
	char rvz[0x60] = "RVZ\1";
	const struct page both[] = { { "launchbox-app.com/disc.png", 200, PIC(5) }, { "gametdb.com/wii/disc/US/GFXE01", 200, PIC(5) }, { NULL, 0, NULL } };
	const struct page small[] = { { "gametdb.com/wii/disc/US/GFXE01", 200, PIC(5) }, { NULL, 0, NULL } };
	const char *file;
	char id[7];

	text("scraper/index/Nintendo_GameCube.tsv", "9\tFox Racing\tNorth America=box.png\t\tNorth America=disc.png\t\n");
	memcpy(rvz + 0x58, "GFXE01", 6);
	file = put("roms/gc/Fox Racing (USA).rvz", rvz, sizeof(rvz));
	check(disc_id(file, id) && !strcmp(id, "GFXE01"), "GameTDB: the id in an .rvz");
	check(!disc_id(text("roms/gc/short.iso", "GF"), id) && !disc_id(text("roms/gc/none.iso", "\1\2\3\4\5\6\7\10"), id), "GameTDB: no id in what is no disc");
	check(run(file, "gamecube", both) == 1 && won(WANT_LABEL, SRC_LB) && !times("gametdb"), "a disc: LaunchBox's photo before GameTDB's small picture");
	check(run(file, "gamecube", small) == 1 && won(WANT_LABEL, SRC_GAMETDB) && place("launchbox") < place("gametdb"), "a disc: GameTDB's when there is no other");
}

static void test_names(void)
{
	static const char *const one[] = { "whatever.gg", NULL };
	const struct page box[] = { { "cdn.thegamesdb.net/images/medium/front.jpg", 200, PIC(10) }, { NULL, 0, NULL } };

	text("scraper/dat/Sega - Game Gear.dat", "game (\n\tname \"Fox Land (Japan)\"\n\trom ( name \"Fox Land (Japan).gg\" size 43 crc 414FA339 )\n)\n");
	text("scraper/index/20.tsv", "1\tFox Land\t\tJapan\tfront.jpg\n");
	check(run(zip("roms/gamegear/renamed.zip", one), "gamegear", box) == 1 && won(WANT_BOX, SRC_TGDB) && !strcmp(got.names[0], "Fox Land (Japan)"),
	      "a renamed game is known by its sum");
	run(text("roms/gamegear/Fox Land (Japan).gg", "not the fox"), "gamegear", box);
	check(!strcmp(got.names[0], "Fox Land (Japan)") && got.nnames == 1, "a game with its right name is not read for it");
	run_as(text("roms/daphne/ace.daphne", ""), "daphne", "arcade", box);
	check(!strcmp(got.names[0], "Space Ace") && got.nnames == 1 && times("romnom=ace.daphne"), "Daphne's \"ace\" is Space Ace, not MAME's");
	run_as(text("roms/daphne/cobra.daphne", ""), "daphne", "arcade", box);
	check(!times("libretro"), "Daphne's \"cobra\": libretro has another game of that name");
	run_as(text("roms/daphne/dlair.zip", ""), "daphne", "arcade", box);
	check(!strcmp(got.names[0], "dlair"), "a laserdisc game of MAME's is as MAME has it");
}

static void test_settings(void)
{
	char conf[600] = "all_systems=0\nsystems=000001", saved[8192] = "";
	FILE *f;

	for (int i = 3; i < 160; i++)
		strcat(conf, "00");
	text("scraper.conf", conf);
	scraper_settings_load();
	check(!scraper.all_systems && !strcmp(scraper.systems, "arcade,"), "settings: systems chosen by their place are kept");
	snprintf(conf, sizeof(conf), "%s/scraper.conf", dir);
	if ((f = fopen(conf, "r"))) {
		saved[fread(saved, 1, sizeof(saved) - 1, f)] = 0;
		fclose(f);
	}
	check(strstr(saved, "\nsystems=arcade,\n") != NULL, "settings: and saved by name from then on");
	scraper_choose("gbc", 1);
	scraper_choose("gbc", 1);
	check(scraper_chosen("gbc") && !scraper_chosen("gb"), "settings: gbc is not gb");
	scraper_choose("gb", 1);
	scraper_choose("arcade", 0);
	scraper_settings_save();
	scraper.systems[0] = 0;
	scraper_settings_load();
	check(!strcmp(scraper.systems, "gbc,gb,"), "settings: saved and read again");
	scraper_choose("gbc", 0);
	scraper_choose("gb", 0);
	scraper_settings_save();
	scraper_settings_load();
	check(scraper.all_systems == 1, "settings: none chosen is all of them");
}
/* nothing private in the log */
static void test_log(void)
{
	char path[600], line[2048];
	int bad = 0, lines = 0;
	FILE *f;

	snprintf(path, sizeof(path), "%s/scraper.log", dir);
	if ((f = fopen(path, "r"))) {
		for (; fgets(line, sizeof(line), f); lines++)
			bad |= strstr(line, SS_DEV_PASSWORD) || strstr(line, SS_DEV_ID) || strstr(line, "my-password");
		fclose(f);
	}
	check(lines > 0 && !bad, "the log has no key and no password");
}

int main(void)
{
	char cmd[128];

	if (!mkdtemp(dir))
		return 2;
	defaults();
	snprintf(scraper.user, sizeof(scraper.user), "me");
	snprintf(scraper.password, sizeof(scraper.password), "my-password");
	ensure_logfile();
	text("scraper/tmp/x", "");
	test_screenscraper();
	test_screenscraper_titles();
	test_libretro();
	test_discs();
	test_names();
	test_outage();
	test_folders();
	test_refusals();
	test_settings();
	test_log();
	fclose(logfile);
	snprintf(cmd, sizeof(cmd), "rm -rf '%s'", dir);
	if (system(cmd))
		printf("left behind: %s\n", dir);
	printf("%d failed\n", failed);
	return failed != 0;
}
