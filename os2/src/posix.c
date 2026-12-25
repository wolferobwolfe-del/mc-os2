/*
   POSIX functions for the OS/2 port of GNU Midnight Commander.
   Everything here goes through the Watcom run-time library, so the same code
   serves the Windows test build; system calls are in sys_os2.c.

   Copyright (C) 2026 The mc-os2 authors

   This file is part of the OS/2 port of the Midnight Commander, distributed
   under the terms of the GNU General Public License, version 3 or later.
 */
#define MCOS2_NATIVE_API
#include <config.h>
#include <glib.h>
#include <dos.h>
#include <share.h>
#include <limits.h>
#include "console.h"

/* POSIX gives "/" when the current "directory" is the list of drives */
static int at_root = 0;

/* ------------------------------------------------------------------- paths */

static int
is_sep (int c)
{
    return c == '/' || c == '\\';
}

/* "/c" or "/c/...": returns the upper case drive letter, or 0 */
static int
unix_drive (const char *p)
{
    if (p[0] == '/' && g_ascii_isalpha (p[1]) && (p[2] == '\0' || p[2] == '/'))
        return g_ascii_toupper (p[1]);
    return 0;
}

static int
is_unc (const char *p)
{
    return strncmp (p, "/unc", 4) == 0 && (p[4] == '\0' || p[4] == '/');
}

/* The list of drives and the empty top of the network tree do not exist for the system */
static int
is_virtual (const char *p)
{
    if (at_root && p[0] == '.' && (p[1] == '\0' || (is_sep (p[1]) && p[2] == '\0')))
        return 1;
    if (p[0] != '/')
        return 0;
    while (p[1] == '/')
        p++;
    return p[1] == '\0' || strcmp (p, "/unc") == 0 || strcmp (p, "/unc/") == 0
        || strcmp (p, "/.") == 0;
}

int
mcos2_is_native (const char *p)
{
    return (g_ascii_isalpha (p[0]) && p[1] == ':' && (p[2] == '\0' || is_sep (p[2])))
        || strchr (p, '\\') != NULL;
}

char *
mcos2_to_unix (const char *p)
{
    char *r, *q;

    if (g_ascii_isalpha (p[0]) && p[1] == ':')
    {
        r = g_strdup_printf ("/%c%s%s", g_ascii_tolower (p[0]),
                             p[2] == '\0' || is_sep (p[2]) ? "" : "/", p + 2);
        if (r[2] == '\\' || r[2] == '/')
            if (r[3] == '\0')
                r[2] = '\0';
    }
    else if (p[0] == '\\' && p[1] == '\\')
        r = g_strconcat ("/unc/", p + 2, NULL);
    else if (p[0] == '\\')
    {
        /* relative to the root of the current drive */
        char cwd[PATH_MAX];

        r = getcwd (cwd, sizeof (cwd)) != NULL && cwd[1] == ':'
            ? g_strdup_printf ("/%c%s", g_ascii_tolower (cwd[0]), p) : g_strdup (p);
    }
    else
        r = g_strdup (p);
    for (q = r; *q != '\0'; q++)
        if (*q == '\\')
            *q = '/';
    return r;
}

const char *
mcos2_native (const char *p)
{
    static char ring[8][PATH_MAX];
    static int next = 0;
    char *b = ring[next = (next + 1) & 7], *q;
    size_t n;
    int d;

    while (p[0] == '/' && p[1] == '/')
        p++;
    d = unix_drive (p);
    if (strcmp (p, "/dev/null") == 0)
        return "NUL";
    if (d != 0)
        g_snprintf (b, PATH_MAX, "%c:%s", d, p[2] == '\0' ? "\\" : p + 2);
    else if (is_unc (p))
        g_snprintf (b, PATH_MAX, "\\\\%s", p[4] == '/' ? p + 5 : "");
    else if (at_root && p[0] != '/' && !(g_ascii_isalpha (p[0]) && p[1] == ':'))
    {
        /* a name in the list of drives */
        while (p[0] == '.' && is_sep (p[1]))
            p += 2;
        if (g_ascii_isalpha (p[0]) && (p[1] == '\0' || is_sep (p[1])))
            g_snprintf (b, PATH_MAX, "%c:%s", g_ascii_toupper (p[0]), p[1] == '\0' ? "\\" : p + 1);
        else
            g_snprintf (b, PATH_MAX, "\\\\?missing?\\%s", p);
    }
    else
        g_strlcpy (b, p, PATH_MAX);
    for (q = b; *q != '\0'; q++)
        if (*q == '/')
            *q = '\\';
    /* the system does not like a trailing backslash, except in C:\ */
    n = strlen (b);
    while (n > 1 && b[n - 1] == '\\' && b[n - 2] != ':' && b[n - 2] != '\\')
        b[--n] = '\0';
    return b;
}

char *
mcos2_quote (const char *name, int force)
{
    const char *n = name[0] == '/' ? mcos2_native (name) : name, *p;
    GString *s;
    gboolean q = force && *n == '\0';

    for (p = n; *p != '\0' && !q; p++)
        q = strchr (" &|<>()^,;=+[]{}'`!", *p) != NULL;
    s = g_string_new (q ? "\"" : "");
    for (p = n; *p != '\0'; p++)
        g_string_append_c (s, *p == '/' ? '\\' : *p);
    if (q)
        g_string_append_c (s, '"');
    return g_string_free (s, FALSE);
}

static char *
from_env (const char *name)
{
    const char *e = getenv (name);

    return e != NULL && *e != '\0' ? mcos2_to_unix (e) : NULL;
}

static void
strip_slash (char *p)
{
    size_t n = strlen (p);

    while (n > 1 && p[n - 1] == '/')
        p[--n] = '\0';
}

const char *
mcos2_data_dir (void)
{
    static char *d = NULL;

    if (d == NULL)
    {
        char b[PATH_MAX];

        d = from_env ("MC_DATADIR");
        if (d == NULL)
        {
            char *t;

            if (!mcos2_program_dir (b, sizeof (b)))
                strcpy (b, ".");
            t = mcos2_to_unix (b);
            strip_slash (t);
            d = g_strconcat (t, "/share", NULL);
            g_free (t);
        }
        strip_slash (d);
    }
    return d;
}

const char *
mcos2_home_dir (void)
{
    static char *d = NULL;

    if (d == NULL)
    {
        d = from_env ("MC_HOME");
        if (d == NULL)
            d = from_env ("HOME");
        if (d == NULL || d[0] != '/')
        {
            char b[PATH_MAX];

            /* no home directory: keep the settings with the program */
            g_free (d);
            if (!mcos2_program_dir (b, sizeof (b)))
                g_strlcpy (b, "C:\\", sizeof (b));
            d = mcos2_to_unix (b);
        }
        strip_slash (d);
    }
    return d;
}

const char *
mcos2_tmp_dir (void)
{
    static char *d = NULL;
    static const char *const vars[] = { "TMPDIR", "TMP", "TEMP" };
    int i;

    for (i = 0; d == NULL && i < 3; i++)
    {
        struct mcos2_stat st;

        d = from_env (vars[i]);
        if (d != NULL)
        {
            strip_slash (d);
            if (d[0] != '/' || mcos2_stat (d, &st) != 0 || !S_ISDIR (st.st_mode))
            {
                g_free (d);
                d = NULL;
            }
        }
    }
    if (d == NULL)
        d = g_strdup (mcos2_home_dir ());
    return d;
}

/* ------------------------------------------------------------------- files */

static int
is_program (const char *name)
{
    const char *e = strrchr (name, '.');

    return e != NULL && (stricmp (e, ".exe") == 0 || stricmp (e, ".com") == 0
                         || stricmp (e, ".cmd") == 0 || stricmp (e, ".bat") == 0);
}

/* mc compares inodes to tell whether two names are the same file, so derive
   one from the full name, ignoring case as the file systems do */
static unsigned long
name_inode (const char *native)
{
    char full[PATH_MAX];
    const char *p;
    unsigned long h = 2166136261UL;

    if (_fullpath (full, native, sizeof (full)) == NULL)
        g_strlcpy (full, native, sizeof (full));
    for (p = full; *p != '\0'; p++)
        h = (h ^ (unsigned long) (mcos2_toupper ((unsigned char) *p) & 0xFF)) * 16777619UL;
    return h == 0 ? 1 : h;
}

/* Drives have no date: show when mc was started */
static time_t
start_time (void)
{
    static time_t t = 0;

    if (t == 0)
        t = time (NULL);
    return t;
}

static void
virtual_dir (struct mcos2_stat *st, unsigned long ino)
{
    memset (st, 0, sizeof (*st));
    st->st_mode = S_IFDIR | 0755;
    st->st_nlink = 2;
    st->st_ino = ino;
    st->st_atime = st->st_mtime = st->st_ctime = start_time ();
    st->st_blksize = 4096;
}

static void
from_native (const struct _stati64 *s, struct mcos2_stat *st)
{
    memset (st, 0, sizeof (*st));
    st->st_dev = s->st_dev + 1;
    st->st_mode = (mode_t) ((s->st_mode & S_IFMT) | 0444);
    if ((s->st_mode & 0222) != 0)
        st->st_mode |= 0200;
    st->st_nlink = 1;
    st->st_size = S_ISDIR (s->st_mode) ? 0 : s->st_size;
    st->st_atime = s->st_atime;
    st->st_mtime = s->st_mtime;
    st->st_ctime = s->st_ctime;
    /* FAT keeps only one time stamp */
    if (st->st_atime == 0 || st->st_atime == (time_t) -1)
        st->st_atime = st->st_mtime;
    if (st->st_ctime == 0 || st->st_ctime == (time_t) -1)
        st->st_ctime = st->st_mtime;
    st->st_blksize = 4096;
    st->st_blocks = (st->st_size + 511) / 512;
}

int
mcos2_stat (const char *path, struct mcos2_stat *st)
{
    struct _stati64 s;
    const char *n;

    if (*path == '\0')
    {
        errno = ENOENT;
        return -1;
    }
    if (is_virtual (path))
    {
        virtual_dir (st, 1);
        return 0;
    }
    n = mcos2_native (path);
    if (n[1] == ':' && n[2] == '\\' && n[3] == '\0')
    {
        /* do not spin up floppies and CDs just to list the drives */
        if (((mcos2_drives () >> (n[0] - 'A')) & 1) == 0)
        {
            errno = ENOENT;
            return -1;
        }
        virtual_dir (st, name_inode (n));
        st->st_dev = n[0] - 'A' + 1;
        return 0;
    }
    if (_stati64 (n, &s) != 0)
        return -1;
    from_native (&s, st);
    st->st_ino = name_inode (n);
    if (S_ISDIR (st->st_mode))
        st->st_mode = S_IFDIR | 0755;
    else if (S_ISREG (st->st_mode) && is_program (n))
        st->st_mode |= 0111;
    return 0;
}

int
mcos2_lstat (const char *path, struct mcos2_stat *st)
{
    return mcos2_stat (path, st);
}

/* The native names of files opened with mcos2_open () */
static char *open_names[256];

static void
remember_name (int fd, const char *native)
{
    if (fd < 0 || fd >= (int) G_N_ELEMENTS (open_names))
        return;
    g_free (open_names[fd]);
    open_names[fd] = native != NULL ? g_strdup (native) : NULL;
}

int
mcos2_close (int fd)
{
    remember_name (fd, NULL);
    return close (fd);
}

/* The run-time library accepts only the mode which matches the translation of the handle */
FILE *
mcos2_fdopen (int fd, const char *mode)
{
    gboolean text = strchr (mode, 't') != NULL;
    char m[4] = "";

    setmode (fd, text ? O_TEXT : O_BINARY);
    m[0] = mode[0];
    m[1] = text ? 't' : 'b';
    if (strchr (mode, '+') != NULL)
        m[2] = '+';
    return fdopen (fd, m);
}

int
mcos2_fstat (int fd, struct mcos2_stat *st)
{
    struct _stati64 s, t;

    if (_fstati64 (fd, &s) != 0)
        return -1;
    from_native (&s, st);
    if (S_ISREG (st->st_mode))
    {
        /* The run-time library reports how the handle was opened instead of the attributes
           of the file. Ask for these by name, if this is still the same file. */
        const char *n = fd < (int) G_N_ELEMENTS (open_names) ? open_names[fd] : NULL;

        st->st_mode |= 0200;
        if (n != NULL && _stati64 (n, &t) == 0 && t.st_size == s.st_size)
        {
            if ((t.st_mode & 0222) == 0)
                st->st_mode &= ~0222;
            if (is_program (n))
                st->st_mode |= 0111;
            st->st_ino = name_inode (n);
            st->st_atime = t.st_atime;
            st->st_mtime = t.st_mtime;
        }
    }
    return 0;
}

int
mcos2_open (const char *path, int flags, ...)
{
    int mode = 0666;
    va_list ap;

    if ((flags & O_CREAT) != 0)
    {
        va_start (ap, flags);
        mode = va_arg (ap, int);
        va_end (ap);
        /* a new file which is read-only could not be written at all */
        mode |= S_IREAD | S_IWRITE;
    }
    if (is_virtual (path))
    {
        errno = EACCES;
        return -1;
    }
    if ((flags & O_TEXT) == 0)
        flags |= O_BINARY;
    {
        const char *n = mcos2_native (path);
        int fd = sopen (n, flags | O_NOINHERIT, SH_DENYNO, mode);

        remember_name (fd, n);
        return fd;
    }
}

mcos2_off_t
mcos2_lseek (int fd, mcos2_off_t off, int whence)
{
    return _lseeki64 (fd, off, whence);
}

FILE *
mcos2_fopen (const char *path, const char *mode)
{
    char m[8];

    g_strlcpy (m, mode, sizeof (m) - 1);
    /* files are read as text to accept CR LF, but are written with plain LF */
    if (strpbrk (m, "wa") != NULL && strpbrk (m, "bt") == NULL)
        strcat (m, "b");
    return fopen (mcos2_native (path), m);
}

int
mcos2_access (const char *path, int mode)
{
    struct mcos2_stat st;

    if (mcos2_stat (path, &st) != 0)
        return -1;
    if (((mode & W_OK) != 0 && (st.st_mode & 0200) == 0)
        || ((mode & X_OK) != 0 && (st.st_mode & 0111) == 0))
    {
        errno = EACCES;
        return -1;
    }
    return 0;
}

int
mcos2_unlink (const char *path)
{
    return unlink (mcos2_native (path));
}

int
mcos2_rename (const char *from, const char *to)
{
    const char *a = mcos2_native (from), *b = mcos2_native (to);
    struct _stati64 s, d;

    if (_stati64 (a, &s) != 0)
        return -1;
    if (g_ascii_isalpha (a[0]) && a[1] == ':' && g_ascii_isalpha (b[0]) && b[1] == ':'
        && g_ascii_toupper (a[0]) != g_ascii_toupper (b[0]))
    {
        errno = EXDEV;
        return -1;
    }
    /* POSIX replaces the target, the system refuses to */
    if (name_inode (a) != name_inode (b) && _stati64 (b, &d) == 0)
    {
        char bak[PATH_MAX];
        const char *name;

        if (S_ISDIR (d.st_mode))
        {
            if (!S_ISDIR (s.st_mode))
            {
                errno = EISDIR;
                return -1;
            }
            if (rmdir (b) != 0)
                return -1;
            return rename (a, b);
        }
        /* move the old file aside first, so that it survives a failure */
        g_strlcpy (bak, b, sizeof (bak) - 13);
        name = strrchr (bak, '\\');
        bak[name != NULL ? name - bak + 1 : b[1] == ':' ? 2 : 0] = '\0';
        g_snprintf (bak + strlen (bak), 13, "mc%06lx.old", (mcos2_msec () >> 4) & 0xFFFFFFUL);
        if (rename (b, bak) != 0)
            return -1;
        if (rename (a, b) != 0)
        {
            int e = errno;

            rename (bak, b);
            errno = e;
            return -1;
        }
        unlink (bak);
        return 0;
    }
    return rename (a, b);
}

int
mcos2_mkdir (const char *path, mode_t mode)
{
    struct mcos2_stat st;

    (void) mode;
    if (mcos2_stat (path, &st) == 0)
    {
        errno = EEXIST;
        return -1;
    }
    return mkdir (mcos2_native (path));
}

int
mcos2_rmdir (const char *path)
{
    const char *n = mcos2_native (path);

    if (rmdir (n) == 0)
        return 0;
    if (errno == EACCES)
    {
        /* tell "not empty" from "not allowed": mc handles the former itself */
        mcos2_DIR *d = mcos2_opendir (path);
        struct mcos2_dirent *e;

        errno = EACCES;
        if (d != NULL)
        {
            while ((e = mcos2_readdir (d)) != NULL)
                if (strcmp (e->d_name, ".") != 0 && strcmp (e->d_name, "..") != 0)
                    break;
            mcos2_closedir (d);
            errno = e != NULL ? ENOTEMPTY : EACCES;
        }
    }
    return -1;
}

int
mcos2_chdir (const char *path)
{
    const char *n;
    unsigned total;

    if (is_virtual (path))
    {
        at_root = 1;
        return 0;
    }
    n = mcos2_native (path);
    if (chdir (n) != 0)
        return -1;
    if (n[1] == ':')
        _dos_setdrive ((unsigned) (g_ascii_toupper (n[0]) - 'A' + 1), &total);
    at_root = 0;
    return 0;
}

char *
mcos2_getcwd (char *buf, size_t n)
{
    char b[PATH_MAX], *u;

    if (at_root)
        strcpy (b, "/");
    else
    {
        if (getcwd (b, sizeof (b)) == NULL)
            return NULL;
        u = mcos2_to_unix (b);
        g_strlcpy (b, u, sizeof (b));
        g_free (u);
    }
    if (strlen (b) + 1 > n)
    {
        errno = ERANGE;
        return NULL;
    }
    return strcpy (buf, b);
}

int
mcos2_chmod (const char *path, mode_t mode)
{
    struct mcos2_stat st;

    if (mcos2_stat (path, &st) != 0)
        return -1;
    /* directories have no usable permissions, and only one bit exists for files */
    if (S_ISDIR (st.st_mode) || ((st.st_mode ^ mode) & 0200) == 0)
        return 0;
    return chmod (mcos2_native (path), (mode & 0200) != 0 ? S_IREAD | S_IWRITE : S_IREAD);
}

int
mcos2_chown (const char *path, uid_t u, gid_t g)
{
    (void) path;
    (void) u;
    (void) g;
    return 0;                   /* no owners: everything belongs to the user */
}

int
mcos2_utime (const char *path, const struct utimbuf *t)
{
    struct mcos2_stat st;

    if (utime (mcos2_native (path), (struct utimbuf *) t) == 0)
        return 0;
    /* the library cannot do it for directories; that is no reason to fail a copy */
    return mcos2_stat (path, &st) == 0 && S_ISDIR (st.st_mode) ? 0 : -1;
}

int
mcos2_ftruncate (int fd, mcos2_off_t n)
{
    if (n > LONG_MAX)
    {
        errno = EINVAL;
        return -1;
    }
    return chsize (fd, (long) n);
}

/* ------------------------------------------------------------- directories */

struct mcos2_dir
{
    GPtrArray *names;
    guint next;
    struct mcos2_dirent e;
};

mcos2_DIR *
mcos2_opendir (const char *path)
{
    mcos2_DIR *d;
    GPtrArray *a = g_ptr_array_new_with_free_func (g_free);

    if (is_virtual (path))
    {
        const char *p = path;

        g_ptr_array_add (a, g_strdup ("."));
        g_ptr_array_add (a, g_strdup (".."));
        if (!is_unc (p))
        {
            unsigned long m = mcos2_drives ();
            int i;

            for (i = 0; i < 26; i++)
                if (((m >> i) & 1) != 0)
                    g_ptr_array_add (a, g_strdup_printf ("%c", 'a' + i));
        }
    }
    else
    {
        struct _finddatai64_t f;
        const char *n = mcos2_native (path);
        size_t l = strlen (n);
        char *mask = g_strconcat (n, l > 0 && n[l - 1] == '\\' ? "*" : "\\*", NULL);
        __w_intptr_t h;
        gboolean dot = FALSE;

        errno = 0;
        h = _findfirsti64 (mask, &f);
        g_free (mask);
        if (h == -1)
        {
            int e = errno;
            struct _stati64 s;
            unsigned long total;

            /* an empty root directory has not even "." */
            total = l == 3 && n[1] == ':' ? (unsigned long) (_stati64 (n, &s) == 0) : 0;
            if (total == 0)
            {
                g_ptr_array_free (a, TRUE);
                errno = e == 0 ? ENOENT : e;
                return NULL;
            }
        }
        else
        {
            do
            {
                if (strcmp (f.name, ".") == 0)
                    dot = TRUE;
                g_ptr_array_add (a, g_strdup (f.name));
            }
            while (_findnexti64 (h, &f) == 0);
            _findclose (h);
        }
        if (!dot)
        {
            /* roots of drives: ".." leads to the list of drives */
            g_ptr_array_insert (a, 0, g_strdup (".."));
            g_ptr_array_insert (a, 0, g_strdup ("."));
        }
    }
    d = g_new0 (mcos2_DIR, 1);
    d->names = a;
    return d;
}

struct mcos2_dirent *
mcos2_readdir (mcos2_DIR *d)
{
    if (d->next >= d->names->len)
        return NULL;
    g_strlcpy (d->e.d_name, (char *) g_ptr_array_index (d->names, d->next), sizeof (d->e.d_name));
    d->e.d_ino = ++d->next;
    return &d->e;
}

void
mcos2_rewinddir (mcos2_DIR *d)
{
    d->next = 0;
}

int
mcos2_closedir (mcos2_DIR *d)
{
    g_ptr_array_free (d->names, TRUE);
    g_free (d);
    return 0;
}

char *
mcos2_realpath (const char *path, char *out)
{
    char b[PATH_MAX], *u;
    struct mcos2_stat st;

    if (mcos2_stat (path, &st) != 0)
        return NULL;
    if (is_virtual (path))
        u = g_strdup (is_unc (path) ? "/unc" : "/");
    else
    {
        if (_fullpath (b, mcos2_native (path), sizeof (b)) == NULL)
            return NULL;
        u = mcos2_to_unix (b);
    }
    if (out == NULL)
        out = (char *) g_malloc (PATH_MAX);
    g_strlcpy (out, u, PATH_MAX);
    g_free (u);
    return out;
}

/* --------------------------------------------------------------- processes */

const char *
mcos2_comspec (void)
{
    const char *c = getenv ("OS2_SHELL");

    if (c == NULL || *c == '\0')
        c = getenv ("COMSPEC");
    return c == NULL || *c == '\0' ? "CMD.EXE" : c;
}

/* mc starts its scripts as "/bin/sh /c/tmp/x.cmd" */
static char *
native_command (const char *cmd)
{
    while (*cmd == ' ')
        cmd++;
    if (strncmp (cmd, "/bin/sh ", 8) == 0)
    {
        char *q = mcos2_quote (cmd + 8, FALSE), *r = g_strconcat (q[0] == '"' ? "@" : "", q, NULL);

        g_free (q);
        return r;
    }
    if (unix_drive (cmd) != 0 || (cmd[0] == '/' && g_ascii_isalpha (cmd[1]) && cmd[2] == '/'))
    {
        gsize n = strcspn (cmd, " ");
        char *prog = g_strndup (cmd, n), *q = mcos2_quote (prog, FALSE);
        char *r = g_strconcat (q[0] == '"' ? "@" : "", q, cmd + n, NULL);

        g_free (prog);
        g_free (q);
        return r;
    }
    /* a leading quote would make the command processor strip the outer quotes */
    return g_strconcat (cmd[0] == '"' ? "@" : "", cmd, NULL);
}

int
mcos2_run (const char *cmd, int flags, const char *out, const char *err)
{
    char *c = cmd != NULL && *cmd != '\0' ? native_command (cmd) : NULL;
    int r;

    r = con_run (c, flags, out != NULL ? mcos2_native (out) : NULL,
                 err != NULL ? mcos2_native (err) : NULL);
    g_free (c);
    return r;
}

int
mcos2_runv (const char *cmd, char *const argv[], int as_shell, int flags)
{
    GString *s = g_string_new ("");
    int r;

    if (as_shell)
    {
        if (argv != NULL && argv[0] != NULL)
            g_string_append (s, argv[0]);
    }
    else
    {
        char *q = cmd != NULL && cmd[0] == '/' ? mcos2_quote (cmd, FALSE) : g_strdup (cmd);

        g_string_append (s, q);
        g_free (q);
        for (; argv != NULL && *argv != NULL; argv++)
        {
            q = mcos2_quote (*argv, TRUE);
            g_string_append_c (s, ' ');
            g_string_append (s, q);
            g_free (q);
        }
    }
    r = mcos2_run (s->str, flags, NULL, NULL);
    g_string_free (s, TRUE);
    /* the command processor reports a missing command this way */
    return r;
}

int
mcos2_system (const char *cmd)
{
    return mcos2_run (cmd, 0, NULL, NULL);
}

/* Pipes go through temporary files: this works the same way for a text mode
   and for a Presentation Manager parent */
typedef struct Pipe
{
    FILE *f;
    char *name;
    char *cmd;                  /* writing: started by pclose() */
    int status;
    struct Pipe *next;
} Pipe;
static Pipe *pipes = NULL;

FILE *
mcos2_popen (const char *cmd, const char *mode)
{
    Pipe *p = g_new0 (Pipe, 1);
    int fd;

    p->name = g_strconcat (mcos2_tmp_dir (), "/mcXXXXXX.tmp", NULL);
    fd = g_mkstemp (p->name);
    if (fd < 0)
        goto fail;
    close (fd);
    if (*mode == 'w')
    {
        p->cmd = g_strdup (cmd);
        p->f = fopen (mcos2_native (p->name), "wb");
    }
    else
    {
        p->status = mcos2_run (cmd, MCOS2_RUN_HIDDEN, p->name, "/dev/null");
        p->f = p->status < 0 ? NULL : fopen (mcos2_native (p->name), "rb");
    }
    if (p->f == NULL)
        goto fail;
    p->next = pipes;
    pipes = p;
    return p->f;
  fail:
    if (fd >= 0)
        mcos2_unlink (p->name);
    g_free (p->cmd);
    g_free (p->name);
    g_free (p);
    return NULL;
}

int
mcos2_pclose (FILE *f)
{
    Pipe **pp = &pipes, *p;
    int r;

    while (*pp != NULL && (*pp)->f != f)
        pp = &(*pp)->next;
    if (*pp == NULL)
        return -1;
    p = *pp;
    *pp = p->next;
    fclose (f);
    r = p->status;
    if (p->cmd != NULL)
    {
        char *c = g_strdup_printf ("%s <%s", p->cmd, mcos2_native (p->name));

        r = mcos2_run (c, MCOS2_RUN_HIDDEN, "/dev/null", "/dev/null");
        g_free (c);
    }
    mcos2_unlink (p->name);
    g_free (p->cmd);
    g_free (p->name);
    g_free (p);
    return r;
}

/* ------------------------------------------------ environment and characters */

char *
mcos2_getenv (const char *name)
{
    static char *shell = NULL;

    /* these hold paths: give them in the form mc expects */
    if (strcmp (name, "HOME") == 0)
        return (char *) mcos2_home_dir ();
    if (strcmp (name, "SHELL") == 0)
    {
        if (shell == NULL)
            shell = mcos2_to_unix (mcos2_comspec ());
        return shell;
    }
    return getenv (name);
}

static unsigned char kind[256];
static unsigned char low[256], up[256];
static int have_tables = 0;

#define K_ALPHA 1
#define K_UPPER 2
#define K_LOWER 4
#define K_PRINT 8
#define K_PUNCT 16

static void
build_tables (void)
{
    char cp[16];
    GIConv to, from;
    int i;

    have_tables = 1;
    g_snprintf (cp, sizeof (cp), "CP%d", mcos2_codepage ());
    to = g_iconv_open (cp, "UTF-8");
    from = g_iconv_open ("UTF-8", cp);
    for (i = 0; i < 256; i++)
    {
        gunichar u = (gunichar) i;

        low[i] = up[i] = (unsigned char) i;
        if (i < 128)
        {
            low[i] = (unsigned char) g_ascii_tolower ((gchar) i);
            up[i] = (unsigned char) g_ascii_toupper ((gchar) i);
        }
        else
        {
            gchar c = (gchar) i, b[8], *in = &c, *out = b;
            gsize il = 1, ol = 7;
            int k;

            if (from == (GIConv) -1 || g_iconv (from, &in, &il, &out, &ol) != 0)
            {
                /* the console can show it, whatever it is */
                kind[i] = K_PRINT;
                continue;
            }
            *out = '\0';
            u = g_utf8_get_char (b);
            for (k = 0; k < 2 && to != (GIConv) -1; k++)
            {
                gunichar v = k == 0 ? g_unichar_tolower (u) : g_unichar_toupper (u);
                gchar o[4], *op = o;

                in = b;
                il = (gsize) g_unichar_to_utf8 (v, b);
                ol = 3;
                if (g_iconv (to, &in, &il, &op, &ol) == 0)
                    (k == 0 ? low : up)[i] = (unsigned char) o[0];
            }
        }
        kind[i] = (unsigned char) ((g_unichar_isalpha (u) ? K_ALPHA : 0)
                                   | (g_unichar_type (u) == G_UNICODE_UPPERCASE_LETTER ? K_UPPER : 0)
                                   | (g_unichar_type (u) == G_UNICODE_LOWERCASE_LETTER ? K_LOWER : 0)
                                   | (g_unichar_isprint (u) || i >= 160 ? K_PRINT : 0)
                                   | (g_unichar_ispunct (u) ? K_PUNCT : 0));
    }
    if (to != (GIConv) -1)
        g_iconv_close (to);
    if (from != (GIConv) -1)
        g_iconv_close (from);
}

int
mcos2_ctype (int c, int what)
{
    int k;

    if (!have_tables)
        build_tables ();
    if (c < -128 || c > 255 || c == EOF)
        return 0;
    c &= 0xFF;
    k = kind[c];
    switch (what)
    {
    case 'a': return (k & K_ALPHA) != 0;
    case 'u': return (k & K_UPPER) != 0;
    case 'l': return (k & K_LOWER) != 0;
    case 'd': return c >= '0' && c <= '9';
    case 'n': return (k & K_ALPHA) != 0 || (c >= '0' && c <= '9');
    case 'p': return (k & K_PRINT) != 0;
    case 'g': return (k & K_PRINT) != 0 && c != ' ';
    case 't': return (k & K_PUNCT) != 0;
    case 's': return c == ' ' || (c >= 9 && c <= 13);
    case 'c': return c < 32 || c == 127;
    case 'x': return g_ascii_isxdigit (c);
    default: return 0;
    }
}

int
mcos2_tolower (int c)
{
    if (!have_tables)
        build_tables ();
    return c < 0 || c > 255 ? c : low[c];
}

int
mcos2_toupper (int c)
{
    if (!have_tables)
        build_tables ();
    return c < 0 || c > 255 ? c : up[c];
}

/* ------------------------------------------------------- things we have not */

char *
nl_langinfo (int item)
{
    static char cp[16];
    const char *force = getenv ("MC_CODEPAGE");

    (void) item;
    if (force != NULL && *force != '\0')
        g_strlcpy (cp, force, sizeof (cp));
    else
        g_snprintf (cp, sizeof (cp), "CP%d", mcos2_codepage ());
    return cp;
}

int
readlink (const char *path, char *buf, size_t n)
{
    (void) path;
    (void) buf;
    (void) n;
    errno = EINVAL;             /* not a symbolic link */
    return -1;
}

int
symlink (const char *a, const char *b)
{
    (void) a;
    (void) b;
    errno = ENOSYS;
    return -1;
}

int
link (const char *a, const char *b)
{
    return symlink (a, b);
}

int
mknod (const char *path, mode_t mode, dev_t dev)
{
    (void) path;
    (void) mode;
    (void) dev;
    errno = ENOSYS;
    return -1;
}

static sighandler_t int_handler = SIG_DFL;

sighandler_t
mcos2_signal (int sig, sighandler_t h)
{
    sighandler_t old = SIG_DFL;

    if (sig == SIGINT)
    {
        old = int_handler;
        int_handler = h;
        signal (SIGINT, h);
        signal (SIGBREAK, h);
    }
    return old;
}

int
sigaction (int sig, const struct sigaction *act, struct sigaction *old)
{
    if (old != NULL)
    {
        memset (old, 0, sizeof (*old));
        old->sa_handler = sig == SIGINT ? int_handler : SIG_DFL;
    }
    if (act != NULL)
        mcos2_signal (sig, act->sa_handler);
    return 0;
}

int
kill (pid_t pid, int sig)
{
    (void) pid;
    if (sig == SIGTSTP)
    {
        /* "suspend" is a command processor on top of mc */
        mcos2_run (NULL, 0, NULL, NULL);
        return 0;
    }
    errno = ENOSYS;
    return -1;
}

pid_t
fork (void)
{
    errno = ENOSYS;
    return -1;
}

pid_t
waitpid (pid_t pid, int *status, int opt)
{
    (void) pid;
    (void) status;
    (void) opt;
    errno = ECHILD;
    return -1;
}

int
select (int n, fd_set *r, fd_set *w, fd_set *e, struct timeval *t)
{
    (void) n;
    if (t != NULL)
        mcos2_sleep ((unsigned long) (t->tv_sec * 1000 + t->tv_usec / 1000));
    if (r != NULL)
        FD_ZERO (r);
    if (w != NULL)
        FD_ZERO (w);
    if (e != NULL)
        FD_ZERO (e);
    return 0;
}

int
gettimeofday (struct timeval *tv, void *tz)
{
    (void) tz;
    tv->tv_sec = (long) time (NULL);
    tv->tv_usec = 0;
    return 0;
}

int
gethostname (char *buf, size_t n)
{
    g_strlcpy (buf, g_get_host_name (), n);
    return 0;
}

static struct passwd *
the_user (void)
{
    static struct passwd p;

    p.pw_name = (char *) g_get_user_name ();
    p.pw_passwd = p.pw_gecos = (char *) "";
    p.pw_dir = (char *) mcos2_home_dir ();
    p.pw_shell = (char *) mcos2_comspec ();
    return &p;
}

static struct group *
the_group (void)
{
    static struct group g;
    static char *none[1] = { NULL };

    g.gr_name = (char *) "users";
    g.gr_passwd = (char *) "";
    g.gr_mem = none;
    return &g;
}

static int pw_done = 0, gr_done = 0;

struct passwd *getpwuid (uid_t u) { return u == 0 ? the_user () : NULL; }
struct passwd *getpwnam (const char *n) { return strcmp (n, the_user ()->pw_name) == 0 ? the_user () : NULL; }
struct passwd *getpwent (void) { return pw_done++ == 0 ? the_user () : NULL; }
void setpwent (void) { pw_done = 0; }
void endpwent (void) { pw_done = 0; }
struct group *getgrgid (gid_t g) { return g == 0 ? the_group () : NULL; }
struct group *getgrnam (const char *n) { return strcmp (n, "users") == 0 ? the_group () : NULL; }
struct group *getgrent (void) { return gr_done++ == 0 ? the_group () : NULL; }
void setgrent (void) { gr_done = 0; }
void endgrent (void) { gr_done = 0; }

int
getgroups (int n, gid_t *list)
{
    if (n > 0)
        list[0] = 0;
    return 1;
}

/* ----------------------------------------------------------------- startup */

void
mcos2_init (int *argc, char ***argv)
{
    int i;
    char **v;
    char *base;
    gboolean files = FALSE;

    if (*argc > 1 && strcmp ((*argv)[1], "--diff") == 0)
    {
        /* there are no links to mc, so that the name of the program cannot select this */
        static char name[] = "mcdiff";

        (*argv)++;
        (*argc)--;
        (*argv)[0] = name;
    }
    v = g_new0 (char *, *argc + 1);

    if (getenv ("TERM") == NULL)
        setenv ("TERM", "os2", 1);
    for (i = 0; i < *argc; i++)
    {
        char *a = (*argv)[i];

        /* arguments are given the native way */
        if (i != 0 && a[0] == '-' && !files)
        {
            files = strcmp (a, "--") == 0;
            v[i] = g_strdup (a);
        }
        else
            v[i] = mcos2_is_native (a) ? mcos2_to_unix (a) : g_strdup (a);
    }
    /* mc looks at its name to choose between mc, mcedit, mcview and mcdiff */
    base = strrchr (v[0], '/');
    for (base = base != NULL ? base + 1 : v[0]; *base != '\0'; base++)
        *base = g_ascii_tolower (*base);
    *argv = v;
}

/* ------------------------------------------------------- checked arithmetic */

int
mcos2_ckd (int op, long long a, long long b, void *r, int size, int is_signed)
{
    unsigned long long ua = (unsigned long long) a, ub = (unsigned long long) b, u;
    long long s;
    int bad;

    u = op == '+' ? ua + ub : op == '-' ? ua - ub : ua * ub;
    s = (long long) u;
    if (is_signed)
    {
        if (op == '+')
            bad = (a >= 0) == (b >= 0) && (s >= 0) != (a >= 0);
        else if (op == '-')
            bad = (a >= 0) != (b >= 0) && (s >= 0) != (a >= 0);
        else
            /* the first test keeps the division from trapping */
            bad = a != 0 && ((a == -1 && s == b && b < -LLONG_MAX) || (a != -1 && s / a != b));
        if (size == 4)
            bad |= s != (long) s;
    }
    else
    {
        bad = op == '+' ? u < ua : op == '-' ? ub > ua : ua != 0 && u / ua != ub;
        if (size == 4)
            bad |= (u >> 32) != 0;
    }
    if (size == 4)
        *(unsigned long *) r = (unsigned long) u;
    else
        *(unsigned long long *) r = u;
    return bad;
}

/* there are no sessions in the sense of Unix */
pid_t
getsid (pid_t pid)
{
    (void) pid;
    return -1;
}
