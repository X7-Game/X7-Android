// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * test_safe - see test_safe.h. The linker's --wrap (CMakeLists.txt) sends
 * the library's own calls of fopen(), open(), unlink(), rename() ... here;
 * a call that would change a file on the shared storage (/storage/...,
 * /sdcard, /mnt, /data/media: the games, saves, pictures ...) is logged and
 * refused (errno EACCES), anything else (the app's own files and cache,
 * /proc, /sys, /dev) goes on to the real call. Reads are never refused.
 * The app's own folder on the storage (Android/data/<its package>) is its
 * own.
 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "test_safe.h"

extern FILE *__real_fopen(const char *path, const char *mode);
extern FILE *__real_freopen(const char *path, const char *mode, FILE *f);
extern int __real_open(const char *path, int flags, ...);
extern int __real_openat(int dfd, const char *path, int flags, ...);
extern int __real_creat(const char *path, mode_t mode);
extern int __real_unlink(const char *path);
extern int __real_unlinkat(int dfd, const char *path, int flags);
extern int __real_rmdir(const char *path);
extern int __real_rename(const char *from, const char *to);
extern int __real_renameat(int ofd, const char *from, int nfd, const char *to);
extern int __real_remove(const char *path);
extern int __real_mkdir(const char *path, mode_t mode);
extern int __real_mkdirat(int dfd, const char *path, mode_t mode);
extern int __real_truncate(const char *path, off_t len);
extern int __real_symlink(const char *target, const char *linkpath);
extern int __real_link(const char *from, const char *to);

/* the shared storage: where the owner's files are */
static int shared(const char *p)
{
	if (strncmp(p, "/storage/", 9) && strncmp(p, "/sdcard", 7) &&
	    strncmp(p, "/mnt/", 5) && strncmp(p, "/data/media", 11) &&
	    strncmp(p, "/storage", 8))
		return 0;
	/* the test build's own folder there (no ".." to climb out of it) */
	if ((strstr(p, "/Android/data/io.github.x7game.asan") ||
	     strstr(p, "/Android/media/io.github.x7game.asan")) &&
	    !strstr(p, ".."))
		return 0;
	return 1;
}

/* is the path (relative to the directory fd, when it is not absolute) on
 * the shared storage? */
static int protect(int dfd, const char *p)
{
	char dir[PATH_MAX], full[PATH_MAX * 2];
	char fdp[64];
	ssize_t n;

	if (!p)
		return 0;
	if (p[0] == '/')
		return shared(p);
	if (dfd == AT_FDCWD || dfd < 0)
		return 0;
	snprintf(fdp, sizeof(fdp), "/proc/self/fd/%d", dfd);
	n = readlink(fdp, dir, sizeof(dir) - 1);
	if (n <= 0)
		return 0;
	dir[n] = 0;
	snprintf(full, sizeof(full), "%s/%s", dir, p);
	return shared(full);
}

#define REFUSE(what, p) do { \
		plat_log("test-safe: skipped %s %s", what, (p) ? (p) : "(null)"); \
		errno = EACCES; \
	} while (0)

static int write_mode(const char *m)
{
	return m && (strchr(m, 'w') || strchr(m, 'a') || strchr(m, '+'));
}

static int write_flags(int fl)
{
	return fl & (O_WRONLY | O_RDWR | O_CREAT | O_TRUNC | O_APPEND);
}

FILE *__wrap_fopen(const char *path, const char *mode)
{
	if (write_mode(mode) && protect(AT_FDCWD, path)) {
		REFUSE("fopen(write)", path);
		return NULL;
	}
	return __real_fopen(path, mode);
}

FILE *__wrap_freopen(const char *path, const char *mode, FILE *f)
{
	if (path && write_mode(mode) && protect(AT_FDCWD, path)) {
		REFUSE("freopen(write)", path);
		return NULL;
	}
	return __real_freopen(path, mode, f);
}

int __wrap_open(const char *path, int flags, ...)
{
	mode_t mode = 0;

	if (flags & (O_CREAT | O_TMPFILE)) {
		va_list ap;

		va_start(ap, flags);
		mode = (mode_t)va_arg(ap, int);
		va_end(ap);
	}
	if (write_flags(flags) && protect(AT_FDCWD, path)) {
		REFUSE("open(write)", path);
		return -1;
	}
	return __real_open(path, flags, mode);
}

int __wrap_openat(int dfd, const char *path, int flags, ...)
{
	mode_t mode = 0;

	if (flags & (O_CREAT | O_TMPFILE)) {
		va_list ap;

		va_start(ap, flags);
		mode = (mode_t)va_arg(ap, int);
		va_end(ap);
	}
	if (write_flags(flags) && protect(dfd, path)) {
		REFUSE("openat(write)", path);
		return -1;
	}
	return __real_openat(dfd, path, flags, mode);
}

int __wrap_creat(const char *path, mode_t mode)
{
	if (protect(AT_FDCWD, path)) {
		REFUSE("creat", path);
		return -1;
	}
	return __real_creat(path, mode);
}

int __wrap_unlink(const char *path)
{
	if (protect(AT_FDCWD, path)) {
		REFUSE("unlink", path);
		return -1;
	}
	return __real_unlink(path);
}

int __wrap_unlinkat(int dfd, const char *path, int flags)
{
	if (protect(dfd, path)) {
		REFUSE("unlinkat", path);
		return -1;
	}
	return __real_unlinkat(dfd, path, flags);
}

int __wrap_rmdir(const char *path)
{
	if (protect(AT_FDCWD, path)) {
		REFUSE("rmdir", path);
		return -1;
	}
	return __real_rmdir(path);
}

int __wrap_rename(const char *from, const char *to)
{
	if (protect(AT_FDCWD, from) || protect(AT_FDCWD, to)) {
		REFUSE("rename", from);
		return -1;
	}
	return __real_rename(from, to);
}

int __wrap_renameat(int ofd, const char *from, int nfd, const char *to)
{
	if (protect(ofd, from) || protect(nfd, to)) {
		REFUSE("renameat", from);
		return -1;
	}
	return __real_renameat(ofd, from, nfd, to);
}

int __wrap_remove(const char *path)
{
	if (protect(AT_FDCWD, path)) {
		REFUSE("remove", path);
		return -1;
	}
	return __real_remove(path);
}

int __wrap_mkdir(const char *path, mode_t mode)
{
	if (protect(AT_FDCWD, path)) {
		REFUSE("mkdir", path);
		return -1;
	}
	return __real_mkdir(path, mode);
}

int __wrap_mkdirat(int dfd, const char *path, mode_t mode)
{
	if (protect(dfd, path)) {
		REFUSE("mkdirat", path);
		return -1;
	}
	return __real_mkdirat(dfd, path, mode);
}

int __wrap_truncate(const char *path, off_t len)
{
	if (protect(AT_FDCWD, path)) {
		REFUSE("truncate", path);
		return -1;
	}
	return __real_truncate(path, len);
}

int __wrap_symlink(const char *target, const char *linkpath)
{
	if (protect(AT_FDCWD, linkpath)) {
		REFUSE("symlink", linkpath);
		return -1;
	}
	return __real_symlink(target, linkpath);
}

int __wrap_link(const char *from, const char *to)
{
	if (protect(AT_FDCWD, to)) {
		REFUSE("link", to);
		return -1;
	}
	return __real_link(from, to);
}
