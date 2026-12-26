/*
   Line comparison for the file comparison viewer.

   mc runs the diff program for this; OS/2 has none, therefore the port brings its own.
   The algorithm is the one of E. Myers, "An O(ND) Difference Algorithm and Its Variations",
   in its linear space version, with an upper limit on the work for very different files.

   Copyright (C) 2026 The mc-os2 authors

   This file is part of the OS/2 port of the Midnight Commander, distributed
   under the terms of the GNU General Public License, version 3 or later.
 */

#include <config.h>
#include <limits.h>
#include <string.h>
#include <glib.h>

#define COST_LIMIT 1500

typedef struct
{
    int n;                      /* number of lines */
    int *id;                    /* lines with the same number are equal */
    char *changed;
} side_t;

static int *fd, *bd;            /* furthest x on every diagonal, forward and backward */
static int cost_limit;

/* --------------------------------------------------------------------------------------------- */

static void
normalize (GString *s, const char *p, gsize len, const char *opts, gboolean no_newline)
{
    gboolean all_space = strstr (opts, " -w") != NULL;
    gboolean space = strstr (opts, " -b") != NULL;
    gboolean tabs = strstr (opts, " -E") != NULL;
    gboolean nocase = strstr (opts, " -i") != NULL;
    gsize i, col = 0;

    if (len > 0 && p[len - 1] == '\r' && strstr (opts, " --strip-trailing-cr") != NULL)
        len--;
    if (all_space || space)
        while (len > 0 && (p[len - 1] == ' ' || p[len - 1] == '\t' || p[len - 1] == '\r'))
            len--;

    g_string_truncate (s, 0);
    for (i = 0; i < len; i++)
    {
        char c = p[i];

        if (c == ' ' || c == '\t')
        {
            if (all_space)
                continue;
            if (space)
            {
                if (i == 0 || (p[i - 1] != ' ' && p[i - 1] != '\t'))
                    g_string_append_c (s, ' ');
                continue;
            }
            if (tabs && c == '\t')
            {
                do
                    g_string_append_c (s, ' ');
                while (++col % 8 != 0);
                continue;
            }
        }
        if (c == '\0')
            c = '\1';
        g_string_append_c (s, nocase ? g_ascii_tolower (c) : c);
        col++;
    }
    if (no_newline && !all_space && !space)
        g_string_append_c (s, '\2');
}

/* --------------------------------------------------------------------------------------------- */

static void
load_side (side_t *d, const char *data, gsize len, const char *opts, GHashTable *ids)
{
    const char *p = data, *end = data + len;
    GString *s = g_string_sized_new (256);
    int n = 0, i;

    while (p < end)
    {
        const char *e = (const char *) memchr (p, '\n', (size_t) (end - p));

        n++;
        p = e == NULL ? end : e + 1;
    }

    d->n = n;
    d->id = g_new (int, n + 1);
    d->changed = g_new0 (char, n + 1);

    p = data;
    for (i = 0; i < n; i++)
    {
        const char *e = (const char *) memchr (p, '\n', (size_t) (end - p));
        gpointer v;

        normalize (s, p, (gsize) ((e == NULL ? end : e) - p), opts, e == NULL);
        v = g_hash_table_lookup (ids, s->str);
        if (v == NULL)
        {
            v = GINT_TO_POINTER ((int) g_hash_table_size (ids) + 1);
            g_hash_table_insert (ids, g_strdup (s->str), v);
        }
        d->id[i] = GPOINTER_TO_INT (v);
        p = e == NULL ? end : e + 1;
    }
    g_string_free (s, TRUE);
}

/* --------------------------------------------------------------------------------------------- */
/* Find a point where the shortest way from the start to the end of both ranges can be split */

static void
find_middle (const side_t *a, int x0, int x1, const side_t *b, int y0, int y1, int *xm, int *ym)
{
    const int *xv = a->id, *yv = b->id;
    const int dmin = x0 - y1, dmax = x1 - y0;
    const int fmid = x0 - y0, bmid = x1 - y1;
    const gboolean odd = ((fmid - bmid) & 1) != 0;
    int fmin = fmid, fmax = fmid, bmin = bmid, bmax = bmid;
    int c, d;

    fd[fmid] = x0;
    bd[bmid] = x1;

    for (c = 1;; c++)
    {
        if (fmin > dmin)
            fd[--fmin - 1] = -1;
        else
            fmin++;
        if (fmax < dmax)
            fd[++fmax + 1] = -1;
        else
            fmax--;
        for (d = fmax; d >= fmin; d -= 2)
        {
            int x = fd[d - 1] >= fd[d + 1] ? fd[d - 1] + 1 : fd[d + 1];
            int y = x - d;

            while (x < x1 && y < y1 && xv[x] == yv[y])
            {
                x++;
                y++;
            }
            fd[d] = x;
            if (odd && bmin <= d && d <= bmax && bd[d] <= x)
            {
                *xm = x;
                *ym = y;
                return;
            }
        }

        if (bmin > dmin)
            bd[--bmin - 1] = INT_MAX;
        else
            bmin++;
        if (bmax < dmax)
            bd[++bmax + 1] = INT_MAX;
        else
            bmax--;
        for (d = bmax; d >= bmin; d -= 2)
        {
            int x = bd[d - 1] < bd[d + 1] ? bd[d - 1] : bd[d + 1] - 1;
            int y = x - d;

            while (x > x0 && y > y0 && xv[x - 1] == yv[y - 1])
            {
                x--;
                y--;
            }
            bd[d] = x;
            if (!odd && fmin <= d && d <= fmax && x <= fd[d])
            {
                *xm = x;
                *ym = y;
                return;
            }
        }

        if (c >= cost_limit)
        {
            /* too different: go on from the best point found so far */
            int best = -1;

            for (d = fmax; d >= fmin; d -= 2)
            {
                int x = MIN (fd[d], x1), y = x - d;

                if (y > y1)
                {
                    y = y1;
                    x = y + d;
                }
                if (x >= x0 && y >= y0 && x + y > best)
                {
                    best = x + y;
                    *xm = x;
                    *ym = y;
                }
            }
            return;
        }
    }
}

/* --------------------------------------------------------------------------------------------- */

static void
compare (side_t *a, int x0, int x1, side_t *b, int y0, int y1)
{
    while (TRUE)
    {
        int xm = x0, ym = y0;

        while (x0 < x1 && y0 < y1 && a->id[x0] == b->id[y0])
        {
            x0++;
            y0++;
        }
        while (x0 < x1 && y0 < y1 && a->id[x1 - 1] == b->id[y1 - 1])
        {
            x1--;
            y1--;
        }
        if (x0 == x1 || y0 == y1)
        {
            memset (a->changed + x0, 1, (size_t) (x1 - x0));
            memset (b->changed + y0, 1, (size_t) (y1 - y0));
            return;
        }

        find_middle (a, x0, x1, b, y0, y1, &xm, &ym);
        if ((xm == x0 && ym == y0) || (xm == x1 && ym == y1))
        {
            memset (a->changed + x0, 1, (size_t) (x1 - x0));
            memset (b->changed + y0, 1, (size_t) (y1 - y0));
            return;
        }
        compare (a, x0, xm, b, y0, ym);
        x0 = xm;
        y0 = ym;
    }
}

/* --------------------------------------------------------------------------------------------- */
/* Returns the number of differences or -1.  An entry of OPS consists of five integers: first and
   last line in the left file, the same for the right file, and 'a', 'c' or 'd', with the meaning
   they have in the output of diff. */

int
mcos2_diff (const char *opts, const char *file1, const char *file2, void *list)
{
    GArray *ops = (GArray *) list;
    char *t1 = NULL, *t2 = NULL;
    gsize l1 = 0, l2 = 0;
    side_t a, b;
    GHashTable *ids;
    int *work;
    int i = 0, j = 0;

    if (!g_file_get_contents (file1, &t1, &l1, NULL)
        || !g_file_get_contents (file2, &t2, &l2, NULL))
    {
        g_free (t1);
        return -1;
    }

    ids = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);
    load_side (&a, t1, l1, opts, ids);
    load_side (&b, t2, l2, opts, ids);
    g_hash_table_destroy (ids);
    g_free (t1);
    g_free (t2);

    /* diagonals run from -b.n - 1 to a.n + 1 */
    work = g_new (int, 2 * (a.n + b.n + 3));
    fd = work + b.n + 1;
    bd = fd + a.n + b.n + 3;
    cost_limit = strstr (opts, " -d") != NULL ? INT_MAX : COST_LIMIT;
    compare (&a, 0, a.n, &b, 0, b.n);
    g_free (work);

    while (i < a.n || j < b.n)
    {
        int i0 = i, j0 = j;
        int op[5];

        while (i < a.n && a.changed[i] != 0)
            i++;
        while (j < b.n && b.changed[j] != 0)
            j++;
        if (i == i0 && j == j0)
        {
            i++;
            j++;
            continue;
        }

        op[4] = i == i0 ? 'a' : j == j0 ? 'd' : 'c';
        op[0] = i == i0 ? i0 : i0 + 1;
        op[1] = i;
        op[2] = j == j0 ? j0 : j0 + 1;
        op[3] = j;
        g_array_append_vals (ops, op, 1);
    }

    g_free (a.id);
    g_free (a.changed);
    g_free (b.id);
    g_free (b.changed);
    return (int) ops->len;
}
