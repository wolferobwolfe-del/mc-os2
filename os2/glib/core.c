/*
   Minimal GLib-compatible API for the OS/2 port of GNU Midnight Commander:
   memory, errors, strings, arrays, lists, queues, hash tables and trees.

   Copyright (C) 2026 The mc-os2 authors

   This file is part of the OS/2 port of the Midnight Commander, distributed
   under the terms of the GNU General Public License, version 3 or later.
 */
#include <config.h>
#include <ctype.h>
#include <glib.h>

const unsigned int glib_major_version = GLIB_MAJOR_VERSION;
const unsigned int glib_minor_version = GLIB_MINOR_VERSION;
const unsigned int glib_micro_version = GLIB_MICRO_VERSION;

void
g_assertion_failed (const char *file, int line, const char *expr)
{
    fprintf (stderr, "\nmc: %s:%d: assertion failed: %s\n", file, line, expr);
    fflush (stderr);
    abort ();
}

/* ------------------------------------------------------------------ memory */

static void
out_of_memory (gsize n)
{
    fprintf (stderr, "\nmc: out of memory allocating %u bytes\n", (unsigned) n);
    abort ();
}

gpointer
g_try_malloc (gsize n)
{
    return n == 0 ? NULL : malloc (n);
}

gpointer
g_try_malloc0 (gsize n)
{
    return n == 0 ? NULL : calloc (1, n);
}

gpointer
g_try_realloc (gpointer p, gsize n)
{
    if (n == 0)
    {
        free (p);
        return NULL;
    }
    return p == NULL ? malloc (n) : realloc (p, n);
}

gpointer
g_malloc (gsize n)
{
    gpointer p = g_try_malloc (n);

    if (p == NULL && n != 0)
        out_of_memory (n);
    return p;
}

gpointer
g_malloc0 (gsize n)
{
    gpointer p = g_try_malloc0 (n);

    if (p == NULL && n != 0)
        out_of_memory (n);
    return p;
}

gpointer
g_realloc (gpointer p, gsize n)
{
    p = g_try_realloc (p, n);
    if (p == NULL && n != 0)
        out_of_memory (n);
    return p;
}

void
g_free (gpointer p)
{
    if (p != NULL)
        free (p);
}

gpointer
g_memdup2 (gconstpointer p, gsize n)
{
    gpointer r;

    if (p == NULL || n == 0)
        return NULL;
    r = g_malloc (n);
    memcpy (r, p, n);
    return r;
}

gpointer
g_memdup (gconstpointer p, guint n)
{
    return g_memdup2 (p, n);
}

/* ------------------------------------------------------------------ errors */

static GHashTable *quarks = NULL;
static GQuark last_quark = 0;

GQuark
g_quark_from_static_string (const gchar *s)
{
    gpointer q;

    if (s == NULL)
        return 0;
    if (quarks == NULL)
        quarks = g_hash_table_new (g_str_hash, g_str_equal);
    q = g_hash_table_lookup (quarks, s);
    if (q == NULL)
    {
        q = GUINT_TO_POINTER (++last_quark);
        g_hash_table_insert (quarks, g_strdup (s), q);
    }
    return GPOINTER_TO_UINT (q);
}

const gchar *
g_intern_string (const gchar *s)
{
    static GHashTable *interned = NULL;
    gchar *r;

    if (s == NULL)
        return NULL;
    if (interned == NULL)
        interned = g_hash_table_new (g_str_hash, g_str_equal);
    r = (gchar *) g_hash_table_lookup (interned, s);
    if (r == NULL)
    {
        r = g_strdup (s);
        g_hash_table_insert (interned, r, r);
    }
    return r;
}

GError *
g_error_new_valist (GQuark domain, gint code, const gchar *fmt, va_list ap)
{
    GError *e = g_new (GError, 1);

    e->domain = domain;
    e->code = code;
    e->message = g_strdup_vprintf (fmt, ap);
    return e;
}

GError *
g_error_new (GQuark domain, gint code, const gchar *fmt, ...)
{
    GError *e;
    va_list ap;

    va_start (ap, fmt);
    e = g_error_new_valist (domain, code, fmt, ap);
    va_end (ap);
    return e;
}

void
g_error_free (GError *e)
{
    if (e != NULL)
    {
        g_free (e->message);
        g_free (e);
    }
}

void
g_clear_error (GError **e)
{
    if (e != NULL && *e != NULL)
    {
        g_error_free (*e);
        *e = NULL;
    }
}

GError *
g_error_copy (const GError *e)
{
    GError *r = g_new (GError, 1);

    r->domain = e->domain;
    r->code = e->code;
    r->message = g_strdup (e->message);
    return r;
}

void
g_set_error (GError **e, GQuark domain, gint code, const gchar *fmt, ...)
{
    va_list ap;

    if (e == NULL || *e != NULL)
        return;
    va_start (ap, fmt);
    *e = g_error_new_valist (domain, code, fmt, ap);
    va_end (ap);
}

void
g_propagate_error (GError **dest, GError *src)
{
    if (dest != NULL && *dest == NULL)
        *dest = src;
    else
        g_error_free (src);
}

/* ----------------------------------------------------------------- strings */

gchar *
g_strdup (const gchar *s)
{
    return s == NULL ? NULL : (gchar *) g_memdup2 (s, strlen (s) + 1);
}

gchar *
g_strndup (const gchar *s, gsize n)
{
    gchar *r;
    gsize l;

    if (s == NULL)
        return NULL;
    for (l = 0; l < n && s[l] != '\0'; l++)
        ;
    r = (gchar *) g_malloc (l + 1);
    memcpy (r, s, l);
    r[l] = '\0';
    return r;
}

gchar *
g_strnfill (gsize n, gchar c)
{
    gchar *r = (gchar *) g_malloc (n + 1);

    memset (r, c, n);
    r[n] = '\0';
    return r;
}

gint
g_vsnprintf (gchar *buf, gulong n, const gchar *fmt, va_list ap)
{
    char dummy[1];

    if (n == 0)
        return vsnprintf (dummy, 0, fmt, ap);
    return vsnprintf (buf, n, fmt, ap);
}

gint
g_snprintf (gchar *buf, gulong n, const gchar *fmt, ...)
{
    gint r;
    va_list ap;

    va_start (ap, fmt);
    r = g_vsnprintf (buf, n, fmt, ap);
    va_end (ap);
    return r;
}

gchar *
g_strdup_vprintf (const gchar *fmt, va_list ap)
{
    va_list ap2;
    gint n;
    gchar *r;

    va_copy (ap2, ap);
    n = g_vsnprintf (NULL, 0, fmt, ap2);
    va_end (ap2);
    if (n < 0)
        n = 0;
    r = (gchar *) g_malloc ((gsize) n + 1);
    r[0] = '\0';
    g_vsnprintf (r, (gulong) n + 1, fmt, ap);
    return r;
}

gchar *
g_strdup_printf (const gchar *fmt, ...)
{
    gchar *r;
    va_list ap;

    va_start (ap, fmt);
    r = g_strdup_vprintf (fmt, ap);
    va_end (ap);
    return r;
}

gchar *
g_strconcat (const gchar *s, ...)
{
    GString *r;
    const gchar *p;
    va_list ap;

    if (s == NULL)
        return NULL;
    r = g_string_new (s);
    va_start (ap, s);
    while ((p = va_arg (ap, const gchar *)) != NULL)
          g_string_append (r, p);
    va_end (ap);
    return g_string_free (r, FALSE);
}

gchar *
g_strjoinv (const gchar *sep, gchar **v)
{
    GString *r = g_string_new ("");
    int i;

    for (i = 0; v[i] != NULL; i++)
    {
        if (i != 0 && sep != NULL)
            g_string_append (r, sep);
        g_string_append (r, v[i]);
    }
    return g_string_free (r, FALSE);
}

gsize
g_strlcpy (gchar *d, const gchar *s, gsize n)
{
    gsize l = strlen (s);

    if (n != 0)
    {
        gsize c = l < n ? l : n - 1;

        memmove (d, s, c);
        d[c] = '\0';
    }
    return l;
}

static gchar **
steal_strv (GPtrArray *a)
{
    g_ptr_array_add (a, NULL);
    return (gchar **) g_ptr_array_free (a, FALSE);
}

gchar **
g_strsplit (const gchar *s, const gchar *delim, gint max)
{
    GPtrArray *a = g_ptr_array_new ();
    gsize dl = strlen (delim);
    const gchar *p;

    if (max < 1)
        max = INT_MAX;
    if (*s != '\0')
    {
        while (--max > 0 && (p = strstr (s, delim)) != NULL)
        {
            g_ptr_array_add (a, g_strndup (s, (gsize) (p - s)));
            s = p + dl;
        }
        g_ptr_array_add (a, g_strdup (s));
    }
    return steal_strv (a);
}

gchar **
g_strsplit_set (const gchar *s, const gchar *delims, gint max)
{
    GPtrArray *a = g_ptr_array_new ();

    if (max < 1)
        max = INT_MAX;
    if (*s != '\0')
    {
        while (--max > 0)
        {
            gsize n = strcspn (s, delims);

            if (s[n] == '\0')
                break;
            g_ptr_array_add (a, g_strndup (s, n));
            s += n + 1;
        }
        g_ptr_array_add (a, g_strdup (s));
    }
    return steal_strv (a);
}

void
g_strfreev (gchar **v)
{
    gchar **p;

    if (v == NULL)
        return;
    for (p = v; *p != NULL; p++)
        g_free (*p);
    g_free (v);
}

guint
g_strv_length (gchar **v)
{
    guint n = 0;

    while (v[n] != NULL)
        n++;
    return n;
}

gchar **
g_strdupv (gchar **v)
{
    guint i, n;
    gchar **r;

    if (v == NULL)
        return NULL;
    n = g_strv_length (v);
    r = g_new (gchar *, n + 1);
    for (i = 0; i < n; i++)
        r[i] = g_strdup (v[i]);
    r[n] = NULL;
    return r;
}

gchar *
g_strchug (gchar *s)
{
    gchar *p = s;

    while (g_ascii_isspace (*p))
        p++;
    memmove (s, p, strlen (p) + 1);
    return s;
}

gchar *
g_strchomp (gchar *s)
{
    gsize n = strlen (s);

    while (n > 0 && g_ascii_isspace (s[n - 1]))
        s[--n] = '\0';
    return s;
}

static gsize
bounded_len (const gchar *s, gssize len)
{
    gsize n;

    if (len < 0)
        return strlen (s);
    for (n = 0; n < (gsize) len && s[n] != '\0'; n++)
        ;
    return n;
}

gchar *
g_strstr_len (const gchar *h, gssize len, const gchar *n)
{
    gsize hl, nl = strlen (n), i;

    if (len < 0)
        return strstr (h, n);
    hl = bounded_len (h, len);
    if (nl > hl)
        return NULL;
    for (i = 0; i <= hl - nl; i++)
        if (memcmp (h + i, n, nl) == 0)
            return (gchar *) h + i;
    return NULL;
}

gchar *
g_strrstr_len (const gchar *h, gssize len, const gchar *n)
{
    gsize hl = bounded_len (h, len), nl = strlen (n), i;

    if (nl > hl)
        return NULL;
    for (i = hl - nl + 1; i > 0; i--)
        if (memcmp (h + i - 1, n, nl) == 0)
            return (gchar *) h + i - 1;
    return NULL;
}

gchar *
g_strrstr (const gchar *h, const gchar *n)
{
    return g_strrstr_len (h, -1, n);
}

gboolean
g_str_has_prefix (const gchar *s, const gchar *p)
{
    return strncmp (s, p, strlen (p)) == 0;
}

gboolean
g_str_has_suffix (const gchar *s, const gchar *p)
{
    gsize sl = strlen (s), pl = strlen (p);

    return sl >= pl && strcmp (s + sl - pl, p) == 0;
}

const gchar *
g_strerror (gint e)
{
    return strerror (e);
}

gint
g_strcmp0 (const gchar *a, const gchar *b)
{
    if (a == NULL)
        return b == NULL ? 0 : -1;
    return b == NULL ? 1 : strcmp (a, b);
}

/* GLib takes a gchar, so callers pass signed values: only 0..127 is ASCII */
#define A(c) ((c) & 0xff)
gboolean g_ascii_isdigit (int c) { return A (c) >= '0' && A (c) <= '9'; }
gboolean g_ascii_islower (int c) { return A (c) >= 'a' && A (c) <= 'z'; }
gboolean g_ascii_isupper (int c) { return A (c) >= 'A' && A (c) <= 'Z'; }
gboolean g_ascii_isalpha (int c) { return g_ascii_islower (c) || g_ascii_isupper (c); }
gboolean g_ascii_isalnum (int c) { return g_ascii_isalpha (c) || g_ascii_isdigit (c); }
gboolean g_ascii_iscntrl (int c) { return A (c) < 32 || A (c) == 127; }
gboolean g_ascii_isgraph (int c) { return A (c) > 32 && A (c) < 127; }
gboolean g_ascii_isprint (int c) { return A (c) >= 32 && A (c) < 127; }
gboolean g_ascii_ispunct (int c) { return g_ascii_isgraph (c) && !g_ascii_isalnum (c); }
gboolean
g_ascii_isspace (int c)
{
    c = A (c);
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}
gchar g_ascii_tolower (gchar c) { return g_ascii_isupper (c) ? (gchar) (c + 32) : c; }
gchar g_ascii_toupper (gchar c) { return g_ascii_islower (c) ? (gchar) (c - 32) : c; }
gint g_ascii_digit_value (gchar c) { return g_ascii_isdigit (c) ? c - '0' : -1; }
gint
g_ascii_xdigit_value (gchar c)
{
    if (g_ascii_isdigit (c))
        return c - '0';
    c = g_ascii_tolower (c);
    return c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}
gboolean g_ascii_isxdigit (int c) { return g_ascii_xdigit_value ((gchar) c) >= 0; }

gint
g_ascii_strncasecmp (const gchar *a, const gchar *b, gsize n)
{
    for (; n > 0; a++, b++, n--)
    {
        int x = (guchar) g_ascii_tolower (*a), y = (guchar) g_ascii_tolower (*b);

        if (x != y)
            return x - y;
        if (x == 0)
            break;
    }
    return 0;
}

gint
g_ascii_strcasecmp (const gchar *a, const gchar *b)
{
    return g_ascii_strncasecmp (a, b, G_MAXSIZE);
}

gchar *
g_ascii_strdown (const gchar *s, gssize len)
{
    gchar *r = g_strndup (s, len < 0 ? strlen (s) : (gsize) len), *p;

    for (p = r; *p != '\0'; p++)
        *p = g_ascii_tolower (*p);
    return r;
}

gchar *
g_ascii_strup (const gchar *s, gssize len)
{
    gchar *r = g_strndup (s, len < 0 ? strlen (s) : (gsize) len), *p;

    for (p = r; *p != '\0'; p++)
        *p = g_ascii_toupper (*p);
    return r;
}

gint64
g_ascii_strtoll (const gchar *s, gchar **end, guint base)
{
    return strtoll (s, end, (int) base);
}

guint64
g_ascii_strtoull (const gchar *s, gchar **end, guint base)
{
    return strtoull (s, end, (int) base);
}

/* ----------------------------------------------------------------- GString */

static void
string_need (GString *s, gsize extra)
{
    gsize want = s->len + extra + 1;

    if (want > s->allocated_len)
    {
        gsize n = s->allocated_len < 16 ? 16 : s->allocated_len;

        while (n < want)
            n *= 2;
        s->str = (gchar *) g_realloc (s->str, n);
        s->allocated_len = n;
    }
}

GString *
g_string_sized_new (gsize n)
{
    GString *s = g_new0 (GString, 1);

    string_need (s, n);
    s->str[0] = '\0';
    return s;
}

GString *
g_string_new_len (const gchar *v, gssize len)
{
    GString *s;

    if (len < 0)
        len = (gssize) strlen (v);
    s = g_string_sized_new ((gsize) len);
    return v == NULL ? s : g_string_append_len (s, v, len);
}

GString *
g_string_new (const gchar *v)
{
    return v == NULL ? g_string_sized_new (2) : g_string_new_len (v, -1);
}

gchar *
g_string_free (GString *s, gboolean free_segment)
{
    gchar *r;

    if (s == NULL)
        return NULL;
    r = s->str;
    g_free (s);
    if (free_segment)
    {
        g_free (r);
        r = NULL;
    }
    return r;
}

GString *
g_string_truncate (GString *s, gsize len)
{
    if (len < s->len)
        s->len = len;
    s->str[s->len] = '\0';
    return s;
}

GString *
g_string_set_size (GString *s, gsize len)
{
    if (len > s->len)
        string_need (s, len - s->len);
    s->len = len;
    s->str[len] = '\0';
    return s;
}

GString *
g_string_insert_len (GString *s, gssize pos, const gchar *v, gssize len)
{
    gsize p, n = len < 0 ? strlen (v) : (gsize) len;
    gchar *tmp = NULL;

    if (n == 0)
        return s;
    p = pos < 0 ? s->len : (gsize) pos;
    if (p > s->len)
        return s;
    /* the source may be part of the string itself */
    if (v >= s->str && v <= s->str + s->len)
        v = tmp = (gchar *) g_memdup2 (v, n);
    string_need (s, n);
    memmove (s->str + p + n, s->str + p, s->len - p);
    memcpy (s->str + p, v, n);
    s->len += n;
    s->str[s->len] = '\0';
    g_free (tmp);
    return s;
}

GString *g_string_insert (GString *s, gssize pos, const gchar *v) { return g_string_insert_len (s, pos, v, -1); }
GString *g_string_insert_c (GString *s, gssize pos, gchar c) { return g_string_insert_len (s, pos, &c, 1); }
GString *g_string_append (GString *s, const gchar *v) { return g_string_insert_len (s, -1, v, -1); }
GString *g_string_append_len (GString *s, const gchar *v, gssize n) { return g_string_insert_len (s, -1, v, n); }
GString *g_string_prepend (GString *s, const gchar *v) { return g_string_insert_len (s, 0, v, -1); }
GString *g_string_prepend_c (GString *s, gchar c) { return g_string_insert_len (s, 0, &c, 1); }
GString *g_string_prepend_len (GString *s, const gchar *v, gssize n) { return g_string_insert_len (s, 0, v, n); }

GString *
g_string_append_c (GString *s, gchar c)
{
    string_need (s, 1);
    s->str[s->len++] = c;
    s->str[s->len] = '\0';
    return s;
}

GString *
g_string_append_unichar (GString *s, gunichar c)
{
    gchar b[8];

    return g_string_append_len (s, b, g_unichar_to_utf8 (c, b));
}

GString *
g_string_assign (GString *s, const gchar *v)
{
    if (v != s->str)
    {
        g_string_truncate (s, 0);
        g_string_append (s, v);
    }
    return s;
}

GString *
g_string_overwrite_len (GString *s, gsize pos, const gchar *v, gssize len)
{
    gsize n = len < 0 ? strlen (v) : (gsize) len;

    if (pos > s->len)
        return s;
    if (pos + n > s->len)
        g_string_set_size (s, pos + n);
    memcpy (s->str + pos, v, n);
    return s;
}

GString *
g_string_erase (GString *s, gssize pos, gssize len)
{
    gsize p = (gsize) pos, n;

    if (p > s->len)
        return s;
    n = len < 0 ? s->len - p : MIN ((gsize) len, s->len - p);
    memmove (s->str + p, s->str + p + n, s->len - p - n + 1);
    s->len -= n;
    return s;
}

gboolean
g_string_equal (const GString *a, const GString *b)
{
    return a->len == b->len && memcmp (a->str, b->str, a->len) == 0;
}

void
g_string_append_vprintf (GString *s, const gchar *fmt, va_list ap)
{
    gchar *t = g_strdup_vprintf (fmt, ap);

    g_string_append (s, t);
    g_free (t);
}

void
g_string_vprintf (GString *s, const gchar *fmt, va_list ap)
{
    gchar *t = g_strdup_vprintf (fmt, ap);

    g_string_assign (s, t);
    g_free (t);
}

void
g_string_append_printf (GString *s, const gchar *fmt, ...)
{
    va_list ap;

    va_start (ap, fmt);
    g_string_append_vprintf (s, fmt, ap);
    va_end (ap);
}

void
g_string_printf (GString *s, const gchar *fmt, ...)
{
    va_list ap;

    va_start (ap, fmt);
    g_string_vprintf (s, fmt, ap);
    va_end (ap);
}

/* ------------------------------------------------------------------ GArray */

typedef struct
{
    gchar *data;                /* the first two members must match GArray */
    guint len;
    guint cap;
    guint elt;
    gboolean zero_term;
    gboolean clear;
    GDestroyNotify free_func;
} RArray;

static void
array_need (RArray *a, guint extra)
{
    guint want = a->len + extra + (a->zero_term ? 1 : 0);

    if (want > a->cap)
    {
        guint n = a->cap < 8 ? 8 : a->cap;

        while (n < want)
            n *= 2;
        a->data = (gchar *) g_realloc (a->data, (gsize) n * a->elt);
        if (a->clear)
            memset (a->data + (gsize) a->cap * a->elt, 0, (gsize) (n - a->cap) * a->elt);
        a->cap = n;
    }
}

static void
array_term (RArray *a)
{
    if (a->zero_term)
        memset (a->data + (gsize) a->len * a->elt, 0, a->elt);
}

GArray *
g_array_sized_new (gboolean zero_term, gboolean clear, guint elt, guint n)
{
    RArray *a = g_new0 (RArray, 1);

    a->elt = elt;
    a->zero_term = zero_term;
    a->clear = clear;
    if (n != 0 || zero_term)
    {
        array_need (a, n);
        array_term (a);
    }
    return (GArray *) a;
}

GArray *
g_array_new (gboolean zero_term, gboolean clear, guint elt)
{
    return g_array_sized_new (zero_term, clear, elt, 0);
}

static void
array_free_elts (RArray *a, guint from, guint n)
{
    guint i;

    if (a->free_func != NULL)
        for (i = from; i < from + n; i++)
            a->free_func (a->data + (gsize) i * a->elt);
}

gchar *
g_array_free (GArray *ga, gboolean free_segment)
{
    RArray *a = (RArray *) ga;
    gchar *d;

    if (a == NULL)
        return NULL;
    d = a->data;
    if (free_segment)
    {
        array_free_elts (a, 0, a->len);
        g_free (d);
        d = NULL;
    }
    g_free (a);
    return d;
}

GArray *
g_array_insert_vals (GArray *ga, guint pos, gconstpointer v, guint n)
{
    RArray *a = (RArray *) ga;
    gchar *p;

    if (n == 0)
        return ga;
    if (pos > a->len)
        g_array_set_size (ga, pos);
    array_need (a, n);
    p = a->data + (gsize) pos * a->elt;
    memmove (p + (gsize) n * a->elt, p, (gsize) (a->len - pos) * a->elt);
    memcpy (p, v, (gsize) n * a->elt);
    a->len += n;
    array_term (a);
    return ga;
}

GArray *
g_array_append_vals (GArray *a, gconstpointer v, guint n)
{
    return g_array_insert_vals (a, a->len, v, n);
}

GArray *
g_array_set_size (GArray *ga, guint n)
{
    RArray *a = (RArray *) ga;

    if (n > a->len)
    {
        array_need (a, n - a->len);
        if (a->clear)
            memset (a->data + (gsize) a->len * a->elt, 0, (gsize) (n - a->len) * a->elt);
    }
    else
        array_free_elts (a, n, a->len - n);
    a->len = n;
    if (a->data != NULL)
        array_term (a);
    return ga;
}

GArray *
g_array_remove_index (GArray *ga, guint i)
{
    RArray *a = (RArray *) ga;
    gchar *p = a->data + (gsize) i * a->elt;

    if (i >= a->len)
        return ga;
    array_free_elts (a, i, 1);
    memmove (p, p + a->elt, (gsize) (a->len - i - 1) * a->elt);
    a->len--;
    array_term (a);
    return ga;
}

void
g_array_set_clear_func (GArray *a, GDestroyNotify f)
{
    ((RArray *) a)->free_func = f;
}

/* Stable merge sort: GLib guarantees stability, qsort() does not */
static void
merge_sort (gchar *b, gchar *t, guint n, guint w, GCompareFunc f)
{
    guint m = n / 2, i = 0, j = m, k = 0;

    if (n < 2)
        return;
    merge_sort (b, t, m, w, f);
    merge_sort (b + (gsize) m * w, t, n - m, w, f);
    while (i < m && j < n)
    {
        guint *src = f (b + (gsize) i * w, b + (gsize) j * w) <= 0 ? &i : &j;

        memcpy (t + (gsize) k++ * w, b + (gsize) *src * w, w);
        (*src)++;
    }
    memcpy (t + (gsize) k * w, b + (gsize) i * w, (gsize) (m - i) * w);
    k += m - i;
    memcpy (b, t, (gsize) k * w);
}

static void
stable_sort (gpointer base, guint n, guint w, GCompareFunc f)
{
    gchar *t;

    if (n < 2)
        return;
    t = (gchar *) g_malloc ((gsize) n * w);
    merge_sort ((gchar *) base, t, n, w, f);
    g_free (t);
}

void
g_array_sort (GArray *a, GCompareFunc f)
{
    stable_sort (a->data, a->len, ((RArray *) a)->elt, f);
}

/* --------------------------------------------------------------- GPtrArray */

typedef struct
{
    gpointer *pdata;            /* the first two members must match GPtrArray */
    guint len;
    guint cap;
    GDestroyNotify free_func;
} RPtrArray;

GPtrArray *
g_ptr_array_new_full (guint n, GDestroyNotify f)
{
    RPtrArray *a = g_new0 (RPtrArray, 1);

    a->free_func = f;
    if (n != 0)
    {
        a->pdata = g_new0 (gpointer, n);
        a->cap = n;
    }
    return (GPtrArray *) a;
}

GPtrArray *g_ptr_array_new (void) { return g_ptr_array_new_full (0, NULL); }
GPtrArray *g_ptr_array_sized_new (guint n) { return g_ptr_array_new_full (n, NULL); }
GPtrArray *g_ptr_array_new_with_free_func (GDestroyNotify f) { return g_ptr_array_new_full (0, f); }

static void
ptr_array_need (RPtrArray *a, guint want)
{
    if (want > a->cap)
    {
        guint n = a->cap < 8 ? 8 : a->cap;

        while (n < want)
            n *= 2;
        a->pdata = g_renew (gpointer, a->pdata, n);
        a->cap = n;
    }
}

gpointer *
g_ptr_array_free (GPtrArray *ga, gboolean free_seg)
{
    RPtrArray *a = (RPtrArray *) ga;
    gpointer *d;
    guint i;

    if (a == NULL)
        return NULL;
    d = a->pdata;
    if (free_seg)
    {
        if (a->free_func != NULL)
            for (i = 0; i < a->len; i++)
                a->free_func (d[i]);
        g_free (d);
        d = NULL;
    }
    g_free (a);
    return d;
}

void
g_ptr_array_insert (GPtrArray *ga, gint pos, gpointer p)
{
    RPtrArray *a = (RPtrArray *) ga;
    guint i = pos < 0 ? a->len : (guint) pos;

    ptr_array_need (a, a->len + 1);
    memmove (a->pdata + i + 1, a->pdata + i, (a->len - i) * sizeof (gpointer));
    a->pdata[i] = p;
    a->len++;
}

void
g_ptr_array_add (GPtrArray *a, gpointer p)
{
    g_ptr_array_insert (a, -1, p);
}

gpointer
g_ptr_array_remove_index (GPtrArray *ga, guint i)
{
    RPtrArray *a = (RPtrArray *) ga;
    gpointer p;

    if (i >= a->len)
        return NULL;
    p = a->pdata[i];
    if (a->free_func != NULL)
        a->free_func (p);
    memmove (a->pdata + i, a->pdata + i + 1, (a->len - i - 1) * sizeof (gpointer));
    a->len--;
    return p;
}

gboolean
g_ptr_array_remove (GPtrArray *a, gpointer p)
{
    guint i;

    for (i = 0; i < a->len; i++)
        if (a->pdata[i] == p)
        {
            g_ptr_array_remove_index (a, i);
            return TRUE;
        }
    return FALSE;
}

void
g_ptr_array_set_size (GPtrArray *ga, gint n)
{
    RPtrArray *a = (RPtrArray *) ga;

    while (a->len > (guint) n)
        g_ptr_array_remove_index (ga, a->len - 1);
    ptr_array_need (a, (guint) n);
    while (a->len < (guint) n)
        a->pdata[a->len++] = NULL;
}

void
g_ptr_array_sort (GPtrArray *a, GCompareFunc f)
{
    stable_sort (a->pdata, a->len, sizeof (gpointer), f);
}

void
g_ptr_array_foreach (GPtrArray *a, GFunc f, gpointer u)
{
    guint i;

    if (a == NULL)
        return;
    for (i = 0; i < a->len; i++)
        f (a->pdata[i], u);
}

/* ------------------------------------------------------------------- GList */

static GList *
list_node (gpointer d, GList *prev, GList *next)
{
    GList *n = g_new (GList, 1);

    n->data = d;
    n->prev = prev;
    n->next = next;
    if (prev != NULL)
        prev->next = n;
    if (next != NULL)
        next->prev = n;
    return n;
}

GList *
g_list_last (GList *l)
{
    if (l != NULL)
        while (l->next != NULL)
            l = l->next;
    return l;
}

GList *
g_list_first (GList *l)
{
    if (l != NULL)
        while (l->prev != NULL)
            l = l->prev;
    return l;
}

GList *
g_list_append (GList *l, gpointer d)
{
    GList *n = list_node (d, g_list_last (l), NULL);

    return l != NULL ? l : n;
}

GList *
g_list_prepend (GList *l, gpointer d)
{
    return list_node (d, l != NULL ? l->prev : NULL, l);
}

GList *
g_list_insert_before (GList *l, GList *sib, gpointer d)
{
    GList *n;

    if (sib == NULL)
        return g_list_append (l, d);
    n = list_node (d, sib->prev, sib);
    return sib == l ? n : l;
}

GList *
g_list_insert (GList *l, gpointer d, gint pos)
{
    return g_list_insert_before (l, pos < 0 ? NULL : g_list_nth (l, (guint) pos), d);
}

GList *
g_list_insert_sorted (GList *l, gpointer d, GCompareFunc f)
{
    GList *p = l;

    while (p != NULL && f (d, p->data) > 0)
        p = p->next;
    return g_list_insert_before (l, p, d);
}

GList *
g_list_concat (GList *a, GList *b)
{
    GList *e;

    if (b == NULL)
        return a;
    if (a == NULL)
        return b;
    e = g_list_last (a);
    e->next = b;
    b->prev = e;
    return a;
}

GList *
g_list_remove_link (GList *l, GList *link)
{
    if (link == NULL)
        return l;
    if (link->prev != NULL)
        link->prev->next = link->next;
    if (link->next != NULL)
        link->next->prev = link->prev;
    if (link == l)
        l = l->next;
    link->next = link->prev = NULL;
    return l;
}

GList *
g_list_delete_link (GList *l, GList *link)
{
    l = g_list_remove_link (l, link);
    g_free (link);
    return l;
}

GList *
g_list_remove (GList *l, gconstpointer d)
{
    return g_list_delete_link (l, g_list_find (l, d));
}

GList *
g_list_reverse (GList *l)
{
    GList *last = NULL;

    while (l != NULL)
    {
        last = l;
        l = last->next;
        last->next = last->prev;
        last->prev = l;
    }
    return last;
}

GList *
g_list_copy (GList *l)
{
    GList *r = NULL;

    for (; l != NULL; l = l->next)
        r = g_list_prepend (r, l->data);
    return g_list_reverse (r);
}

GList *
g_list_nth (GList *l, guint n)
{
    while (n-- > 0 && l != NULL)
        l = l->next;
    return l;
}

gpointer
g_list_nth_data (GList *l, guint n)
{
    l = g_list_nth (l, n);
    return l != NULL ? l->data : NULL;
}

GList *
g_list_find (GList *l, gconstpointer d)
{
    while (l != NULL && l->data != d)
        l = l->next;
    return l;
}

GList *
g_list_find_custom (GList *l, gconstpointer d, GCompareFunc f)
{
    while (l != NULL && f (l->data, d) != 0)
        l = l->next;
    return l;
}

gint
g_list_position (GList *l, GList *link)
{
    gint i;

    for (i = 0; l != NULL; l = l->next, i++)
        if (l == link)
            return i;
    return -1;
}

gint
g_list_index (GList *l, gconstpointer d)
{
    gint i;

    for (i = 0; l != NULL; l = l->next, i++)
        if (l->data == d)
            return i;
    return -1;
}

guint
g_list_length (GList *l)
{
    guint n = 0;

    for (; l != NULL; l = l->next)
        n++;
    return n;
}

void
g_list_foreach (GList *l, GFunc f, gpointer u)
{
    while (l != NULL)
    {
        GList *n = l->next;

        f (l->data, u);
        l = n;
    }
}

GList *
g_list_sort (GList *l, GCompareFunc f)
{
    guint i = 0, n = g_list_length (l);
    gpointer *v;
    GList *p;

    if (n < 2)
        return l;
    v = g_new (gpointer, n);
    for (p = l; p != NULL; p = p->next)
        v[i++] = p->data;
    {
        /* insertion into runs: elements are data pointers, not addresses of them */
        guint w;
        gpointer *t = g_new (gpointer, n), *a = v, *b = t, *x;

        for (w = 1; w < n; w *= 2)
        {
            guint lo;

            for (lo = 0; lo < n; lo += 2 * w)
            {
                guint mid = MIN (lo + w, n), hi = MIN (lo + 2 * w, n), q = lo, r = mid, k = lo;

                while (q < mid && r < hi)
                    b[k++] = f (a[q], a[r]) <= 0 ? a[q++] : a[r++];
                while (q < mid)
                    b[k++] = a[q++];
                while (r < hi)
                    b[k++] = a[r++];
            }
            x = a;
            a = b;
            b = x;
        }
        for (i = 0, p = l; p != NULL; p = p->next)
            p->data = a[i++];
        g_free (t);
    }
    g_free (v);
    return l;
}

void
g_list_free (GList *l)
{
    while (l != NULL)
    {
        GList *n = l->next;

        g_free (l);
        l = n;
    }
}

void
g_list_free_1 (GList *l)
{
    g_free (l);
}

void
g_list_free_full (GList *l, GDestroyNotify f)
{
    GList *p;

    for (p = l; p != NULL; p = p->next)
        f (p->data);
    g_list_free (l);
}

/* ------------------------------------------------------------------ GSList */

GSList *
g_slist_prepend (GSList *l, gpointer d)
{
    GSList *n = g_new (GSList, 1);

    n->data = d;
    n->next = l;
    return n;
}

GSList *
g_slist_last (GSList *l)
{
    if (l != NULL)
        while (l->next != NULL)
            l = l->next;
    return l;
}

GSList *
g_slist_concat (GSList *a, GSList *b)
{
    if (a == NULL)
        return b;
    g_slist_last (a)->next = b;
    return a;
}

GSList *
g_slist_append (GSList *l, gpointer d)
{
    return g_slist_concat (l, g_slist_prepend (NULL, d));
}

GSList *
g_slist_insert_sorted (GSList *l, gpointer d, GCompareFunc f)
{
    GSList **p = &l;

    while (*p != NULL && f (d, (*p)->data) > 0)
        p = &(*p)->next;
    *p = g_slist_prepend (*p, d);
    return l;
}

GSList *
g_slist_remove_link (GSList *l, GSList *link)
{
    GSList **p = &l;

    while (*p != NULL && *p != link)
        p = &(*p)->next;
    if (*p != NULL)
    {
        *p = link->next;
        link->next = NULL;
    }
    return l;
}

GSList *
g_slist_delete_link (GSList *l, GSList *link)
{
    l = g_slist_remove_link (l, link);
    g_free (link);
    return l;
}

GSList *
g_slist_remove (GSList *l, gconstpointer d)
{
    GSList *n = g_slist_find (l, d);

    return n != NULL ? g_slist_delete_link (l, n) : l;
}

GSList *
g_slist_remove_all (GSList *l, gconstpointer d)
{
    GSList *n;

    while ((n = g_slist_find (l, d)) != NULL)
        l = g_slist_delete_link (l, n);
    return l;
}

GSList *
g_slist_reverse (GSList *l)
{
    GSList *r = NULL;

    while (l != NULL)
    {
        GSList *n = l->next;

        l->next = r;
        r = l;
        l = n;
    }
    return r;
}

GSList *
g_slist_nth (GSList *l, guint n)
{
    while (n-- > 0 && l != NULL)
        l = l->next;
    return l;
}

gpointer
g_slist_nth_data (GSList *l, guint n)
{
    l = g_slist_nth (l, n);
    return l != NULL ? l->data : NULL;
}

GSList *
g_slist_find (GSList *l, gconstpointer d)
{
    while (l != NULL && l->data != d)
        l = l->next;
    return l;
}

GSList *
g_slist_find_custom (GSList *l, gconstpointer d, GCompareFunc f)
{
    while (l != NULL && f (l->data, d) != 0)
        l = l->next;
    return l;
}

guint
g_slist_length (GSList *l)
{
    guint n = 0;

    for (; l != NULL; l = l->next)
        n++;
    return n;
}

void
g_slist_foreach (GSList *l, GFunc f, gpointer u)
{
    while (l != NULL)
    {
        GSList *n = l->next;

        f (l->data, u);
        l = n;
    }
}

GSList *
g_slist_sort (GSList *l, GCompareFunc f)
{
    GSList *r = NULL;

    /* taking the elements backwards keeps equal ones in their order */
    for (l = g_slist_reverse (l); l != NULL;)
    {
        GSList *n = l->next, **p = &r;

        while (*p != NULL && f (l->data, (*p)->data) > 0)
            p = &(*p)->next;
        l->next = *p;
        *p = l;
        l = n;
    }
    return r;
}

void
g_slist_free (GSList *l)
{
    while (l != NULL)
    {
        GSList *n = l->next;

        g_free (l);
        l = n;
    }
}

void
g_slist_free_1 (GSList *l)
{
    g_free (l);
}

void
g_slist_free_full (GSList *l, GDestroyNotify f)
{
    GSList *p;

    for (p = l; p != NULL; p = p->next)
        f (p->data);
    g_slist_free (l);
}

/* ------------------------------------------------------------------ GQueue */

GQueue *g_queue_new (void) { return g_new0 (GQueue, 1); }
void g_queue_init (GQueue *q) { memset (q, 0, sizeof (*q)); }
void g_queue_clear (GQueue *q) { g_list_free (q->head); g_queue_init (q); }
void g_queue_free (GQueue *q) { g_list_free (q->head); g_free (q); }
void g_queue_free_full (GQueue *q, GDestroyNotify f) { g_list_free_full (q->head, f); g_free (q); }
gboolean g_queue_is_empty (GQueue *q) { return q->head == NULL; }
guint g_queue_get_length (GQueue *q) { return q->length; }
void g_queue_foreach (GQueue *q, GFunc f, gpointer u) { g_list_foreach (q->head, f, u); }
GList *g_queue_find (GQueue *q, gconstpointer d) { return g_list_find (q->head, d); }
GList *g_queue_find_custom (GQueue *q, gconstpointer d, GCompareFunc f) { return g_list_find_custom (q->head, d, f); }
gpointer g_queue_peek_head (GQueue *q) { return q->head != NULL ? q->head->data : NULL; }
gpointer g_queue_peek_tail (GQueue *q) { return q->tail != NULL ? q->tail->data : NULL; }
GList *g_queue_peek_head_link (GQueue *q) { return q->head; }
GList *g_queue_peek_tail_link (GQueue *q) { return q->tail; }
GList *g_queue_peek_nth_link (GQueue *q, guint n) { return g_list_nth (q->head, n); }
gpointer g_queue_peek_nth (GQueue *q, guint n) { return g_list_nth_data (q->head, n); }

void
g_queue_reverse (GQueue *q)
{
    q->tail = q->head;
    q->head = g_list_reverse (q->head);
}

void
g_queue_push_head_link (GQueue *q, GList *l)
{
    l->prev = NULL;
    l->next = q->head;
    if (q->head != NULL)
        q->head->prev = l;
    else
        q->tail = l;
    q->head = l;
    q->length++;
}

void
g_queue_push_tail_link (GQueue *q, GList *l)
{
    l->next = NULL;
    l->prev = q->tail;
    if (q->tail != NULL)
        q->tail->next = l;
    else
        q->head = l;
    q->tail = l;
    q->length++;
}

void g_queue_push_head (GQueue *q, gpointer d) { g_queue_push_head_link (q, list_node (d, NULL, NULL)); }
void g_queue_push_tail (GQueue *q, gpointer d) { g_queue_push_tail_link (q, list_node (d, NULL, NULL)); }

void
g_queue_unlink (GQueue *q, GList *l)
{
    if (l == q->tail)
        q->tail = l->prev;
    q->head = g_list_remove_link (q->head, l);
    q->length--;
}

void
g_queue_delete_link (GQueue *q, GList *l)
{
    g_queue_unlink (q, l);
    g_free (l);
}

gpointer
g_queue_pop_head (GQueue *q)
{
    gpointer d = g_queue_peek_head (q);

    if (q->head != NULL)
        g_queue_delete_link (q, q->head);
    return d;
}

gpointer
g_queue_pop_tail (GQueue *q)
{
    gpointer d = g_queue_peek_tail (q);

    if (q->tail != NULL)
        g_queue_delete_link (q, q->tail);
    return d;
}

gboolean
g_queue_remove (GQueue *q, gconstpointer d)
{
    GList *l = g_queue_find (q, d);

    if (l != NULL)
        g_queue_delete_link (q, l);
    return l != NULL;
}

void
g_queue_insert_before (GQueue *q, GList *sib, gpointer d)
{
    if (sib == NULL)
        g_queue_push_tail (q, d);
    else
    {
        q->head = g_list_insert_before (q->head, sib, d);
        q->length++;
    }
}

void
g_queue_insert_after (GQueue *q, GList *sib, gpointer d)
{
    if (sib == NULL)
        g_queue_push_head (q, d);
    else
        g_queue_insert_before (q, sib->next, d);
}

void
g_queue_insert_sorted (GQueue *q, gpointer d, GCompareDataFunc f, gpointer u)
{
    GList *l = q->head;

    while (l != NULL && f (l->data, d, u) < 0)
        l = l->next;
    g_queue_insert_before (q, l, d);
}

/* -------------------------------------------------------------- GHashTable */

typedef struct HNode
{
    gpointer key, value;
    guint hash;
    struct HNode *next;
} HNode;

struct GHashTable_
{
    HNode **b;
    guint nb, n;
    GHashFunc h;
    GEqualFunc e;
    GDestroyNotify kf, vf;
};

guint
g_str_hash (gconstpointer p)
{
    const signed char *s = (const signed char *) p;
    guint h = 5381;

    for (; *s != '\0'; s++)
        h = h * 33 + (guint) *s;
    return h;
}

gboolean g_str_equal (gconstpointer a, gconstpointer b) { return strcmp ((const char *) a, (const char *) b) == 0; }
guint g_direct_hash (gconstpointer p) { return GPOINTER_TO_UINT (p); }
gboolean g_direct_equal (gconstpointer a, gconstpointer b) { return a == b; }
guint g_int_hash (gconstpointer p) { return *(const guint *) p; }
gboolean g_int_equal (gconstpointer a, gconstpointer b) { return *(const gint *) a == *(const gint *) b; }

GHashTable *
g_hash_table_new_full (GHashFunc h, GEqualFunc e, GDestroyNotify kf, GDestroyNotify vf)
{
    GHashTable *t = g_new0 (GHashTable, 1);

    t->nb = 31;
    t->b = g_new0 (HNode *, t->nb);
    t->h = h != NULL ? h : g_direct_hash;
    t->e = e != NULL ? e : g_direct_equal;
    t->kf = kf;
    t->vf = vf;
    return t;
}

GHashTable *
g_hash_table_new (GHashFunc h, GEqualFunc e)
{
    return g_hash_table_new_full (h, e, NULL, NULL);
}

static HNode **
hash_find (GHashTable *t, gconstpointer k, guint h)
{
    HNode **p = &t->b[h % t->nb];

    while (*p != NULL && !((*p)->hash == h && t->e ((*p)->key, k)))
        p = &(*p)->next;
    return p;
}

static void
hash_drop (GHashTable *t, HNode **p)
{
    HNode *n = *p;

    *p = n->next;
    t->n--;
    if (t->kf != NULL)
        t->kf (n->key);
    if (t->vf != NULL)
        t->vf (n->value);
    g_free (n);
}

static gboolean
hash_put (GHashTable *t, gpointer k, gpointer v, gboolean new_key)
{
    guint h = t->h (k);
    HNode **p = hash_find (t, k, h), *n = *p;

    if (n != NULL)
    {
        gpointer ok = n->key, ov = n->value;

        n->value = v;
        if (new_key)
            n->key = k;
        else
            ok = k;
        if (t->kf != NULL)
            t->kf (ok);
        if (t->vf != NULL)
            t->vf (ov);
        return FALSE;
    }
    n = g_new (HNode, 1);
    n->key = k;
    n->value = v;
    n->hash = h;
    n->next = NULL;
    *p = n;
    if (++t->n > t->nb * 2)
    {
        guint nb = t->nb * 4 + 1, i;
        HNode **b = g_new0 (HNode *, nb);

        for (i = 0; i < t->nb; i++)
            while ((n = t->b[i]) != NULL)
            {
                t->b[i] = n->next;
                n->next = b[n->hash % nb];
                b[n->hash % nb] = n;
            }
        g_free (t->b);
        t->b = b;
        t->nb = nb;
    }
    return TRUE;
}

gboolean g_hash_table_insert (GHashTable *t, gpointer k, gpointer v) { return hash_put (t, k, v, FALSE); }
gboolean g_hash_table_replace (GHashTable *t, gpointer k, gpointer v) { return hash_put (t, k, v, TRUE); }

gpointer
g_hash_table_lookup (GHashTable *t, gconstpointer k)
{
    HNode *n = *hash_find (t, k, t->h (k));

    return n != NULL ? n->value : NULL;
}

gboolean
g_hash_table_remove (GHashTable *t, gconstpointer k)
{
    HNode **p = hash_find (t, k, t->h (k));

    if (*p == NULL)
        return FALSE;
    hash_drop (t, p);
    return TRUE;
}

void
g_hash_table_remove_all (GHashTable *t)
{
    guint i;

    if (t == NULL)
        return;
    for (i = 0; i < t->nb; i++)
        while (t->b[i] != NULL)
            hash_drop (t, &t->b[i]);
}

void
g_hash_table_destroy (GHashTable *t)
{
    if (t == NULL)
        return;
    g_hash_table_remove_all (t);
    g_free (t->b);
    g_free (t);
}

guint g_hash_table_size (GHashTable *t) { return t->n; }

void
g_hash_table_foreach (GHashTable *t, GHFunc f, gpointer u)
{
    guint i;
    HNode *n;

    for (i = 0; i < t->nb; i++)
        for (n = t->b[i]; n != NULL; n = n->next)
            f (n->key, n->value, u);
}

guint
g_hash_table_foreach_remove (GHashTable *t, GHRFunc f, gpointer u)
{
    guint i, r = 0;

    for (i = 0; i < t->nb; i++)
    {
        HNode **p = &t->b[i];

        while (*p != NULL)
            if (f ((*p)->key, (*p)->value, u))
            {
                hash_drop (t, p);
                r++;
            }
            else
                p = &(*p)->next;
    }
    return r;
}

gpointer
g_hash_table_find (GHashTable *t, GHRFunc f, gpointer u)
{
    guint i;
    HNode *n;

    for (i = 0; i < t->nb; i++)
        for (n = t->b[i]; n != NULL; n = n->next)
            if (f (n->key, n->value, u))
                return n->value;
    return NULL;
}

/* ------------------------------------------------- GTree as a sorted array */

struct GTree_
{
    gpointer *k, *v;
    guint n, cap;
    GCompareDataFunc f;
    gpointer u;
    GDestroyNotify kf, vf;
};

GTree *
g_tree_new_full (GCompareDataFunc f, gpointer u, GDestroyNotify kf, GDestroyNotify vf)
{
    GTree *t = g_new0 (GTree, 1);

    t->f = f;
    t->u = u;
    t->kf = kf;
    t->vf = vf;
    return t;
}

GTree *
g_tree_new (GCompareFunc f)
{
    /* cdecl-like conventions make the surplus argument harmless, but the
       register convention is only safe because it is passed last */
    return g_tree_new_full ((GCompareDataFunc) f, NULL, NULL, NULL);
}

static gboolean
tree_find (GTree *t, gconstpointer k, guint *pos)
{
    guint lo = 0, hi = t->n;

    while (lo < hi)
    {
        guint m = (lo + hi) / 2;
        gint c = t->f (k, t->k[m], t->u);

        if (c == 0)
        {
            *pos = m;
            return TRUE;
        }
        if (c < 0)
            hi = m;
        else
            lo = m + 1;
    }
    *pos = lo;
    return FALSE;
}

void
g_tree_insert (GTree *t, gpointer k, gpointer v)
{
    guint i;

    if (tree_find (t, k, &i))
    {
        if (t->vf != NULL)
            t->vf (t->v[i]);
        if (t->kf != NULL)
            t->kf (k);
        t->v[i] = v;
        return;
    }
    if (t->n == t->cap)
    {
        t->cap = t->cap == 0 ? 16 : t->cap * 2;
        t->k = g_renew (gpointer, t->k, t->cap);
        t->v = g_renew (gpointer, t->v, t->cap);
    }
    memmove (t->k + i + 1, t->k + i, (t->n - i) * sizeof (gpointer));
    memmove (t->v + i + 1, t->v + i, (t->n - i) * sizeof (gpointer));
    t->k[i] = k;
    t->v[i] = v;
    t->n++;
}

gpointer
g_tree_lookup (GTree *t, gconstpointer k)
{
    guint i;

    return tree_find (t, k, &i) ? t->v[i] : NULL;
}

gboolean
g_tree_remove (GTree *t, gconstpointer k)
{
    guint i;
    gpointer ok, ov;

    if (!tree_find (t, k, &i))
        return FALSE;
    ok = t->k[i];
    ov = t->v[i];
    t->n--;
    memmove (t->k + i, t->k + i + 1, (t->n - i) * sizeof (gpointer));
    memmove (t->v + i, t->v + i + 1, (t->n - i) * sizeof (gpointer));
    if (t->kf != NULL)
        t->kf (ok);
    if (t->vf != NULL)
        t->vf (ov);
    return TRUE;
}

void
g_tree_foreach (GTree *t, GTraverseFunc f, gpointer u)
{
    guint i;

    for (i = 0; i < t->n; i++)
        if (f (t->k[i], t->v[i], u))
            break;
}

void
g_tree_destroy (GTree *t)
{
    guint i;

    if (t == NULL)
        return;
    for (i = 0; i < t->n; i++)
    {
        if (t->kf != NULL)
            t->kf (t->k[i]);
        if (t->vf != NULL)
            t->vf (t->v[i]);
    }
    g_free (t->k);
    g_free (t->v);
    g_free (t);
}
