/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * scraper_fit - a scraped picture made into the sticker of a system's 3D
 * medium: the label cut out of a photo of the whole cartridge, a label
 * scan cleaned, a box front cut to where its title is, a screen shown
 * whole. The rules are X7 Scraper's (the desktop scraper, fit.rs), ported.
 *
 * Plain C on decoded pixels: no Android call, so a PC build can test it.
 */
#ifndef X7_SCRAPER_FIT_H
#define X7_SCRAPER_FIT_H

#include <stdint.h>

/* the sticker's long side, in pixels */
#define FIT_LONG_SIDE	192

/* a label that lost at most this share of its picture suits its area */
#define FIT_SUITS	0.35f

/* what a picture shows */
enum fit_shows {
	FIT_LABEL,	/* the label alone (a flat scan) */
	FIT_PHOTO,	/* the whole medium from the front (a photo) */
	FIT_BOX,	/* a box front */
	FIT_SCREEN	/* a screen: a title screen, the game being played */
};

/* a decoded picture: w x h pixels of R, G, B, A bytes, the colours NOT
 * multiplied by the alpha */
struct fit_image {
	const uint8_t *rgba;
	int w, h;
};

/* The sticker of <img> for the picture area of <model>'s medium (the
 * model's id: "nes", "megadrive", "amiga600" ...; the makes of its
 * cartridges and the parts the 3D model has of its own are keyed by it),
 * whose shape is <aspect> (width / height).
 *
 * 0: *px is malloc'd, *w x *h RGB565 (the long side FIT_LONG_SIDE), and
 * *loss the share of the picture that was cut off, 0..1.
 * -1: the picture is refused (not this system's cartridge, the wrong
 * medium, a blank label, an undecided way up ...) or there is no memory;
 * *px is NULL. */
int scraper_fit(const struct fit_image *img, const char *model, float aspect,
		enum fit_shows shows, uint16_t **px, int *w, int *h,
		float *loss);

/* does <model> have a measured make at all (can a FIT_PHOTO of it ever be
 * used)? The sources are not asked for photos of a medium that has none. */
int scraper_fit_has_shell(const char *model);

#endif
