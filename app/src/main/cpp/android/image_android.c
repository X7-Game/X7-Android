// SPDX-License-Identifier: GPL-3.0-or-later
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <android/bitmap.h>
#include "image_android.h"
#include "jnu.h"

#define LABEL_MAX 192

static uint16_t pack(int r, int g, int b)
{
	if (r < 0) r = 0; if (r > 255) r = 255;
	if (g < 0) g = 0; if (g > 255) g = 255;
	if (b < 0) b = 0; if (b > 255) b = 255;
	return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

int image_android_label(const char *file, float aspect, uint16_t bg,
			int front_wrap, uint16_t **px, int *w, int *h)
{
	JNIEnv *e = jnu_env();
	jclass bc = NULL, bfc = NULL;
	jmethodID decode = NULL, recycle = NULL;
	jobject opts = NULL, bmp = NULL;
	AndroidBitmapInfo info;
	void *bits = NULL;
	int sw, sh, cw, ch, dw, dh, left, top, fit = 0;
	uint16_t *out = NULL;
	*px = NULL;
	if (!e) return -1;
	if (jnu_frame(e, 24)) return -1;
	bc = jnu_class(e, "android/graphics/Bitmap");
	bfc = jnu_class(e, "android/graphics/BitmapFactory");
	decode = jnu_smethod(e, bfc, "decodeFile",
			     "(Ljava/lang/String;Landroid/graphics/BitmapFactory$Options;)Landroid/graphics/Bitmap;");
	if (!bc || !bfc || !decode) goto done;
	{
		jclass oc = jnu_class(e, "android/graphics/BitmapFactory$Options");
		jmethodID optctor = jnu_method(e, oc, "<init>", "()V");
		if (oc && optctor) {
			jfieldID f = (*e)->GetFieldID(e, oc, "inPreferredConfig", "Landroid/graphics/Bitmap$Config;");
			jclass cc = jnu_class(e, "android/graphics/Bitmap$Config");
			jfieldID cf = cc ? (*e)->GetStaticFieldID(e, cc, "ARGB_8888", "Landroid/graphics/Bitmap$Config;") : NULL;
			jobject cfg = cf ? (*e)->GetStaticObjectField(e, cc, cf) : NULL;
			opts = (*e)->NewObject(e, oc, optctor);
			if (f && cfg && opts) {
				(*e)->SetObjectField(e, opts, f, cfg);
				jnu_fail(e, "bitmap config");
			}
		}
	}
	{
		jstring s = jnu_str(e, file);
		if (s) { bmp = (*e)->CallStaticObjectMethod(e, bfc, decode, s, opts); jnu_fail(e, "decodeFile"); }
	}
	if (!bmp || AndroidBitmap_getInfo(e, bmp, &info) != 0 ||
	    (info.format != ANDROID_BITMAP_FORMAT_RGBA_8888 &&
	     info.format != ANDROID_BITMAP_FORMAT_RGB_565) ||
	    info.width <= 0 || info.height <= 0 || info.width > 8192 || info.height > 8192)
		goto done;
	sw = (int)info.width; sh = (int)info.height;
	left = top = 0; cw = sw; ch = sh;
	/* A full wrap: keep the front (the right-hand part, 135 x 190). */
	if (front_wrap && (long long)sw * 5 >= (long long)sh * 6) {
		int fw = sh * 135 / 190;
		if (fw < 1) fw = 1;
		if (fw > sw) fw = sw;
		left = sw - fw; cw = fw;
	}
	if (aspect > 0) {
		double cur = (double)cw / (double)ch;
		if (cur > aspect) {
			int nw = (int)((double)ch * aspect + 0.5);
			if (nw < 1) nw = 1;
			left += (cw - nw) / 2; cw = nw;
		} else if (cur < aspect) {
			int nh = (int)((double)cw / aspect + 0.5);
			if (nh < 1) nh = 1;
			top += (ch - nh) / 2; ch = nh;
		}
		/* output shape follows the cropped area, at most LABEL_MAX */
		if (cw >= ch) { dw = LABEL_MAX; dh = (int)((double)LABEL_MAX * ch / cw + 0.5); }
		else { dh = LABEL_MAX; dw = (int)((double)LABEL_MAX * cw / ch + 0.5); }
	} else {
		fit = 1;
		if (cw >= ch) { dw = LABEL_MAX; dh = (int)((long long)ch * LABEL_MAX / cw + 0.5); }
		else { dh = LABEL_MAX; dw = (int)((long long)cw * LABEL_MAX / ch + 0.5); }
	}
	if (dw < 1) dw = 1; if (dh < 1) dh = 1;
	if (dw > LABEL_MAX) dw = LABEL_MAX; if (dh > LABEL_MAX) dh = LABEL_MAX;
	if (AndroidBitmap_lockPixels(e, bmp, &bits) != 0) goto done;
	out = malloc((size_t)dw * dh * 2);
	if (!out) goto done;
	{
		int br = ((bg >> 11) & 31) * 255 / 31;
		int bgc = ((bg >> 5) & 63) * 255 / 63;
		int bb = (bg & 31) * 255 / 31;
		int rgba = info.format == ANDROID_BITMAP_FORMAT_RGBA_8888;
		size_t stride = info.stride;
		for (int y = 0; y < dh; y++) {
			int sy0, sy1;
			if (fit) sy0 = (int)((long long)y * sh / dh);
			else sy0 = top + (int)((long long)y * ch / dh);
			sy1 = fit ? (int)((long long)(y + 1) * sh / dh)
				  : top + (int)((long long)(y + 1) * ch / dh);
			if (sy1 <= sy0) sy1 = sy0 + 1;
			if (sy1 > sh) sy1 = sh;
			for (int x = 0; x < dw; x++) {
				int sx0, sx1;
				long long sr = 0, sg = 0, sb = 0, sa = 0, count = 0;
				if (fit) sx0 = (int)((long long)x * sw / dw);
				else sx0 = left + (int)((long long)x * cw / dw);
				sx1 = fit ? (int)((long long)(x + 1) * sw / dw)
					  : left + (int)((long long)(x + 1) * cw / dw);
				if (sx1 <= sx0) sx1 = sx0 + 1;
				if (sx1 > sw) sx1 = sw;
				for (int yy = sy0; yy < sy1; yy++) {
					const unsigned char *row = (const unsigned char *)bits + (size_t)yy * stride;
					for (int xx = sx0; xx < sx1; xx++) {
						int r, g, b, a;
						if (rgba) {
							const unsigned char *p = row + (size_t)xx * 4;
							/* android/bitmap.h: RGBA_8888 is R,G,B,A bytes,
							 * premultiplied by alpha */
							r = p[0]; g = p[1]; b = p[2]; a = p[3];
						} else {
							uint16_t c = ((const uint16_t *)row)[xx];
							r = ((c >> 11) & 31) * 255 / 31;
							g = ((c >> 5) & 63) * 255 / 63;
							b = (c & 31) * 255 / 31;
							a = 255;
						}
						/* composite over the background colour */
						if (a < 255) {
							int na = 255 - a;
							r = (r * 255 + (br * na + 127)) / 255;
							g = (g * 255 + (bgc * na + 127)) / 255;
							b = (b * 255 + (bb * na + 127)) / 255;
							if (r > 255) r = 255;
							if (g > 255) g = 255;
							if (b > 255) b = 255;
						}
						sr += r; sg += g; sb += b; sa += a; count++;
					}
				}
				if (count && sa) {
					out[(size_t)y * dw + x] = pack((int)(sr / count), (int)(sg / count), (int)(sb / count));
				} else out[(size_t)y * dw + x] = bg;
			}
		}
	}
	*w = dw; *h = dh; *px = out; out = NULL;
done:
	if (bits) AndroidBitmap_unlockPixels(e, bmp);
	if (bc) {
		recycle = jnu_method(e, bc, "recycle", "()V");
		if (bmp && recycle) (*e)->CallVoidMethod(e, bmp, recycle);
	}
	free(out);
	jnu_fail(e, "image label");
	jnu_unframe(e);
	return *px ? 0 : -1;
}

static jfieldID opt_field(JNIEnv *e, jclass c, const char *name, const char *sig)
{
	jfieldID f = (*e)->GetFieldID(e, c, name, sig);

	return jnu_fail(e, name) ? NULL : f;
}

int image_android_rgba(const char *file, uint8_t **rgba, int *w, int *h)
{
	JNIEnv *e = jnu_env();
	jclass bc, bfc, oc, cc;
	jmethodID decode, ctor, recycle;
	jfieldID bounds, sample, premul, pref, outw, outh, argb;
	jobject opts, cfg, bmp = NULL;
	jstring s;
	AndroidBitmapInfo info;
	void *bits = NULL;
	uint8_t *out;
	long big;
	int sw, sh, n = 1;

	*rgba = NULL;
	if (!e || jnu_frame(e, 24)) return -1;
	bc = jnu_class(e, "android/graphics/Bitmap");
	bfc = jnu_class(e, "android/graphics/BitmapFactory");
	oc = jnu_class(e, "android/graphics/BitmapFactory$Options");
	cc = jnu_class(e, "android/graphics/Bitmap$Config");
	if (!bc || !bfc || !oc || !cc) goto done;
	decode = jnu_smethod(e, bfc, "decodeFile",
			     "(Ljava/lang/String;Landroid/graphics/BitmapFactory$Options;)Landroid/graphics/Bitmap;");
	ctor = jnu_method(e, oc, "<init>", "()V");
	recycle = jnu_method(e, bc, "recycle", "()V");
	bounds = opt_field(e, oc, "inJustDecodeBounds", "Z");
	sample = opt_field(e, oc, "inSampleSize", "I");
	premul = opt_field(e, oc, "inPremultiplied", "Z");
	pref = opt_field(e, oc, "inPreferredConfig", "Landroid/graphics/Bitmap$Config;");
	outw = opt_field(e, oc, "outWidth", "I");
	outh = opt_field(e, oc, "outHeight", "I");
	argb = (*e)->GetStaticFieldID(e, cc, "ARGB_8888", "Landroid/graphics/Bitmap$Config;");
	if (jnu_fail(e, "ARGB_8888")) argb = NULL;
	if (!decode || !ctor || !recycle || !bounds || !sample || !premul ||
	    !pref || !outw || !outh || !argb)
		goto done;
	cfg = (*e)->GetStaticObjectField(e, cc, argb);
	opts = (*e)->NewObject(e, oc, ctor);
	s = jnu_str(e, file);
	if (jnu_fail(e, "decode options") || !cfg || !opts || !s) goto done;
	/* the size first: what is huge is sampled down as it is decoded */
	(*e)->SetBooleanField(e, opts, bounds, JNI_TRUE);
	(*e)->CallStaticObjectMethod(e, bfc, decode, s, opts);
	if (jnu_fail(e, "decodeFile bounds")) goto done;
	sw = (*e)->GetIntField(e, opts, outw);
	sh = (*e)->GetIntField(e, opts, outh);
	if (sw <= 0 || sh <= 0 || sw > 32768 || sh > 32768) goto done;
	big = sw > sh ? sw : sh;
	while ((big + n - 1) / n > IMAGE_RGBA_MAX) n *= 2;
	(*e)->SetBooleanField(e, opts, bounds, JNI_FALSE);
	(*e)->SetIntField(e, opts, sample, n);
	(*e)->SetBooleanField(e, opts, premul, JNI_FALSE);
	(*e)->SetObjectField(e, opts, pref, cfg);
	bmp = (*e)->CallStaticObjectMethod(e, bfc, decode, s, opts);
	if (jnu_fail(e, "decodeFile")) bmp = NULL;
	if (!bmp || AndroidBitmap_getInfo(e, bmp, &info) != 0 ||
	    (info.format != ANDROID_BITMAP_FORMAT_RGBA_8888 &&
	     info.format != ANDROID_BITMAP_FORMAT_RGB_565) ||
	    info.width <= 0 || info.height <= 0 ||
	    info.width > IMAGE_RGBA_MAX || info.height > IMAGE_RGBA_MAX)
		goto done;
	if (AndroidBitmap_lockPixels(e, bmp, &bits) != 0) {
		bits = NULL;
		goto done;
	}
	out = malloc((size_t)info.width * info.height * 4);
	if (!out) goto done;
	for (int y = 0; y < (int)info.height; y++) {
		const unsigned char *row = (const unsigned char *)bits + (size_t)y * info.stride;
		uint8_t *p = out + (size_t)y * info.width * 4;

		if (info.format == ANDROID_BITMAP_FORMAT_RGBA_8888) {
			memcpy(p, row, (size_t)info.width * 4);
			continue;
		}
		for (int x = 0; x < (int)info.width; x++, p += 4) {
			uint16_t c = ((const uint16_t *)row)[x];

			p[0] = (uint8_t)(((c >> 11) & 31) * 255 / 31);
			p[1] = (uint8_t)(((c >> 5) & 63) * 255 / 63);
			p[2] = (uint8_t)((c & 31) * 255 / 31);
			p[3] = 255;
		}
	}
	*w = (int)info.width;
	*h = (int)info.height;
	*rgba = out;
done:
	if (bits) AndroidBitmap_unlockPixels(e, bmp);
	if (bmp) (*e)->CallVoidMethod(e, bmp, recycle);
	jnu_fail(e, "image decode");
	jnu_unframe(e);
	return *rgba ? 0 : -1;
}
