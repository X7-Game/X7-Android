// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * scraper_fit - see scraper_fit.h. X7 Scraper's fit.rs, and the screen fit
 * and the packing of its label.rs, on decoded pixels.
 *
 * A picture is passed around as a view (struct pic): a crop copies nothing.
 * Where one is see-through it reads as it would on white, wherever it is
 * averaged (thumb(), pack()), so no white copy of it is needed either.
 * Reentrant: no state but the const tables.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "scraper_fit.h"

/* a picture is shown up to this much narrower or flatter than it is, so
 * that less of it is cut off */
#define SQUEEZE		1.12
/* bare plastic, by its spread() */
#define BARE		4.0
/* a pixel with less alpha than this is not the picture's */
#define SOLID		200
/* no picture is bigger: w * h still fits an int */
#define SIDE_MAX	16384
#define PI		3.14159265358979323846

/* ---- pictures ------------------------------------------------------- */

struct pic {
	const uint8_t *px;	/* the top left pixel; NULL: no picture */
	size_t stride;		/* bytes from a row to the next */
	int w, h;
	int n;			/* bytes a pixel: 4 RGBA, 3 RGB */
};

static const uint8_t *pix(struct pic p, int x, int y)
{
	return p.px + (size_t)y * p.stride + (size_t)x * (size_t)p.n;
}

/* the colour of a pixel, on white where it is see-through */
static void on_white(struct pic p, int x, int y, int rgb[3])
{
	const uint8_t *s = pix(p, x, y);
	int k, a = p.n == 4 ? s[3] : 255;

	for (k = 0; k < 3; k++)
		rgb[k] = (s[k] * a + 255 * (255 - a) + 127) / 255;
}

/* a part of a picture, cut to what there is of it */
static struct pic view(struct pic p, int x, int y, int w, int h)
{
	if (x > p.w)
		x = p.w;
	if (y > p.h)
		y = p.h;
	if (w > p.w - x)
		w = p.w - x;
	if (h > p.h - y)
		h = p.h - y;
	p.px = pix(p, x, y);
	p.w = w;
	p.h = h;
	return p;
}

/* a new RGB picture, in *own (to be freed). px NULL: no memory */
static struct pic new_rgb(int w, int h, uint8_t **own)
{
	struct pic p = { NULL, (size_t)w * 3, w, h, 3 };

	*own = NULL;
	if (w > 0 && h > 0 && (size_t)h <= SIZE_MAX / p.stride)
		*own = malloc(p.stride * (size_t)h);
	p.px = *own;
	return p;
}

static double luma(const uint8_t *p)
{
	return 0.299 * p[0] + 0.587 * p[1] + 0.114 * p[2];
}

static int min3(const uint8_t *p)
{
	int m = p[0] < p[1] ? p[0] : p[1];

	return m < p[2] ? m : p[2];
}

static int max3(const uint8_t *p)
{
	int m = p[0] > p[1] ? p[0] : p[1];

	return m > p[2] ? m : p[2];
}

static int clampi(int v, int lo, int hi)
{
	return v < lo ? lo : v > hi ? hi : v;
}

/*
 * The picture (on white) scaled to nw x nh RGB pixels at out, the way the
 * Rust image crate's thumbnail() does it: each pixel the mean of its block
 * of the picture; where the picture has less than a pixel for it, a mix of
 * the two (or four) around.
 */
static void thumb(struct pic p, uint8_t *out, int nw, int nh)
{
	float xr = (float)p.w / (float)nw, yr = (float)p.h / (float)nh;
	int ox, oy, x, y, k, c[3];

	if (p.w <= 0 || p.h <= 0) {
		memset(out, 0, (size_t)nw * (size_t)nh * 3);
		return;
	}
	for (oy = 0; oy < nh; oy++) {
		float bf = (float)oy * yr, tf = bf + yr;
		int b = clampi((int)ceilf(bf), 0, p.h - 1);
		int t = clampi((int)ceilf(tf), b, p.h);

		for (ox = 0; ox < nw; ox++, out += 3) {
			float lf = (float)ox * xr, rf = lf + xr;
			int l = clampi((int)ceilf(lf), 0, p.w - 1);
			int r = clampi((int)ceilf(rf), l, p.w);
			/* between two columns (rows): how far to the second */
			float fx = (lf - floorf(lf) + rf - floorf(rf)) / 2;
			float fy = (tf - floorf(tf) + bf - floorf(bf)) / 2;
			int x0 = l, x1 = r, y0 = b, y1 = t;
			uint64_t sum[2][2][3];
			float wx[2] = { 1, 0 }, wy[2] = { 1, 0 };
			int nx = 1, ny = 1, i, j;

			if (l == r) {
				x0 = r > 0 ? r - 1 : 0;
				x1 = x0 + 1;
				nx = p.w > 1 ? 2 : 1;
				wx[0] = 1 - fx;
				wx[1] = fx;
			}
			if (b == t) {
				y0 = t > 0 ? t - 1 : 0;
				y1 = y0 + 1;
				ny = p.h > 1 ? 2 : 1;
				wy[0] = 1 - fy;
				wy[1] = fy;
			}
			memset(sum, 0, sizeof(sum));
			for (j = 0; j < ny; j++)
				for (i = 0; i < nx; i++)
					for (y = y0 + j; y < y1 + j; y++)
						for (x = x0 + i; x < x1 + i; x++) {
							on_white(p, clampi(x, 0, p.w - 1),
								 clampi(y, 0, p.h - 1), c);
							for (k = 0; k < 3; k++)
								sum[j][i][k] += (unsigned)c[k];
						}
			for (k = 0; k < 3; k++) {
				uint64_t n = (uint64_t)(x1 - x0) * (uint64_t)(y1 - y0);

				if (nx == 1 && ny == 1) {
					out[k] = (uint8_t)((sum[0][0][k] + n / 2) / n);
				} else {
					float v = 0;

					for (j = 0; j < ny; j++)
						for (i = 0; i < nx; i++)
							v += wy[j] * wx[i] * ((float)sum[j][i][k] / (float)n);
					out[k] = (uint8_t)v;
				}
			}
		}
	}
}

/* ---- what goes where ------------------------------------------------ */

/* a make of cartridge: the width / height of its outline (from, to) and
 * the label's box in it (left, top, right, bottom, as parts of 1) */
struct shell {
	double from, to;
	double label[4];
	/* where it has plastic only, if that tells it from another make of
	 * about the same outline; all 0: nowhere */
	double bare[4];
	/* a 3.5" disk, which is photographed either way up: the label's box
	 * with the shutter end up (label is the one with the label end up);
	 * all 0: not one */
	double turned[4];
};

/* a disc, or a picture of the label alone */
#define WHOLE	{ 0.0, 0.0, 1.0, 1.0 }

/* The makes of a system's cartridges, measured on LaunchBox's photos
 * (fit.rs, shells(): the numbers are copied from it). */

/* the front-loading Game Pak; a Famicom cartridge is 1.45 to 1.55 */
static const struct shell s_nes[] = {
	{ 0.87, 0.93, .label = { 0.402, 0.004, 0.871, 0.679 } },
};
/* the disk card, or its label alone */
static const struct shell s_fds[] = {
	{ 0.83, 0.865, .label = { 0.152, 0.632, 0.848, 0.868 } },
	{ 2.30, 2.70, .label = WHOLE },
};
/* USA, Europe, Japan */
static const struct shell s_snes[] = {
	{ 1.51, 1.60, .label = { 0.195, 0.0, 0.805, 0.435 } },
	{ 1.33, 1.39, .label = { 0.070, 0.054, 0.920, 0.469 } },
	{ 1.42, 1.48, .label = { 0.084, 0.052, 0.920, 0.477 } },
};
static const struct shell s_gb[] = {
	{ 0.85, 0.935, .label = { 0.122, 0.306, 0.863, 0.900 } },
};
static const struct shell s_gbc[] = {
	{ 0.85, 0.935, .label = { 0.125, 0.295, 0.870, 0.900 } },
};
static const struct shell s_gba[] = {
	{ 1.65, 1.77, .label = { 0.135, 0.226, 0.878, 0.888 } },
};
static const struct shell s_pokemini[] = {
	{ 1.03, 1.07, .label = { 0.080, 0.358, 0.920, 0.800 } },
};
static const struct shell s_virtualboy[] = {
	{ 1.0, 1.05, .label = { 0.152, 0.092, 0.852, 0.672 } },
};
/* the strip along the top edge */
static const struct shell s_mastersystem[] = {
	{ 1.53, 1.59, .label = { 0.020, 0.010, 0.980, 0.232 } },
};
/* USA and Europe (without the title along the top edge, seen at a slant),
 * Japan, Electronic Arts' own */
static const struct shell s_megadrive[] = {
	{ 1.51, 1.565, .label = { 0.138, 0.035, 0.862, 0.887 } },
	{ 1.565, 1.61, .label = { 0.130, 0.039, 0.875, 0.874 } },
	{ 1.05, 1.11, .label = { 0.235, 0.022, 0.905, 0.818 } },
};
static const struct shell s_gamegear[] = {
	{ 0.955, 0.995, .label = { 0.090, 0.190, 0.908, 0.782 } },
};
static const struct shell s_sg1000[] = {
	{ 0.74, 0.80, .label = { 0.090, 0.0, 0.933, 0.598 } },
};
static const struct shell s_sega32x[] = {
	{ 1.52, 1.58, .label = { 0.170, 0.109, 0.830, 0.721 } },
};
static const struct shell s_pico[] = {
	{ 0.785, 0.828, .label = { 0.035, 0.030, 0.925, 0.700 } },
	{ 0.829, 0.86, .label = { 0.005, 0.105, 0.975, 0.895 } },
};
static const struct shell s_pcengine[] = {
	{ 0.62, 0.67, .label = { 0.055, 0.335, 0.945, 0.905 } },
};
/* the same card, the other way up on its photos: the label is the upper
 * part */
static const struct shell s_supergrafx[] = {
	{ 0.61, 0.65, .label = { 0.040, 0.090, 0.960, 0.580 } },
};
static const struct shell s_ngp[] = {
	{ 1.16, 1.20, .label = { 0.100, 0.213, 0.900, 0.725 } },
};
static const struct shell s_ngpc[] = {
	{ 1.16, 1.20, .label = { 0.085, 0.201, 0.920, 0.728 } },
};
static const struct shell s_wswan[] = {
	{ 1.55, 1.64, .label = { 0.032, 0.148, 0.962, 0.710 } },
};
static const struct shell s_wswanc[] = {
	{ 1.57, 1.63, .label = { 0.040, 0.152, 0.955, 0.704 } },
};
/* the label alone on the front; with the end label below it */
static const struct shell s_atari2600[] = {
	{ 0.785, 0.85, .label = { 0.065, 0.050, 0.940, 0.955 } },
	{ 0.655, 0.69, .label = { 0.061, 0.049, 0.943, 0.785 } },
};
static const struct shell s_atari5200[] = {
	{ 1.06, 1.11, .label = { 0.120, 0.088, 0.892, 0.770 } },
};
static const struct shell s_atari7800[] = {
	{ 0.805, 0.835, .label = { 0.057, 0.057, 0.943, 0.940 } },
};
static const struct shell s_lynx[] = {
	{ 0.945, 1.0, .label = { 0.024, 0.240, 0.980, 0.868 } },
};
static const struct shell s_colecovision[] = {
	{ 0.815, 0.855, .label = { 0.100, 0.027, 0.910, 0.775 } },
};
/* the end label: Mattel's cartridges, the others' */
static const struct shell s_intellivision[] = {
	{ 0.735, 0.775, .label = { 0.115, 0.864, 0.890, 0.964 } },
	{ 0.64, 0.665, .label = { 0.170, 0.907, 0.820, 0.984 } },
};
static const struct shell s_vectrex[] = {
	{ 1.01, 1.05, .label = { 0.037, 0.437, 0.960, 0.954 } },
};
static const struct shell s_o2em[] = {
	{ 0.62, 0.67, .label = { 0.060, 0.279, 0.927, 0.845 } },
};
/* a label on the upper half (ASCII, Square, ...): with some of the plastic
 * below it, as it looks on the cartridge. On nearly all of it (Konami) */
static const struct shell s_msx[] = {
	{ 1.53, 1.75, .label = { 0.140, 0.005, 0.860, 0.745 }, .bare = { 0.2, 0.64, 0.9, 0.86 } },
	{ 1.53, 1.61, .label = { 0.143, 0.0, 0.955, 0.897 } },
};
static const struct shell s_zxspectrum[] = {
	{ 1.56, 1.65, .label = { 0.040, 0.040, 0.960, 0.720 } },
};
/* the same cassette, on photos that are cut less evenly */
static const struct shell s_zx81[] = {
	{ 1.50, 1.70, .label = { 0.040, 0.040, 0.960, 0.720 } },
};
/* the black label of a Videocart */
static const struct shell s_channelf[] = {
	{ 0.70, 0.75, .label = { 0.083, 0.105, 0.917, 0.810 } },
};
static const struct shell s_supervision[] = {
	{ 0.945, 1.01, .label = { 0.070, 0.240, 0.930, 0.800 } },
};
/* Commodore's own and those like them: the label is nearly all of the
 * front. The wider ones of other makers, each with its label at another
 * place: with the plastic around it, as it looks */
static const struct shell s_vic20[] = {
	{ 1.69, 1.80, .label = { 0.030, 0.100, 0.970, 0.900 } },
	{ 1.80, 1.99, .label = { 0.030, 0.060, 0.970, 0.940 } },
};
/* Atari's own: the label on the upper part. The others' is there too, or
 * most of it */
static const struct shell s_atari800[] = {
	{ 0.74, 0.95, .label = { 0.050, 0.040, 0.950, 0.740 } },
};
/* a picture of the cart, which is the cart */
static const struct shell s_pico8[] = {
	{ 0.76, 0.80, .label = WHOLE },
};
/* a 3.5" disk: the label, 70 x 54 mm at the end away from the shutter, up
 * to the disk's edge, where many a title starts. A disk without one is
 * printed there */
static const struct shell s_amiga600[] = {
	{ 0.93, 1.0, .label = { 0.115, 0.010, 0.885, 0.575 }, .turned = { 0.115, 0.425, 0.885, 0.990 } },
};
/* a 5.25" disk: the strip along its top edge, where the label is all
 * across or on the left part, with some of the jacket below it. A 3.5"
 * disk: the upper part of its label */
static const struct shell s_dos[] = {
	{ 0.985, 1.04, .label = { 0.030, 0.020, 0.970, 0.340 } },
	{ 0.93, 0.985, .label = { 0.115, 0.010, 0.885, 0.500 }, .turned = { 0.115, 0.425, 0.885, 0.890 } },
};
static const struct shell s_neogeo[] = {
	{ 1.29, 1.325, .label = { 0.270, 0.004, 0.737, 0.444 } },
	{ 1.36, 1.40, .label = { 0.270, 0.004, 0.740, 0.424 } },
};
static const struct shell s_disc[] = {
	{ 0.97, 1.03, .label = WHOLE },
};

/*
 * From here on: makes that fit.rs has not, measured for X7-Android on
 * 2026-12-22 on LaunchBox's front photos (the number of them looked at with
 * each), the box inside the label on the photos of the make.
 */
/* 30 photos; Japan's and Europe's Game Paks are the same */
static const struct shell s_n64[] = {
	{ 1.41, 1.58, .label = { 0.262, 0.110, 0.735, 0.900 } },
};
/* 30: the whole card label, its red head too. The case is 0.62 */
static const struct shell s_switch[] = {
	{ 0.65, 0.74, .label = { 0.085, 0.088, 0.915, 0.865 } },
};
/* 30, DSi-enhanced and DSi-only cards among them: the same label */
static const struct shell s_nds[] = {
	{ 0.88, 0.975, .label = { 0.100, 0.050, 0.900, 0.875 } },
};
/* 30: the outline has the tab at the right */
static const struct shell s_3ds[] = {
	{ 0.945, 1.06, .label = { 0.092, 0.110, 0.848, 0.885 } },
};
/* 30, filed as discs: the UMD in its shell. The model's picture is the
 * print of the disc, a ring: the square round the disc */
static const struct shell s_psp[] = {
	{ 0.965, 1.01, .label = { 0.040, 0.036, 0.960, 0.940 } },
};
/* 30; the case is 0.78 */
static const struct shell s_psvita[] = {
	{ 0.68, 0.74, .label = { 0.112, 0.105, 0.885, 0.842 } },
};
/* 30: the XE cartridge. The black ones of the home computers, a few of
 * them, have their label at about the same place */
static const struct shell s_atarixegs[] = {
	{ 0.795, 0.84, .label = { 0.080, 0.092, 0.920, 0.752 } },
};
/* 30: with the handle; above the ribbed foot */
static const struct shell s_jaguar[] = {
	{ 1.16, 1.28, .label = { 0.068, 0.272, 0.925, 0.748 } },
};
/* 30: the Videocade. Bally BASIC's audio cassette has the same outline, but
 * print where the cartridge is plain black */
static const struct shell s_astrocde[] = {
	{ 1.54, 1.62, .label = { 0.085, 0.280, 0.915, 0.875 },
	  .bare = { 0.15, 0.04, 0.85, 0.20 } },
};
/* 19 (17 of this make; the two tall cartridges are too few to measure): the
 * label on the upper half, which mostly shows the game's controls */
static const struct shell s_scv[] = {
	{ 1.03, 1.14, .label = { 0.105, 0.035, 0.895, 0.485 } },
};
/* 24, all made from one template: Cougar Boy's cartridge (South America),
 * whose side is plain where Mega Duck's has the maker's name, and Mega
 * Duck's. The art only: the lettering around it is the model's own */
static const struct shell s_megaduck[] = {
	{ 0.83, 0.87, .label = { 0.175, 0.158, 0.822, 0.722 },
	  .bare = { 0.10, 0.52, 0.16, 0.70 } },
	{ 0.83, 0.87, .label = { 0.235, 0.158, 0.900, 0.722 } },
};
/* 25: the picture below the red band, which the model has of its own */
static const struct shell s_gx4000[] = {
	{ 0.95, 1.06, .label = { 0.160, 0.130, 0.840, 0.565 } },
};
/* 30 (27 cartridges, 3 cassettes): the label runs off the lower edge */
static const struct shell s_trs80coco[] = {
	{ 1.38, 1.46, .label = { 0.072, 0.338, 0.925, 0.995 } },
};
/* 237, all of the system's: 7 are of a cartridge (Dragon Data's), the rest
 * cassettes and a disk. 6 of them whole: head-on, or a bit from below with
 * the end that goes in showing, which puts the label higher up. So this is
 * not the label's box but where its white strip is looked for
 * (white_strip()) */
static const struct shell s_dragon[] = {
	{ 1.39, 1.56, .label = { 0.080, 0.220, 0.920, 0.740 } },
};

/* what else there is to know about a medium */
#define FLOPPY	1	/* a floppy disk: a round photo is a CD's */
#define CD	2	/* a CD: a photo that is not round is not it */
#define TAPE	4	/* a cassette: its window shows through a hole */

#define S(a)	.shells = s_##a, .n = (int)(sizeof(s_##a) / sizeof(s_##a[0]))

/* by the model's id. reels: over this much mirrored() it is a cassette,
 * not this cartridge (on a make without a bare zone); 0: not asked */
static const struct medium {
	const char *model;
	const struct shell *shells;
	int n;
	int flags;
	double reels;
} media[] = {
	{ "nes", S(nes) },
	{ "fds", S(fds) },
	{ "snes", S(snes) },
	{ "gb", S(gb) },
	{ "gbc", S(gbc) },
	{ "gba", S(gba) },
	{ "pokemini", S(pokemini) },
	{ "virtualboy", S(virtualboy) },
	{ "mastersystem", S(mastersystem) },
	{ "megadrive", S(megadrive) },
	{ "gamegear", S(gamegear) },
	{ "sg1000", S(sg1000) },
	{ "sega32x", S(sega32x) },
	{ "pico", S(pico) },
	{ "pcengine", S(pcengine) },
	{ "supergrafx", S(supergrafx) },
	{ "ngp", S(ngp) },
	{ "ngpc", S(ngpc) },
	{ "wswan", S(wswan) },
	{ "wswanc", S(wswanc) },
	{ "atari2600", S(atari2600) },
	{ "atari5200", S(atari5200) },
	{ "atari7800", S(atari7800) },
	{ "lynx", S(lynx) },
	{ "colecovision", S(colecovision) },
	{ "intellivision", S(intellivision) },
	{ "vectrex", S(vectrex) },
	{ "o2em", S(o2em) },
	/* an MSX game came on a cassette too, of the same outline: the model
	 * is the cartridge. So did a VIC-20 one, on a photo that is a bit
	 * wide */
	{ "msx1", S(msx), .reels = 0.6 },
	{ "msx2", S(msx), .reels = 0.6 },
	{ "zxspectrum", S(zxspectrum), .flags = TAPE },
	{ "amstradcpc", S(zxspectrum), .flags = TAPE },
	{ "zx81", S(zx81), .flags = TAPE },
	{ "chip8", S(zx81), .flags = TAPE },
	{ "enterprise", S(zx81), .flags = TAPE },
	{ "tvc", S(zx81), .flags = TAPE },
	{ "channelf", S(channelf) },
	{ "supervision", S(supervision) },
	{ "vic20", S(vic20), .reels = 0.75 },
	{ "atari800", S(atari800) },
	{ "pico8", S(pico8) },
	/* a computer on floppy disks or on a CD, both as wide as high: the
	 * model is one of the two */
	{ "amiga600", S(amiga600), .flags = FLOPPY },
	{ "atarist", S(amiga600), .flags = FLOPPY },
	{ "macintosh", S(amiga600), .flags = FLOPPY },
	{ "doom", S(amiga600), .flags = FLOPPY },
	{ "wolf", S(amiga600), .flags = FLOPPY },
	{ "dos", S(dos), .flags = FLOPPY },
	{ "pc88", S(dos), .flags = FLOPPY },
	{ "x1", S(dos), .flags = FLOPPY },
	{ "c128", S(dos), .flags = FLOPPY },
	{ "apple2", S(dos), .flags = FLOPPY },
	{ "pc98", S(dos), .flags = FLOPPY },
	{ "x68000", S(dos), .flags = FLOPPY },
	{ "bbcmicro", S(dos), .flags = FLOPPY },
	{ "neogeo", S(neogeo) },
	{ "segacd", S(disc) },
	{ "pcenginecd", S(disc) },
	{ "psx", S(disc) },
	{ "pcfx", S(disc) },
	{ "gamecube", S(disc) },
	{ "wii", S(disc) },
	{ "saturn", S(disc) },
	{ "dreamcast", S(disc) },
	{ "neogeocd", S(disc) },
	{ "ps2", S(disc) },
	{ "ps3", S(disc) },
	{ "xbox", S(disc) },
	{ "cdimono1", S(disc) },
	{ "3do", S(disc) },
	{ "amigacd32", S(disc) },
	/* the games these engines run came on disks and discs both */
	{ "scummvm", S(disc), .flags = CD },
	{ "easyrpg", S(disc), .flags = CD },
	{ "solarus", S(disc), .flags = CD },
	{ "puzzlescript", S(disc), .flags = CD },
	{ "onscripter", S(disc), .flags = CD },
	{ "cavestory", S(disc), .flags = CD },
	/* measured here */
	{ "n64", S(n64) },
	{ "switch", S(switch) },
	{ "nds", S(nds) },
	{ "3ds", S(3ds) },
	{ "psp", S(psp) },
	{ "psvita", S(psvita) },
	{ "atarixegs", S(atarixegs) },
	{ "jaguar", S(jaguar) },
	{ "astrocde", S(astrocde) },
	{ "scv", S(scv) },
	{ "megaduck", S(megaduck) },
	{ "gx4000", S(gx4000) },
	{ "trs80coco", S(trs80coco) },
	{ "dragon", S(dragon) },
};

#undef S

static const struct medium *medium_of(const char *model)
{
	size_t i;

	for (i = 0; i < sizeof(media) / sizeof(media[0]); i++)
		if (!strcmp(media[i].model, model))
			return &media[i];
	return NULL;
}

/* ---- photos of the cartridge ---------------------------------------- */

/* The part of a picture in a box of parts of 1. 0: there is not enough of
 * it. */
static int part(struct pic p, const double at[4], struct pic *out)
{
	int x = (int)round(at[0] * p.w), y = (int)round(at[1] * p.h);
	int x1 = (int)round(at[2] * p.w), y1 = (int)round(at[3] * p.h);

	if (x1 > p.w)
		x1 = p.w;
	if (y1 > p.h)
		y1 = p.h;
	if (x1 < x + 8 || y1 < y + 8)
		return 0;
	*out = view(p, x, y, x1 - x, y1 - y);
	return 1;
}

/* how much the brightness varies over the picture (its standard
 * deviation) */
static double spread(struct pic p)
{
	uint8_t s[24 * 24 * 3];
	double mean = 0, var = 0;
	int i;

	thumb(p, s, 24, 24);
	for (i = 0; i < 24 * 24; i++)
		mean += luma(s + i * 3);
	mean /= 24 * 24;
	for (i = 0; i < 24 * 24; i++) {
		double d = luma(s + i * 3) - mean;

		var += d * d;
	}
	return sqrt(var / (24 * 24));
}

/* Is that part of the photo plastic only? A moulded line or a rib may cross
 * it (up to 10 on the photos; a cassette's lower half has 18 and more). */
static int bare(struct pic p, const double at[4])
{
	struct pic z;

	return part(p, at, &z) && spread(z) < 14.0;
}

/* the make of the cartridge in a photo cut to it */
static const struct shell *make(struct pic p, const struct medium *m)
{
	double a = (double)p.w / p.h;
	int i;

	for (i = 0; i < m->n; i++) {
		const struct shell *s = &m->shells[i];

		if (a >= s->from && a <= s->to &&
		    (s->bare[2] <= 0 || bare(p, s->bare)))
			return s;
	}
	return NULL;
}

/* what a photo has around the cartridge */
enum around {
	CLEAR,		/* nothing: the photo is see-through there */
	PLAIN,		/* a plain colour */
	UNKNOWN		/* cut to the cartridge, or it is not plain */
};

struct ground {
	enum around kind;
	uint8_t bg[3];	/* PLAIN's */
};

/* the pixels (1, 1) in from the four corners */
static void corner_pixels(struct pic p, const uint8_t *c[4])
{
	c[0] = pix(p, 1, 1);
	c[1] = pix(p, p.w - 2, 1);
	c[2] = pix(p, 1, p.h - 2);
	c[3] = pix(p, p.w - 2, p.h - 2);
}

static struct ground ground_of(struct pic p)
{
	struct ground g = { UNKNOWN, { 0, 0, 0 } };
	const uint8_t *c[4];
	int x, y, i, k;

	for (y = 0; y < p.h; y++)
		for (x = 0; x < p.w; x++)
			if (pix(p, x, y)[3] < 250) {
				g.kind = CLEAR;
				return g;
			}
	if (p.w <= 4 || p.h <= 4)
		return g;
	corner_pixels(p, c);
	for (i = 1; i < 4; i++)
		for (k = 0; k < 3; k++)
			if (abs(c[i][k] - c[0][k]) >= 14)
				return g;
	g.kind = PLAIN;
	memcpy(g.bg, c[0], 3);
	return g;
}

/* is this pixel a part of it? A soft shadow on a see-through one is */
static int ground_has(struct ground g, const uint8_t *p)
{
	if (g.kind == CLEAR)
		return p[3] <= 40;
	if (g.kind == PLAIN)
		return (299 * abs(p[0] - g.bg[0]) + 587 * abs(p[1] - g.bg[1]) +
			114 * abs(p[2] - g.bg[2])) / 1000 <= 26;
	return 0;
}

/* the photo cut to the cartridge: without what is around it */
static struct pic outline(struct pic p, struct ground g)
{
	int x, y, x0 = p.w, y0 = p.h, x1 = 0, y1 = 0;

	if (g.kind == UNKNOWN)
		return p;
	for (y = 0; y < p.h; y++)
		for (x = 0; x < p.w; x++) {
			if (ground_has(g, pix(p, x, y)))
				continue;
			if (x < x0)
				x0 = x;
			if (y < y0)
				y0 = y;
			if (x >= x1)
				x1 = x + 1;
			if (y >= y1)
				y1 = y + 1;
		}
	/* something small on a plain picture is no cartridge */
	if (x0 >= x1 || (g.kind != CLEAR &&
			 (double)(x1 - x0) * (y1 - y0) <= 0.2 * p.w * p.h))
		return p;
	return view(p, x0, y0, x1 - x0, y1 - y0);
}

/* Is there something at the corners that can be plastic: not see-through,
 * and not the white of a page? */
static int plastic_corners(struct pic p)
{
	const uint8_t *c[4];
	int i;

	if (p.w <= 4 || p.h <= 4)
		return 0;
	corner_pixels(p, c);
	for (i = 0; i < 4; i++)
		if (c[i][3] < 250 || luma(c[i]) >= 200.0)
			return 0;
	return 1;
}

/* How much of a square at each corner of a photo cut to the cartridge is
 * not the cartridge: top left, top right, bottom left, bottom right.
 * size: the square's, as a part of the photo's shorter side. */
static void corners(struct pic p, struct ground g, double size, double out[4])
{
	int side = p.w < p.h ? p.w : p.h;
	int n = clampi((int)(size * side), 1, side);
	int i, x, y;

	for (i = 0; i < 4; i++) {
		int x0 = i & 1 ? p.w - n : 0, y0 = i & 2 ? p.h - n : 0;
		int has = 0;

		for (y = 0; y < n; y++)
			for (x = 0; x < n; x++)
				has += ground_has(g, pix(p, x0 + x, y0 + y));
		out[i] = (double)has / ((double)n * n);
	}
}

/* is it a disc? Then there is nothing of it at the corners */
static int is_round(struct pic p, struct ground g)
{
	double c[4];
	int i, n = 0;

	corners(p, g, 0.10, c);
	for (i = 0; i < 4; i++)
		n += c[i] >= 0.8;
	return n >= 3;
}

/* is the zone of the disk at this height bare metal? -1: too small */
static int metal(struct pic p, double top)
{
	const double at[4] = { 0.26, top, 0.74, top + 0.30 };
	uint8_t s[48 * 30 * 3];
	struct pic z;
	int i, grey = 0, white = 0;

	if (!part(p, at, &z))
		return -1;
	thumb(z, s, 48, 30);
	for (i = 0; i < 48 * 30; i++) {
		const uint8_t *c = s + i * 3;
		double l = luma(c);

		grey += l >= 70.0 && l <= 215.0 && max3(c) - min3(c) < 28;
		white += l > 215.0;
	}
	return grey >= 0.55 * (48 * 30) && white <= 0.05 * (48 * 30);
}

/*
 * Is the label end of a 3.5" disk up in a photo (1), or the end with the
 * shutter (0)? -1: it can't be told. One corner of the shutter end is cut
 * off (the bottom left one with the label end up). Failing that, the shutter
 * is bare metal with a window in it, and a label is not (a black or a gold
 * shutter and a grey label say nothing).
 */
static int label_up(struct pic p, struct ground g)
{
	double c[4];	/* tl, tr, bl, br */
	int top, foot;

	corners(p, g, 0.045, c);
	if (c[2] >= 0.2 && c[2] >= 2.0 * fmax(fmax(c[0], c[1]), c[3]))
		return 1;
	if (c[1] >= 0.2 && c[1] >= 2.0 * fmax(fmax(c[0], c[2]), c[3]))
		return 0;
	top = metal(p, 0.02);
	foot = metal(p, 0.68);
	if (top < 0 || foot < 0 || top == foot)
		return -1;
	return foot;
}

/* how alike the left and right half of the middle are, where a cassette
 * has its two reels (1: mirror images) */
static double mirrored(struct pic p)
{
	uint8_t s[48 * 16 * 3];
	double v[48 * 16], mean = 0, same = 0, all = 1e-9;
	int i, x, y, h = (int)fmax(0.31 * p.h, 1.0);

	thumb(view(p, (int)(0.22 * p.w), (int)(0.27 * p.h), (int)(0.56 * p.w), h),
	      s, 48, 16);
	for (i = 0; i < 48 * 16; i++) {
		v[i] = luma(s + i * 3);
		mean += v[i];
	}
	mean /= 48 * 16;
	for (y = 0; y < 16; y++)
		for (x = 0; x < 48; x++) {
			double a = v[y * 48 + x] - mean, b = v[y * 48 + 47 - x] - mean;

			same += a * b;
			all += a * a;
		}
	return same / all;
}

/* the darkest and the brightest pixel of a row of a copy 40 px across,
 * without its ends */
static void row_range(const uint8_t *s, int y, double *lo, double *hi)
{
	int x;

	*lo = 255;
	*hi = 0;
	for (x = 4; x < 36; x++) {
		double l = luma(s + ((size_t)y * 40 + (size_t)x) * 3);

		*lo = fmin(*lo, l);
		*hi = fmax(*hi, l);
	}
}

/* The label without the bare rows at its top: black ones, if any, then
 * white ones, at most a quarter of it. 0 on no memory. */
static int below_white(struct pic *label)
{
	int h = label->h, most = h / 4, y, end;
	uint8_t *s = malloc((size_t)h * 40 * 3);
	double lo, hi;

	if (!s)
		return 0;
	thumb(*label, s, 40, h);
	for (y = 0; y < most; y++) {
		row_range(s, y, &lo, &hi);
		if (hi >= 90.0)
			break;
	}
	/* from black to white over a few rows */
	end = y + h / 30 + 1;
	if (end > most)
		end = most;
	for (; y < end; y++) {
		row_range(s, y, &lo, &hi);
		if (lo > 175.0)
			break;
	}
	if (y >= end) {
		free(s);
		return 1;	/* no white edge: a label dark at its top */
	}
	for (; y < most; y++) {
		row_range(s, y, &lo, &hi);
		if (!(lo > 175.0))
			break;
	}
	free(s);
	/* and from white to the label */
	y += h / 80 + 1;
	if (y > h - 1)
		y = h - 1;
	*label = view(*label, 0, y, label->w, h - y);
	return 1;
}

/*
 * A Dragon's cartridge has a white strip of a label across black plastic.
 * *label (where it may be) cut to the strip. 0: there is no such strip, one
 * of about the label's height with black on all four sides and nothing else
 * white above or below (a cassette's label has a window in it, or goes on
 * over the edge); or no memory.
 */
static int white_strip(struct pic *label)
{
	uint8_t *s = malloc(100 * 100 * 3);
	int bright[100], x, y, i, n, start = 0, from = 0, to = 0, rows = 0;
	int x0 = -1, x1 = 0, dark = 0, seen = 0, count[256] = { 0 }, hi;
	double white, black;

	if (!s)
		return 0;
	thumb(*label, s, 100, 100);
	/* white and black go by the brightest twentieth, the label's white:
	 * photos are exposed all sorts of ways */
	for (i = 0; i < 100 * 100; i++)
		count[(int)luma(s + i * 3)]++;
	for (hi = 255, n = 0; hi > 0 && (n += count[hi]) < 500; hi--)
		;
	if (hi < 120)
		goto no;	/* nothing white */
	white = 0.6 * hi;
	black = 0.42 * hi;
	/* the rows that are white for most of the middle; the longest run of
	 * them, over the letters of the title */
	for (y = 0, i = -1; y < 100; y++) {
		n = 0;
		for (x = 15; x < 85; x++)
			n += luma(s + (y * 100 + x) * 3) > white;
		bright[y] = n >= 35;
		if (!bright[y])
			continue;
		rows++;
		if (i < 0 || y - i > 4)
			start = y;
		i = y;
		if (y + 1 - start > to - from) {
			from = start;
			to = y + 1;
		}
	}
	for (y = from; y < to; y++)
		seen += bright[y];
	/* the label is 0.20 to 0.26 of the cartridge's height */
	if (to - from < 30 || to - from > 62 || from < 3 || to > 97 ||
	    rows - seen > 2)
		goto no;
	for (x = 0; x < 100; x++) {
		n = 0;
		for (y = from; y < to; y++)
			n += luma(s + (y * 100 + x) * 3) > white;
		if (n * 2 >= to - from) {
			if (x0 < 0)
				x0 = x;
			x1 = x + 1;
		}
	}
	if (x0 < 1 || x1 > 99 || x1 - x0 < 65)
		goto no;
	/* black above and below it, and beside it */
	n = 0;
	for (x = x0; x < x1; x++) {
		dark += luma(s + ((from - 3) * 100 + x) * 3) < black;
		dark += luma(s + ((to + 2) * 100 + x) * 3) < black;
		n += 2;
	}
	for (y = from; y < to; y++) {
		dark += luma(s + (y * 100 + (x0 > 2 ? x0 - 3 : 0)) * 3) < black;
		dark += luma(s + (y * 100 + (x1 < 98 ? x1 + 2 : 99)) * 3) < black;
		n += 2;
	}
	if (dark * 10 < n * 8)
		goto no;
	free(s);
	/* just inside its edges */
	*label = view(*label, (x0 + 1) * label->w / 100, (from + 1) * label->h / 100,
		      (x1 - x0 - 2) * label->w / 100,
		      (to - from - 2) * label->h / 100);
	/* 4.6 head-on, up to 5.6 from below */
	return label->w >= 8 && label->h >= 8 &&
	       label->w >= 3.5 * label->h && label->w <= 6.2 * label->h;
no:
	free(s);
	return 0;
}

/* The label cut out of a photo of the cartridge. 0: refused (or no
 * memory). */
static int cut_label(struct pic photo, const char *model, struct pic *label)
{
	const struct medium *m = medium_of(model);
	const struct shell *s;
	const double *at;
	struct ground g;
	struct pic img;

	if (!m)
		return 0;
	g = ground_of(photo);
	img = outline(photo, g);
	s = make(img, m);
	if (!s) {
		/* the "background" may be the cartridge's own plastic, in a
		 * photo that is cut to it already */
		if (!plastic_corners(photo) || !(s = make(photo, m)))
			return 0;	/* not this system's cartridge */
		img = photo;
		g.kind = UNKNOWN;
	}
	if (m->reels > 0 && s->bare[2] <= 0 && mirrored(img) > m->reels)
		return 0;	/* a cassette, not a cartridge */
	if ((m->flags & FLOPPY) && is_round(img, g))
		return 0;	/* a CD, not a floppy disk */
	if ((m->flags & CD) && !is_round(img, g))
		return 0;	/* not a CD */
	at = s->label;
	if (s->turned[2] > 0) {
		int up = label_up(img, g);

		if (up < 0)
			return 0;	/* it may be either way up */
		if (!up)
			at = s->turned;
	}
	if (!part(img, at, label))
		return 0;	/* too small */
	if (!strcmp(model, "dragon"))
		return white_strip(label);
	/* the label of a HuCard starts a bit higher or lower: below the white
	 * edge that parts it from the black end with the contacts */
	return strcmp(model, "pcengine") || below_white(label);
}

/* ---- labels --------------------------------------------------------- */

/*
 * The label without its see-through parts: at the ends of a row (rounded
 * corners, round a disc) the colour beside them goes on, and a hole shows
 * `hole`. A new picture, in *own.
 */
static struct pic square_off(struct pic img, const uint8_t hole[3], uint8_t **own)
{
	struct pic out = new_rgb(img.w, img.h, own);
	int x, y, k;

	for (y = 0; out.px && y < img.h; y++) {
		uint8_t *d = *own + (size_t)y * out.stride;
		int a = 0, b = img.w - 1;

		while (a < img.w && pix(img, a, y)[3] < SOLID)
			a++;
		while (b >= 0 && pix(img, b, y)[3] < SOLID)
			b--;
		for (x = 0; x < img.w; x++, d += 3) {
			const uint8_t *c = pix(img, x, y);
			int alpha;

			/* one pixel in, if there is one: the outermost is
			 * often a dark edge */
			if (a < img.w && x < a)
				c = pix(img, a + (a < b), y);
			else if (a < img.w && x > b)
				c = pix(img, b - (a < b), y);
			alpha = a < img.w && (x < a || x > b) ? 255 : c[3];
			for (k = 0; k < 3; k++)
				d[k] = (uint8_t)((c[k] * alpha +
						  hole[k] * (255 - alpha) + 127) / 255);
		}
	}
	return out;
}

/* how much of a row of the copy is blue, at the end where there is less */
static double blue_ends(const uint8_t *row, const int edge[4])
{
	double least = 1.0;
	int i, x;

	for (i = 0; i < 4; i += 2) {
		int n = 0;

		for (x = edge[i]; x < edge[i + 1]; x++)
			n += row[x * 3 + 2] > row[x * 3] + 40 &&
			     row[x * 3 + 2] > row[x * 3 + 1] + 20;
		least = fmin(least, (double)n / (edge[i + 1] - edge[i]));
	}
	return least;
}

/*
 * Where the blue band at the foot of a European Mega Drive label starts, in
 * rows of the copy s: solid blue at first, and much of it further down, by
 * its letters and small print. -1: none.
 */
static int blue_top(const uint8_t *s, int sw, int sh, const int edge[4])
{
	int foot = sh * 98 / 100, top = -1, run = 0, y;
	double sum = 0.0;

	for (y = foot - 1; y >= sh * 7 / 10; y--) {
		double blue = blue_ends(s + (size_t)y * sw * 3, edge);

		sum += blue;
		run = blue < 0.6 ? 0 : run + 1;
		if (run >= 4 && sum >= 0.4 * (foot - y))
			top = y;
	}
	/* a picture as blue as the band hides where it starts */
	return run ? -1 : top;
}

/*
 * Where the black band at the foot of a Genesis / Mega Drive label starts:
 * from the bottom up, the rows that are dark at both ends (its logo is in
 * the middle); else the blue one (blue_top()). -1: the label has none (Japan,
 * and the USA from 1993 on); -2: no memory.
 */
static int band_top(struct pic img)
{
	int sw = img.w < 240 ? img.w : 240;
	int sh = (int)round((double)img.h * sw / img.w);
	int foot, top, gap = 0, best = -1, x, y, bright = 0, n = 0;
	int edge[4];	/* left strip, right strip */
	double band, arch, at, logo;
	uint8_t *s;

	if (sh < 1)
		sh = 1;
	s = malloc((size_t)sw * (size_t)sh * 3);
	if (!s)
		return -2;
	thumb(img, s, sw, sh);
	edge[0] = (int)(0.025 * sw);
	edge[1] = (int)(0.14 * sw);
	edge[2] = (int)(0.86 * sw);
	edge[3] = (int)(0.975 * sw);
	/* the last rows may show the label's edge or the plastic */
	foot = sh - (int)(sh * 0.04);
	top = foot;
/* a line that may be the band's top: the highest one that leaves a band of
 * a likely height counts */
#define EDGE_AT(t) do {							\
		double share = 1.0 - (double)(t) / sh;			\
		if (share >= 0.12 && share <= 0.42)			\
			best = (t);					\
	} while (0)
	/* a light line may be a line of the band's grid or the one above it,
	 * where a dark picture goes on */
	for (y = foot - 1; y >= 0; y--) {
		int i, row = 1;

		/* most of each end is dark, by the brightest channel (a red
		 * stripe is not): there may be some print */
		for (i = 0; i < 4 && row; i += 2) {
			int dark = 0;

			for (x = edge[i]; x < edge[i + 1]; x++)
				dark += max3(s + ((size_t)y * sw + x) * 3) < 92;
			row = dark * 10 >= (edge[i + 1] - edge[i]) * 6;
		}
		if (row) {
			if (gap > 0)
				EDGE_AT(top);
			top = y;
			gap = 0;
		} else if (++gap > 3) {
			break;
		}
	}
	EDGE_AT(top);
#undef EDGE_AT
	if (best >= 0)
		for (y = best; y < foot; y++)		/* the logo */
			for (x = (int)(0.25 * sw); x < (int)(0.75 * sw); x++) {
				n++;
				bright += luma(s + ((size_t)y * sw + x) * 3) > 130.0;
			}
	logo = (double)bright / (n > 1 ? n : 1);
	if (best < 0 || !(logo >= 0.06 && logo <= 0.75)) {
		best = blue_top(s, sw, sh, edge);
		free(s);
		/* SEGA, in its middle, stands a bit above it */
		return best < 0 ? -1 : (int)((best - 0.035 * sw) * img.h / sh);
	}
	free(s);
	/* the light line above the band goes with it, and on most labels the
	 * arch that line makes over the logo, in the middle of the picture (its
	 * height goes by the label's width, as the whole band does) */
	band = (double)(sh - best) / sw;
	arch = band >= 0.125 && band < 0.225 ? 0.055 : 0.012;
	at = fmax(best - arch * sw, sh / 2.0);
	return (int)(at * img.h / sh);
}

/*
 * The label of an Electronic Arts cartridge, taller than Sega's: the art on
 * it, without the maker's name above and the small print below, and more of
 * the plain ground at its sides instead of a cut through the title.
 * px NULL: no memory. *own: a new picture, if one was made.
 */
static struct pic electronic_arts(struct pic img, double aspect, uint8_t **own)
{
	static const int cols[4] = { 2, 3, 116, 117 };
	struct pic none = { NULL, 0, 0, 0, 3 }, art, out;
	uint8_t *s, ground[3];
	int from = 0, to = 0, start = -1, gap = 0, x, y, k, i, n, plain = 1;
	double side;

	*own = NULL;
	s = malloc(120 * 100 * 3);
	if (!s)
		return none;
	thumb(img, s, 120, 100);
	/* the ground, at both sides: the middle value of each channel */
	for (k = 0; k < 3; k++) {
		int count[256] = { 0 }, left = 100 * 4 / 2;

		for (y = 0; y < 100; y++)
			for (i = 0; i < 4; i++)
				count[s[(y * 120 + cols[i]) * 3 + k]]++;
		for (i = 0; i < 255 && count[i] <= left; i++)
			left -= count[i];
		ground[k] = (uint8_t)i;
	}
#define OFF(x, y) (abs(s[((y) * 120 + (x)) * 3] - ground[0]) > 60 ||	\
		   abs(s[((y) * 120 + (x)) * 3 + 1] - ground[1]) > 60 ||	\
		   abs(s[((y) * 120 + (x)) * 3 + 2] - ground[2]) > 60)
	/* the rows of the art are off the ground for most of their width,
	 * those of the print are not */
	for (y = 0; y < 100; y++) {
		n = 0;
		for (x = 12; x < 108; x++)
			n += OFF(x, y);
		if (n > 43) {
			if (start < 0)
				start = y;
			gap = 0;
			if (y + 1 - start > to - from) {
				from = start;
				to = y + 1;
			}
		} else if (++gap > 3) {
			start = -1;
		}
	}
	/* art all over the label, or none to be told from the ground: its
	 * place on most of these labels */
	if (to - from < 40 || to - from > 88) {
		from = 6;
		to = 78;
	}
	art = view(img, 0, img.h * from / 100, img.w,
		   img.h * to / 100 - img.h * from / 100);
	/* is the ground at both sides? */
	for (i = 1; i < 3; i++) {
		n = 0;
		for (y = from; y < to; y++)
			n += OFF(cols[i], y);
		plain = plain && n * 10 < (to - from) * 7;
	}
#undef OFF
	free(s);
	side = round((art.h * aspect / SQUEEZE - img.w) / 2.0);
	if (!plain || side < 1.0)
		return art;
	/* it may have a pattern: the outer columns go on, back and forth */
	{
		int sd = (int)side, w = img.w;

		n = w / 25 > 1 ? w / 25 : 1;
		out = new_rgb(w + 2 * sd, art.h, own);
		for (y = 0; out.px && y < art.h; y++) {
			uint8_t *d = *own + (size_t)y * out.stride;

			for (x = 0; x < out.w; x++, d += 3) {
				int at;

				if (x >= sd && x < sd + w) {
					at = x - sd;
				} else {
					int back = x < sd ? sd - 1 - x : x - sd - w;

					back %= 2 * n;
					if (back >= n)
						back = 2 * n - 1 - back;
					at = x < sd ? back : w - 1 - back;
				}
				memcpy(d, pix(art, at, y), 3);
			}
		}
	}
	return out;
}

/* Where the yellow bar at the left of a 32X label ends. -1: it has none
 * (Europe); -2: no memory. */
static int bar_end(struct pic img)
{
	uint8_t *s = malloc(200 * 100 * 3);
	int x, y, last = -1, count = 0, end;

	if (!s)
		return -2;
	thumb(img, s, 200, 100);
	for (x = 0; x < 44; x++) {
		int n = 0;

		for (y = 0; y < 100; y++) {
			const uint8_t *p = s + (y * 200 + x) * 3;

			n += p[0] > 150 && p[1] > 80 && p[2] < 120 &&
			     p[0] - p[2] > 80;
		}
		if (n >= 35) {
			last = x;
			count++;
		}
	}
	free(s);
	if (last < 14 || count * 10 < (last + 1) * 6)
		return -1;
	/* the picture itself may be yellow: the bar is 14 to 16 % wide, and a
	 * Japanese one has a black line beside it */
	end = last > 34 ? 30 : last + 3;
	return (int)(end / 200.0 * img.w);
}

/* The label without what the 3D cartridge has of its own. px NULL: no
 * memory. *own: a new picture, if one was made. */
static struct pic own_parts(struct pic img, const char *model, double aspect,
			    uint8_t **own)
{
	struct pic none = { NULL, 0, 0, 0, 3 };
	double a = (double)img.w / img.h;

	*own = NULL;
	if (!strcmp(model, "megadrive")) {
		int y, foot = img.h;

		if (a >= 0.80 && a < 1.02)
			return electronic_arts(img, aspect, own);
		/* the black GENESIS / MEGA DRIVE band below the picture */
		y = band_top(img);
		if (y == -2)
			return none;
		/* unless what is above it is a strip only */
		if (y > 0 && (double)img.w / y <= aspect * 1.25)
			foot = y;
		/* a scan of an American or European label has small print
		 * there instead */
		else if (y == -1 && a < 1.28)
			foot = img.h * 43 / 50;
		return view(img, 0, 0, img.w, foot);
	}
	if (!strcmp(model, "sega32x")) {
		/* the yellow 32X bar left of the picture */
		int x = bar_end(img);

		if (x == -2)
			return none;
		return x < 0 ? img : view(img, x, 0, img.w - x, img.h);
	}
	/* the model's label is the lower half only: the picture, without the
	 * ATARI 7800 line above it and the small print below. The label of
	 * another maker, not plain silver at the side, has its title at the top
	 * and more small print: what fits, from the top */
	if (!strcmp(model, "atari7800") && a >= 0.74 && a < 0.92) {
		int y0 = (int)(img.h * 0.163), y1 = (int)(img.h * 0.803);
		struct pic edge = view(img, img.w / 40, y0, img.w / 12, y1 - y0);
		uint8_t side[3];

		thumb(edge, side, 1, 1);
		/* (Atari's vary by up to 4; 23 and more with print there) */
		if (min3(side) <= 120 || max3(side) >= 230 ||
		    max3(side) - min3(side) >= 45 || spread(edge) >= 14.0) {
			y0 = 0;
			y1 = (int)(img.h * 0.71);
		}
		return view(img, 0, y0, img.w, y1 - y0);
	}
	return img;
}

/* The columns (from, to) of the white title on a Master System strip,
 * without the logos at its right end. 0: there is nothing white. */
static int title(struct pic img, int *from, int *to)
{
	int y0 = (int)(img.h * 0.15), y1 = (int)(img.h * 0.85);
	int gap = (int)(img.w * 0.05);
	int a = -1, b = 0;		/* the run of white columns */
	int n = 0, first = 0, start = 0, end = 0, before = 0;	/* kept runs */
	int x, y;

	for (x = 0; x <= img.w; x++) {
		int white = 0;

		if (x < img.w) {
			for (y = y0; y < y1; y++)
				white += min3(pix(img, x, y)) > 135;
			if (white * 100 < (y1 - y0) * 9)
				continue;
			if (a >= 0 && x - b <= gap) {
				b = x;
				continue;
			}
		}
		/* the run before has ended; specks are not kept */
		if (a >= 0 && b - a > img.w / 60) {
			if (!n++)
				first = a;
			before = end;
			start = a;
			end = b;
		}
		a = b = x;
	}
	if (!n)
		return 0;
	*from = first;
	*to = n > 1 && start > 0.64 * img.w ? before : end;
	return 1;
}

/* rows of the zone (a, b: parts of the strip's height) of `part`, back and
 * forth, on from its edge: over the rows of `out` from `from` to `to`,
 * going away from the strip */
static void carry_on(uint8_t *out, struct pic part, double a, double b,
		     int from, int to, int up)
{
	int first = (int)(a * part.h), n = (int)((b - a) * part.h);
	int i, rows = to - from;

	if (n < 1)
		n = 1;
	for (i = 0; i < rows; i++) {
		int k = i % (2 * n), row, y = up ? to - 1 - i : from + i;

		if (k >= n)
			k = 2 * n - 1 - k;
		row = up ? first + k : first + n - 1 - k;
		if (row > part.h - 1)
			row = part.h - 1;
		memcpy(out + (size_t)y * (size_t)part.w * 3, pix(part, 0, row),
		       (size_t)part.w * 3);
	}
}

/*
 * A label that is a long strip with the title on a plain ground (a Master
 * System cartridge's top edge, the end of an Intellivision one): the title's
 * part, with more of the ground above and below it, so the title is not cut.
 * 1: made, in *out and *own; 0: not such a label; -1: no memory.
 */
static int strip(struct pic img, const char *model, double aspect,
		 struct pic *out, uint8_t **own)
{
	int sms = !strcmp(model, "mastersystem");
	struct pic part = img;
	uint32_t count[3][256];
	uint8_t ground[3], *d;
	int x, y, k, near = 0, plain, red = 0, oh, above;

	*own = NULL;
	if ((!sms && strcmp(model, "intellivision")) ||
	    (double)img.w / img.h <= aspect * 1.05 || img.h < 8)
		return 0;
	/* the ground's colour: the middle value of each channel */
	memset(count, 0, sizeof(count));
	for (y = 0; y < img.h; y++)
		for (x = 0; x < img.w; x++)
			for (k = 0; k < 3; k++)
				count[k][pix(img, x, y)[k]]++;
	for (k = 0; k < 3; k++) {
		uint32_t left = (uint32_t)img.w * (uint32_t)img.h / 2;

		for (x = 0; x < 255 && count[k][x] <= left; x++)
			left -= count[k][x];
		ground[k] = (uint8_t)x;
	}
	for (y = 0; y < img.h; y++)
		for (x = 0; x < img.w; x++) {
			const uint8_t *p = pix(img, x, y);

			near += abs(p[0] - ground[0]) < 40 &&
				abs(p[1] - ground[1]) < 40 &&
				abs(p[2] - ground[2]) < 40;
		}
	plain = near >= 0.35 * ((double)img.w * img.h);
	if (sms) {
		/* nearly always red, with a black grid: the rows clear of the
		 * title carry it on */
		int t0 = 0, t1 = img.w;
		double from, to;

		red = ground[0] >= 60 && ground[0] * 10 >= ground[1] * 18 &&
		      ground[0] * 10 >= ground[2] * 18;
		if (!red && !plain)
			return 0;
		/* the title starts near the left end */
		title(img, &t0, &t1);
		from = t0 < img.w / 4 ? 0.0 : t0 - 0.045 * img.w;
		from = fmin(from, img.w - img.h * aspect);
		from = fmax(from, 0.0);
		to = fmin(fmax(t1 + 0.045 * img.w, from + img.h * aspect), img.w);
		part = view(img, (int)from, 0, (int)(to - from), img.h);
	} else if (!plain) {
		return 0;
	}
	if (part.w < 1)
		return 0;
	oh = (int)round(part.w / aspect);
	if (oh < part.h)
		oh = part.h;
	above = (oh - part.h) / 2;
	*out = new_rgb(part.w, oh, own);
	if (!out->px)
		return -1;
	d = *own;
	for (y = 0; y < oh; y++) {
		if (y >= above && y < above + part.h) {
			memcpy(d, pix(part, 0, y - above), out->stride);
			d += out->stride;
			continue;
		}
		for (x = 0; x < part.w; x++, d += 3)
			memcpy(d, ground, 3);
	}
	if (red) {
		carry_on(*own, part, 0.10, 0.22, 0, above, 1);
		carry_on(*own, part, 0.80, 0.95, above + part.h, oh, 0);
	}
	return 1;
}

/* ---- the crop ------------------------------------------------------- */

/*
 * How much there is to see in each row (or column): the steps in colour of a
 * copy 48 px across, where the big letters of a title still stand out and
 * small print is gone. Returns the running sums (*n + 1 of them, to be
 * freed; NULL: no memory).
 */
static double *detail(struct pic img, int rows, int *n)
{
	double k = 48.0 / (img.w < img.h ? img.w : img.h);
	int sw = (int)fmax(round(img.w * k), 2.0);
	int sh = (int)fmax(round(img.h * k), 2.0);
	int x, y, c, i;
	uint8_t *s;
	double *sum;

	*n = rows ? sh : sw;
	s = malloc((size_t)sw * (size_t)sh * 3);
	sum = malloc(((size_t)*n + 1) * sizeof(*sum));
	if (!s || !sum) {
		free(s);
		free(sum);
		return NULL;
	}
	thumb(img, s, sw, sh);
	memset(sum, 0, ((size_t)*n + 1) * sizeof(*sum));
	for (y = 0; y < sh - 1; y++)
		for (x = 0; x < sw - 1; x++) {
			const uint8_t *p = s + ((size_t)y * sw + x) * 3;
			const uint8_t *right = p + 3, *below = p + (size_t)sw * 3;
			int d = 0;

			for (c = 0; c < 3; c++)
				d += abs(p[c] - right[c]) + abs(p[c] - below[c]);
			sum[(rows ? y : x) + 1] += d < 255 ? d : 255;
		}
	/* whole numbers: the sums are exact */
	for (i = 1; i <= *n; i++)
		sum[i] += sum[i - 1];
	free(s);
	return sum;
}

/* the detail at a cut between two rows, 0 at the picture's own edge */
static double cut_at(const double *sum, int n, double mean, int i)
{
	if (i <= 1 || i + 1 >= n)
		return 0.0;
	return fmin((sum[i + 1] - sum[i - 1]) / 2.0 / mean, 2.0);
}

/*
 * Where to put a window of `part` of the length (0: at the start, 1: at the
 * end): with the most detail in it, its edges not in the middle of
 * something, and leaning a little to `toward`.
 */
static double best(const double *sum, int n, double part, double toward)
{
	const double edge = 0.05, lean = 0.07;
	int win = clampi((int)round(n * part), 1, n), s, at = 0;
	double total = sum[n], mean, top = 0;

	if (win == n || total <= 0.0)
		return toward;
	mean = total / n;
	for (s = 0; s <= n - win; s++) {
		double score = (sum[s + win] - sum[s]) / total -
			       edge * (cut_at(sum, n, mean, s) +
				       cut_at(sum, n, mean, s + win)) -
			       lean * fabs((double)s / (n - win) - toward);

		if (!s || score >= top) {
			top = score;
			at = s;
		}
	}
	return (double)at / (n - win);
}

static int at_least_1(double v)
{
	return (int)fmax(floor(v + 0.5), 1.0);
}

/* where the title is in a picture too tall for the area: near the top more
 * often than not, on a box more so than on a label, or always */
enum lean { ON_LABEL, ON_BOX, AT_TOP };

/* Where the part to show is, where there is the most to see. Its shape is
 * the area's, or as far from it as it may be squeezed. 0: no memory. */
static int place(struct pic img, double aspect, enum lean lean, int *x, int *y,
		 int *w, int *h)
{
	int nw = at_least_1(img.h * aspect * SQUEEZE);
	int nh = at_least_1(img.w / aspect * SQUEEZE);
	double *sum, at;
	int n;

	*x = *y = 0;
	*w = img.w;
	*h = img.h;
	if (nw >= img.w && nh >= img.h)
		return 1;
	sum = detail(img, nw >= img.w, &n);
	if (!sum)
		return 0;
	if (nw < img.w) {
		/* the middle, unless there is clearly more at one side */
		at = best(sum, n, (double)nw / img.w, 0.5);
		*x = (int)((img.w - nw) * at);
		*w = nw;
	} else {
		at = lean == AT_TOP ? 0.0 :
		     best(sum, n, (double)nh / img.h, lean == ON_BOX ? 0.1 : 0.25);
		*y = (int)((img.h - nh) * at);
		*h = nh;
	}
	free(sum);
	return 1;
}

/* the part of the picture to show, and how much was cut off. 0: no
 * memory */
static int crop(struct pic img, double aspect, enum lean lean, struct pic *out,
		double *loss)
{
	int x, y, w, h;

	if (!place(img, aspect, lean, &x, &y, &w, &h))
		return 0;
	*loss = w == img.w && h == img.h ? 0.0 :
		1.0 - ((double)w * h) / ((double)img.w * img.h);
	*out = view(img, x, y, w, h);
	return 1;
}

/* ---- the sticker ---------------------------------------------------- */

static double lanczos3(double x)
{
	if (x == 0.0)
		return 1.0;
	if (fabs(x) >= 3.0)
		return 0.0;
	x *= PI;
	return 3.0 * sin(x) * sin(x / 3.0) / (x * x);
}

/* which of the `len` pixels go into pixel `out` of `n`, and by how much
 * (the image crate's resize()) */
static int taps(int len, int n, int out, float *w, int *first)
{
	double ratio = (double)len / n, scale = ratio < 1.0 ? 1.0 : ratio;
	double mid = (out + 0.5) * ratio, sum = 0;
	int l = clampi((int)floor(mid - 3.0 * scale), 0, len - 1);
	int r = clampi((int)ceil(mid + 3.0 * scale), l + 1, len);
	int i;

	mid -= 0.5;
	for (i = l; i < r; i++) {
		w[i - l] = (float)lanczos3((i - mid) / scale);
		sum += w[i - l];
	}
	for (i = 0; i < r - l; i++)
		w[i] /= (float)sum;
	*first = l;
	return r - l;
}

/*
 * The picture (on white) scaled with Lanczos3 to tw x th and packed as
 * RGB565, down first and then across. The picture is taken as lying at
 * (ox, oy) on a black one of cw x ch: a screen between its bars, which is
 * never made. It gets <gain> times as bright. NULL: no memory.
 */
static uint16_t *pack(struct pic img, int cw, int ch, int ox, int oy, int tw,
		      int th, float gain)
{
	/* the most taps there can be, either way */
	int most_x = 6 * (cw / tw + 1) + 4, most_y = 6 * (ch / th + 1) + 4;
	float *wt = malloc((size_t)(most_x > most_y ? most_x : most_y) * sizeof(*wt));
	float *tmp = NULL;
	uint16_t *px = malloc((size_t)tw * (size_t)th * sizeof(*px));
	int x, y, i, k, n, first, c[3];

	if ((size_t)cw <= SIZE_MAX / 3 / sizeof(*tmp) / (size_t)th)
		tmp = malloc((size_t)cw * (size_t)th * 3 * sizeof(*tmp));
	if (!wt || !tmp || !px) {
		free(px);
		px = NULL;
		goto out;
	}
	memset(tmp, 0, (size_t)cw * (size_t)th * 3 * sizeof(*tmp));
	for (y = 0; y < th; y++) {
		float *row = tmp + (size_t)y * (size_t)cw * 3;

		n = taps(ch, th, y, wt, &first);
		for (i = 0; i < n; i++) {
			int sy = first + i - oy;

			if (sy < 0 || sy >= img.h)
				continue;	/* black */
			for (x = 0; x < img.w; x++) {
				float *d = row + (size_t)(x + ox) * 3;

				on_white(img, x, sy, c);
				for (k = 0; k < 3; k++)
					d[k] += wt[i] * (float)c[k];
			}
		}
	}
	for (x = 0; x < tw; x++) {
		n = taps(cw, tw, x, wt, &first);
		for (y = 0; y < th; y++) {
			const float *row = tmp + (size_t)y * (size_t)cw * 3 +
					   (size_t)first * 3;
			float v[3] = { 0, 0, 0 };

			for (i = 0; i < n; i++)
				for (k = 0; k < 3; k++)
					v[k] += wt[i] * row[i * 3 + k];
			for (k = 0; k < 3; k++)
				c[k] = (int)(fminf(fmaxf(v[k] * gain, 0.0f), 255.0f) + 0.5f);
			px[y * tw + x] = (uint16_t)(
				((c[0] * 31 + 127) / 255) << 11 |
				((c[1] * 63 + 127) / 255) << 5 |
				((c[2] * 31 + 127) / 255));
		}
	}
out:
	free(wt);
	free(tmp);
	return px;
}

/* the sticker's size for the area's shape */
static void label_size(double aspect, int *w, int *h)
{
	*w = *h = FIT_LONG_SIDE;
	if (aspect >= 1.0)
		*h = at_least_1(FIT_LONG_SIDE / aspect);
	else
		*w = at_least_1(FIT_LONG_SIDE * aspect);
}

/* Without a see-through margin (scans often come with one): a row or column
 * with nothing of at least that alpha is margin. ScreenScraper's are not quite
 * empty (1 or 2 of 255), and the edge of a disc may be soft */
static struct pic trim(struct pic p, int least)
{
	int x, y, x0 = p.w, y0 = p.h, x1 = -1, y1 = -1;

	for (y = 0; y < p.h; y++)
		for (x = 0; x < p.w; x++) {
			if (pix(p, x, y)[3] < least)
				continue;
			if (x < x0)
				x0 = x;
			if (y < y0)
				y0 = y;
			if (x > x1)
				x1 = x;
			if (y > y1)
				y1 = y;
		}
	if (x1 < 0)
		return p;	/* all see-through: leave it */
	return view(p, x0, y0, x1 - x0 + 1, y1 - y0 + 1);
}

/*
 * How much brighter a screen of n pixels has to be to be seen: the lines of a
 * vector game are a pixel wide, and nearly black once the picture is made
 * smaller. 1: as it is, when a pixel in 200 is bright.
 */
static float gain_of(const uint16_t *px, int n)
{
	int count[64] = { 0 }, left = n / 200, i, v = 63;

	for (i = 0; i < n; i++) {
		uint8_t c[3] = { (px[i] >> 11) * 2, px[i] >> 5 & 63, (px[i] & 31) * 2 };

		count[max3(c)]++;
	}
	while (v > 6 && (left -= count[v]) >= 0)
		v--;
	return v < 35 ? 50.0f / (float)v : 1.0f;
}

/*
 * A screen: shown whole between black bars when cutting it to the area's
 * shape would lose more than 10 % of it, else its middle. NULL: no memory.
 */
static uint16_t *screen(struct pic img, double aspect, int tw, int th)
{
	double a = (double)img.w / img.h;
	int wide = a > aspect, w = img.w, h = img.h, ox = 0, oy = 0;
	uint16_t *px;
	float gain;

	if (1.0 - fmin(a / aspect, aspect / a) > 0.10) {
		if (wide) {
			h = at_least_1(img.w / aspect);
			if (h < img.h)
				h = img.h;
		} else {
			w = at_least_1(img.h * aspect);
			if (w < img.w)
				w = img.w;
		}
		ox = (w - img.w) / 2;
		oy = (h - img.h) / 2;
	} else {
		if (wide) {
			w = at_least_1(img.h * aspect);
			if (w > img.w)
				w = img.w;
		} else {
			h = at_least_1(img.w / aspect);
			if (h > img.h)
				h = img.h;
		}
		img = view(img, (img.w - w) / 2, (img.h - h) / 2, w, h);
	}
	px = pack(img, w, h, ox, oy, tw, th, 1.0f);
	gain = px ? gain_of(px, tw * th) : 1.0f;
	if (gain > 1.0f) {
		free(px);
		px = pack(img, w, h, ox, oy, tw, th, gain);
	}
	return px;
}

/* a label (or a photo of its cartridge): the part of it that goes on the
 * area, packed. NULL: refused, or no memory */
static uint16_t *label(struct pic img, const char *model, double aspect,
		       int photo, int tw, int th, double *loss)
{
	const struct medium *m = medium_of(model);
	/* what shows through a hole: a cassette's tape window, else the
	 * white of the paper */
	static const uint8_t white[3] = { 255, 255, 255 }, tape[3] = { 48, 48, 50 };
	uint8_t *square = NULL, *own = NULL;
	struct pic cut;
	uint16_t *px = NULL;
	int made;

	if (photo) {
		if (!cut_label(img, model, &cut))
			return NULL;
		img = trim(cut, SOLID);
	}
	img = square_off(img, m && (m->flags & TAPE) ? tape : white, &square);
	if (!img.px || spread(img) < BARE)	/* the label is blank */
		goto out;
	made = strip(img, model, aspect, &cut, &own);
	if (made < 0)
		goto out;
	if (made) {
		img = cut;
		*loss = 0.0;
	} else if (photo && !strcmp(model, "dragon")) {
		/* all of the white strip: a camera looking from below shows
		 * it flatter than it is, so it is stretched back */
		*loss = 0.0;
	} else {
		img = own_parts(img, model, aspect, &own);
		/* nothing left of a picture a pixel or so high */
		if (!img.px || img.w <= 0 || img.h <= 0 ||
		    !crop(img, aspect, !strcmp(model, "megadrive") ? AT_TOP : ON_LABEL,
			  &img, loss))
			goto out;
	}
	px = pack(img, img.w, img.h, 0, 0, tw, th, 1.0f);
out:
	free(square);
	free(own);
	return px;
}

int scraper_fit(const struct fit_image *img, const char *model, float aspect,
		enum fit_shows shows, uint16_t **px, int *w, int *h,
		float *loss)
{
	struct pic p, cut;
	double lost = 0.0;
	int tw, th;

	if (!px || !w || !h || !loss)
		return -1;
	*px = NULL;
	*w = *h = 0;
	*loss = 0;
	if (!img || !img->rgba || !model || img->w <= 0 || img->h <= 0 ||
	    img->w > SIDE_MAX || img->h > SIDE_MAX ||
	    !(aspect > 0.05f && aspect < 20.0f))
		return -1;
	p = (struct pic){ img->rgba, (size_t)img->w * 4, img->w, img->h, 4 };
	/* a photo's outline is found by its own measure */
	p = trim(p, shows == FIT_PHOTO ? 1 : SOLID);
	label_size(aspect, &tw, &th);

	switch (shows) {
	case FIT_SCREEN:
		*px = screen(p, aspect, tw, th);
		break;
	case FIT_BOX:
		if (crop(p, aspect, ON_BOX, &cut, &lost))
			*px = pack(cut, cut.w, cut.h, 0, 0, tw, th, 1.0f);
		break;
	case FIT_LABEL:
	case FIT_PHOTO:
		*px = label(p, model, aspect, shows == FIT_PHOTO, tw, th, &lost);
		break;
	}
	if (!*px)
		return -1;
	*w = tw;
	*h = th;
	*loss = (float)lost;
	return 0;
}

int scraper_fit_has_shell(const char *model)
{
	return model && medium_of(model);
}
