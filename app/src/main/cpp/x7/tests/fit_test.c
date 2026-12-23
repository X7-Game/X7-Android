// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * fit_test - scraper_fit's tests for the PC: fit.rs's (and label.rs's screen
 * fit) in C. Each paints its own picture. It includes scraper_fit.c, to get
 * at its insides and to make its allocations fail.
 *
 *	fit_test [assets/models/media]		(the default is from this folder)
 *
 * PASS or FAIL per test; the exit status is 1 on a failure.
 */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/* the module's malloc: the fail_at'th one fails (0: none) */
static int allocs, fail_at;

static void *test_malloc(size_t n)
{
	if (++allocs == fail_at)
		return NULL;
	return malloc(n);
}
#define malloc(n) test_malloc(n)
#include "../scraper_fit.c"
#undef malloc

static const char *media_dir = "../../../../../../assets/models/media";
static int failed;	/* checks of the running test */

#define CHECK(c, ...) do {						\
		if (!(c)) {						\
			failed++;					\
			printf("  line %d: %s  [", __LINE__, #c);	\
			printf(__VA_ARGS__);				\
			printf("]\n");					\
		}							\
	} while (0)

/* ---- painting ------------------------------------------------------- */

#define DARK	0x1E1E22u
#define CLEAR_PX	0x01000000u	/* paint_a()'s see-through */

struct img {
	uint8_t *px;	/* RGBA */
	int w, h;
};

/* the colour at a place (0..1 across and down), 0xRRGGBB */
typedef unsigned (*painter)(double x, double y, const void *arg);

static struct img blank(int w, int h, unsigned rgb, int alpha)
{
	struct img m = { malloc((size_t)w * h * 4), w, h };
	int i;

	for (i = 0; i < w * h; i++) {
		m.px[i * 4] = rgb >> 16;
		m.px[i * 4 + 1] = rgb >> 8;
		m.px[i * 4 + 2] = rgb;
		m.px[i * 4 + 3] = alpha;
	}
	return m;
}

static void put(struct img m, int x, int y, unsigned rgb, int alpha)
{
	uint8_t *p = m.px + ((size_t)y * m.w + x) * 4;

	p[0] = rgb >> 16;
	p[1] = rgb >> 8;
	p[2] = rgb;
	p[3] = alpha;
}

static struct img paint(int w, int h, painter f, const void *arg)
{
	struct img m = blank(w, h, 0, 255);
	int x, y;

	for (y = 0; y < h; y++)
		for (x = 0; x < w; x++) {
			unsigned c = f((x + 0.5) / w, (y + 0.5) / h, arg);

			if (c == CLEAR_PX)
				put(m, x, y, 0, 0);
			else
				put(m, x, y, c, 255);
		}
	return m;
}

/* src over dst at (x, y) (imageops::replace: the alpha goes too) */
static void replace(struct img dst, struct img src, int x, int y)
{
	int j;

	for (j = 0; j < src.h && y + j < dst.h; j++)
		memcpy(dst.px + ((size_t)(y + j) * dst.w + x) * 4,
		       src.px + (size_t)j * src.w * 4,
		       (size_t)(x + src.w > dst.w ? dst.w - x : src.w) * 4);
}

static struct pic whole(struct img m)
{
	return (struct pic){ m.px, (size_t)m.w * 4, m.w, m.h, 4 };
}

/* something to see: a chequer of two colours, n fields across */
static unsigned art(double x, double y, double n)
{
	return ((int)(x * n) + (int)(y * n)) % 2 == 0 ? 0xDC3C28 : 0xF0DC5A;
}

static unsigned art_n(double x, double y, const void *arg)
{
	return art(x, y, *(const double *)arg);
}

static unsigned flat(double x, double y, const void *arg)
{
	(void)x;
	(void)y;
	return *(const unsigned *)arg;
}

static struct img chequer(int w, int h, double n)
{
	return paint(w, h, art_n, &n);
}

static struct img plain(int w, int h, unsigned c)
{
	return paint(w, h, flat, &c);
}

/* a photo of a cartridge: a label in its box, dark plastic around it */
struct cart {
	double box[4];
	painter label;
	const void *arg;
};

static unsigned cart_px(double x, double y, const void *arg)
{
	const struct cart *c = arg;
	const double *b = c->box;

	if (x > b[0] && x < b[2] && y > b[1] && y < b[3])
		return c->label((x - b[0]) / (b[2] - b[0]),
				(y - b[1]) / (b[3] - b[1]), c->arg);
	return DARK;
}

static struct img cartridge(double aspect, const double box[4], painter label,
			    const void *arg)
{
	struct cart c = { { box[0], box[1], box[2], box[3] }, label, arg };

	return paint((int)(500.0 * aspect), 500, cart_px, &c);
}

/* three fields: where each corner of a label went shows */
static unsigned fields(double x, double y, const void *arg)
{
	(void)arg;
	return y < 0.5 ? 0xC81E1E : x < 0.5 ? 0x1EC81E : 0x1E1EC8;
}

/* ---- stickers ------------------------------------------------------- */

/* the models' picture areas: the "# image_aspect" line of the media model */
static double aspect_of(const char *model)
{
	char path[1024], line[256];
	double a = 0;
	FILE *f;

	snprintf(path, sizeof(path), "%s/%s.obj", media_dir, model);
	f = fopen(path, "r");
	while (f && fgets(line, sizeof(line), f))
		if (sscanf(line, "# image_aspect %lf", &a) == 1)
			break;
	if (f)
		fclose(f);
	if (a <= 0) {
		printf("no image_aspect: %s\n", path);
		exit(2);
	}
	return a;
}

struct sticker {
	uint16_t *px;	/* NULL: refused */
	int w, h;
	float loss;
};

static struct sticker fit_as(struct img m, const char *model, float aspect,
			     enum fit_shows shows)
{
	struct fit_image in = { m.px, m.w, m.h };
	struct sticker s = { NULL, 0, 0, 0 };
	int r = scraper_fit(&in, model, aspect, shows, &s.px, &s.w, &s.h, &s.loss);

	CHECK((r == 0) == (s.px != NULL), "%d %p", r, (void *)s.px);
	return s;
}

static struct sticker fit(struct img m, const char *model, enum fit_shows shows)
{
	return fit_as(m, model, (float)aspect_of(model), shows);
}

/* is it refused? (nothing left to free) */
static int refused(struct img m, const char *model, enum fit_shows shows)
{
	struct sticker s = fit(m, model, shows);
	int r = !s.px;

	free(s.px);
	return r;
}

static int suits(struct sticker s)
{
	return s.px && s.loss <= FIT_SUITS;
}

/* is the colour at a place (0..1) of the sticker that? */
static int near(struct sticker s, double x, double y, unsigned c)
{
	int p, r, g, b;

	if (!s.px)
		return 0;
	p = s.px[(int)(y * s.h) * s.w + (int)(x * s.w)];
	r = (p >> 11) * 255 / 31;
	g = (p >> 5 & 63) * 255 / 63;
	b = (p & 31) * 255 / 31;
	return abs(r - (int)(c >> 16)) < 24 && abs(g - (int)(c >> 8 & 255)) < 24 &&
	       abs(b - (int)(c & 255)) < 24;
}

/* ---- fit.rs's tests ------------------------------------------------- */

static unsigned nes_label(double x, double y, const void *arg)
{
	return fields(x, y, arg);
}

static void label_from_a_photo(void)
{
	/* a Game Pak: only its label is on the sticker, all of it */
	struct img photo = cartridge(0.90, s_nes[0].label, nes_label, NULL);
	struct sticker s = fit(photo, "nes", FIT_PHOTO);
	struct img on[2], other, bare_one;
	static const double wide[4] = { 0.1, 0.1, 0.9, 0.7 }, none[4] = { 0, 0, 0, 0 };
	struct fit_image bad = { NULL, 10, 10 };
	uint16_t *px;
	float loss;
	int i, w, h;

	CHECK(suits(s) && s.loss < 0.02, "%f", s.loss);
	CHECK(s.w == 117 && s.h == 192, "%dx%d", s.w, s.h);
	CHECK(near(s, 0.05, 0.05, 0xC81E1E), "top");
	CHECK(near(s, 0.05, 0.95, 0x1EC81E), "bottom left");
	CHECK(near(s, 0.95, 0.95, 0x1E1EC8), "bottom right");
	free(s.px);
	/* the same with a white background and with a transparent one */
	on[0] = blank(photo.w + 80, photo.h + 60, 0xFFFFFF, 255);
	replace(on[0], photo, 40, 30);
	on[1] = blank(photo.w + 80, photo.h + 60, 0, 0);
	replace(on[1], photo, 50, 10);
	for (i = 0; i < 2; i++) {
		s = fit(on[i], "nes", FIT_PHOTO);
		CHECK(near(s, 0.05, 0.05, 0xC81E1E) && near(s, 0.95, 0.95, 0x1E1EC8), "%d", i);
		free(s.px);
		free(on[i].px);
	}
	/* a Famicom cartridge has another outline, a bare one no label */
	other = cartridge(1.5, wide, nes_label, NULL);
	bare_one = cartridge(0.90, none, nes_label, NULL);
	CHECK(refused(other, "nes", FIT_PHOTO), "famicom");
	CHECK(refused(bare_one, "nes", FIT_PHOTO), "bare");
	/* a system without a cartridge */
	CHECK(refused(photo, "arcade", FIT_PHOTO), "arcade");
	/* (fit.rs: not a picture) no pixels, no size, no shape */
	CHECK(scraper_fit(&bad, "nes", 1, FIT_PHOTO, &px, &w, &h, &loss) == -1 && !px, "null");
	bad = (struct fit_image){ photo.px, 0, photo.h };
	CHECK(scraper_fit(&bad, "nes", 1, FIT_BOX, &px, &w, &h, &loss) == -1 && !px, "zero");
	bad.w = photo.w;
	CHECK(scraper_fit(&bad, "nes", 0, FIT_BOX, &px, &w, &h, &loss) == -1 && !px, "flat");
	CHECK(scraper_fit(&bad, "nes", NAN, FIT_BOX, &px, &w, &h, &loss) == -1 && !px, "nan");
	free(photo.px);
	free(other.px);
	free(bare_one.px);
}

static int listed(const char *model, const char *const *list)
{
	for (; *list; list++)
		if (!strcmp(*list, model))
			return 1;
	return 0;
}

static void every_label_box_is_on_the_cartridge(void)
{
	static const char *const odd[] = {
		"mastersystem", "wswan", "atari7800", "intellivision", "megadrive",
		"dos", "pc88", "x1",
		/* the dos shells on other models */
		"c128", "apple2", "pc98", "x68000", "bbcmicro",
		/* where the white strip is looked for */
		"dragon", NULL
	};
	size_t i;
	int j, k;

	for (i = 0; i < sizeof(media) / sizeof(media[0]); i++) {
		const struct medium *m = &media[i];
		double area = aspect_of(m->model);

		CHECK(m->n > 0 && medium_of(m->model) == m, "%s", m->model);
		for (j = 0; j < m->n; j++) {
			const struct shell *s = &m->shells[j];

			CHECK(s->from < s->to, "%s", m->model);
			for (k = 0; k < 2; k++) {
				const double *b = k ? s->turned : s->label;
				double a, off;

				if (k && b[2] <= 0)
					continue;
				CHECK(0 <= b[0] && b[0] < b[2] && b[2] <= 1 &&
				      0 <= b[1] && b[1] < b[3] && b[3] <= 1, "%s", m->model);
				/* the label has about the area's shape, or the
				 * sticker shows a part of it only */
				a = (s->from + s->to) / 2 * (b[2] - b[0]) / (b[3] - b[1]);
				off = fmax(a / area, area / a);
				CHECK(listed(m->model, odd) || off < 1.45,
				      "%s %.2f for %.2f", m->model, a, area);
			}
			/* two makes of one outline: the one asked first has a
			 * plain zone that tells them apart */
			for (k = 0; k < j; k++) {
				const struct shell *e = &m->shells[k];

				CHECK(e->bare[2] > 0 || s->from >= e->to || s->to <= e->from,
				      "%s: makes %d and %d", m->model, k, j);
			}
		}
	}
	/* measured here, and what could not be */
	{
		static const char *const here[] = { "n64", "switch", "nds", "3ds", "psp",
			"psvita", "atarixegs", "jaguar", "astrocde", "scv", "megaduck",
			"gx4000", "trs80coco", "dragon" };
		static const char *const not[] = { "advision", "c16", "mv", "ti994a" };

		for (i = 0; i < sizeof(here) / sizeof(*here); i++)
			CHECK(scraper_fit_has_shell(here[i]), "%s", here[i]);
		for (i = 0; i < sizeof(not) / sizeof(*not); i++)
			CHECK(!scraper_fit_has_shell(not[i]), "%s", not[i]);
	}
}

/* the picture above, a black band with a light logo below */
static unsigned band_px(double x, double y, const void *arg)
{
	double from = *(const double *)arg;

	if (y < from)
		return art(x, y, 6.0);
	if (x >= 0.3 && x < 0.7 && y > from + 0.08 && y < 0.92)
		return 0xE6E6E6;
	return 0x101012;
}

static unsigned dark_foot(double x, double y, const void *arg)
{
	(void)arg;
	return y < 0.75 ? art(x, y, 6.0) : 0x101012;
}

static void genesis_band_goes(void)
{
	double from = 0.75, y;
	struct img m = paint(480, 400, band_px, &from), n;
	struct sticker s;

	y = band_top(whole(m)) / 400.0;
	/* 0.75, less the arch over the logo: 0.055 of the width */
	CHECK(y >= 0.66 && y < 0.70, "%f", y);
	/* no band: a picture dark at its foot, or nothing dark there */
	n = paint(480, 400, dark_foot, NULL);
	CHECK(band_top(whole(n)) == -1, "%d", band_top(whole(n)));
	free(n.px);
	n = chequer(480, 400, 6.0);
	CHECK(band_top(whole(n)) == -1, "%d", band_top(whole(n)));
	free(n.px);
	/* on the sticker nothing of it is left */
	s = fit(m, "megadrive", FIT_LABEL);
	CHECK(s.px && !near(s, 0.04, 0.97, 0x101012) && !near(s, 0.96, 0.97, 0x101012), "band");
	free(s.px);
	free(m.px);
}

/* a scan as it comes: a light line over the band, print in it, and a picture
 * that is as dark at its sides above it */
static unsigned scan_px(double x, double y, const void *arg)
{
	(void)arg;
	if (y < 0.72)
		return x >= 0.2 && x < 0.8 ? art(x, y, 6.0) : 0x141218;
	if (y < 0.735)
		return 0xC8C8C8;
	if (x >= 0.3 && x < 0.7 && y >= 0.80 && y < 0.92)
		return 0xE6E6E6;
	if (x >= 0.03 && x < 0.06)
		return 0x969696;
	return 0x101012;
}

static unsigned small_print(double x, double y, const void *arg)
{
	(void)arg;
	return y < 0.86 ? art(x, y, 6.0) : 0xC8C8D2;
}

static int own_height(struct img m, const char *model, double aspect)
{
	uint8_t *own;
	struct pic p = own_parts(whole(m), model, aspect, &own);
	int h = p.h;

	free(own);
	return h;
}

static void genesis_band_on_a_scan(void)
{
	double mega = aspect_of("megadrive"), y;
	struct img m = paint(480, 400, scan_px, NULL), n;

	y = band_top(whole(m)) / 400.0;
	CHECK(y >= 0.62 && y < 0.70, "%f", y);
	free(m.px);
	/* a label with small print there instead loses that */
	n = paint(480, 400, small_print, NULL);
	CHECK(own_height(n, "megadrive", mega) == 344, "%d", own_height(n, "megadrive", mega));
	free(n.px);
	/* a Japanese one has neither */
	n = chequer(532, 400, 6.0);
	CHECK(own_height(n, "megadrive", mega) == 400, "%d", own_height(n, "megadrive", mega));
	free(n.px);
	/* a wide label keeps its band: a strip would be left without it */
	n = paint(748, 400, scan_px, NULL);
	CHECK(own_height(n, "megadrive", mega) == 400, "%d", own_height(n, "megadrive", mega));
	free(n.px);
}

/* a European one: a blue band with the part's number in a white box, and
 * white letters nearly from end to end */
static unsigned blue_px(double x, double y, const void *arg)
{
	double from = *(const double *)arg;

	if (y < from)
		return art(x, y, 6.0);
	if (x < 0.2 && y >= from + 0.03 && y < from + 0.07)
		return 0xF0F0FA;
	return y >= 0.87 && y < 0.93 && (int)(x * 60) % 2 ? 0xF0F0FA : 0x0A2878;
}

static void mega_drive_band_goes(void)
{
	double from = 0.775, y;
	struct img m = paint(480, 400, blue_px, &from);
	struct sticker s = fit(m, "megadrive", FIT_LABEL);

	y = band_top(whole(m)) / 400.0;
	/* 0.775, less what stands above it of its SEGA: 0.035 of the width */
	CHECK(y >= 0.72 && y < 0.745, "%f", y);
	CHECK(s.px && s.loss == 0.0f && !near(s, 0.04, 0.99, 0x0A2878), "%f", s.loss);
	free(s.px);
	free(m.px);
	/* a picture as blue as the band: where that starts can't be told */
	from = 0.5;
	m = paint(480, 400, blue_px, &from);
	CHECK(band_top(whole(m)) == -1, "%d", band_top(whole(m)));
	free(m.px);
	/* a scrap of a picture */
	from = 0.775;
	m = paint(480, 40, blue_px, &from);
	CHECK(band_top(whole(m)) == -1, "%d", band_top(whole(m)));
	free(m.px);
}

/* the title in the first rows, and more to see at the foot */
static unsigned top_line(double x, double y, const void *arg)
{
	(void)arg;
	return y < 0.03 ? 0xFA2828 : y > 0.6 ? art(x, y, 20.0) : 0x1E1E78;
}

static void genesis_label_from_the_top(void)
{
	struct img m = paint(480, 400, top_line, NULL);
	struct sticker s = fit(m, "megadrive", FIT_LABEL);

	CHECK(s.px && s.loss > 0.01 && near(s, 0.5, 0.0, 0xFA2828), "%f", s.loss);
	free(s.px);
	free(m.px);
}

static unsigned ea_px(double x, double y, const void *arg)
{
	(void)arg;
	if (x >= 0.12 && x < 0.88 && y >= 0.08 && y < 0.78)
		return y < 0.13 ? 0xFA2828 : y > 0.73 ? 0x2828FA : 0xBEBEBE;
	if (x >= 0.1 && x < 0.3 && y >= 0.83 && y < 0.85)
		return 0xFFFFFF;
	return 0x020202;
}

static void electronic_arts_art_is_whole(void)
{
	/* black, the art in the middle, print below it: all of the art's
	 * height shows, between more of the black */
	struct img m = paint(500, 550, ea_px, NULL);
	struct sticker s = fit(m, "megadrive", FIT_LABEL);

	CHECK(s.px && s.loss < 0.02, "%f", s.loss);
	CHECK(near(s, 0.5, 0.03, 0xFA2828) && near(s, 0.5, 0.97, 0x2828FA), "art");
	CHECK(near(s, 0.03, 0.5, 0x020202) && near(s, 0.97, 0.5, 0x020202), "sides");
	free(s.px);
	free(m.px);
}

static unsigned bar_px(double x, double y, const void *arg)
{
	double bar = *(const double *)arg;

	return x < bar ? 0xF0BE14 : 0x1E1E00 + (unsigned)(60 + (int)(100.0 * y));
}

static void yellow_bar_goes(void)
{
	double bar = 0.14, none = 0, x;
	unsigned yellow = 0xF0BE14;
	struct img m = paint(500, 280, bar_px, &bar), n;
	struct sticker s;

	x = bar_end(whole(m)) / 500.0;
	CHECK(x >= 0.14 && x < 0.17, "%f", x);
	n = paint(500, 280, bar_px, &none);
	CHECK(bar_end(whole(n)) == -1, "%d", bar_end(whole(n)));
	free(n.px);
	/* a picture that is yellow all over keeps most of itself */
	n = plain(500, 280, yellow);
	x = bar_end(whole(n)) / 500.0;
	CHECK(x >= 0 && x <= 0.15, "%f", x);
	free(n.px);
	s = fit(m, "sega32x", FIT_LABEL);
	CHECK(s.px && !near(s, 0.01, 0.5, 0xF0BE14), "bar");
	free(s.px);
	free(m.px);
}

static unsigned red_strip(double x, double y, const void *arg)
{
	int title = x >= 0.06 && x < 0.40 && y >= 0.35 && y < 0.65 && (int)(x * 100.0) % 3 != 0;
	int logo = x >= 0.88 && x < 0.96 && y >= 0.35 && y < 0.65;

	(void)arg;
	return title || logo ? 0xFAFAFA : 0xBE281E;
}

static unsigned ground_strip(double x, double y, const void *arg)
{
	unsigned ground = *(const unsigned *)arg;
	unsigned ink = (ground >> 16) > 200 ? 0x282878 : 0xFAFAFA;
	int t = x >= 0.06 && x < 0.40 && y >= 0.35 && y < 0.65 && (int)(x * 100.0) % 3 != 0;

	return t ? ink : ground;
}

static unsigned blend(double x, double y, const void *arg)
{
	int r = (int)(255.0 * x), g = (int)(255.0 * y);

	(void)arg;
	return (unsigned)(r << 16 | g << 8 | (255 - r));
}

static void master_system_title_is_whole(void)
{
	/* the red strip with its title at the left and the logo at the right */
	static const unsigned grounds[3] = { 0x5A0705, 0xF5F5F5, 0x060957 };
	struct img m = paint(1400, 200, red_strip, NULL), n;
	struct sticker s;
	int a = 0, b = 0, i;

	CHECK(title(whole(m), &a, &b), "none");
	CHECK(fabs(a / 1400.0 - 0.06) < 0.02 && fabs(b / 1400.0 - 0.40) < 0.02, "%d %d", a, b);
	s = fit(m, "mastersystem", FIT_LABEL);
	CHECK(s.px && s.loss < 0.01, "%f", s.loss);
	/* red all round, with the title in the middle */
	CHECK(near(s, 0.02, 0.05, 0xBE281E) && near(s, 0.98, 0.95, 0xBE281E), "red");
	free(s.px);
	free(m.px);
	/* no title to find on a plain strip */
	n = plain(1400, 200, 0xBE281E);
	CHECK(!title(whole(n), &a, &b), "%d %d", a, b);
	free(n.px);
	/* other grounds do as well (dark red, white, blue), a picture does
	 * not */
	for (i = 0; i < 3; i++) {
		n = paint(1400, 200, ground_strip, &grounds[i]);
		s = fit(n, "mastersystem", FIT_LABEL);
		CHECK(s.px && s.loss < 0.01 && near(s, 0.02, 0.05, grounds[i]), "%d %f", i, s.loss);
		free(s.px);
		free(n.px);
	}
	n = paint(1400, 200, blend, NULL);
	s = fit(n, "mastersystem", FIT_LABEL);
	CHECK(s.px && s.loss > 0.3, "%f", s.loss);
	free(s.px);
	free(n.px);
}

/* a HuCard's label with the end of the black part and the white edge */
static unsigned card_px(double x, double y, const void *arg)
{
	(void)arg;
	return y < 0.06 ? 0x141414 : y < 0.12 ? 0xF0F0F0 : art(x, y, 5.0);
}

static void card_without_its_white_edge(void)
{
	struct img m = paint(300, 240, card_px, NULL), n = chequer(300, 240, 5.0);
	struct pic p = whole(m), q = whole(n);

	CHECK(below_white(&p) && p.h >= 205 && p.h <= 211, "%d", p.h);
	/* without one it stays as it is */
	CHECK(below_white(&q) && q.h == 240, "%d", q.h);
	free(m.px);
	free(n.px);
}

/* a cassette: a label all over with two reels, alike */
static unsigned tape_px(double x, double y, const void *arg)
{
	double a = *(const double *)arg;	/* width / height */
	double l = (x - 0.3) * a, r = (x - 0.7) * a, d = (y - 0.43) * (y - 0.43);

	if (l * l + d < 0.005 || r * r + d < 0.005)
		return 0x141414;
	return y < 0.75 ? 0xE6E6DC : DARK;
}

static struct img tape(int w)
{
	double a = w / 500.0;

	return paint(w, 500, tape_px, &a);
}

static void msx_cartridges_and_cassettes(void)
{
	/* the label on the upper half: some of the plastic below it shows */
	static const double box[4] = { 0.14, 0.0, 0.86, 0.54 };
	static const unsigned yellow = 0xC8C83C;
	struct img half = cartridge(1.58, box, flat, &yellow), t = tape(790);
	struct sticker s = fit(half, "msx1", FIT_PHOTO);

	CHECK(near(s, 0.5, 0.3, 0xC8C83C) && near(s, 0.5, 0.95, DARK), "%f", s.loss);
	free(s.px);
	CHECK(refused(t, "msx1", FIT_PHOTO), "tape");
	CHECK(refused(t, "msx2", FIT_PHOTO), "tape");
	/* as a Spectrum game that is what the photo has to be */
	CHECK(!refused(t, "zxspectrum", FIT_PHOTO), "tape");
	free(half.px);
	free(t.px);
}

static void see_through_parts(void)
{
	/* a disc: its corners take the colour beside them, not white */
	static const uint8_t white[3] = { 255, 255, 255 };
	struct img disc = blank(200, 200, 0, 0);
	uint8_t *own;
	const uint8_t *p;
	struct pic out;
	int x, y;

	for (y = 0; y < 200; y++)
		for (x = 0; x < 200; x++) {
			double r = hypot(x - 99.5, y - 99.5);

			if (r >= 15.0 && r < 100.0)
				put(disc, x, y, 0x143CA0, 255);
		}
	out = square_off(whole(disc), white, &own);
	p = pix(out, 2, 60);
	CHECK(p[0] == 20 && p[1] == 60 && p[2] == 160, "%d %d %d", p[0], p[1], p[2]);
	p = pix(out, 100, 100);		/* the hole */
	CHECK(p[0] == 255 && p[1] == 255 && p[2] == 255, "%d %d %d", p[0], p[1], p[2]);
	free(own);
	free(disc.px);
}

/* ScreenScraper's margins are not quite empty (1 or 2 of 255), and a disc's
 * edge may be soft: what is solid goes up to the sticker's edges */
static void margins_that_are_not_empty(void)
{
	struct img disc = blank(240, 240, 0xFFFFFF, 2), box = blank(300, 400, 0xFFFFFF, 1);
	struct img front = paint(240, 330, fields, NULL);
	struct sticker s;
	int x, y, i;

	for (y = 0; y < 240; y++)
		for (x = 0; x < 240; x++) {
			double r = hypot(x - 119.5, y - 119.5);

			if (r >= 30.0 && r < 106.0)
				put(disc, x, y, 0x143CA0, r < 100.0 ? 255 : 120);
		}
	for (i = 0; i < 2; i++) {
		s = fit(disc, "ps2", i ? FIT_PHOTO : FIT_LABEL);
		CHECK(s.px && near(s, 0.5, 0.0, 0x143CA0) && near(s, 0.5, 0.999, 0x143CA0) &&
		      near(s, 0.0, 0.5, 0x143CA0) && near(s, 0.999, 0.5, 0x143CA0), "%d", i);
		free(s.px);
	}
	replace(box, front, 30, 40);
	s = fit(box, "wii", FIT_BOX);
	CHECK(s.px && near(s, 0.0, 0.0, 0xC81E1E) && near(s, 0.999, 0.0, 0xC81E1E), "box");
	free(s.px);
	free(disc.px);
	free(box.px);
	free(front.px);
}

static unsigned top_title(double x, double y, const void *arg)
{
	const double *band = arg;

	return y >= band[0] && y < band[1] ? art(x, y, 20.0) : 0x283C78;
}

static void crops_where_the_title_is(void)
{
	/* a tall box with its title near the top and nothing much below */
	static const double top[2] = { 0.05, 0.25 }, foot[2] = { 0.70, 0.92 };
	struct img m = paint(300, 420, top_title, top);
	int x, y, w, h;

	CHECK(place(whole(m), 1.67, ON_BOX, &x, &y, &w, &h) && x == 0 && w == 300 &&
	      y <= 0.05 * 420 && y + h >= 0.25 * 420, "%d %d", y, h);
	free(m.px);
	/* near the foot */
	m = paint(300, 420, top_title, foot);
	CHECK(place(whole(m), 1.67, ON_BOX, &x, &y, &w, &h) &&
	      y <= 0.71 * 420 && y + h >= 0.91 * 420, "%d %d", y, h);
	free(m.px);
	/* unless it is known to be at the top */
	m = paint(300, 420, top_title, foot);
	CHECK(place(whole(m), 1.67, AT_TOP, &x, &y, &w, &h) && !y && h < 420, "%d %d", y, h);
	free(m.px);
	/* nothing to go by: a box near its top, a wide picture in the middle */
	m = plain(300, 420, 0x283C78);
	CHECK(place(whole(m), 1.0, ON_BOX, &x, &y, &w, &h) &&
	      fabs((double)y / (420 - h) - 0.1) < 0.03, "%d %d", y, h);
	free(m.px);
	m = plain(600, 200, 0x283C78);
	CHECK(place(whole(m), 1.0, ON_LABEL, &x, &y, &w, &h) &&
	      fabs((double)x / (600 - w) - 0.5) < 0.01, "%d %d", x, w);
	free(m.px);
}

static void squeezed_before_it_is_cut(void)
{
	/* up to SQUEEZE narrower or flatter it is all there */
	static const double shapes[3] = { 1.0 / 1.11, 1.0, 1.11 };
	struct img m;
	struct pic out;
	double loss = -1;
	int i;

	for (i = 0; i < 3; i++) {
		m = chequer((int)(400.0 * shapes[i]), 400, 8.0);
		CHECK(crop(whole(m), 1.0, ON_LABEL, &out, &loss) && loss == 0.0, "%f %f", shapes[i], loss);
		free(m.px);
	}
	/* beyond that only the rest is cut */
	m = chequer(800, 400, 8.0);
	CHECK(crop(whole(m), 1.0, ON_LABEL, &out, &loss) &&
	      fabs(loss - (1.0 - SQUEEZE / 2.0)) < 0.01 && loss > FIT_SUITS, "%f", loss);
	CHECK(out.w == 448, "%d", out.w);
	free(m.px);
}

/* A photo of a 3.5" disk: the label in its box, the shutter with its window
 * at the other end, and (corner) nothing where the corner beside the shutter
 * is cut off. up: with the label end up. */
struct disk_photo {
	int up, corner;
	unsigned shutter;
};

static unsigned disk_px(double x, double y, const void *arg)
{
	const struct disk_photo *d = arg;
	const double *b = d->up ? s_amiga600[0].label : s_amiga600[0].turned;
	/* the place on the disk, as it is with the label end up */
	double dx = d->up ? x : 1.0 - x, dy = d->up ? y : 1.0 - y;

	if (d->corner && dx + (1.0 - dy) < 0.05)
		return CLEAR_PX;
	if (x > b[0] && x < b[2] && y > b[1] && y < b[3])
		return fields((x - b[0]) / (b[2] - b[0]), (y - b[1]) / (b[3] - b[1]), NULL);
	if (dx >= 0.24 && dx < 0.76 && dy > 0.66)
		return dx >= 0.56 && dx < 0.68 && dy > 0.72 ? 0x191E46 : d->shutter;
	return 0x1E3C96;
}

static struct img disk(int up, int corner, unsigned shutter)
{
	struct disk_photo d = { up, corner, shutter };

	return paint(480, 500, disk_px, &d);
}

static void disks_either_way_up(void)
{
	static const unsigned silver = 0x96989B, black = 0x161618;
	static const char *const models[] = { "amiga600", "atarist", "macintosh", "doom", "wolf" };
	/* the cut corner tells, whatever the shutter is like; without it (a
	 * photo cut to the disk) a shutter of bare metal does */
	const struct disk_photo cases[4] = {
		{ 1, 1, black }, { 0, 1, black }, { 1, 0, silver }, { 0, 0, silver }
	};
	struct sticker s;
	struct img m;
	int i, k;

	for (i = 0; i < 5; i++) {
		for (k = 0; k < 4; k++) {
			m = disk(cases[k].up, cases[k].corner, cases[k].shutter);
			s = fit(m, models[i], FIT_PHOTO);
			CHECK(suits(s) && s.loss < 0.02, "%s %d %f", models[i], k, s.loss);
			CHECK(near(s, 0.05, 0.05, 0xC81E1E), "%s %d", models[i], k);
			CHECK(near(s, 0.05, 0.95, 0x1EC81E) && near(s, 0.95, 0.95, 0x1E1EC8),
			      "%s %d", models[i], k);
			free(s.px);
			free(m.px);
		}
		/* neither: it may be either way up */
		for (k = 0; k < 2; k++) {
			m = disk(!k, 0, black);
			CHECK(refused(m, models[i], FIT_PHOTO), "%s %d", models[i], k);
			free(m.px);
		}
	}
	/* a DOS game's label is a strip: the upper part of such a disk's */
	m = disk(1, 1, black);
	s = fit(m, "dos", FIT_PHOTO);
	CHECK(suits(s) && near(s, 0.5, 0.1, 0xC81E1E), "%f", s.loss);
	free(s.px);
	free(m.px);
}

static unsigned floppy_px(double x, double y, const void *arg)
{
	(void)arg;
	return x > 0.05 && x < 0.95 && y > 0.04 && y < 0.29 ? art(x, y, 14.0) : DARK;
}

static unsigned disc_px(double x, double y, const void *arg)
{
	double r = hypot(x - 0.5, y - 0.5);

	(void)arg;
	return r >= 0.06 && r < 0.5 ? art(x, y, 10.0) : CLEAR_PX;
}

static void floppy_disks_and_discs(void)
{
	/* a 5.25" disk: black, its label along the top edge, above the hub */
	struct img floppy = paint(500, 500, floppy_px, NULL);
	/* a CD: nothing of it at the corners */
	struct img disc = paint(400, 400, disc_px, NULL);
	static const char *const disks[] = { "dos", "pc88", "x1", "c128", "apple2",
					     "pc98", "x68000", "bbcmicro" };
	static const char *const cds[] = { "scummvm", "easyrpg", "solarus",
					   "puzzlescript", "onscripter", "cavestory" };
	static const char *const consoles[] = { "psx", "pcfx", "gamecube", "wii", "saturn",
						"dreamcast", "neogeocd", "ps2", "ps3",
						"xbox", "cdimono1", "3do", "amigacd32" };
	struct sticker s;
	size_t i;

	CHECK(s_dos[0].label[3] < 0.36, "%f", s_dos[0].label[3]);
	for (i = 0; i < sizeof(disks) / sizeof(*disks); i++) {
		s = fit(floppy, disks[i], FIT_PHOTO);
		CHECK(suits(s), "%s %f", disks[i], s.loss);
		free(s.px);
		CHECK(refused(disc, disks[i], FIT_PHOTO), "%s", disks[i]);
	}
	CHECK(refused(disc, "amiga600", FIT_PHOTO), "amiga600");
	/* the games ScummVM runs came on both, and its model is the CD */
	for (i = 0; i < sizeof(cds) / sizeof(*cds); i++) {
		s = fit(disc, cds[i], FIT_PHOTO);
		CHECK(suits(s), "%s", cds[i]);
		free(s.px);
		CHECK(refused(floppy, cds[i], FIT_PHOTO), "%s", cds[i]);
	}
	/* a console's did not: a photo cut to its disc's square is the disc */
	for (i = 0; i < sizeof(consoles) / sizeof(*consoles); i++) {
		CHECK(!refused(floppy, consoles[i], FIT_PHOTO), "%s", consoles[i]);
		CHECK(!refused(disc, consoles[i], FIT_PHOTO), "%s", consoles[i]);
	}
	free(floppy.px);
	free(disc.px);
}

static void a_computers_cartridges_and_cassettes(void)
{
	struct img cart = cartridge(1.74, s_vic20[0].label, fields, NULL);
	struct img t = tape(790), wide = tape(860), atari, pico;
	struct sticker s = fit(cart, "vic20", FIT_PHOTO);
	static const char *const tapes[] = { "zx81", "enterprise", "tvc" };
	int i;

	/* the VIC-20's model is the cartridge: not a cassette, and not one on
	 * a photo as wide as a cartridge's either */
	CHECK(suits(s) && near(s, 0.05, 0.05, 0xC81E1E) && near(s, 0.95, 0.95, 0x1E1EC8), "vic20");
	free(s.px);
	CHECK(refused(t, "vic20", FIT_PHOTO), "tape");
	CHECK(refused(wide, "vic20", FIT_PHOTO), "wide tape");
	/* the Atari 8-bit's too */
	atari = cartridge(0.83, s_atari800[0].label, fields, NULL);
	s = fit(atari, "atari800", FIT_PHOTO);
	CHECK(suits(s), "atari800");
	free(s.px);
	CHECK(refused(t, "atari800", FIT_PHOTO), "tape");
	/* the ZX81's is the cassette */
	for (i = 0; i < 3; i++) {
		s = fit(t, tapes[i], FIT_PHOTO);
		CHECK(suits(s), "%s", tapes[i]);
		free(s.px);
	}
	/* a Commodore 64 game came on all sorts of things, each maker's
	 * cartridge with its label at another place: no photo is used */
	CHECK(!scraper_fit_has_shell("c64"), "c64");
	CHECK(refused(t, "c64", FIT_PHOTO), "c64");
	CHECK(scraper_fit_has_shell("nes") && scraper_fit_has_shell("x1") &&
	      !scraper_fit_has_shell("arcade") && !scraper_fit_has_shell("") &&
	      !scraper_fit_has_shell(NULL), "has_shell");
	/* a PICO-8 cart's photo is the cart's picture */
	pico = chequer(160, 205, 8.0);
	s = fit(pico, "pico8", FIT_PHOTO);
	CHECK(s.px && s.loss < 0.02, "%f", s.loss);
	free(s.px);
	free(cart.px);
	free(t.px);
	free(wide.px);
	free(atari.px);
	free(pico.px);
}

static void what_is_around_a_cartridge(void)
{
	static const double box[4] = { 0.2, 0.2, 0.8, 0.8 };
	struct img photo = cartridge(0.9, box, fields, NULL);
	struct img clear = blank(600, 600, 0, 0), all = chequer(200, 200, 8.0);
	struct ground g = ground_of(whole(photo));
	struct pic p;

	CHECK(g.kind == PLAIN && g.bg[0] == 30 && g.bg[1] == 30 && g.bg[2] == 34, "%d", g.kind);
	/* see-through, with a soft shadow */
	replace(clear, photo, 20, 30);
	put(clear, 5, 5, 0, 30);
	g = ground_of(whole(clear));
	CHECK(g.kind == CLEAR, "%d", g.kind);
	p = outline(whole(clear), g);
	CHECK(p.w == photo.w && p.h == photo.h, "%dx%d", p.w, p.h);
	/* a picture all over: nothing to cut it to */
	g = ground_of(whole(all));
	CHECK(g.kind == UNKNOWN, "%d", g.kind);
	p = outline(whole(all), g);
	CHECK(p.w == 200 && p.h == 200, "%dx%d", p.w, p.h);
	CHECK(!is_round(whole(all), g) && label_up(whole(all), g) == -1, "corners");
	free(photo.px);
	free(clear.px);
	free(all.px);
}

/* label.rs's fits_screens */
static void screens_are_shown_whole(void)
{
	static const unsigned blue = 0x0000FF;
	struct img tall = plain(224, 320, blue), wide = plain(320, 224, blue);
	struct sticker s = fit_as(tall, "gw", 4.0f / 3.0f, FIT_SCREEN);
	int i, all;

	/* a vertical game's title screen on a 4:3 sticker: whole, between
	 * black bars */
	CHECK(s.px && s.w == 192 && s.h == 144 && s.loss == 0, "%dx%d %f", s.w, s.h, s.loss);
	CHECK(s.px && s.px[72 * 192] == 0 && s.px[72 * 192 + 191] == 0 &&
	      s.px[96] == 0x001F && s.px[143 * 192 + 96] == 0x001F, "bars");
	free(s.px);
	/* a 320x224 screen loses little when cropped: no bars */
	s = fit_as(wide, "gw", 4.0f / 3.0f, FIT_SCREEN);
	for (i = 0, all = s.px != NULL; all && i < s.w * s.h; i++)
		all = s.px[i] == 0x001F;
	CHECK(all && s.loss == 0, "crop");
	free(s.px);
	/* the same portrait picture as a box: cropped, no bars */
	s = fit_as(tall, "gw", 4.0f / 3.0f, FIT_BOX);
	for (i = 0, all = s.px != NULL; all && i < s.w * s.h; i++)
		all = s.px[i] == 0x001F;
	CHECK(all && s.loss > 0.3, "box %f", s.loss);
	free(s.px);
	free(tall.px);
	free(wide.px);
}

/* ---- beyond fit.rs -------------------------------------------------- */

/* a painted cartridge as it is photographed: on white */
static struct img on_white_page(double aspect, const double box[4], painter label,
				const void *arg)
{
	struct img cart = cartridge(aspect, box, label, arg);
	struct img m = blank(cart.w + 60, cart.h + 60, 0xFFFFFF, 255);

	replace(m, cart, 30, 30);
	free(cart.px);
	return m;
}

/* is the label in its box, and nothing but it, on the sticker? */
static void whole_label(const char *model, double aspect, const double box[4])
{
	struct img m = on_white_page(aspect, box, fields, NULL);
	struct sticker s = fit(m, model, FIT_PHOTO);

	CHECK(suits(s) && near(s, 0.5, 0.1, 0xC81E1E) && near(s, 0.1, 0.9, 0x1EC81E) &&
	      near(s, 0.9, 0.9, 0x1E1EC8), "%s %f", model, s.loss);
	free(s.px);
	free(m.px);
}

/* is a photo of that outline no cartridge of the system's? */
static void no_cartridge(const char *model, double aspect)
{
	static const double box[4] = { 0.1, 0.1, 0.9, 0.9 };
	struct img m = on_white_page(aspect, box, fields, NULL);

	CHECK(refused(m, model, FIT_PHOTO), "%s %.2f", model, aspect);
	free(m.px);
}

/* 640 x 480: lines a pixel wide, or a bar of white and grey beside them */
static unsigned lines_px(double x, double y, const void *arg)
{
	int px = (int)(x * 640), py = (int)(y * 480);

	if (*(const int *)arg && py > 200 && py < 280)
		return px < 320 ? 0xFFFFFF : 0x505050;
	return px % 40 == 20 ? 0xAAAAAA : 0;
}

/* the lines of a vector game are not lost as the picture is made smaller */
static void thin_lines_are_seen(void)
{
	static const int bar[2] = { 0, 1 };
	int i;

	for (i = 0; i < 2; i++) {
		struct img m = paint(640, 480, lines_px, &bar[i]);
		struct sticker s = fit_as(m, "arcade", 4.0f / 3.0f, FIT_SCREEN);
		int x, most = 0, dark = 0;

		/* across the lines */
		for (x = 0; s.px && x < s.w; x++) {
			int g = s.px[12 * s.w + x] >> 5 & 63;

			most = g > most ? g : most;
			dark += g < 3;
		}
		CHECK(i ? most < 25 : most > 40, "%d %d", i, most);
		CHECK(dark > s.w / 2, "%d %d", i, dark);
		/* a picture that has something bright is as it was */
		if (i)
			CHECK(near(s, 0.75, 0.5, 0x505050) && near(s, 0.25, 0.5, 0xFFFFFF), "bar");
		free(s.px);
		free(m.px);
	}
}

/* silver with the picture in the middle and a line above it, as Atari's (2:
 * a bluish scan of it); black with the title at the top, as Absolute's (1); or
 * with a title in two lines from end to end on cream paper, as Froggo's (3) */
static unsigned label_7800(double x, double y, const void *arg)
{
	int kind = *(const int *)arg;

	if (kind == 1)
		return x > 0.1 && x < 0.9 && y > 0.05 && y < 0.2 ? 0xF0DC1E :
		       x > 0.35 && x < 0.65 && y > 0.5 && y < 0.65 ? 0xFFFFFF : 0x080808;
	if (kind == 3)
		return x > 0.05 && x < 0.5 && y > 0.03 && y < 0.15 ? 0x0A5A14 :
		       x > 0.03 && x < 0.95 && y > 0.22 && y < 0.4 ? 0x142814 : 0xECEAD8;
	return x > 0.2 && x < 0.8 && y > 0.17 && y < 0.8 ? 0xC81E1E :
	       x > 0.1 && x < 0.9 && y > 0.03 && y < 0.14 ? 0x101010 :
	       kind ? 0xA9BBCD : 0xB4B4B4;
}

static void atari_7800_labels(void)
{
	static const int kind[4] = { 0, 1, 2, 3 };
	struct img own = cartridge(0.82, s_atari7800[0].label, label_7800, &kind[0]);
	struct img other = cartridge(0.82, s_atari7800[0].label, label_7800, &kind[1]);
	struct img scan = paint(384, 480, label_7800, &kind[2]);
	struct img cream = paint(384, 480, label_7800, &kind[3]);
	struct sticker s = fit(own, "atari7800", FIT_PHOTO);

	CHECK(suits(s) && near(s, 0.5, 0.05, 0xC81E1E) && near(s, 0.5, 0.95, 0xC81E1E) &&
	      near(s, 0.05, 0.5, 0xB4B4B4), "atari");
	free(s.px);
	s = fit(other, "atari7800", FIT_PHOTO);
	CHECK(suits(s) && near(s, 0.5, 0.15, 0xF0DC1E) && near(s, 0.5, 0.8, 0xFFFFFF), "another's title, %f", s.loss);
	free(s.px);
	s = fit(scan, "atari7800", FIT_LABEL);
	CHECK(suits(s) && near(s, 0.5, 0.05, 0xC81E1E) && near(s, 0.5, 0.95, 0xC81E1E) &&
	      near(s, 0.05, 0.5, 0xA9BBCD), "a bluish scan");
	free(s.px);
	s = fit(cream, "atari7800", FIT_LABEL);
	CHECK(suits(s) && near(s, 0.25, 0.13, 0x0A5A14) && near(s, 0.5, 0.43, 0x142814) &&
	      near(s, 0.5, 0.9, 0xECEAD8), "cream paper is no silver");
	free(s.px);
	free(cream.px);
	free(own.px);
	free(other.px);
	free(scan.px);
}

static void nintendo_cartridges(void)
{
	whole_label("n64", 1.49, s_n64[0].label);
	whole_label("switch", 0.69, s_switch[0].label);
	whole_label("nds", 0.93, s_nds[0].label);
	whole_label("3ds", 1.0, s_3ds[0].label);
	no_cartridge("switch", 0.62);	/* its case */
}

static void sony_media(void)
{
	whole_label("psp", 0.985, s_psp[0].label);
	whole_label("psvita", 0.71, s_psvita[0].label);
	no_cartridge("psvita", 0.78);	/* its case */
}

static void atari_cartridges(void)
{
	whole_label("atarixegs", 0.815, s_atarixegs[0].label);
	whole_label("jaguar", 1.22, s_jaguar[0].label);
}

/* a cartridge or, with print at its top, a cassette of the same outline */
static unsigned videocade_px(double x, double y, const void *arg)
{
	const double *b = s_astrocde[0].label;

	if (x > b[0] && x < b[2] && y > b[1] && y < b[3])
		return fields((x - b[0]) / (b[2] - b[0]), (y - b[1]) / (b[3] - b[1]), NULL);
	return *(const int *)arg && y > 0.06 && y < 0.18 && (int)(x * 20.0) % 2 ?
		0xE6E6DC : DARK;
}

static void astrocade_cartridge_and_cassette(void)
{
	static const int cart = 0, cassette = 1;
	struct img m = paint(790, 500, videocade_px, &cart);
	struct sticker s = fit(m, "astrocde", FIT_PHOTO);

	CHECK(suits(s) && near(s, 0.5, 0.1, 0xC81E1E), "%f", s.loss);
	free(s.px);
	free(m.px);
	m = paint(790, 500, videocade_px, &cassette);
	CHECK(refused(m, "astrocde", FIT_PHOTO), "cassette");
	free(m.px);
}

/* Mega Duck's cartridge has the maker's name down its left side, Cougar Boy's
 * is plain there; the art is further left on the latter */
static unsigned duck_px(double x, double y, const void *arg)
{
	int duck = *(const int *)arg;
	const double *b = s_megaduck[duck].label;

	if (x > b[0] && x < b[2] && y > b[1] && y < b[3])
		return fields((x - b[0]) / (b[2] - b[0]), (y - b[1]) / (b[3] - b[1]), NULL);
	return duck && x > 0.09 && x < 0.17 && y > 0.45 && y < 0.75 &&
	       (int)(y * 40.0) % 2 ? 0xFAFAFA : DARK;
}

static void mega_duck_brandings(void)
{
	static const int which[2] = { 0, 1 };
	int i;

	for (i = 0; i < 2; i++) {
		struct img m = paint(424, 500, duck_px, &which[i]);
		struct sticker s = fit(m, "megaduck", FIT_PHOTO);

		CHECK(suits(s) && near(s, 0.04, 0.9, 0x1EC81E) && near(s, 0.96, 0.9, 0x1E1EC8),
		      "%d %f", i, s.loss);
		free(s.px);
		free(m.px);
	}
}

static void scv_gx4000_and_coco(void)
{
	whole_label("scv", 1.08, s_scv[0].label);
	whole_label("gx4000", 1.03, s_gx4000[0].label);
	whole_label("trs80coco", 1.42, s_trs80coco[0].label);
	no_cartridge("scv", 0.65);		/* the tall one, not measured */
	no_cartridge("trs80coco", 1.57);	/* a cassette */
}

/* a Dragon cartridge's label: white (arg: how white), a title across the
 * middle, a mark of its own at either end */
static unsigned strip_label(double x, double y, const void *arg)
{
	unsigned white = *(const unsigned *)arg;

	if (y > 0.35 && y < 0.65) {
		if (x < 0.07)
			return 0xC81E1E;
		if (x > 0.93)
			return 0x1E1EC8;
		if (x > 0.2 && x < 0.8 && (int)(x * 40.0) % 3 == 0)
			return 0xC86432;
	}
	return white;
}

static void dragon_cartridge(void)
{
	/* head-on, and from below: the label higher up and flatter */
	static const double at[2][4] = {
		{ 0.140, 0.370, 0.875, 0.610 }, { 0.140, 0.315, 0.840, 0.510 }
	};
	static const unsigned whites[2] = { 0xF0F0F0, 0x8C8C8C };
	int i, k;

	for (i = 0; i < 2; i++)
		for (k = 0; k < 2; k++) {
			struct img m = on_white_page(1.49, at[i], strip_label, &whites[k]);
			struct sticker s = fit(m, "dragon", FIT_PHOTO);

			/* the whole strip, end to end */
			CHECK(s.px && s.loss == 0 && near(s, 0.02, 0.5, 0xC81E1E) &&
			      near(s, 0.98, 0.5, 0x1E1EC8) && near(s, 0.5, 0.08, whites[k]) &&
			      near(s, 0.5, 0.92, whites[k]), "%d %d", i, k);
			free(s.px);
			free(m.px);
		}
}

/* a black cassette with a white label and its window (0), one whose only
 * white is a strip below the window (1), a white one (2), a black one with a
 * black label (3) */
static unsigned dragon_tape_px(double x, double y, const void *arg)
{
	int kind = *(const int *)arg;
	int window = x > 0.2 && x < 0.8 && y > 0.34 && y < 0.56;
	int label = x > 0.07 && x < 0.93 && y > 0.06 && y < 0.70;

	if (window)
		return (x > 0.25 && x < 0.35) || (x > 0.65 && x < 0.75) ? 0x969696 : DARK;
	if (kind == 2)
		return 0xE6E6DC;
	if ((kind == 0 && label) || (kind == 1 && label && y > 0.58))
		return 0xF0F0F0;
	return DARK;
}

static void dragon_cassettes(void)
{
	static const double all[4] = { 0, 0, 1, 1 };
	static const int kinds[4] = { 0, 1, 2, 3 };
	int i;

	/* about the outline of a cartridge's, and a cassette's own */
	for (i = 0; i < 4; i++) {
		struct img m = on_white_page(1.50, all, dragon_tape_px, &kinds[i]);
		struct img n = on_white_page(1.58, all, dragon_tape_px, &kinds[i]);

		CHECK(refused(m, "dragon", FIT_PHOTO), "%d", i);
		CHECK(refused(n, "dragon", FIT_PHOTO), "%d", i);
		free(m.px);
		free(n.px);
	}
}

static unsigned noise(unsigned *seed)
{
	*seed = *seed * 1103515245u + 12345u;
	return *seed >> 8;
}

/* odd sizes, shapes and see-through pictures: only that nothing breaks */
static void any_size_and_shape(void)
{
	static const int sizes[] = { 1, 2, 5, 8, 9, 23, 48, 241, 700 };
	static const float shapes[] = { 0.051f, 0.611f, 1.0f, 1.678f, 4.1f, 19.9f };
	static const char *const models[] = { "nes", "megadrive", "sega32x", "mastersystem",
					      "intellivision", "atari7800", "pcengine",
					      "msx1", "vic20", "dos", "scummvm", "zx81", "n64",
					      "astrocde", "megaduck", "dragon" };
	const int ns = sizeof(sizes) / sizeof(*sizes);
	unsigned seed = 1;
	int i, j, k, kind, n, shows, x;

	for (i = 0; i < ns; i++)
		for (j = 0; j < ns; j++)
			for (kind = 0; kind < 3; kind++) {
				/* noise, see-through noise, nothing at all */
				struct img m = blank(sizes[i], sizes[j], 0x808080,
						     kind == 2 ? 0 : 255);

				for (x = 0; kind < 2 && x < m.w * m.h; x++) {
					unsigned v = noise(&seed);

					put(m, x % m.w, x / m.w, v,
					    kind ? (int)(noise(&seed) & 255) : 255);
				}
				for (k = 0; k < (int)(sizeof(models) / sizeof(*models)); k++)
					for (shows = FIT_LABEL; shows <= FIT_SCREEN; shows++) {
						n = (i + j + k) % 6;
						free(fit_as(m, models[k], shapes[n],
							    (enum fit_shows)shows).px);
					}
				free(m.px);
			}
}

/* every allocation there is, failing in turn: refused, and nothing leaks */
static void no_memory(void)
{
	struct img pics[7];
	static const struct {
		const char *model;
		enum fit_shows shows;
		int pic;
	} runs[] = {
		{ "pcengine", FIT_PHOTO, 0 }, { "megadrive", FIT_LABEL, 1 },
		{ "megadrive", FIT_LABEL, 2 }, { "sega32x", FIT_LABEL, 3 },
		{ "mastersystem", FIT_LABEL, 4 }, { "nes", FIT_BOX, 3 },
		{ "gw", FIT_SCREEN, 5 }, { "nes", FIT_LABEL, 1 },
		{ "dragon", FIT_PHOTO, 6 },
	};
	double from = 0.75, bar = 0.14;
	static const double strip_at[4] = { 0.140, 0.370, 0.875, 0.610 };
	static const unsigned white = 0xF0F0F0;
	size_t i;
	int k, n;

	pics[0] = cartridge(0.645, s_pcengine[0].label, card_px, NULL);
	pics[1] = paint(480, 400, band_px, &from);
	pics[2] = paint(500, 550, ea_px, NULL);
	pics[3] = paint(500, 280, bar_px, &bar);
	pics[4] = paint(1400, 200, red_strip, NULL);
	pics[5] = plain(224, 320, 0x0000FF);
	pics[6] = on_white_page(1.49, strip_at, strip_label, &white);
	for (i = 0; i < sizeof(runs) / sizeof(*runs); i++) {
		struct sticker s;

		allocs = fail_at = 0;
		s = fit(pics[runs[i].pic], runs[i].model, runs[i].shows);
		CHECK(s.px, "%zu", i);
		free(s.px);
		n = allocs;
		for (k = 1; k <= n; k++) {
			allocs = 0;
			fail_at = k;
			CHECK(refused(pics[runs[i].pic], runs[i].model, runs[i].shows),
			      "run %zu, allocation %d of %d", i, k, n);
		}
		fail_at = 0;
	}
	for (i = 0; i < 7; i++)
		free(pics[i].px);
}

/* the biggest pictures there are, with the time each takes */
static void biggest_pictures(void)
{
	static const struct {
		const char *model;
		float aspect;
		enum fit_shows shows;
	} runs[] = {
		{ "nes", 0.611f, FIT_PHOTO }, { "megadrive", 1.3f, FIT_LABEL },
		{ "nes", 0.611f, FIT_BOX }, { "gw", 1.333f, FIT_SCREEN },
	};
	struct img m = chequer(8192, 8192, 24.0);
	struct img photo = blank(8192, 8192, 0xFFFFFF, 255);
	struct img cart = cartridge(0.90, s_nes[0].label, fields, NULL);
	size_t i;
	int x, y;

	/* the cartridge, 16 times as big, on white */
	for (y = 0; y < 8000; y++)
		for (x = 0; x < 7200; x++)
			memcpy(photo.px + ((size_t)(y + 90) * 8192 + x + 500) * 4,
			       cart.px + ((size_t)(y / 16) * cart.w + x / 16) * 4, 4);
	for (i = 0; i < sizeof(runs) / sizeof(*runs); i++) {
		clock_t t = clock();
		struct sticker s = fit_as(i ? m : photo, runs[i].model,
					  runs[i].aspect, runs[i].shows);

		printf("  8192x8192, shows %d: %.2f s\n", runs[i].shows,
		       (double)(clock() - t) / CLOCKS_PER_SEC);
		CHECK(s.px, "%zu", i);
		free(s.px);
	}
	free(m.px);
	free(photo.px);
	free(cart.px);
}

/* not a test: the media models that have no make of cartridge */
static void list_without_a_shell(void)
{
	DIR *d = opendir(media_dir);
	struct dirent *e;
	char names[256][32];
	int n = 0, all = 0, i, j;

	while (d && (e = readdir(d))) {
		char *dot = strrchr(e->d_name, '.');

		if (!dot || strcmp(dot, ".obj") || dot - e->d_name > 31)
			continue;
		all++;
		*dot = 0;
		if (!scraper_fit_has_shell(e->d_name) && n < 256)
			strcpy(names[n++], e->d_name);
	}
	if (d)
		closedir(d);
	for (i = 1; i < n; i++)
		for (j = i; j && strcmp(names[j - 1], names[j]) > 0; j--) {
			char t[32];

			strcpy(t, names[j]);
			strcpy(names[j], names[j - 1]);
			strcpy(names[j - 1], t);
		}
	printf("%d media models, %d without a shell:", all, n);
	for (i = 0; i < n; i++)
		printf(" %s", names[i]);
	printf("\n");
}

#define T(f)	{ #f, f }

int main(int argc, char **argv)
{
	static const struct {
		const char *name;
		void (*run)(void);
	} tests[] = {
		T(label_from_a_photo), T(every_label_box_is_on_the_cartridge),
		T(genesis_band_goes), T(genesis_band_on_a_scan),
		T(mega_drive_band_goes), T(genesis_label_from_the_top),
		T(electronic_arts_art_is_whole), T(yellow_bar_goes),
		T(master_system_title_is_whole), T(card_without_its_white_edge),
		T(msx_cartridges_and_cassettes), T(a_computers_cartridges_and_cassettes),
		T(disks_either_way_up), T(floppy_disks_and_discs),
		T(see_through_parts), T(margins_that_are_not_empty),
		T(what_is_around_a_cartridge),
		T(crops_where_the_title_is), T(squeezed_before_it_is_cut),
		T(screens_are_shown_whole), T(thin_lines_are_seen),
		T(nintendo_cartridges), T(sony_media),
		T(atari_cartridges), T(atari_7800_labels), T(astrocade_cartridge_and_cassette),
		T(mega_duck_brandings), T(scv_gx4000_and_coco),
		T(dragon_cartridge), T(dragon_cassettes),
		T(any_size_and_shape), T(no_memory),
		T(biggest_pictures),
	};
	size_t i;
	int bad = 0;

	if (argc > 1)
		media_dir = argv[1];
	setvbuf(stdout, NULL, _IOLBF, 0);
	for (i = 0; i < sizeof(tests) / sizeof(*tests); i++) {
		failed = 0;
		tests[i].run();
		printf("%s %s\n", failed ? "FAIL" : "PASS", tests[i].name);
		bad += !!failed;
	}
	list_without_a_shell();
	printf("%zu tests, %d failed\n", i, bad);
	return bad ? 1 : 0;
}
