// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * setup - the permissions screen of X7 Android, see setup.c.
 *
 * Two ways up:
 *  - the gate the frontend shows before X7 Game is used: on the first start
 *    and whenever a required permission is missing (setup_gate(), called
 *    from main.c);
 *  - the page Settings > System > Permissions opens (pd_setup, pushed with
 *    nav_push() from syspage.c).
 *
 * Both draw the same list of permissions in the frontend's list look
 * (wlist.c): each row says what the permission is for and whether it is
 * granted, and A (or a tap) opens the Android settings page that grants it.
 */
#ifndef X7_SETUP_H
#define X7_SETUP_H

#ifdef X7_ANDROID

#include "nav.h"

/* the storage permission (All files access, or the storage permission
 * before Android 11): the one X7 Game needs before it can be used */
int  setup_required_ok(void);
/* the gate is due: the first start (the flag in /boot/x7game is not
 * there), or a required permission is missing */
int  setup_needed(void);
/* the gate: draws itself and takes every button until Continue (once the
 * required permission is granted), writing the flag; without the boot
 * lock before it, main.c calls it from load_games() (or boot_lock_done()) */
void setup_gate(void);

/* Settings > System > Permissions */
extern const struct page_def pd_setup;

#endif
#endif
