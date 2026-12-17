// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * test_safe - the asan test build (Gradle build type "asan", CMake
 * X7_TEST_SAFE): every destructive or outward action is a logged no-op, so
 * a monkey can press everything with the owner's real games on the card.
 * Only compiled in with X7_TEST_SAFE; the normal builds never see this.
 *
 * The header is force-included (-include) into every file of the library:
 * the log call the guards use ("test-safe: skipped ...", in logcat under
 * X7Game). test_safe.c is the net under the explicit guards: it refuses
 * every file-changing libc call on the shared storage.
 */
#ifndef X7_TEST_SAFE_H
#define X7_TEST_SAFE_H

#ifdef X7_TEST_SAFE
void plat_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
#define TS_SKIP(...)	plat_log("test-safe: skipped " __VA_ARGS__)
#endif

#endif
