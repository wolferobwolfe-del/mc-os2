/*
   POSIX environment for the OS/2 port of GNU Midnight Commander.

   mc sees Unix style paths: C:\DIR is /c/DIR, "/" lists the drives and
   \\SERVER\SHARE is /unc/SERVER/SHARE.  The functions below take such paths
   and hand native ones to the system.

   Copyright (C) 2026 The mc-os2 authors

   This file is part of the OS/2 port of the Midnight Commander, distributed
   under the terms of the GNU General Public License, version 3 or later.
 */
#ifndef MCOS2_H
#define MCOS2_H

/* All system headers come first: the macros below must not touch them */
#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <limits.h>
#include <errno.h>
#include <time.h>
#include <signal.h>
#include <fcntl.h>
#include <io.h>
#include <direct.h>
#include <process.h>
#include <locale.h>
#include <math.h>
#include <inttypes.h>
#include <stdint.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <utime.h>

#ifndef __cplusplus
#define __attribute__(x)
#endif

#undef PATH_MAX
#define PATH_MAX 1024
#undef MAXPATHLEN
#define MAXPATHLEN PATH_MAX

/* ---- types ---- */
typedef long long mcos2_off_t;
struct mcos2_stat
{
    dev_t st_dev;
    unsigned long st_ino;
    mode_t st_mode;
    nlink_t st_nlink;
    uid_t st_uid;
    gid_t st_gid;
    dev_t st_rdev;
    mcos2_off_t st_size;
    time_t st_atime;
    time_t st_mtime;
    time_t st_ctime;
    long st_blksize;
    long long st_blocks;
};
struct mcos2_dirent
{
    unsigned long d_ino;
    char d_name[260];
};
typedef struct mcos2_dir mcos2_DIR;

struct passwd
{
    char *pw_name, *pw_passwd;
    uid_t pw_uid;
    gid_t pw_gid;
    char *pw_gecos, *pw_dir, *pw_shell;
};
struct group
{
    char *gr_name, *gr_passwd;
    gid_t gr_gid;
    char **gr_mem;
};

typedef int sigset_t;
typedef void (*sighandler_t) (int);
struct sigaction
{
    sighandler_t sa_handler;
    sigset_t sa_mask;
    int sa_flags;
};

struct timeval
{
    long tv_sec;
    long tv_usec;
};
typedef struct
{
    unsigned long bits[2];
} fd_set;
#define FD_ZERO(s) memset ((s), 0, sizeof (fd_set))
#define FD_SET(f,s) ((s)->bits[(f) >> 5 & 1] |= 1UL << ((f) & 31))
#define FD_CLR(f,s) ((s)->bits[(f) >> 5 & 1] &= ~(1UL << ((f) & 31)))
#define FD_ISSET(f,s) (((s)->bits[(f) >> 5 & 1] >> ((f) & 31)) & 1)

/* ---- constants which the Watcom headers lack ---- */
#undef S_IFLNK
#undef S_IFSOCK
#undef S_IFBLK
#ifndef NAME_MAX
#define NAME_MAX 255
#endif
typedef long blksize_t;
typedef long long blkcnt_t;
#ifndef S_IFLNK
#define S_IFLNK 0xA000
#endif
#ifndef S_IFSOCK
#define S_IFSOCK 0xC000
#endif
#ifndef S_IFBLK
#define S_IFBLK 0x6000
#endif
#undef S_IFMT
#define S_IFMT 0xF000
#undef S_ISLNK
#undef S_ISSOCK
#undef S_ISBLK
#define S_ISLNK(m) (((m) & S_IFMT) == S_IFLNK)
#define S_ISSOCK(m) (((m) & S_IFMT) == S_IFSOCK)
#define S_ISBLK(m) (((m) & S_IFMT) == S_IFBLK)
#ifndef S_ISUID
#define S_ISUID 04000
#endif
#ifndef S_ISGID
#define S_ISGID 02000
#endif
#ifndef S_ISVTX
#define S_ISVTX 01000
#endif
#undef S_IRWXU
#undef S_IRUSR
#undef S_IWUSR
#undef S_IXUSR
#undef S_IRWXG
#undef S_IRGRP
#undef S_IWGRP
#undef S_IXGRP
#undef S_IRWXO
#undef S_IROTH
#undef S_IWOTH
#undef S_IXOTH
#define S_IRWXU 0700
#define S_IRUSR 0400
#define S_IWUSR 0200
#define S_IXUSR 0100
#define S_IRWXG 0070
#define S_IRGRP 0040
#define S_IWGRP 0020
#define S_IXGRP 0010
#define S_IRWXO 0007
#define S_IROTH 0004
#define S_IWOTH 0002
#define S_IXOTH 0001

#ifndef O_NONBLOCK
#define O_NONBLOCK 0
#endif
#ifndef O_NOCTTY
#define O_NOCTTY 0
#endif
#ifndef EOPNOTSUPP
#define EOPNOTSUPP ENOSYS
#endif
#ifndef ENOTSUP
#define ENOTSUP ENOSYS
#endif
#ifndef ELOOP
#define ELOOP EMFILE
#endif
#ifndef ENAMETOOLONG
#define ENAMETOOLONG EINVAL
#endif
#ifndef ENOTDIR
#define ENOTDIR ENOENT
#endif

/* signals which exist only so that the code compiles */
#define SIGQUIT 101
#define SIGTSTP 102
#define SIGCHLD 103
#define SIGCONT 104
#define SIGHUP 105
#define SIGPIPE 106
#define SIGWINCH 107
#define SIGKILL 108
#define SIGALRM 109
#define SA_RESTART 0
#define SIG_BLOCK 0
#define SIG_UNBLOCK 1
#define SIG_SETMASK 2

#define WNOHANG 1
#define WUNTRACED 2
#undef WIFEXITED
#undef WEXITSTATUS
#undef WIFSTOPPED
#undef WIFSIGNALED
#undef WTERMSIG
#undef WSTOPSIG
#define WIFEXITED(s) 1
#define WEXITSTATUS(s) (s)
#define WIFSTOPPED(s) 0
#define WIFSIGNALED(s) 0
#define WTERMSIG(s) 0
#define WSTOPSIG(s) 0

#define CODESET 1

#ifndef O_ACCMODE
#define O_ACCMODE (O_RDONLY | O_WRONLY | O_RDWR)
#endif

typedef unsigned int major_t;
typedef unsigned int minor_t;
#undef major
#undef minor
#undef makedev
#define major(d) ((int) (((d) >> 8) & 0xff))
#define minor(d) ((int) ((d) & 0xff))
#define makedev(a,b) ((dev_t) ((((a) & 0xff) << 8) | ((b) & 0xff)))

/* ---- paths ---- */
/* the directory with the support files, as mc sees it */
const char *mcos2_data_dir (void);
const char *mcos2_home_dir (void);
const char *mcos2_tmp_dir (void);
/* any path -> native path in a rotating static buffer */
const char *mcos2_native (const char *path);
/* native or mixed path -> new string in Unix style; Unix paths stay as they are */
char *mcos2_to_unix (const char *path);
/* TRUE for D:, D:\DIR, \\SERVER and everything else with a backslash */
int mcos2_is_native (const char *path);
/* new string: a file name for a command line of the command processor */
char *mcos2_quote (const char *name, int force);

/* ---- processes ---- */
#define MCOS2_RUN_HIDDEN 1      /* no visible window, output is redirected */
#define MCOS2_RUN_PAUSE 2       /* let the user read the output if it is in a new window */
#define MCOS2_RUN_NOWAIT 4      /* do not wait for the end, if it is in a new window */
/* run a command line, NULL is an interactive command processor */
int mcos2_run (const char *cmd, int flags, const char *out, const char *err);
/* the same, for argument vectors with Unix style paths */
int mcos2_runv (const char *cmd, char *const argv[], int as_shell, int flags);
const char *mcos2_comspec (void);

/* ---- system ---- */
void mcos2_init (int *argc, char ***argv);
unsigned long mcos2_msec (void);
void mcos2_sleep (unsigned long ms);
int mcos2_codepage (void);
unsigned long mcos2_drives (void);
int mcos2_program_dir (char *buf, size_t n);
int mcos2_map_error (unsigned long rc);
int mcos2_copy_attrs (const char *from, const char *to);
int mcos2_diff (const char *opts, const char *file1, const char *file2, void *ops);
int mcos2_fsinfo (int drive, char *label, char *type, unsigned long long *total,
                  unsigned long long *avail);

/* ---- POSIX functions ---- */
int mcos2_stat (const char *path, struct mcos2_stat *st);
int mcos2_lstat (const char *path, struct mcos2_stat *st);
int mcos2_fstat (int fd, struct mcos2_stat *st);
int mcos2_close (int fd);
FILE *mcos2_fdopen (int fd, const char *mode);
int mcos2_open (const char *path, int flags, ...);
mcos2_off_t mcos2_lseek (int fd, mcos2_off_t off, int whence);
FILE *mcos2_fopen (const char *path, const char *mode);
int mcos2_access (const char *path, int mode);
int mcos2_unlink (const char *path);
int mcos2_rename (const char *from, const char *to);
int mcos2_mkdir (const char *path, mode_t mode);
int mcos2_rmdir (const char *path);
int mcos2_chdir (const char *path);
char *mcos2_getcwd (char *buf, size_t n);
int mcos2_chmod (const char *path, mode_t mode);
int mcos2_chown (const char *path, uid_t u, gid_t g);
int mcos2_utime (const char *path, const struct utimbuf *t);
int mcos2_ftruncate (int fd, mcos2_off_t n);
mcos2_DIR *mcos2_opendir (const char *path);
struct mcos2_dirent *mcos2_readdir (mcos2_DIR *d);
void mcos2_rewinddir (mcos2_DIR *d);
int mcos2_closedir (mcos2_DIR *d);
char *mcos2_realpath (const char *path, char *out);
FILE *mcos2_popen (const char *cmd, const char *mode);
int mcos2_pclose (FILE *f);
int mcos2_system (const char *cmd);
char *mcos2_getenv (const char *name);
sighandler_t mcos2_signal (int sig, sighandler_t h);
int mcos2_ctype (int c, int what);
int mcos2_tolower (int c);
int mcos2_toupper (int c);

int readlink (const char *path, char *buf, size_t n);
int symlink (const char *a, const char *b);
int link (const char *a, const char *b);
int mknod (const char *path, mode_t mode, dev_t dev);
int sigaction (int sig, const struct sigaction *act, struct sigaction *old);
int kill (pid_t pid, int sig);
pid_t fork (void);
pid_t getsid (pid_t pid);
pid_t waitpid (pid_t pid, int *status, int opt);
int select (int n, fd_set *r, fd_set *w, fd_set *e, struct timeval *t);
int gettimeofday (struct timeval *tv, void *tz);
int gethostname (char *buf, size_t n);
struct passwd *getpwuid (uid_t u);
struct passwd *getpwnam (const char *n);
struct passwd *getpwent (void);
void setpwent (void);
void endpwent (void);
struct group *getgrgid (gid_t g);
struct group *getgrnam (const char *n);
struct group *getgrent (void);
void setgrent (void);
void endgrent (void);
int getgroups (int n, gid_t *list);
char *nl_langinfo (int item);
#define getuid() ((uid_t) 0)
#define geteuid() ((uid_t) 0)
#define getgid() ((gid_t) 0)
#define getegid() ((gid_t) 0)
#define getppid() ((pid_t) 1)
#define sigemptyset(s) (*(s) = 0)
#define sigaddset(s,n) (*(s) |= 0, 0)

#ifndef MCOS2_NATIVE_API
#define off_t mcos2_off_t
#define stat mcos2_stat
#define lstat mcos2_lstat
#define fstat mcos2_fstat
#undef dirent
#define dirent mcos2_dirent
#define DIR mcos2_DIR
#define open mcos2_open
#undef close
#define close mcos2_close
#define lseek mcos2_lseek
#define fopen mcos2_fopen
#define fdopen mcos2_fdopen
#define access mcos2_access
#define unlink mcos2_unlink
#define remove mcos2_unlink
#define rename mcos2_rename
#define mkdir mcos2_mkdir
#define rmdir mcos2_rmdir
#define chdir mcos2_chdir
#define getcwd mcos2_getcwd
#define chmod mcos2_chmod
#define chown mcos2_chown
#define lchown mcos2_chown
#define utime mcos2_utime
#define ftruncate mcos2_ftruncate
#define opendir mcos2_opendir
#define readdir mcos2_readdir
#define rewinddir mcos2_rewinddir
#define closedir mcos2_closedir
#define realpath mcos2_realpath
#define popen mcos2_popen
#define pclose mcos2_pclose
#define system mcos2_system
#define getenv mcos2_getenv
#define signal mcos2_signal

/* the C library knows only ASCII letters, the codepage has more */
#undef isalpha
#undef isalnum
#undef isupper
#undef islower
#undef isprint
#undef isgraph
#undef ispunct
#undef isspace
#undef isdigit
#undef iscntrl
#undef isxdigit
#undef tolower
#undef toupper
#define isupper(c) mcos2_ctype ((c), 'u')
#define islower(c) mcos2_ctype ((c), 'l')
#define isalpha(c) mcos2_ctype ((c), 'a')
#define isdigit(c) mcos2_ctype ((c), 'd')
#define isalnum(c) mcos2_ctype ((c), 'n')
#define isprint(c) mcos2_ctype ((c), 'p')
#define isgraph(c) mcos2_ctype ((c), 'g')
#define ispunct(c) mcos2_ctype ((c), 't')
#define isspace(c) mcos2_ctype ((c), 's')
#define iscntrl(c) mcos2_ctype ((c), 'c')
#define isxdigit(c) mcos2_ctype ((c), 'x')
#define tolower mcos2_tolower
#define toupper mcos2_toupper
#endif /* !MCOS2_NATIVE_API */

#endif /* MCOS2_H */
