// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef X7_IMAGE_ANDROID_H
#define X7_IMAGE_ANDROID_H
#include <stdint.h>
#include <stddef.h>
/* Decode an image with BitmapFactory and scale it into at most 192x192
 * RGB565 pixels, cropped (centred) to the given aspect (width / height).
 * If aspect <= 0 the whole image is fitted on a neutral background.
 * front_wrap: the image is a full DVD keep-case wrap (back, spine, front):
 * only the right-hand front part (135 x 190 mm) is used. */
int image_android_label(const char *file, float aspect, uint16_t bg,
                        int front_wrap, uint16_t **px, int *w, int *h);
#endif
