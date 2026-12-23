// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * x7files - the File Manager, a program of its own on the console
 * (x7files.c). X7 Android runs it inside the frontend (launch.c run_app()).
 */
#ifndef X7_X7FILES_H
#define X7_X7FILES_H

/* until the user leaves it: 1 when it changed something on a storage, 0 when
 * it did not, -1 when it could not start */
int x7files_run(void);

#endif
