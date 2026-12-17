// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * words_android - the console's wording, said the Android way. The
 * frontend's English speaks of the console's own things: X7DATA (its data
 * partition), "the card", "this console", a PC to fix the card on. On
 * Android the games are on a storage the owner chose (Settings > System >
 * Games storage), the handheld is an Android device and X7 Game an app.
 *
 * i18n.c asks here first (words_android()): a sentence of the table is
 * shown as its Android wording; the translations follow it once the .tsv
 * files have the new sentence (until then a language shows its translation
 * of the console's sentence: the right language over the exact words).
 * One table instead of the same #ifdef in thirty places; the sentences
 * are matched whole, as T() is.
 */
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#include "words_android.h"

struct word {
	const char *key;	/* the console's sentence, exactly */
	const char *one;	/* Android's (the singular of a plural) */
	const char *many;	/* a plural's other form, or NULL */
};

static struct word words[] = {
	{ "X7DATA used", "Storage used", NULL },
	{ "X7DATA free", "Storage free", NULL },
	{ "X7DATA total", "Storage total", NULL },
	{ "X7DATA (SD card)", "your games' storage", NULL },
	{ "Still no games on the card", "Still no games on the storage",
	  NULL },
	{ "X7DATA is read-only: games will not save. Check the card on a PC.",
	  "The storage is read-only: games will not save.", NULL },
	{ "X7DATA is almost full: games may not save.",
	  "The storage is almost full: games may not save.", NULL },
	{ "Not a port for this console", "Not a port for Android", NULL },
	{ "Copy these files into %s on the card:",
	  "Copy these files into %s on the storage:", NULL },
	{ "A game is already running (started from the USB shell?)",
	  "A game is already running", NULL },
	{ "The folder \"%s\" and everything in it are removed from X7DATA.",
	  "The folder \"%s\" and everything in it are removed from the "
	  "storage.", NULL },
	{ "Only its game file, its CD tracks and its picture are removed from "
	  "X7DATA; the folder and its other games stay.",
	  "Only its game file, its CD tracks and its picture are removed from "
	  "the storage; the folder and its other games stay.", NULL },
	{ "The game file and its picture are removed from X7DATA.",
	  "The game file and its picture are removed from the storage.",
	  NULL },
	{ "Delete the security files in X7GAME/x7game on a PC.",
	  "Clear X7 Game's storage in Android's settings (Apps > X7 Game) to "
	  "remove them.", NULL },
	{ "This puts these back to what they were when the console was new:",
	  "This puts these back to what they were when X7 Game was "
	  "installed:", NULL },
	{ "Could not save the name: the card refused the write.",
	  "Could not save the name: the storage refused the write.", NULL },
	{ "Not on the card", "Not on the storage", NULL },
	{ "Child mode hides it. Nothing is deleted from the card.",
	  "Child mode hides it. Nothing is deleted from the storage.", NULL },
	{ "Child mode is turned off too, and the console no longer locks at "
	  "start-up.",
	  "Child mode is turned off too, and X7 Game no longer locks at "
	  "start-up.", NULL },
	{ "Silent while the console's volume is 0",
	  "Silent while the media volume is 0", NULL },
	{ "No button pressed: the console switches off soon.",
	  "No button pressed: the screen turns off soon.", NULL },
	{ "POWER puts it to sleep; hold POWER to switch off",
	  "POWER turns the screen off; hold POWER for Android's power menu",
	  NULL },
	{ "Full control of the console", "Full control of the handheld",
	  NULL },
	{ "%s wants full control of this console.",
	  "%s wants full control of this handheld.", NULL },
	{ "The rest of the card", "The rest of the storage", NULL },
	{ "\"%s\": the game's own file, its CD tracks and its picture are "
	  "removed from X7DATA. The rest of its folder, with its other games "
	  "and their pictures, stays. Its saves and save states stay, and so "
	  "do child mode's.",
	  "\"%s\": the game's own file, its CD tracks and its picture are "
	  "removed from the storage. The rest of its folder, with its other "
	  "games and their pictures, stays. Its saves and save states stay, "
	  "and so do child mode's.", NULL },
	{ "\"%s\": the game's folder, with all its discs and files, and its "
	  "picture are removed from X7DATA. Its saves and save states stay, "
	  "and so do child mode's.",
	  "\"%s\": the game's folder, with all its discs and files, and its "
	  "picture are removed from the storage. Its saves and save states "
	  "stay, and so do child mode's.", NULL },
	{ "\"%s\": the game file and its picture are removed from X7DATA. Its "
	  "saves and save states stay, and so do child mode's.",
	  "\"%s\": the game file and its picture are removed from the "
	  "storage. Its saves and save states stay, and so do child mode's.",
	  NULL },
	{ "Every file in X7DATA/saves-child goes: %d file, %s (child mode's "
	  "saves, save states and screenshots). The folder stays; the folders "
	  "in it go once empty. Saves made outside child mode stay. This "
	  "cannot be undone.",
	  "Every file in saves-child goes: %d file, %s (child mode's saves, "
	  "save states and screenshots). The folder stays; the folders in it "
	  "go once empty. Saves made outside child mode stay. This cannot be "
	  "undone.",
	  "Every file in saves-child goes: %d files, %s (child mode's saves, "
	  "save states and screenshots). The folder stays; the folders in it "
	  "go once empty. Saves made outside child mode stay. This cannot be "
	  "undone." },
	{ "\"%s\": the game's own file, its CD tracks and its picture are "
	  "removed from X7DATA, with %d save file or save state (%s). The rest "
	  "of its folder, with its other games, stays. Child mode's saves "
	  "stay. This cannot be undone.",
	  "\"%s\": the game's own file, its CD tracks and its picture are "
	  "removed from the storage, with %d save file or save state (%s). The "
	  "rest of its folder, with its other games, stays. Child mode's saves "
	  "stay. This cannot be undone.",
	  "\"%s\": the game's own file, its CD tracks and its picture are "
	  "removed from the storage, with %d save files or save states (%s). "
	  "The rest of its folder, with its other games, stays. Child mode's "
	  "saves stay. This cannot be undone." },
	{ "\"%s\": the game's folder with all its discs, its picture and %d "
	  "save file or save state (%s) are removed from X7DATA. Child mode's "
	  "saves stay. This cannot be undone.",
	  "\"%s\": the game's folder with all its discs, its picture and %d "
	  "save file or save state (%s) are removed from the storage. Child "
	  "mode's saves stay. This cannot be undone.",
	  "\"%s\": the game's folder with all its discs, its picture and %d "
	  "save files or save states (%s) are removed from the storage. Child "
	  "mode's saves stay. This cannot be undone." },
	{ "\"%s\": the game file, its picture and %d save file or save state "
	  "(%s) are removed from X7DATA. Child mode's saves stay. This cannot "
	  "be undone.",
	  "\"%s\": the game file, its picture and %d save file or save state "
	  "(%s) are removed from the storage. Child mode's saves stay. This "
	  "cannot be undone.",
	  "\"%s\": the game file, its picture and %d save files or save states "
	  "(%s) are removed from the storage. Child mode's saves stay. This "
	  "cannot be undone." },
	{ "%s \xC2\xB7 %d%% of the card", "%s \xC2\xB7 %d%% of the storage",
	  NULL },
	{ "Checking the card... %d%%", "Checking the storage... %d%%", NULL },
	{ "Checking the card...", "Checking the storage...", NULL },
	{ "The card could not be read.", "The storage could not be read.",
	  NULL },
	{ "No games on the card", "No games on the storage", NULL },
	{ "No saves on the card", "No saves on the storage", NULL },
	{ "No child mode saves on the card",
	  "No child mode saves on the storage", NULL },
	{ "No music on the card", "No music on the storage", NULL },
	{ "No videos on the card", "No videos on the storage", NULL },
	{ "No photos or screenshots on the card",
	  "No photos or screenshots on the storage", NULL },
	{ "No books on the card", "No books on the storage", NULL },
	{ "No other files on the card", "No other files on the storage",
	  NULL },
	{ "BIOS files are the start-up programs of the consoles themselves. "
	  "Some emulators need them to run games of those systems, so removing "
	  "them can stop those games from starting. They are in X7DATA/bios.",
	  "BIOS files are the start-up programs of the consoles themselves. "
	  "Some emulators need them to run games of those systems, so removing "
	  "them can stop those games from starting. They are in the bios "
	  "folder.", NULL },
	{ "X7 Game's own files: the settings, the emulators' configurations, "
	  "logs and caches in X7DATA/system, and the space the card's file "
	  "system keeps for itself. To free space here, use Clear the cache in "
	  "the Storage page's options (X).",
	  "X7 Game's own files: the settings, logs and caches in X7Game/system, "
	  "and the space the storage's file system keeps for itself. To free "
	  "space here, use Clear the cache in the Storage page's options (X).",
	  NULL },
	{ "This game is no longer on the card",
	  "This game is no longer on the storage", NULL },
	{ "Not supported on this console", "Not supported on this device",
	  NULL },
	{ "Native port", "Android app", NULL },
};

#define NWORDS	((int)(sizeof(words) / sizeof(words[0])))

static int by_key(const void *a, const void *b)
{
	return strcmp(((const struct word *)a)->key,
		      ((const struct word *)b)->key);
}

static pthread_once_t words_once = PTHREAD_ONCE_INIT;

static void sort_words(void)
{
	/* the scraper and thumbnail threads ask for translated text too */
	qsort(words, NWORDS, sizeof(words[0]), by_key);
}

const char *words_android(const char *key, int plural, long n)
{
	int lo = 0, hi = NWORDS - 1;

	if (!key)
		return NULL;
	pthread_once(&words_once, sort_words);
	while (lo <= hi) {
		int mid = (lo + hi) / 2, c = strcmp(key, words[mid].key);

		if (!c) {
			if (plural && words[mid].many && n != 1)
				return words[mid].many;
			return words[mid].one;
		}
		if (c < 0)
			hi = mid - 1;
		else
			lo = mid + 1;
	}
	return NULL;
}
