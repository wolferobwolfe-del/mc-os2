/*
   Minimal GLib-compatible API for the OS/2 port of GNU Midnight Commander:
   files, directories, environment, time and shell quoting.

   Copyright (C) 2026 The mc-os2 authors

   This file is part of the OS/2 port of the Midnight Commander, distributed
   under the terms of the GNU General Public License, version 3 or later.
 */
#include <config.h>
#include <glib.h>

#define FILE_ERROR g_quark_from_static_string ("g-file-error-quark")

static void
set_file_error (GError **err, const gchar *what, const gchar *name)
{
    int e = errno;

    g_set_error (err, FILE_ERROR, e, "Failed to %s file '%s': %s", what, name, strerror (e));
}

/* ------------------------------------------------------------------- files */

struct GDir_
{
    DIR *d;
};

GDir *
g_dir_open (const gchar *path, guint flags, GError **err)
{
    DIR *d = opendir (path);
    GDir *r;

    (void) flags;
    if (d == NULL)
    {
        set_file_error (err, "open", path);
        return NULL;
    }
    r = g_new (GDir, 1);
    r->d = d;
    return r;
}

const gchar *
g_dir_read_name (GDir *d)
{
    struct dirent *e;

    while ((e = readdir (d->d)) != NULL)
        if (strcmp (e->d_name, ".") != 0 && strcmp (e->d_name, "..") != 0)
            return e->d_name;
    return NULL;
}

void
g_dir_close (GDir *d)
{
    closedir (d->d);
    g_free (d);
}

gboolean
g_file_test (const gchar *name, GFileTest t)
{
    struct stat st;

    if (stat (name, &st) != 0)
        return FALSE;
    return (t & G_FILE_TEST_EXISTS) != 0
        || ((t & G_FILE_TEST_IS_REGULAR) != 0 && S_ISREG (st.st_mode))
        || ((t & G_FILE_TEST_IS_DIR) != 0 && S_ISDIR (st.st_mode))
        || ((t & G_FILE_TEST_IS_EXECUTABLE) != 0 && (st.st_mode & S_IXUSR) != 0);
}

gboolean
g_file_get_contents (const gchar *name, gchar **data, gsize *len, GError **err)
{
    int fd = open (name, O_RDONLY | O_BINARY);
    struct stat st;
    gsize got = 0, cap;
    gchar *b;
    int r;

    *data = NULL;
    if (len != NULL)
        *len = 0;
    if (fd < 0)
    {
        set_file_error (err, "open", name);
        return FALSE;
    }
    cap = fstat (fd, &st) == 0 && st.st_size > 0 && st.st_size < 0x20000000 ? (gsize) st.st_size : 0;
    cap += 1024;
    b = (gchar *) g_malloc (cap + 1);
    while ((r = (int) read (fd, b + got, cap - got)) > 0)
    {
        got += (gsize) r;
        if (got == cap)
        {
            cap *= 2;
            b = (gchar *) g_realloc (b, cap + 1);
        }
    }
    if (r < 0)
    {
        set_file_error (err, "read", name);
        g_free (b);
        close (fd);
        return FALSE;
    }
    close (fd);
    b[got] = '\0';
    *data = b;
    if (len != NULL)
        *len = got;
    return TRUE;
}

gboolean
g_file_set_contents (const gchar *name, const gchar *data, gssize len, GError **err)
{
    gsize n = len < 0 ? strlen (data) : (gsize) len;
    gchar *tmp = g_strconcat (name, ".XXXXXX", NULL);
    int fd = g_mkstemp (tmp);
    gboolean ok;

    /* short names only (FAT): write in place */
    if (fd < 0)
    {
        g_free (tmp);
        tmp = NULL;
        fd = open (name, O_WRONLY | O_CREAT | O_TRUNC | O_BINARY, 0600);
    }
    if (fd < 0)
    {
        set_file_error (err, "create", name);
        return FALSE;
    }
    ok = (gsize) write (fd, data, n) == n;
    if (close (fd) != 0)
        ok = FALSE;
    if (ok && tmp != NULL)
        ok = rename (tmp, name) == 0;
    if (!ok)
    {
        set_file_error (err, "write", name);
        if (tmp != NULL)
            unlink (tmp);
    }
    g_free (tmp);
    return ok;
}

gint
g_mkdir_with_parents (const gchar *path, gint mode)
{
    gchar *p, *s = g_strdup (path);
    struct stat st;
    int r = 0;

    for (p = s + 1; r == 0; p++)
        if (*p == '/' || *p == '\0')
        {
            gchar c = *p;

            *p = '\0';
            if (stat (s, &st) != 0)
                r = mkdir (s, (mode_t) mode);
            else if (!S_ISDIR (st.st_mode))
            {
                errno = ENOTDIR;
                r = -1;
            }
            *p = c;
            if (c == '\0')
                break;
        }
    g_free (s);
    return r;
}

static gboolean
fill_template (gchar *t, int round)
{
    static const gchar letters[] = "abcdefghijklmnopqrstuvwxyz0123456789";
    static guint32 seed = 0;
    gchar *x = g_strrstr (t, "XXXXXX");
    int i;

    if (round == 0 && x == NULL)
    {
        errno = EINVAL;
        return FALSE;
    }
    if (seed == 0)
        seed = (guint32) g_get_monotonic_time () ^ ((guint32) getpid () << 16);
    for (i = 0; i < 6; i++)
    {
        seed = seed * 1103515245U + 12345U;
        x[i] = letters[(seed >> 16) % (sizeof (letters) - 1)];
    }
    return TRUE;
}

gint
g_mkstemp (gchar *tmpl)
{
    int i, fd = -1;
    gchar *t = NULL;

    for (i = 0; i < 100 && fd < 0; i++)
    {
        g_free (t);
        t = g_strdup (tmpl);
        if (!fill_template (t, 0))
            break;
        fd = open (t, O_RDWR | O_CREAT | O_EXCL | O_BINARY, 0600);
        if (fd < 0 && errno != EEXIST)
            break;
    }
    if (fd >= 0)
        strcpy (tmpl, t);
    g_free (t);
    return fd;
}

gchar *
g_mkdtemp (gchar *tmpl)
{
    int i;

    for (i = 0; i < 100; i++)
    {
        gchar *t = g_strdup (tmpl);
        int r = -1;

        if (fill_template (t, 0))
            r = mkdir (t, 0700);
        if (r == 0)
            strcpy (tmpl, t);
        g_free (t);
        if (r == 0)
            return tmpl;
        if (errno != EEXIST)
            break;
    }
    return NULL;
}

/* ------------------------------------------------------------------- paths */

static gchar *
build_pathv (const gchar *sep, const gchar *first, va_list ap)
{
    GString *r = g_string_new ("");
    const gchar *p = first;
    gsize sl = strlen (sep);
    gboolean started = FALSE;

    while (p != NULL)
    {
        const gchar *next = va_arg (ap, const gchar *);

        if (*p != '\0')
        {
            gsize n;

            if (started)
            {
                /* exactly one separator between the elements */
                while (sl != 0 && strncmp (p, sep, sl) == 0)
                    p += sl;
                while (sl != 0 && r->len >= sl && strcmp (r->str + r->len - sl, sep) == 0)
                    g_string_truncate (r, r->len - sl);
                g_string_append (r, sep);
            }
            n = strlen (p);
            g_string_append_len (r, p, (gssize) n);
            started = TRUE;
        }
        p = next;
    }
    return g_string_free (r, FALSE);
}

gchar *
g_build_path (const gchar *sep, const gchar *first, ...)
{
    gchar *r;
    va_list ap;

    va_start (ap, first);
    r = build_pathv (sep, first, ap);
    va_end (ap);
    return r;
}

gchar *
g_build_filename (const gchar *first, ...)
{
    gchar *r;
    va_list ap;

    va_start (ap, first);
    r = build_pathv ("/", first, ap);
    va_end (ap);
    return r;
}

gchar *
g_path_get_basename (const gchar *p)
{
    gsize e, b;

    if (*p == '\0')
        return g_strdup (".");
    for (e = strlen (p); e > 0 && p[e - 1] == '/'; e--)
        ;
    if (e == 0)
        return g_strdup ("/");
    for (b = e; b > 0 && p[b - 1] != '/'; b--)
        ;
    return g_strndup (p + b, e - b);
}

gchar *
g_path_get_dirname (const gchar *p)
{
    const gchar *b = strrchr (p, '/');

    if (b == NULL)
        return g_strdup (".");
    while (b > p && *b == '/')
        b--;
    return g_strndup (p, (gsize) (b - p) + 1);
}

gboolean
g_path_is_absolute (const gchar *p)
{
    return *p == '/';
}

const gchar *
g_path_skip_root (const gchar *p)
{
    if (*p != '/')
        return NULL;
    while (*p == '/')
        p++;
    return p;
}

gchar *
g_get_current_dir (void)
{
    gchar b[MAXPATHLEN];

    return g_strdup (getcwd (b, sizeof (b)) != NULL ? b : "/");
}

const gchar *g_get_home_dir (void) { return mcos2_home_dir (); }
const gchar *g_get_tmp_dir (void) { return mcos2_tmp_dir (); }

const gchar *
g_get_user_name (void)
{
    const gchar *u = getenv ("USER");

    return u != NULL && *u != '\0' ? u : "user";
}

const gchar *
g_get_host_name (void)
{
    const gchar *h = getenv ("HOSTNAME");

    return h != NULL && *h != '\0' ? h : "localhost";
}

static const gchar *
user_dir (const gchar *var, const gchar *def, gchar **cache)
{
    if (*cache == NULL)
    {
        const gchar *e = getenv (var);

        *cache = e != NULL && *e != '\0' ? mcos2_to_unix (e)
            : g_build_filename (g_get_home_dir (), def, NULL);
    }
    return *cache;
}

/* FAT cannot store names with a leading dot, so these do not have one */
const gchar *
g_get_user_config_dir (void)
{
    static gchar *d = NULL;

    return user_dir ("XDG_CONFIG_HOME", "config", &d);
}

const gchar *
g_get_user_data_dir (void)
{
    static gchar *d = NULL;

    return user_dir ("XDG_DATA_HOME", "data", &d);
}

const gchar *
g_get_user_cache_dir (void)
{
    static gchar *d = NULL;

    return user_dir ("XDG_CACHE_HOME", "cache", &d);
}

/* ------------------------------------------------------- environment, time */

const gchar *
g_getenv (const gchar *n)
{
    return getenv (n);
}

gboolean
g_setenv (const gchar *n, const gchar *v, gboolean overwrite)
{
    return setenv (n, v, overwrite) == 0;
}

void
g_unsetenv (const gchar *n)
{
    unsetenv (n);
}

gint64
g_get_monotonic_time (void)
{
    static guint32 last = 0;
    static gint64 high = 0;
    guint32 t = mcos2_msec ();

    if (t < last)
        high += (gint64) 1 << 32;
    last = t;
    return (high + t) * 1000;
}

gint64
g_get_real_time (void)
{
    return (gint64) time (NULL) * G_USEC_PER_SEC;
}

/* ------------------------------------------------------------------- shell */

/* The quoting which the OS/2 command processor understands */
gchar *
g_shell_quote (const gchar *s)
{
    return mcos2_quote (s, TRUE);
}

gboolean
g_shell_parse_argv (const gchar *cmd, gint *argc, gchar ***argv, GError **err)
{
    GPtrArray *a = g_ptr_array_new ();

    while (*cmd != '\0')
    {
        GString *w;
        gboolean q = FALSE;

        while (g_ascii_isspace (*cmd))
            cmd++;
        if (*cmd == '\0')
            break;
        w = g_string_new ("");
        for (; *cmd != '\0' && (q || !g_ascii_isspace (*cmd)); cmd++)
            if (*cmd == '"')
                q = !q;
            else
                g_string_append_c (w, *cmd);
        g_ptr_array_add (a, g_string_free (w, FALSE));
    }
    if (a->len == 0)
    {
        g_ptr_array_free (a, TRUE);
        g_set_error (err, g_quark_from_static_string ("g-shell-error-quark"), 1,
                     "Text was empty (or contained only whitespace)");
        return FALSE;
    }
    if (argc != NULL)
        *argc = (gint) a->len;
    g_ptr_array_add (a, NULL);
    *argv = (gchar **) g_ptr_array_free (a, FALSE);
    return TRUE;
}

gchar *
g_uri_escape_string (const gchar *s, const gchar *allowed, gboolean utf8)
{
    GString *r = g_string_new ("");

    (void) utf8;
    for (; *s != '\0'; s++)
        if (g_ascii_isalnum (*s) || strchr ("-._~", *s) != NULL
            || (allowed != NULL && strchr (allowed, *s) != NULL))
            g_string_append_c (r, *s);
        else
            g_string_append_printf (r, "%%%02X", (guint) (guchar) *s);
    return g_string_free (r, FALSE);
}
