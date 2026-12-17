// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef X7_WORDS_ANDROID_H
#define X7_WORDS_ANDROID_H
/* the Android wording of one of the console's sentences (words_android.c),
 * NULL when it has none; plural: the form for n of a plural sentence */
const char *words_android(const char *key, int plural, long n);
#endif
