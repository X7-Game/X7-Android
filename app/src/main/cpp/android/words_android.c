// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * words_android - the console's wording, said the Android way. The
 * frontend's English speaks of the console's own things: X7DATA (its data
 * partition), "the card", "this console", a PC to fix the card on. On
 * Android the games are on a storage the owner chose (Settings > System >
 * Games storage), the handheld is an Android device and X7 Game an app.
 *
 * i18n.c asks here first (words_android()): a sentence of the table is
 * shown as its Android wording. N_() marks that wording for
 * tools/i18n/extract.py: the .tsv files translate it (a language without it
 * shows its translation of the console's sentence: the right language over
 * the exact words). One table instead of the same #ifdef in thirty places; the sentences
 * are matched whole, as T() is.
 */
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#include "i18n.h"
#include "words_android.h"

struct word {
	const char *key;	/* the console's sentence, exactly */
	const char *one;	/* Android's (the singular of a plural) */
	const char *many;	/* a plural's other form, or NULL */
};

static struct word words[] = {
	{ "X7DATA used", N_("Storage used"), NULL },
	{ "X7DATA free", N_("Storage free"), NULL },
	{ "X7DATA total", N_("Storage total"), NULL },
	{ "X7DATA (SD card)", N_("your games' storage"), NULL },
	{ "Still no games on the card",
	  N_("Still no games on the storage"), NULL },
	{ "Copy each game into the folder for its system on the SD card.",
	  N_("Copy each game into the folder for its system on the storage."),
	  NULL },
	{ "No saved positions yet. Hold FN in a game to save one.",
	  N_("No saved positions yet."), NULL },
	{ "X7DATA is read-only: games will not save. Check the card on a PC.",
	  N_("The storage is read-only: games will not save."), NULL },
	{ "X7DATA is almost full: games may not save.",
	  N_("The storage is almost full: games may not save."), NULL },
	{ "Not a port for this console", N_("Not a port for Android"), NULL },
	{ "Copy these files into %s on the card:",
	  N_("Copy these files into %s on the storage:"), NULL },
	{ "A game is already running (started from the USB shell?)",
	  N_("A game is already running"), NULL },
	{ "The folder \"%s\" and everything in it are removed from X7DATA.",
	  N_("The folder \"%s\" and everything in it are removed from the "
	     "storage."),
	  NULL },
	{ "The game file and its picture are removed from X7DATA.",
	  N_("The game file and its picture are removed from the storage."),
	  NULL },
	{ "Delete the security files in X7GAME/x7game on a PC.",
	  N_("Clear X7 Game's storage in Android's settings (Apps > X7 Game) "
	     "to remove them."), NULL },
	{ "This puts these back to what they were when the console was new:",
	  N_("This puts these back to what they were when X7 Game was "
	     "installed:"), NULL },
	{ "Could not save the name: the card refused the write.",
	  N_("Could not save the name: the storage refused the write."),
	  NULL },
	{ "Not on the card", N_("Not on the storage"), NULL },
	{ "Child mode hides it. Nothing is deleted from the card.",
	  N_("Child mode hides it. Nothing is deleted from the storage."),
	  NULL },
	{ "Child mode is turned off too, and the console no longer locks at "
	  "start-up.",
	  N_("Child mode is turned off too, and X7 Game no longer locks at "
	     "start-up."),
	  NULL },
	{ "Silent while the console's volume is 0",
	  N_("Silent while the media volume is 0"), NULL },
	{ "No button pressed: the console switches off soon.",
	  N_("No button pressed: the screen turns off soon."), NULL },
	{ "POWER puts it to sleep; hold POWER to switch off",
	  N_("POWER turns the screen off; hold POWER for Android's power "
	     "menu"),
	  NULL },
	{ "Full control of the console",
	  N_("Full control of the handheld"), NULL },
	{ "%s wants full control of this console.",
	  N_("%s wants full control of this handheld."), NULL },
	{ "The rest of the card", N_("The rest of the storage"), NULL },
	{ "\"%s\": the game's folder, with all its discs and files, and its "
	  "picture are removed from X7DATA. Its saves and save states stay, "
	  "and so do child mode's.",
	  N_("\"%s\": the game's folder, with all its discs and files, and "
	     "its picture are removed from the storage. Its saves and save "
	     "states stay, and so do child mode's."), NULL },
	{ "\"%s\": the game file and its picture are removed from X7DATA. Its "
	  "saves and save states stay, and so do child mode's.",
	  N_("\"%s\": the game file and its picture are removed from the "
	     "storage. Its saves and save states stay, and so do child "
	     "mode's."),
	  NULL },
	{ "Every file in X7DATA/saves-child goes: %d file, %s (child mode's "
	  "saves, save states and screenshots). The folder stays; the folders "
	  "in it go once empty. Saves made outside child mode stay. This "
	  "cannot be undone.",
	  N_("Every file in saves-child goes: %d file, %s (child mode's "
	     "saves, save states and screenshots). The folder stays; the "
	     "folders in it go once empty. Saves made outside child mode "
	     "stay. This cannot be undone."),
	  "Every file in saves-child goes: %d files, %s (child mode's saves, "
	  "save states and screenshots). The folder stays; the folders in it "
	  "go once empty. Saves made outside child mode stay. This cannot be "
	  "undone." },
	{ "\"%s\": the game's folder with all its discs, its picture and %d "
	  "save file or save state (%s) are removed from X7DATA. Child mode's "
	  "saves stay. This cannot be undone.",
	  N_("\"%s\": the game's folder with all its discs, its picture and "
	     "%d save file or save state (%s) are removed from the storage. "
	     "Child mode's saves stay. This cannot be undone."),
	  "\"%s\": the game's folder with all its discs, its picture and %d "
	  "save files or save states (%s) are removed from the storage. Child "
	  "mode's saves stay. This cannot be undone." },
	{ "\"%s\": the game file, its picture and %d save file or save state "
	  "(%s) are removed from X7DATA. Child mode's saves stay. This cannot "
	  "be undone.",
	  N_("\"%s\": the game file, its picture and %d save file or save "
	     "state (%s) are removed from the storage. Child mode's saves "
	     "stay. This cannot be undone."),
	  "\"%s\": the game file, its picture and %d save files or save "
	  "states (%s) are removed from the storage. Child mode's saves stay. "
	  "This cannot be undone." },
	{ "%s · %d%% of the card", N_("%s · %d%% of the storage"), NULL },
	{ "Checking the card... %d%%",
	  N_("Checking the storage... %d%%"), NULL },
	{ "Checking the card...", N_("Checking the storage..."), NULL },
	{ "The card could not be read.",
	  N_("The storage could not be read."), NULL },
	{ "No games on the card", N_("No games on the storage"), NULL },
	{ "No saves on the card", N_("No saves on the storage"), NULL },
	{ "No child mode saves on the card",
	  N_("No child mode saves on the storage"), NULL },
	{ "No music on the card", N_("No music on the storage"), NULL },
	{ "No videos on the card", N_("No videos on the storage"), NULL },
	{ "No photos or screenshots on the card",
	  N_("No photos or screenshots on the storage"), NULL },
	{ "No books on the card", N_("No books on the storage"), NULL },
	{ "No other files on the card",
	  N_("No other files on the storage"), NULL },
	{ "BIOS files are the start-up programs of the consoles themselves. "
	  "Some emulators need them to run games of those systems, so "
	  "removing them can stop those games from starting. They are in "
	  "X7DATA/bios.",
	  N_("BIOS files are the start-up programs of the consoles "
	     "themselves. Some emulators need them to run games of those "
	     "systems, so removing them can stop those games from starting. "
	     "They are in the bios folder."), NULL },
	{ "X7 Game's own files: the settings, the emulators' configurations, "
	  "logs and caches in X7DATA/system, and the space the card's file "
	  "system keeps for itself. To free space here, use Clear the cache "
	  "in the Storage page's options (X).",
	  N_("X7 Game's own files: the settings, logs and caches in "
	     "X7Game/system, and the space the storage's file system keeps "
	     "for itself. To free space here, use Clear the cache in the "
	     "Storage page's options (X)."), NULL },
	{ "This game is no longer on the card",
	  N_("This game is no longer on the storage"), NULL },
	{ "Not supported on this console",
	  N_("Not supported on this device"), NULL },
	{ "Native port", N_("Android app"), NULL },
	{ "This is the console's live system, not stored files. It cannot be "
	  "changed, copied or measured here.",
	  N_("Android does not let this folder be changed, copied or "
	     "measured."), NULL },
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
