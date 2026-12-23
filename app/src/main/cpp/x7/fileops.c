// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * fileops - the File Manager's file operations, see fileops.h.
 *
 * Every file and folder is reached through the descriptor of the folder
 * that holds it (openat(), fstatat(), unlinkat() ...), with
 * AT_SYMLINK_NOFOLLOW / O_NOFOLLOW, and what was opened is checked against
 * what was looked at (same device and inode): a name that turns into a
 * link between the look and the open is refused, never followed. No path
 * is ever built to be handed to the system: a name can be as long as
 * NAME_MAX and the tree as deep as DEPTH_MAX whatever PATH_MAX says. The
 * path kept in struct fo is only what the messages show.
 *
 * The code is single-threaded and keeps no state between calls.
 */
#define _GNU_SOURCE
#define _FILE_OFFSET_BITS 64
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/statfs.h>
#include <sys/statvfs.h>
#include <sys/sysmacros.h>
#include <unistd.h>
#ifdef X7_ANDROID
#include <pthread.h>
#include <stdatomic.h>
#endif

#include "fileops.h"

#define CHUNK		(256 * 1024)	/* one read and one write */
#define FSYNC_MIN	(1024 * 1024)	/* a file this big is fsync()ed, so a
					   full card says so here, not later */
#define DEPTH_MAX	128		/* folders inside folders */
#define UNIT		4096		/* what a file, folder or link counts in
					   the progress besides its bytes */

struct fo {
	const struct fo_hooks *h;
	struct fo_stats *st;
	unsigned long long total, done;	/* in bytes and UNITs */
	int stop;			/* the user (or a signal) said stop */
	int quiet;			/* counting ahead: no errors reported */
	int scan;			/* counting: the progress gets no
					   measure (done 0, total 0) */
	int depth;
	dev_t dev;			/* the file system the item is on: the
					   tree stays on it */
	/* the destination folder: a copy never enters it from inside the
	 * source */
	dev_t into_dev;
	ino_t into_ino;
	/* the folder being copied (kept open while it is, so its number
	 * stays its own on FAT and exFAT too): a merge never enters it */
	dev_t src_dev;
	ino_t src_ino;
	int durable;			/* a move: the source goes after, so
					   all of the copy is fsync()ed */
	char path[PATH_MAX];		/* the item and where in it we are, for
					   the messages */
	char *buf;			/* CHUNK bytes, for the copy */
	unsigned seq;			/* the temporary names */
	/* a move: the files and links that have a copy (item_key()), sorted
	 * once all of them have. only_took: the source goes now, and nothing
	 * of it but these */
	uint64_t *took;
	size_t ntook, ctook;
	int only_took;
};

/* a result that need not be looked at (the owner, the mode and the times
 * of a copy: FAT and exFAT keep none of them, and a copy that could not
 * set them is still a copy) */
static void ignore(int rc)
{
	(void)rc;
}

static void fo_init(struct fo *f, const struct fo_hooks *h,
		    struct fo_stats *st)
{
	memset(f, 0, sizeof(*f));
	f->h = h;
	f->st = st;
	memset(st, 0, sizeof(*st));
}

/* ----------------------------------------------------------- the path */

/* "/name" at the end of f->path (what does not fit is cut: the path is
 * only for the messages). Returns the length before, for path_pop(). */
static size_t path_push(struct fo *f, const char *name)
{
	size_t before = strlen(f->path), len = before;
	size_t room = sizeof(f->path) - 1 - len;

	if (len && room) {
		f->path[len++] = '/';
		room--;
	}
	if (strlen(name) < room)
		room = strlen(name);
	memcpy(f->path + len, name, room);
	f->path[len + room] = 0;
	return before;
}

static void path_pop(struct fo *f, size_t len)
{
	f->path[len] = 0;
}

/* ------------------------------------------------------------- hooks */

/* one step of the work: tells the user, and 1 when the user stopped it */
static int tick(struct fo *f)
{
	if (!f->stop && f->h && f->h->progress &&
	    f->h->progress(f->h->ctx, f->path, f->scan ? 0 : f->done,
			   f->scan ? 0 : f->total))
		f->stop = 1;
	return f->stop;
}

#ifdef X7_ANDROID
/* It can take many seconds on a slow card, and Android calls an app that
 * does not look after its window meanwhile "not responding": it is done on a
 * thread, and tick() looks. */
struct flush {
	int fd, err;
	atomic_int done;
};

static void *flush_run(void *arg)
{
	struct flush *w = arg;

	if (w->fd < 0)
		sync();
	else if (fsync(w->fd) && errno != EINVAL)
		w->err = errno;	/* (EINVAL: nothing to flush a folder with) */
	atomic_store(&w->done, 1);
	return NULL;
}

/* the file fd (-1: everything) on the card: 0, or an errno */
static int flush(struct fo *f, int fd)
{
	struct flush w = { .fd = fd };
	pthread_t t;
	int n = 0;

	if (pthread_create(&t, NULL, flush_run, &w)) {
		flush_run(&w);
		return w.err;
	}
	while (!atomic_load(&w.done)) {
		tick(f);
		usleep(n++ < 10 ? 1000 : 20000);
	}
	pthread_join(t, NULL);
	return w.err;
}
#else
/* the file fd (-1: everything) on the card: 0, or an errno */
static int flush(struct fo *f, int fd)
{
	(void)f;
	if (fd < 0) {
		sync();
		return 0;
	}
	return fsync(fd) ? errno : 0;
}
#endif

/* the item at f->path could not be done: the user decides to go on or not.
 * 1 when the operation is to stop. */
static int fail(struct fo *f, int err)
{
	if (f->quiet || f->stop)
		return f->stop;
	f->st->errors++;
	if (f->h && f->h->error &&
	    f->h->error(f->h->ctx, f->path, err) == FO_CANCEL)
		f->stop = 1;
	return f->stop;
}

/* the name at f->path is there: FO_REPLACE, FO_SKIP or FO_CANCEL */
static int ask_exists(struct fo *f, int is_dir)
{
	int r = FO_SKIP;

	if (f->h && f->h->exists)
		r = f->h->exists(f->h->ctx, f->path, is_dir);
	if (r == FO_CANCEL)
		f->stop = 1;
	else if (r != FO_REPLACE) {
		f->st->skipped++;
		r = FO_SKIP;
	}
	return r;
}

/* ---------------------------------------------------------- the place */

int fo_within(const char *root, const char *path, char *real, size_t n)
{
	char rr[PATH_MAX], pr[PATH_MAX];
	size_t rl;
	int in;

	if (real && n)
		real[0] = 0;
	if (!root || !path || !realpath(root, rr) || !realpath(path, pr))
		return -1;
	rl = strlen(rr);
	/* the root "/" holds everything; else the same path, or the root's
	 * path and a '/' (so "/share2" is not inside "/share") */
	in = rl == 1 || (!strncmp(pr, rr, rl) && (pr[rl] == 0 || pr[rl] == '/'));
	if (real && n) {
		if (strlen(pr) >= n)
			return -1;
		memcpy(real, pr, strlen(pr) + 1);
	}
	return in;
}

/* --------------------------------------------------------------- names */

int fo_name_ok(const char *name, int *why)
{
	size_t i, n = name ? strlen(name) : 0;
	int w = 0;

	if (!n || !strcmp(name, ".") || !strcmp(name, ".."))
		w = EINVAL;
	else if (n > NAME_MAX)
		w = ENAMETOOLONG;
	for (i = 0; !w && i < n; i++)
		if (name[i] == '/' || (unsigned char)name[i] < 0x20 ||
		    name[i] == 0x7f)
			w = EINVAL;
	if (why)
		*why = w;
	return !w;
}

/* an item that is there already may have any byte but '/' in its name;
 * this is only the check that it is one name of this folder */
static int item_ok(const char *name)
{
	return name && name[0] && !strchr(name, '/') && strcmp(name, ".") &&
	       strcmp(name, "..") && strlen(name) <= NAME_MAX;
}

/* ------------------------------------------------------------- helpers */

static int open_dir(const char *path)
{
	return open(path, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
}

/* ------------------------------------------------- what a folder is on */

static char mountinfo_path[PATH_MAX] = "/proc/self/mountinfo";

void fo_fs_mountinfo(const char *path)
{
	snprintf(mountinfo_path, sizeof(mountinfo_path), "%s",
		 path && path[0] ? path : "/proc/self/mountinfo");
}

/* file systems that are the running system, not stored files: a write
 * there acts on the kernel (a node of /dev, a switch of /sys, the USB
 * flag in /run), and a read of them is not a copy of anything. By the
 * name the mount table gives them. */
static const char *const live_fs[] = {	/* i18n: no */
	"proc", "sysfs", "devtmpfs", "devpts", "configfs", "debugfs", /* i18n: no */
	"tracefs", "securityfs", "cgroup", "cgroup2", "pstore", "bpf", /* i18n: no */
	"mqueue", "binfmt_misc", "fusectl", "efivarfs", "selinuxfs", "nsfs", /* i18n: no */
	"rpc_pipefs", NULL	/* i18n: no */
};

/* the same by the magic number statfs() gives them (when the mount table
 * cannot be read, or does not know the device). devtmpfs and tmpfs have
 * the same one: a tmpfs is told apart by its mount point, below. */
static int live_magic(long t)
{
	switch ((unsigned long)t & 0xffffffffUL) {
	case 0x9fa0UL:		/* proc */
	case 0x62656572UL:	/* sysfs */
	case 0x62656570UL:	/* configfs */
	case 0x64626720UL:	/* debugfs */
	case 0x74726163UL:	/* tracefs */
	case 0x73636673UL:	/* securityfs */
	case 0x27e0ebUL:	/* cgroup */
	case 0x63677270UL:	/* cgroup2 */
	case 0x1cd1UL:		/* devpts */
	case 0x6165676cUL:	/* pstore */
	case 0xcafe4a11UL:	/* bpf */
	case 0x19800202UL:	/* mqueue */
	case 0x42494e4dUL:	/* binfmt_misc */
	case 0xde5e81e4UL:	/* efivarfs */
	case 0xf97cff8cUL:	/* selinuxfs */
		return 1;
	}
	return 0;
}

/* "\040" and the like in a mount point of the table */
static void mi_unescape(char *s)
{
	char *o = s;

	while (*s) {
		if (s[0] == '\\' && s[1] >= '0' && s[1] <= '3' &&
		    s[2] >= '0' && s[2] <= '7' && s[3] >= '0' && s[3] <= '7') {
			*o++ = (char)(((s[1] - '0') << 6) | ((s[2] - '0') << 3) |
				      (s[3] - '0'));
			s += 4;
		} else {
			*o++ = *s++;
		}
	}
	*o = 0;
}

/* what one mount of the table is */
static int mount_kind(const char *mp, const char *fstype)
{
	int i;

	for (i = 0; live_fs[i]; i++)
		if (!strcmp(fstype, live_fs[i]))
			return FO_FS_SYSTEM;
	/* /run is a tmpfs of the running system (the USB flag, the pid
	 * files); any other tmpfs (/tmp, /dev/shm) is only a place to put
	 * files */
	if ((!strcmp(fstype, "tmpfs") || !strcmp(fstype, "ramfs")) &&
	    (!strcmp(mp, "/run") || !strncmp(mp, "/run/", 5)))
		return FO_FS_SYSTEM;
	/* the boot partition: the kernel and what starts it */
	if (!strcmp(mp, "/boot"))
		return FO_FS_BOOT;
	return FO_FS_NORMAL;
}

/* is opt one of the comma-separated options of a mount table's field? */
static int opt_has(const char *opts, const char *opt)
{
	size_t n = strlen(opt);
	const char *p = opts;

	while (p && *p) {
		const char *e = strchr(p, ',');
		size_t l;

		if (!e)
			e = p + strlen(p);
		l = (size_t)(e - p);
		if (l == n && !strncmp(p, opt, n))
			return 1;
		p = *e ? e + 1 : NULL;
	}
	return 0;
}

/* the file system of the open descriptor by its magic number, told only
 * when the mount table cannot say (unreadable, or the device is not in
 * it). The fallback, never the first answer. */
static int magic_kind_fd(int fd)
{
	struct statfs sf;

	if (fstatfs(fd, &sf))
		return FO_FS_SYSTEM;
	if (live_magic((long)sf.f_type))
		return FO_FS_SYSTEM;
	if ((unsigned long)sf.f_type == 0x01021994UL ||
	    (unsigned long)sf.f_type == 0x858458f6UL)
		return FO_FS_SYSTEM;	/* a tmpfs the table does not know: the
					   running system's /run (fail closed) */
	return FO_FS_NORMAL;
}

/* The fallback when the mount table cannot say (unreadable, or the device
 * is not in it): the magic number for the kind, and fstatvfs()'s read-only
 * flag OR-ed into *ro. Only these fallback returns ask fstatvfs: the
 * mountinfo path stays statfs/statvfs-free. */
static int magic_kind_ro(int fd, int *ro)
{
	struct statvfs vfs;
	int k = magic_kind_fd(fd);

	if (ro && fstatvfs(fd, &vfs) == 0 && (vfs.f_flag & ST_RDONLY))
		*ro = 1;
	return k;
}

/* how many times the mount table has been read (the tests count them) */
static int mount_scans;

int fo_mount_scans(void)
{
	return mount_scans;
}

/* The file system of the open descriptor (a folder, or O_PATH of one) and,
 * when ro is not NULL, whether it is mounted read-only. The device, its
 * file system type and the read-only flags come from the kernel's mount
 * table: the mount's own ro option and the superblock's (the options after
 * " - ": errors=remount-ro puts ro there while the mount's field stays
 * rw). Never from the name the caller used for it. When the table is
 * unreadable, or does not know the device, the magic number gives the kind
 * and fstatvfs()'s ST_RDONLY ORs the read-only flag. Fails closed on the
 * kind; read-only that cannot be told counts as writable (the write then
 * says what is wrong). */
static int kind_ro_fd(int fd, int *ro)
{
	struct stat sb;
	unsigned maj, min, want_maj, want_min;
	int kind = FO_FS_NORMAL, seen = 0;
	int best = FO_FS_NORMAL, best_len = -1, best_ro = 0, any_ro = 0;
	char *line = NULL;
	char here[PATH_MAX], self[48];
	ssize_t hn;
	size_t cap = 0;
	FILE *fp;

	if (ro)
		*ro = 0;
	if (fstat(fd, &sb))
		return FO_FS_SYSTEM;
	want_maj = major(sb.st_dev);
	want_min = minor(sb.st_dev);
	/* where the kernel says the descriptor is: one device can be
	 * mounted in two places (/dev/shm and /run/shm), and the mount the
	 * folder was reached through is the one that counts. Not the name
	 * the caller gave: what the kernel made of it. */
	here[0] = 0;
	snprintf(self, sizeof(self), "/proc/self/fd/%d", fd);
	hn = readlink(self, here, sizeof(here) - 1);
	here[hn > 0 ? hn : 0] = 0;
	fp = fopen(mountinfo_path, "re");
	if (!fp)
		return magic_kind_ro(fd, ro);
	mount_scans++;
	while (getline(&line, &cap, fp) > 0) {
		char *tok[48], *sp = NULL, *t, *mp, *fst = NULL, *sopt = "";
		int n = 0, i, k, line_ro;

		for (t = strtok_r(line, " \n", &sp); t && n < 48;
		     t = strtok_r(NULL, " \n", &sp))
			tok[n++] = t;
		if (n < 10 || sscanf(tok[2], "%u:%u", &maj, &min) != 2 ||
		    maj != want_maj || min != want_min)
			continue;
		for (i = 6; i + 1 < n; i++)
			if (!strcmp(tok[i], "-")) {
				fst = tok[i + 1];
				if (i + 3 < n)
					sopt = tok[i + 3];
				break;
			}
		if (!fst)
			continue;
		mp = tok[4];
		mi_unescape(mp);
		seen = 1;
		k = mount_kind(mp, fst);
		if (k > kind)
			kind = k;
		line_ro = opt_has(tok[5], "ro") || opt_has(sopt, "ro");
		if (line_ro)
			any_ro = 1;
		/* the mount the folder is in: the longest mount point that
		 * is a folder-wise prefix of where it is; of stacked mounts
		 * at one point the last in the table is the one on top */
		if (here[0]) {
			size_t ml = strlen(mp);

			if ((ml == 1 && mp[0] == '/') ||
			    (!strncmp(here, mp, ml) &&
			     (here[ml] == 0 || here[ml] == '/'))) {
				if ((int)ml >= best_len) {
					best_len = (int)ml;
					best = k;
					best_ro = line_ro;
				}
			}
		}
	}
	free(line);
	fclose(fp);
	if (!seen)
		return magic_kind_ro(fd, ro);
	if (ro)
		*ro = best_len >= 0 ? best_ro : any_ro;
	/* the mount it is in, when that is plain; else (the path told
	 * nothing: the worst of every mount of the device) fail closed */
	return best_len >= 0 ? best : kind;
}

static int kind_fd(int fd)
{
	return kind_ro_fd(fd, NULL);
}

int fo_fs_kind(const char *dir)
{
	int fd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC), k;

	if (fd < 0)
		return FO_FS_SYSTEM;
	k = kind_fd(fd);
	close(fd);
	return k;
}

/* a folder on a file system mounted read-only: the ro flag in the mount
 * table, the mount's own option or the superblock's, or fstatvfs() in the
 * fallback when the table cannot say (the same look kind_ro_fd makes).
 * What cannot be told counts as writable: the write then says what is
 * wrong. */
static int (*ro_hook)(int fd);

void fo_fs_readonly_hook(int (*fn)(int fd))
{
	ro_hook = fn;
}

/* the kind and the read-only flag of the open folder: one look at the
 * mount table (the tests' hook, when set, says read-only) */
static int fd_kind_ro(int fd, int *ro)
{
	int r = 0, k = kind_ro_fd(fd, &r);

	if (ro) {
		if (ro_hook)
			r = ro_hook(fd);
		*ro = r ? 1 : 0;
	}
	return k;
}

static int ro_fd(int fd)
{
	int ro = 0;

	fd_kind_ro(fd, &ro);
	return ro;
}

int fo_fs_readonly(const char *dir)
{
	int fd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC), r;

	if (fd < 0)
		return 0;
	r = ro_fd(fd);
	close(fd);
	return r;
}

int fo_fs_kind_ro(const char *dir, int *ro)
{
	int fd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC), k;

	if (ro)
		*ro = 0;
	if (fd < 0)
		return FO_FS_SYSTEM;
	k = fd_kind_ro(fd, ro);
	close(fd);
	return k;
}

/* the item itself: a folder that is a mount point is its own file
 * system; anything else is on the folder's (whose kind, when known, is
 * passed in so the mount table is not read again) */
static int kind_at_parent(int dfd, const char *name, int pkind)
{
	struct stat sb, ds;
	int fd, k;

	if (fstat(dfd, &ds))
		return FO_FS_SYSTEM;
	if (fstatat(dfd, name, &sb, AT_SYMLINK_NOFOLLOW))
		return errno == ENOENT ? pkind : FO_FS_SYSTEM;
	if (!S_ISDIR(sb.st_mode) || sb.st_dev == ds.st_dev)
		return pkind;
	fd = openat(dfd, name, O_PATH | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
	if (fd < 0)
		return FO_FS_SYSTEM;
	k = kind_fd(fd);
	close(fd);
	if (pkind > k)
		k = pkind;
	return k;
}

static int kind_at(int dfd, const char *name)
{
	return kind_at_parent(dfd, name, kind_fd(dfd));
}

int fo_fs_kind_at(const char *dir, const char *name)
{
	int fd, k;

	if (!name || !name[0] || strchr(name, '/'))
		return FO_FS_SYSTEM;
	fd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (fd < 0)
		return FO_FS_SYSTEM;
	k = kind_at(fd, name);
	close(fd);
	return k;
}

int fo_fs_kind_names(const char *dir, const char **names, int n)
{
	struct stat ds, sb;
	int fd, i, k;

	fd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (fd < 0)
		return FO_FS_SYSTEM;
	k = kind_fd(fd);
	if (k == FO_FS_SYSTEM || fstat(fd, &ds)) {
		close(fd);
		return FO_FS_SYSTEM;
	}
	/* only a folder on another file system than dir's can be a mount
	 * point: every other name is on dir's file system, already told */
	for (i = 0; i < n && k != FO_FS_SYSTEM; i++) {
		int cfd, ck;

		if (!names || !names[i] || !names[i][0] ||
		    strchr(names[i], '/')) {
			k = FO_FS_SYSTEM;
			break;
		}
		if (fstatat(fd, names[i], &sb, AT_SYMLINK_NOFOLLOW)) {
			if (errno != ENOENT)
				k = FO_FS_SYSTEM;
			continue;
		}
		if (!S_ISDIR(sb.st_mode) || sb.st_dev == ds.st_dev)
			continue;
		cfd = openat(fd, names[i],
			     O_PATH | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
		if (cfd < 0) {
			k = FO_FS_SYSTEM;
			break;
		}
		ck = kind_fd(cfd);
		close(cfd);
		if (ck > k)
			k = ck;
	}
	close(fd);
	return k;
}

/* the temporary name of a file being made beside its destination: short,
 * and never a name the user could have */
static void temp_name(struct fo *f, char *dst, size_t n)
{
#ifdef X7_ANDROID
	/* the program is the whole app: a file a copy could not take away
	 * again (its card was pulled out) has the number of this process, so
	 * it stays until the next start. No later copy may meet its name */
	static unsigned seq;

	f->seq = seq++;
	/* i18n: no */
	snprintf(dst, n, ".x7files-%ld-%u.tmp", (long)getpid(), f->seq);
#else
	/* i18n: no */
	snprintf(dst, n, ".x7files-%ld-%u.tmp", (long)getpid(), f->seq++);
#endif
}

#ifdef X7_ANDROID
/* where the kernel says an open file or folder is: 0, or -1 */
static int fd_where(int fd, char *dst, size_t n)
{
	char self[48];
	ssize_t l;

	snprintf(self, sizeof(self), "/proc/self/fd/%d", fd);
	l = readlink(self, dst, n);
	if (l <= 0 || (size_t)l >= n)
		return -1;
	dst[l] = 0;
	return 0;
}

/* Is dfd the folder sfd/name (looked at: st), or a folder somewhere inside
 * it? An app may not look at what is above Android's storages, so there is
 * no walking up through ".." here: where the kernel has the two folders
 * tells it (the storages tell no upper from lower case). Fails closed: 1
 * when it cannot tell. */
static int is_inside(int dfd, int sfd, const char *name,
		     const struct stat *st)
{
	char item[PATH_MAX], dest[PATH_MAX];
	struct stat cur;
	int fd = openat(sfd, name, O_PATH | O_DIRECTORY | O_NOFOLLOW |
			O_CLOEXEC), in = 1;

	if (fd < 0)
		return 1;
	if (!fstat(fd, &cur) && cur.st_dev == st->st_dev &&
	    cur.st_ino == st->st_ino && !fd_where(fd, item, sizeof(item)) &&
	    !fd_where(dfd, dest, sizeof(dest))) {
		size_t l = strlen(item);

		in = !strncasecmp(dest, item, l) &&
		     (dest[l] == 0 || dest[l] == '/');
	}
	close(fd);
	return in;
}
#else
/* Is dfd the folder st (sfd/name), or a folder somewhere inside it? Walked
 * up through "..", so links and the names used do not matter: the answer is
 * about the folders themselves. Fails closed: 1 when it cannot tell. */
static int is_inside(int dfd, int sfd, const char *name,
		     const struct stat *st)
{
	int fd = fcntl(dfd, F_DUPFD_CLOEXEC, 3), i;

	(void)sfd;
	(void)name;
	if (fd < 0)
		return 1;
	for (i = 0; i < 4096; i++) {
		struct stat cur, par;
		int up;

		if (fstat(fd, &cur))
			break;
		if (cur.st_dev == st->st_dev && cur.st_ino == st->st_ino) {
			close(fd);
			return 1;
		}
		up = openat(fd, "..", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
		if (up < 0)
			break;
		if (fstat(up, &par)) {
			close(up);
			break;
		}
		if (par.st_dev == cur.st_dev && par.st_ino == cur.st_ino) {
			/* the top of the tree: ".." is itself */
			close(up);
			close(fd);
			return 0;
		}
		close(fd);
		fd = up;
	}
	close(fd);
	return 1;
}
#endif

/* the names in the folder behind fd (which stays open and is not
 * consumed), as a NULL-ended array; NULL on an error, with errno. The
 * names are read whole before anything is deleted, so the folder is not
 * changing under the reading. */
static char **list_names(int fd)
{
	char **v = NULL;
	size_t n = 0, cap = 0;
	struct dirent *e;
	DIR *d;
	int dup = fcntl(fd, F_DUPFD_CLOEXEC, 3);

	if (dup < 0)
		return NULL;
	d = fdopendir(dup);
	if (!d) {
		close(dup);
		return NULL;
	}
	rewinddir(d);
	errno = 0;
	while ((e = readdir(d))) {
		if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, ".."))
			continue;
		if (n + 2 > cap) {
			size_t nc = cap ? cap * 2 : 64;
			char **nv = realloc(v, nc * sizeof(*v));

			if (!nv)
				goto bad;
			v = nv;
			cap = nc;
		}
		v[n] = strdup(e->d_name);
		if (!v[n])
			goto bad;
		v[++n] = NULL;
		errno = 0;
	}
	if (errno)
		goto bad;
	closedir(d);
	if (!v)
		v = calloc(1, sizeof(*v));
	return v;
bad:
	{
		int err = errno ? errno : ENOMEM;

		for (size_t i = 0; v && i < n; i++)
			free(v[i]);
		free(v);
		closedir(d);
		errno = err;
	}
	return NULL;
}

static void names_free(char **v)
{
	for (size_t i = 0; v && v[i]; i++)
		free(v[i]);
	free(v);
}

/* Is name one of ours: ".x7files-<pid>-<n>.tmp", with *pid the process
 * that made it. Nothing else matches - not a file a user could have
 * named by accident ("." and the exact pattern only). */
static int temp_owner(const char *name, long *pid)
{
	const char *p;
	char *end;
	long v;

	if (strncmp(name, ".x7files-", 9))	/* i18n: no */
		return 0;
	p = name + 9;
	if (*p < '1' || *p > '9')
		return 0;
	v = strtol(p, &end, 10);
	if (end == p || *end != '-' || v <= 0 || v > 4194304L * 16)
		return 0;
	p = end + 1;
	if (*p < '0' || *p > '9')
		return 0;
	while (*p >= '0' && *p <= '9')
		p++;
	if (strcmp(p, ".tmp"))	/* i18n: no */
		return 0;
	*pid = v;
	return 1;
}

/* A copy that was killed (power cut, SIGKILL) leaves its half-written
 * ".x7files-<pid>-<n>.tmp" in the destination, and nothing ever looks for
 * it again. Before a copy writes into a folder, the ones of processes that
 * are gone are removed - a file or a link only, never a folder, and never
 * one whose process is alive (this one's too: they are the copy under
 * way; a number the system has given to another process by now only
 * leaves the file where it is). */
static int clean_scans;		/* looks made (the tests count them) */
static int batch_on;		/* inside fo_batch(1) */
static int batch_have;		/* the folder below was looked at already */
static dev_t batch_dev;
static ino_t batch_ino;

void fo_batch(int on)
{
	batch_on = on;
	batch_have = 0;
}

int fo_clean_scans(void)
{
	return clean_scans;
}

static void clean_stale(int dfd)
{
	char **v = list_names(dfd);
	size_t i;

	clean_scans++;
	for (i = 0; v && v[i]; i++) {
		struct stat sb;
		long pid;

		if (!temp_owner(v[i], &pid) || pid == (long)getpid())
			continue;
		if (!kill((pid_t)pid, 0) || errno != ESRCH)
			continue;
		if (fstatat(dfd, v[i], &sb, AT_SYMLINK_NOFOLLOW) ||
		    S_ISDIR(sb.st_mode))
			continue;
		ignore(unlinkat(dfd, v[i], 0));
	}
	names_free(v);
}

/* the destination of a copy or a move: looked at once for the whole run
 * between fo_batch(1) and fo_batch(0) (a folder of thousands of names is not
 * read again and again for each item), every time outside one */
static void clean_dest(int dfd)
{
	struct stat ds;

	if (batch_on && !fstat(dfd, &ds)) {
		if (batch_have && batch_dev == ds.st_dev &&
		    batch_ino == ds.st_ino)
			return;
		batch_have = 1;
		batch_dev = ds.st_dev;
		batch_ino = ds.st_ino;
	}
	clean_stale(dfd);
}

/* ------------------------------------------------------------- counting */

/* Count dir/name: what a copy has to move (for the bar), or what a Size
 * asks for. Looks at nothing it may not: errors count as nothing here when
 * quiet, else they are reported as any. 1: stop. */
static int count_node(struct fo *f, int pfd, const char *name)
{
	struct stat sb, chk;
	size_t keep;
	char **v;
	int cfd, i, r = 0;

	if (f->stop)
		return 1;
	if (fstatat(pfd, name, &sb, AT_SYMLINK_NOFOLLOW)) {
		if (f->quiet)
			return 0;
		return fail(f, errno);
	}
	f->st->used += (unsigned long long)sb.st_blocks * 512;
	f->total += UNIT;
	if (S_ISLNK(sb.st_mode)) {
		f->st->links++;
		return 0;
	}
	if (S_ISREG(sb.st_mode)) {
		f->st->files++;
		f->st->bytes += (unsigned long long)sb.st_size;
		f->total += (unsigned long long)sb.st_size;
		return 0;
	}
	if (!S_ISDIR(sb.st_mode))
		return 0;
	f->st->dirs++;
	if (sb.st_dev != f->dev) {
		f->st->other_fs++;
		return 0;
	}
	if (f->depth >= DEPTH_MAX)
		return f->quiet ? 0 : fail(f, FO_E_DEEP);
	/* the progress is told it is busy (a count has no measure yet) */
	if (tick(f))
		return 1;
	cfd = openat(pfd, name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
	if (cfd < 0)
		return f->quiet ? 0 : fail(f, errno);
	if (fstat(cfd, &chk) || chk.st_dev != sb.st_dev ||
	    chk.st_ino != sb.st_ino) {
		close(cfd);
		return f->quiet ? 0 : fail(f, ESTALE);
	}
	v = list_names(cfd);
	if (!v) {
		int err = errno;

		close(cfd);
		return f->quiet ? 0 : fail(f, err);
	}
	f->depth++;
	for (i = 0; v[i] && !r; i++) {
		keep = path_push(f, v[i]);
		r = count_node(f, cfd, v[i]);
		path_pop(f, keep);
	}
	f->depth--;
	names_free(v);
	close(cfd);
	return r;
}

int fo_size(const char *dir, const char *name, struct fo_stats *st,
	    const struct fo_hooks *h)
{
	struct fo f;
	struct stat sb;
	int dfd;

	fo_init(&f, h, st);
	if (!item_ok(name)) {
		fail(&f, FO_E_NAME);
		return FO_PARTLY;
	}
	dfd = open_dir(dir);
	if (dfd < 0) {
		fail(&f, errno);
		return f.stop ? FO_CANCELLED : FO_PARTLY;
	}
	snprintf(f.path, sizeof(f.path), "%s", name);
	/* the running system is not files to measure (its sizes are not
	 * real, and some of it blocks a read) */
	if (kind_at(dfd, name) == FO_FS_SYSTEM) {
		fail(&f, FO_E_SYSFS);
		close(dfd);
		return f.stop ? FO_CANCELLED : FO_PARTLY;
	}
	f.scan = 1;
	if (!fstatat(dfd, name, &sb, AT_SYMLINK_NOFOLLOW))
		f.dev = sb.st_dev;
	count_node(&f, dfd, name);
	close(dfd);
	return f.stop ? FO_CANCELLED : st->errors ? FO_PARTLY : FO_DONE;
}

/* ---------------------------------------------------------------- copy */

static int copy_node(struct fo *f, int sfd, int dfd, const char *name);

/* the folder behind sfd (consumed) into the folder dfd (not consumed):
 * every entry in turn */
static int copy_children(struct fo *f, int sfd, int dfd)
{
	struct dirent *e;
	DIR *d = fdopendir(sfd);

	if (!d) {
		int err = errno;

		close(sfd);
		return fail(f, err);
	}
	errno = 0;
	while (!f->stop && (e = readdir(d))) {
		size_t keep;

		if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) {
			keep = path_push(f, e->d_name);
			copy_node(f, dirfd(d), dfd, e->d_name);
			path_pop(f, keep);
		}
		errno = 0;
	}
	if (!f->stop && errno)
		fail(f, errno);
	closedir(d);
	return f->stop;
}

/* the folder sfd/name (looked at: sb) as dfd/name; db: what is there
 * already, or NULL */
static int copy_dir(struct fo *f, int sfd, int dfd, const char *name,
		    const struct stat *sb, const struct stat *db)
{
	struct stat chk;
	int cfd, ndfd, made = 0;

	if (sb->st_dev != f->dev) {
		f->st->other_fs++;
		return 0;
	}
	/* the destination folder itself, met from inside the source: left
	 * alone, or the copy would go into what it is making */
	if (sb->st_dev == f->into_dev && sb->st_ino == f->into_ino)
		return 0;
	if (f->depth >= DEPTH_MAX)
		return fail(f, FO_E_DEEP);
	if (db) {
		if (!S_ISDIR(db->st_mode))
			return fail(f, FO_E_KIND);
		/* merging into a folder above the source can lead back
		 * into the source (A/A moved to where A is): a move would
		 * then delete the only copy. The top folder is the one way
		 * in, so it is the one to look for */
		if (f->depth && db->st_dev == f->src_dev &&
		    db->st_ino == f->src_ino)
			return fail(f, FO_E_INTO);
		/* a folder met inside another that is merged is merged too:
		 * only the one the user chose is asked about */
		if (f->depth == 0 && ask_exists(f, 1) != FO_REPLACE)
			return f->stop;
	} else {
		if (mkdirat(dfd, name, 0700))
			return fail(f, errno);
		made = 1;
		f->st->dirs++;
	}
	cfd = openat(sfd, name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
	if (cfd < 0 || fstat(cfd, &chk) || chk.st_dev != sb->st_dev ||
	    chk.st_ino != sb->st_ino) {
		int err = cfd < 0 ? errno : ESTALE;

		if (cfd >= 0)
			close(cfd);
		if (made)
			ignore(unlinkat(dfd, name, AT_REMOVEDIR));
		return fail(f, err);
	}
	if (!f->depth) {
		f->src_dev = chk.st_dev;
		f->src_ino = chk.st_ino;
	}
	ndfd = openat(dfd, name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
	if (ndfd < 0) {
		int err = errno;

		close(cfd);
		if (made)
			ignore(unlinkat(dfd, name, AT_REMOVEDIR));
		return fail(f, err);
	}
	/* a folder merged into may hold what an earlier copy that was killed
	 * left; one just made holds nothing */
	if (!made)
		clean_stale(ndfd);
	f->depth++;
	copy_children(f, cfd, ndfd);
	f->depth--;
	if (made) {
		/* the folder as it was, now that it has been written into
		 * (it may be read-only: it was made 0700 for the work), also
		 * after a cancel: what was made stays, as it should be */
		struct timespec ts[2] = { sb->st_atim, sb->st_mtim };

		ignore(fchown(ndfd, sb->st_uid, sb->st_gid));
		ignore(fchmod(ndfd, sb->st_mode & 07777));
		ignore(futimens(ndfd, ts));
	}
	if (f->durable && !f->stop) {
		int err = flush(f, ndfd);

		if (err)
			fail(f, err);
	}
	close(ndfd);
	f->done += UNIT;
	return f->stop;
}

/* the file or link at f->path as it is, in a number: where it is in the
 * item, its size, when it was last written (in steps of 2 s, all that a FAT
 * card keeps of a time: the rest is gone once the kernel reads it again) */
static uint64_t item_key(const struct fo *f, const struct stat *sb)
{
	const uint64_t v[2] = { (uint64_t)sb->st_size,
				(uint64_t)(sb->st_mtim.tv_sec >> 1) };
	const unsigned char *p = (const unsigned char *)f->path;
	uint64_t h = 14695981039346656037ULL;	/* FNV-1a */
	size_t i;

	for (; *p; p++)
		h = (h ^ *p) * 1099511628211ULL;
	p = (const unsigned char *)v;
	for (i = 0; i < sizeof(v); i++)
		h = (h ^ p[i]) * 1099511628211ULL;
	return h;
}

/* a move: f->path has its copy, made of what sb (looked at before) says.
 * Without the memory to note it the source stays, as after any error */
static int took_add(struct fo *f, const struct stat *sb)
{
	if (!f->durable)
		return f->stop;
	if (f->ntook == f->ctook) {
		size_t n = f->ctook ? f->ctook * 2 : 256;
		uint64_t *v = realloc(f->took, n * sizeof(*v));

		if (!v)
			return fail(f, ENOMEM);
		f->took = v;
		f->ctook = n;
	}
	f->took[f->ntook++] = item_key(f, sb);
	return f->stop;
}

static int by_key(const void *a, const void *b)
{
	const uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b;

	return (x > y) - (x < y);
}

static int took_has(const struct fo *f, const struct stat *sb)
{
	uint64_t k = item_key(f, sb);

	return f->ntook && bsearch(&k, f->took, f->ntook, sizeof(k), by_key);
}

/* the regular file sfd/name (looked at: sb) as dfd/name. It is written
 * under a temporary name and renamed over the old one when whole. */
static int copy_file(struct fo *f, int sfd, int dfd, const char *name,
		     const struct stat *sb, int replace)
{
	struct stat chk;
	struct timespec ts[2] = { sb->st_atim, sb->st_mtim };
	unsigned long long copied = 0;
	char tmp[64];
	int in, out, err = 0;

	in = openat(sfd, name, O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
	if (in < 0)
		return fail(f, errno);
	if (fstat(in, &chk) || !S_ISREG(chk.st_mode) ||
	    chk.st_dev != sb->st_dev || chk.st_ino != sb->st_ino) {
		close(in);
		return fail(f, FO_E_OTHER);
	}
	temp_name(f, tmp, sizeof(tmp));
	out = openat(dfd, tmp, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW |
		     O_CLOEXEC, 0600);
	if (out < 0) {
		err = errno;
		close(in);
		return fail(f, err);
	}
	for (;;) {
		ssize_t n = read(in, f->buf, CHUNK), off = 0;

		if (n < 0) {
			if (errno == EINTR)
				continue;
			err = errno;
			break;
		}
		if (n == 0)
			break;
		while (off < n) {
			ssize_t w = write(out, f->buf + off, (size_t)(n - off));

			if (w < 0) {
				if (errno == EINTR)
					continue;
				err = errno;
				break;
			}
			off += w;
		}
		if (err)
			break;
		copied += (unsigned long long)n;
		f->done += (unsigned long long)n;
		if (tick(f)) {
			err = -1;	/* the user's stop, not an error */
			break;
		}
	}
	if (!err) {
		/* the owner first (a new owner clears the set-id bits), then
		 * the mode, then the times, which the writing moved */
		ignore(fchown(out, sb->st_uid, sb->st_gid));
		/* never the set-user-id and set-group-id bits: a copy made
		 * by root of a program that has them is not a program that
		 * runs as its owner (the kernel keeps them when root's
		 * chown changes nothing, so they are cleared here) */
		ignore(fchmod(out, sb->st_mode & 01777));
		ignore(futimens(out, ts));
		/* a big file is written out here, so a full card says so now;
		 * a file that takes the place of another is too, whatever its
		 * size: the rename below must not leave an empty one if the
		 * power goes between the rename and the write-back. A move
		 * writes out every file: a write that fails later is seen by
		 * nobody, and the source is then gone */
		if (f->durable || replace || sb->st_size >= FSYNC_MIN)
			err = flush(f, out);
	}
	if (close(out) && !err)
		err = errno;
	close(in);
	/* the name was free when this began: what another program has put
	 * there since is not written over (nobody was asked) */
	if (!err && !replace && !fstatat(dfd, name, &chk, AT_SYMLINK_NOFOLLOW))
		err = EEXIST;
	if (!err && renameat(dfd, tmp, dfd, name))
		err = errno;
	if (err) {
		ignore(unlinkat(dfd, tmp, 0));
		return err < 0 ? 1 : fail(f, err);
	}
	f->st->files++;
	f->st->bytes += copied;
	f->done += UNIT;
	return took_add(f, sb);
}

/* the link sfd/name as a link dfd/name (what it points at is not touched
 * or looked at) */
static int copy_link(struct fo *f, int sfd, int dfd, const char *name,
		     const struct stat *sb, int replace)
{
	struct stat chk;
	struct timespec ts[2] = { sb->st_atim, sb->st_mtim };
	char target[PATH_MAX + 1], tmp[64];
	ssize_t n = readlinkat(sfd, name, target, sizeof(target));
	int err = 0;

	if (n < 0)
		return fail(f, errno);
	if ((size_t)n >= sizeof(target))
		return fail(f, ENAMETOOLONG);
	target[n] = 0;
	temp_name(f, tmp, sizeof(tmp));
	if (symlinkat(target, dfd, tmp))
		return fail(f, errno);
	ignore(fchownat(dfd, tmp, sb->st_uid, sb->st_gid,
			AT_SYMLINK_NOFOLLOW));
	ignore(utimensat(dfd, tmp, ts, AT_SYMLINK_NOFOLLOW));
	if (!replace && !fstatat(dfd, name, &chk, AT_SYMLINK_NOFOLLOW))
		err = EEXIST;	/* there since (copy_file()) */
	else if (renameat(dfd, tmp, dfd, name))
		err = errno;
	if (err) {
		ignore(unlinkat(dfd, tmp, 0));
		return fail(f, err);
	}
	f->st->links++;
	f->done += UNIT;
	return took_add(f, sb);
}

/* sfd/name as dfd/name, whatever it is */
static int copy_node(struct fo *f, int sfd, int dfd, const char *name)
{
	struct stat sb, db;
	int have;

	if (tick(f))
		return 1;
	if (fstatat(sfd, name, &sb, AT_SYMLINK_NOFOLLOW))
		return fail(f, errno);
	have = !fstatat(dfd, name, &db, AT_SYMLINK_NOFOLLOW);
	if (!have && errno != ENOENT)
		return fail(f, errno);
	/* the same file (a hard link, or a folder onto itself) */
	if (have && sb.st_dev == db.st_dev && sb.st_ino == db.st_ino)
		return fail(f, FO_E_SAME);
	if (S_ISDIR(sb.st_mode))
		return copy_dir(f, sfd, dfd, name, &sb, have ? &db : NULL);
	if (!S_ISREG(sb.st_mode) && !S_ISLNK(sb.st_mode))
		return fail(f, FO_E_OTHER);
	if (have && S_ISDIR(db.st_mode))
		return fail(f, FO_E_KIND);
	if (have && ask_exists(f, 0) != FO_REPLACE)
		return f->stop;
	return S_ISREG(sb.st_mode) ? copy_file(f, sfd, dfd, name, &sb, have) :
	       copy_link(f, sfd, dfd, name, &sb, have);
}

/* what a copy starts with: both folders open, the item looked at, the
 * checks that it may go there, the count for the bar. 0 to go on; else
 * the result of the operation. */
static int copy_begin(struct fo *f, const char *dir, const char *name,
		      const char *ddir, int *sfd, int *dfd)
{
	struct fo_stats scratch;
	struct fo c;
	struct stat sb, ds;
	int dro = 0, dk;

	*sfd = *dfd = -1;
	if (!item_ok(name)) {
		fail(f, FO_E_NAME);
		return FO_PARTLY;
	}
	snprintf(f->path, sizeof(f->path), "%s", name);
	*sfd = open_dir(dir);
	if (*sfd < 0) {
		fail(f, errno);
		return f->stop ? FO_CANCELLED : FO_PARTLY;
	}
	*dfd = open_dir(ddir);
	if (*dfd < 0) {
		fail(f, errno);
		return f->stop ? FO_CANCELLED : FO_PARTLY;
	}
	if (fstatat(*sfd, name, &sb, AT_SYMLINK_NOFOLLOW)) {
		fail(f, errno);
		return f->stop ? FO_CANCELLED : FO_PARTLY;
	}
	if (fstat(*dfd, &ds)) {
		fail(f, errno);
		return f->stop ? FO_CANCELLED : FO_PARTLY;
	}
	/* never from the running system (a copy of /proc is the kernel's
	 * memory on the card), never into it */
	dk = fd_kind_ro(*dfd, &dro);
	if (kind_at(*sfd, name) == FO_FS_SYSTEM || dk == FO_FS_SYSTEM) {
		fail(f, FO_E_SYSFS);
		return f->stop ? FO_CANCELLED : FO_PARTLY;
	}
	/* nothing is written to a read-only file system: said here, once,
	 * not once per file */
	if (dro) {
		fail(f, FO_E_RDONLY);
		return f->stop ? FO_CANCELLED : FO_PARTLY;
	}
	if (S_ISDIR(sb.st_mode) && is_inside(*dfd, *sfd, name, &sb)) {
		fail(f, FO_E_INTO);
		return f->stop ? FO_CANCELLED : FO_PARTLY;
	}
	/* a copy killed before leaves its temporary file here for good */
	clean_dest(*dfd);
	f->dev = sb.st_dev;
	f->into_dev = ds.st_dev;
	f->into_ino = ds.st_ino;
	f->buf = malloc(CHUNK);
	if (!f->buf) {
		fail(f, ENOMEM);
		return f->stop ? FO_CANCELLED : FO_PARTLY;
	}
	/* the bar needs the total: count first (the progress is told the
	 * count is under way, total 0) */
	if (f->h && f->h->progress) {
		memset(&scratch, 0, sizeof(scratch));
		c = *f;
		c.st = &scratch;
		c.quiet = 1;
		c.scan = 1;
		count_node(&c, *sfd, name);
		if (c.stop) {
			f->stop = 1;
			return FO_CANCELLED;
		}
		f->total = c.total;
	}
	return 0;
}

static int op_result(const struct fo *f)
{
	if (f->stop)
		return FO_CANCELLED;
	return f->st->errors || f->st->skipped || f->st->other_fs ?
	       FO_PARTLY : FO_DONE;
}

int fo_copy(const char *dir, const char *name, const char *ddir,
	    const struct fo_hooks *h, struct fo_stats *st)
{
	struct fo f;
	int sfd, dfd, r;

	fo_init(&f, h, st);
	r = copy_begin(&f, dir, name, ddir, &sfd, &dfd);
	if (!r) {
		f.path[0] = 0;
		path_push(&f, name);
		copy_node(&f, sfd, dfd, name);
		r = op_result(&f);
	}
	if (sfd >= 0)
		close(sfd);
	if (dfd >= 0)
		close(dfd);
	free(f.buf);
	return r;
}

/* -------------------------------------------------------------- delete */

/* pfd/name and all in it away. Does not cross into another file system
 * (a mount point below is left, and the folder above it then stays). At the
 * end of a move only what was copied goes: the camera and the downloads go
 * on writing while one is under way. */
static int del_node(struct fo *f, int pfd, const char *name)
{
	struct stat sb, chk;
	unsigned errs, other;
	size_t keep;
	char **v;
	int cfd, i;

	if (tick(f))
		return 1;
	if (fstatat(pfd, name, &sb, AT_SYMLINK_NOFOLLOW)) {
		if (errno == ENOENT)
			return 0;
		return fail(f, errno);
	}
	f->done++;
	if (!S_ISDIR(sb.st_mode)) {
		/* a file, or a link: the link itself goes, never its target */
		if (f->only_took && !took_has(f, &sb))
			return fail(f, FO_E_CHANGED);
		if (unlinkat(pfd, name, 0))
			return fail(f, errno);
		if (S_ISLNK(sb.st_mode))
			f->st->links++;
		else
			f->st->files++;
		return f->stop;
	}
	if (sb.st_dev != f->dev) {
		f->st->other_fs++;
		return 0;
	}
	if (f->depth >= DEPTH_MAX)
		return fail(f, FO_E_DEEP);
	cfd = openat(pfd, name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
	if (cfd < 0)
		return fail(f, errno);
	if (fstat(cfd, &chk) || chk.st_dev != sb.st_dev ||
	    chk.st_ino != sb.st_ino) {
		close(cfd);
		return fail(f, ESTALE);
	}
	v = list_names(cfd);
	if (!v) {
		int err = errno;

		close(cfd);
		return fail(f, err);
	}
	errs = f->st->errors;
	other = f->st->other_fs;
	f->depth++;
	for (i = 0; v[i] && !f->stop; i++) {
		keep = path_push(f, v[i]);
		del_node(f, cfd, v[i]);
		path_pop(f, keep);
	}
	f->depth--;
	names_free(v);
	close(cfd);
	/* the folder itself, when all that was in it is gone: one that
	 * could not be emptied is already reported */
	if (!f->stop && errs == f->st->errors && other == f->st->other_fs) {
		if (unlinkat(pfd, name, AT_REMOVEDIR))
			return fail(f, errno);
		f->st->dirs++;
	}
	return f->stop;
}

int fo_delete(const char *dir, const char *name, const struct fo_hooks *h,
	      struct fo_stats *st)
{
	struct fo f;
	struct stat sb, ds;
	int dfd, dro = 0;

	fo_init(&f, h, st);
	if (!item_ok(name)) {
		fail(&f, FO_E_NAME);
		return FO_PARTLY;
	}
	snprintf(f.path, sizeof(f.path), "%s", name);
	dfd = open_dir(dir);
	if (dfd < 0) {
		fail(&f, errno);
		return f.stop ? FO_CANCELLED : FO_PARTLY;
	}
	if (fstatat(dfd, name, &sb, AT_SYMLINK_NOFOLLOW) || fstat(dfd, &ds)) {
		fail(&f, errno);
		close(dfd);
		return f.stop ? FO_CANCELLED : FO_PARTLY;
	}
	/* one look at the mount table: the running system is not deleted
	 * from (a node of /dev, the USB flag of /run, a switch of /sys),
	 * and a read-only file system (the root) is said once here, not
	 * once per file */
	{
		int kind = fd_kind_ro(dfd, &dro);

		if (kind == FO_FS_SYSTEM) {
			fail(&f, FO_E_SYSFS);
			close(dfd);
			return f.stop ? FO_CANCELLED : FO_PARTLY;
		}
	}
	if (dro) {
		fail(&f, FO_E_RDONLY);
		close(dfd);
		return f.stop ? FO_CANCELLED : FO_PARTLY;
	}
	/* a folder that is another file system than the one holding it is a
	 * mount point: its contents are not this program's to take away
	 * with it */
	if (S_ISDIR(sb.st_mode) && sb.st_dev != ds.st_dev) {
		fail(&f, FO_E_MOUNT);
		close(dfd);
		return f.stop ? FO_CANCELLED : FO_PARTLY;
	}
	f.dev = sb.st_dev;
	del_node(&f, dfd, name);
	close(dfd);
	return op_result(&f);
}

/* ---------------------------------------------------------------- move */

int fo_move(const char *dir, const char *name, const char *ddir,
	    const struct fo_hooks *h, struct fo_stats *st)
{
	struct fo f;
	struct stat sb, db, ds, ss;
	int sfd, dfd, have, r, sro = 0, dro = 0, sk, dk;

	fo_init(&f, h, st);
	if (!item_ok(name)) {
		fail(&f, FO_E_NAME);
		return FO_PARTLY;
	}
	snprintf(f.path, sizeof(f.path), "%s", name);
	sfd = open_dir(dir);
	dfd = sfd < 0 ? -1 : open_dir(ddir);
	if (sfd < 0 || dfd < 0 || fstatat(sfd, name, &sb, AT_SYMLINK_NOFOLLOW) ||
	    fstat(sfd, &ss) || fstat(dfd, &ds)) {
		fail(&f, errno);
		if (sfd >= 0)
			close(sfd);
		if (dfd >= 0)
			close(dfd);
		return f.stop ? FO_CANCELLED : FO_PARTLY;
	}
	/* one look at the mount table per folder: the running system is
	 * neither a source nor a destination, and a move takes the name out
	 * of the source and puts it in the destination, so neither may be
	 * read-only */
	sk = fd_kind_ro(sfd, &sro);
	dk = fd_kind_ro(dfd, &dro);
	if (sk == FO_FS_SYSTEM || dk == FO_FS_SYSTEM ||
	    kind_at_parent(sfd, name, sk) == FO_FS_SYSTEM) {
		fail(&f, FO_E_SYSFS);
		goto out;
	}
	if (sro || dro) {
		fail(&f, FO_E_RDONLY);
		goto out;
	}
	if (S_ISDIR(sb.st_mode) && sb.st_dev != ss.st_dev) {
		fail(&f, FO_E_MOUNT);
		goto out;
	}
	if (S_ISDIR(sb.st_mode) && is_inside(dfd, sfd, name, &sb)) {
		fail(&f, FO_E_INTO);
		goto out;
	}
	have = !fstatat(dfd, name, &db, AT_SYMLINK_NOFOLLOW);
	if (have && sb.st_dev == db.st_dev && sb.st_ino == db.st_ino) {
		fail(&f, FO_E_SAME);
		goto out;
	}
	/* one file system, and nothing to merge: a rename moves it whole,
	 * whatever its size, and keeps its owner and times as they are */
	if (sb.st_dev == ds.st_dev && (!have ||
	    (!S_ISDIR(sb.st_mode) && !S_ISDIR(db.st_mode)))) {
		if (have && ask_exists(&f, 0) != FO_REPLACE)
			goto out;
		if (!renameat(sfd, name, dfd, name)) {
			if (S_ISDIR(sb.st_mode))
				st->dirs++;
			else if (S_ISLNK(sb.st_mode))
				st->links++;
			else {
				st->files++;
				st->bytes += (unsigned long long)sb.st_size;
			}
			goto out;
		}
		if (errno != EXDEV) {
			fail(&f, errno);
			goto out;
		}
	}
	/* another file system, or a folder to merge into: copy, and take the
	 * source away only when all of it arrived */
	close(sfd);
	close(dfd);
	r = copy_begin(&f, dir, name, ddir, &sfd, &dfd);
	if (!r) {
		f.path[0] = 0;
		path_push(&f, name);
		f.durable = 1;
		copy_node(&f, sfd, dfd, name);
		/* the item's own name in the destination */
		if (!f.stop) {
			int err = flush(&f, dfd);

			if (err)
				fail(&f, err);
		}
		r = op_result(&f);
	}
	if (r == FO_DONE) {
		/* the copy is on the card before the original goes */
		flush(&f, -1);
		f.path[0] = 0;
		path_push(&f, name);
		f.done = 0;
		f.total = 0;
		f.dev = sb.st_dev;
		f.only_took = 1;
		if (f.ntook > 1)
			qsort(f.took, f.ntook, sizeof(*f.took), by_key);
		del_node(&f, sfd, name);
		r = op_result(&f);
	}
	if (sfd >= 0)
		close(sfd);
	if (dfd >= 0)
		close(dfd);
	free(f.buf);
	free(f.took);
	return r;
out:
	close(sfd);
	close(dfd);
	return op_result(&f);
}

/* ------------------------------------------------- new folder, rename */

int fo_mkdir(const char *dir, const char *name)
{
	int dfd, why, err = 0, ro = 0;

	if (!fo_name_ok(name, &why))
		return why;
	dfd = open_dir(dir);
	if (dfd < 0)
		return errno;
	if (fd_kind_ro(dfd, &ro) == FO_FS_SYSTEM)
		err = FO_E_SYSFS;
	else if (ro)
		err = FO_E_RDONLY;
	else if (mkdirat(dfd, name, 0755))
		err = errno;
	close(dfd);
	return err;
}

#ifdef X7_ANDROID
/* from and to are one file, the names differ in case only: to Android's
 * storage they are one name, and a rename from one to the other changes
 * nothing. It goes by way of a third name. 0, or an errno (the file has its
 * old name again) */
static int rename_case(int dfd, const char *from, const char *to)
{
	char by[NAME_MAX + 1];
	struct stat sb;
	int i, err;

	for (i = 1; i < 100; i++) {
		/* i18n: no */
		if (snprintf(by, sizeof(by), "%s~%d", to, i) >= (int)sizeof(by))
			return ENAMETOOLONG;
		if (fstatat(dfd, by, &sb, AT_SYMLINK_NOFOLLOW))
			break;
	}
	if (i == 100)
		return EEXIST;
	if (errno != ENOENT || renameat(dfd, from, dfd, by))
		return errno;
	/* (0 and still there: it did nothing after all) */
	err = renameat(dfd, by, dfd, to) ? errno :
	      fstatat(dfd, by, &sb, AT_SYMLINK_NOFOLLOW) ? 0 : EEXIST;
	if (err)
		ignore(renameat(dfd, by, dfd, from));
	return err;
}
#else
static int rename_case(int dfd, const char *from, const char *to)
{
	return renameat(dfd, from, dfd, to) ? errno : 0;
}
#endif

int fo_rename(const char *dir, const char *from, const char *to)
{
	struct stat fb, tb;
	int dfd, why, err = 0, ro = 0;

	if (!item_ok(from))
		return EINVAL;
	if (!fo_name_ok(to, &why))
		return why;
	dfd = open_dir(dir);
	if (dfd < 0)
		return errno;
	if (fd_kind_ro(dfd, &ro) == FO_FS_SYSTEM) {
		close(dfd);
		return FO_E_SYSFS;
	}
	if (ro) {
		close(dfd);
		return FO_E_RDONLY;
	}
	if (!fstatat(dfd, to, &tb, AT_SYMLINK_NOFOLLOW)) {
		/* there already; only the same file under a name that differs
		 * in case (a card that does not tell them apart) goes on */
		if (fstatat(dfd, from, &fb, AT_SYMLINK_NOFOLLOW) ||
		    fb.st_dev != tb.st_dev || fb.st_ino != tb.st_ino ||
		    strcasecmp(from, to))
			err = EEXIST;
		else
			err = rename_case(dfd, from, to);
	} else if (errno != ENOENT || renameat(dfd, from, dfd, to)) {
		err = errno;
	}
	close(dfd);
	return err;
}
