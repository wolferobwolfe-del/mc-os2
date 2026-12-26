/*
   Minimal GLib-compatible API for the OS/2 port of GNU Midnight Commander:
   UTF-8, character properties and character set conversion.

   Copyright (C) 2026 The mc-os2 authors

   This file is part of the OS/2 port of the Midnight Commander, distributed
   under the terms of the GNU General Public License, version 3 or later.
 */
#include <config.h>
#include <glib.h>
#include "tables.h"

/* ------------------------------------------------------------------- UTF-8 */

#define ONE16 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
static const gchar skip_data[256] = {
    ONE16, ONE16, ONE16, ONE16, ONE16, ONE16, ONE16, ONE16,
    ONE16, ONE16, ONE16, ONE16,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 1, 1
};
const gchar *const g_utf8_skip = skip_data;

/* Decode one character of at most n bytes.
   Returns its length, 0 if it is malformed, -1 if it is cut short. */
static int
decode (const guchar *s, gsize n, gunichar *out)
{
    static const gunichar least[5] = { 0, 0, 0x80, 0x800, 0x10000 };
    int len, i;
    gunichar c;

    if (n == 0)
        return -1;
    if (s[0] < 0x80)
    {
        *out = s[0];
        return 1;
    }
    if (s[0] < 0xC2 || s[0] > 0xF4)
        return 0;
    len = s[0] < 0xE0 ? 2 : s[0] < 0xF0 ? 3 : 4;
    c = s[0] & (0x7F >> len);
    for (i = 1; i < len; i++)
    {
        if ((gsize) i >= n)
            return -1;
        if ((s[i] & 0xC0) != 0x80)
            return 0;
        c = (c << 6) | (s[i] & 0x3F);
    }
    if (c < least[len] || c > 0x10FFFF || (c >= 0xD800 && c < 0xE000))
        return 0;
    *out = c;
    return len;
}

/* strings without a length end at the terminator, which is never a
   continuation byte, so decoding cannot run past it */
gunichar
g_utf8_get_char (const gchar *p)
{
    gunichar c;

    return decode ((const guchar *) p, 6, &c) > 0 ? c : (gunichar) -1;
}

gunichar
g_utf8_get_char_validated (const gchar *p, gssize max)
{
    gunichar c;
    int r;
    gsize n;

    if (max == 0)
        return (gunichar) -2;
    if (max < 0)
        for (n = 0; n < 6 && p[n] != '\0'; n++)
            ;
    else
        n = (gsize) max;
    if (n == 0)
        return 0;
    r = decode ((const guchar *) p, n, &c);
    return r > 0 ? c : r < 0 ? (gunichar) -2 : (gunichar) -1;
}

gboolean
g_utf8_validate (const gchar *s, gssize len, const gchar **end)
{
    gsize n = len < 0 ? strlen (s) : (gsize) len;
    gunichar c;

    while (n > 0)
    {
        int r = decode ((const guchar *) s, n, &c);

        if (r <= 0 || c == 0)
            break;
        s += r;
        n -= (gsize) r;
    }
    if (end != NULL)
        *end = s;
    return n == 0;
}

glong
g_utf8_strlen (const gchar *s, gssize len)
{
    glong n = 0;
    const gchar *start = s;

    if (s == NULL)
        return 0;
    while (*s != '\0' && (len < 0 || s - start < len))
    {
        s = g_utf8_next_char (s);
        if (len >= 0 && s - start > len)
            break;
        n++;
    }
    return n;
}

gchar *
g_utf8_prev_char (const gchar *p)
{
    do
        p--;
    while ((*p & 0xC0) == 0x80);
    return (gchar *) p;
}

gchar *
g_utf8_find_prev_char (const gchar *s, const gchar *p)
{
    while (p > s)
    {
        p--;
        if ((*p & 0xC0) != 0x80)
            return (gchar *) p;
    }
    return NULL;
}

gchar *
g_utf8_offset_to_pointer (const gchar *s, glong off)
{
    for (; off > 0; off--)
        s = g_utf8_next_char (s);
    for (; off < 0; off++)
        s = g_utf8_prev_char (s);
    return (gchar *) s;
}

gint
g_unichar_to_utf8 (gunichar c, gchar *out)
{
    int n, i;
    static const guchar lead[7] = { 0, 0, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC };

    n = c < 0x80 ? 1 : c < 0x800 ? 2 : c < 0x10000 ? 3 : c < 0x200000 ? 4 : c < 0x4000000 ? 5 : 6;
    if (out != NULL)
    {
        for (i = n - 1; i > 0; i--)
        {
            out[i] = (gchar) (0x80 | (c & 0x3F));
            c >>= 6;
        }
        out[0] = (gchar) (lead[n] | c);
    }
    return n;
}

/* OS/2 file systems do not decompose names, so there is nothing to normalize */
gchar *
g_utf8_normalize (const gchar *s, gssize len, GNormalizeMode m)
{
    (void) m;
    return g_utf8_validate (s, len, NULL) ? g_strndup (s, len < 0 ? strlen (s) : (gsize) len) : NULL;
}

gchar *
g_utf8_casefold (const gchar *s, gssize len)
{
    gsize n = len < 0 ? strlen (s) : (gsize) len;
    GString *r = g_string_sized_new (n);

    while (n > 0 && *s != '\0')
    {
        gunichar c;
        int l = decode ((const guchar *) s, n, &c);

        if (l <= 0)
        {
            g_string_append_c (r, *s);
            l = 1;
        }
        else
            g_string_append_unichar (r, g_unichar_tolower (c));
        s += l;
        n -= (gsize) l;
    }
    return g_string_free (r, FALSE);
}

/* -------------------------------------------------------------- properties */

GUnicodeType
g_unichar_type (gunichar c)
{
    unsigned lo = 0, hi = mcos2_ncatruns;

    if (c > 0xFFFF)
    {
        /* outside the BMP only the common blocks are told apart */
        if (c >= 0x1F000 && c < 0x1FB00)
            return G_UNICODE_OTHER_SYMBOL;
        if ((c >= 0x10000 && c < 0x14700) || (c >= 0x16800 && c < 0x18D00)
            || (c >= 0x1B000 && c < 0x1B300) || (c >= 0x1D400 && c < 0x1D800)
            || (c >= 0x20000 && c < 0x323B0))
            return G_UNICODE_OTHER_LETTER;
        if (c >= 0xE0100 && c < 0xE01F0)
            return G_UNICODE_NON_SPACING_MARK;
        if (c >= 0xF0000 && c < 0x110000)
            return G_UNICODE_PRIVATE_USE;
        return G_UNICODE_UNASSIGNED;
    }
    while (hi - lo > 1)
    {
        unsigned m = (lo + hi) / 2;

        if (mcos2_catruns[m].start <= c)
            lo = m;
        else
            hi = m;
    }
    return (GUnicodeType) mcos2_catruns[lo].type;
}

gboolean
g_unichar_isprint (gunichar c)
{
    switch (g_unichar_type (c))
    {
    case G_UNICODE_CONTROL:
    case G_UNICODE_FORMAT:
    case G_UNICODE_UNASSIGNED:
    case G_UNICODE_SURROGATE:
        return FALSE;
    default:
        return TRUE;
    }
}

gboolean
g_unichar_isalpha (gunichar c)
{
    GUnicodeType t = g_unichar_type (c);

    return t >= G_UNICODE_LOWERCASE_LETTER && t <= G_UNICODE_UPPERCASE_LETTER;
}

gboolean
g_unichar_isalnum (gunichar c)
{
    GUnicodeType t = g_unichar_type (c);

    return (t >= G_UNICODE_LOWERCASE_LETTER && t <= G_UNICODE_UPPERCASE_LETTER)
        || (t >= G_UNICODE_DECIMAL_NUMBER && t <= G_UNICODE_OTHER_NUMBER);
}

gboolean g_unichar_isdigit (gunichar c) { return g_unichar_type (c) == G_UNICODE_DECIMAL_NUMBER; }

gboolean
g_unichar_isspace (gunichar c)
{
    return (c >= 9 && c <= 13 && c != 11) || g_unichar_type (c) >= G_UNICODE_LINE_SEPARATOR;
}

gboolean
g_unichar_ispunct (gunichar c)
{
    GUnicodeType t = g_unichar_type (c);

    return t >= G_UNICODE_CONNECT_PUNCTUATION && t <= G_UNICODE_OTHER_SYMBOL;
}

gboolean
g_unichar_ismark (gunichar c)
{
    GUnicodeType t = g_unichar_type (c);

    return t >= G_UNICODE_SPACING_MARK && t <= G_UNICODE_NON_SPACING_MARK;
}

gboolean
g_unichar_iszerowidth (gunichar c)
{
    GUnicodeType t;

    if (c == 0x00AD)
        return FALSE;
    t = g_unichar_type (c);
    return t == G_UNICODE_NON_SPACING_MARK || t == G_UNICODE_ENCLOSING_MARK
        || t == G_UNICODE_FORMAT || (c >= 0x1160 && c < 0x1200) || c == 0x200B;
}

gboolean
g_unichar_iswide (gunichar c)
{
    static const guint32 wide[][2] = {
        {0x1100, 0x115F}, {0x2329, 0x232A}, {0x2E80, 0x303E}, {0x3041, 0x33FF}, {0x3400, 0x4DBF},
        {0x4E00, 0x9FFF}, {0xA000, 0xA4CF}, {0xA960, 0xA97F}, {0xAC00, 0xD7A3}, {0xF900, 0xFAFF},
        {0xFE10, 0xFE19}, {0xFE30, 0xFE6F}, {0xFF00, 0xFF60}, {0xFFE0, 0xFFE6}, {0x16FE0, 0x18DFF},
        {0x1B000, 0x1B2FF}, {0x1F300, 0x1F64F}, {0x1F680, 0x1F6FF}, {0x1F900, 0x1FAFF},
        {0x20000, 0x3FFFD}
    };
    guint i;

    for (i = 0; i < G_N_ELEMENTS (wide); i++)
        if (c >= wide[i][0] && c <= wide[i][1])
            return TRUE;
    return FALSE;
}

static gunichar
map_case (gunichar c, const mcos2_casepair_t *t, unsigned n)
{
    unsigned lo = 0, hi = n;

    while (lo < hi)
    {
        unsigned m = (lo + hi) / 2;

        if (t[m].from == c)
            return t[m].to;
        if (t[m].from < c)
            lo = m + 1;
        else
            hi = m;
    }
    return c;
}

gunichar
g_unichar_toupper (gunichar c)
{
    if (c < 0x80)
        return c >= 'a' && c <= 'z' ? c - 32 : c;
    return map_case (c, mcos2_uppairs, mcos2_ntoupper);
}

gunichar
g_unichar_tolower (gunichar c)
{
    if (c < 0x80)
        return c >= 'A' && c <= 'Z' ? c + 32 : c;
    return map_case (c, mcos2_lowpairs, mcos2_ntolower);
}

/* ------------------------------------------------------------------- iconv */

enum { CS_ASCII, CS_UTF8, CS_TABLE, CS_UCS2LE, CS_UCS2BE };

typedef struct
{
    int kind;
    const unsigned short *hi;   /* CS_TABLE: characters 128..255 */
} Charset;

typedef struct { unsigned short u; unsigned char b; } Reverse;

struct GIConv_
{
    Charset from, to;
    gboolean translit, ignore;
    Reverse rev[128];           /* sorted by character */
    int nrev;
};

/* "ISO-8859-1", "iso8859_1" and "IBM-437", "437", "CP437" are the same names */
static void
squeeze (const gchar *s, gchar *d, gsize n)
{
    gsize i = 0;

    for (; *s != '\0' && *s != '/' && i + 1 < n; s++)
        if (g_ascii_isalnum (*s))
            d[i++] = g_ascii_toupper (*s);
    d[i] = '\0';
}

static gboolean
find_charset (const gchar *name, Charset *cs)
{
    gchar n[40], t[48];
    const gchar *p;
    int i;

    squeeze (name, n, sizeof (n));
    cs->hi = NULL;
    if (strcmp (n, "UTF8") == 0 || strcmp (n, "1208") == 0 || strcmp (n, "CP1208") == 0)
    {
        cs->kind = CS_UTF8;
        return TRUE;
    }
    if (n[0] == '\0' || strcmp (n, "ASCII") == 0 || strcmp (n, "USASCII") == 0
        || strcmp (n, "7BITASCII") == 0 || strcmp (n, "ANSIX341968") == 0)
    {
        cs->kind = CS_ASCII;
        return TRUE;
    }
    if (strcmp (n, "UTF16LE") == 0 || strcmp (n, "UCS2LE") == 0)
    {
        cs->kind = CS_UCS2LE;
        return TRUE;
    }
    if (strcmp (n, "UTF16BE") == 0 || strcmp (n, "UCS2BE") == 0 || strcmp (n, "UTF16") == 0)
    {
        cs->kind = CS_UCS2BE;
        return TRUE;
    }
    p = n;
    if (strncmp (p, "WINDOWS", 7) == 0)
        p += 7;
    else if (strncmp (p, "IBM", 3) == 0)
        p += 3;
    else if (strncmp (p, "CP", 2) == 0)
        p += 2;
    if (strcmp (p, "LATIN1") == 0 || strcmp (p, "819") == 0)
        strcpy (t, "ISO88591");
    else if (strcmp (p, "LATIN2") == 0 || strcmp (p, "912") == 0)
        strcpy (t, "ISO88592");
    else if (strcmp (p, "915") == 0)
        strcpy (t, "ISO88595");
    else if (strcmp (p, "813") == 0)
        strcpy (t, "ISO88597");
    else if (strcmp (p, "920") == 0)
        strcpy (t, "ISO88599");
    else if (strcmp (p, "923") == 0)
        strcpy (t, "ISO885915");
    else if (strcmp (p, "878") == 0)
        strcpy (t, "KOI8R");
    else if (strcmp (p, "1004") == 0)
        strcpy (t, "CP1252");
    else if (g_ascii_isdigit (*p))
        g_snprintf (t, sizeof (t), "CP%s", p);
    else
        strcpy (t, p);
    for (i = 0; mcos2_codepages[i].name != NULL; i++)
        if (strcmp (mcos2_codepages[i].name, t) == 0)
        {
            cs->kind = CS_TABLE;
            cs->hi = mcos2_codepages[i].uni;
            return TRUE;
        }
    return FALSE;
}

static int
rev_cmp (const void *a, const void *b)
{
    return (int) ((const Reverse *) a)->u - (int) ((const Reverse *) b)->u;
}

GIConv
g_iconv_open (const gchar *to, const gchar *from)
{
    GIConv c = g_new0 (struct GIConv_, 1);
    int i;

    if (!find_charset (to, &c->to) || !find_charset (from, &c->from))
    {
        g_free (c);
        errno = EINVAL;
        return (GIConv) -1;
    }
    c->translit = strstr (to, "//TRANSLIT") != NULL;
    c->ignore = strstr (to, "//IGNORE") != NULL;
    if (c->to.kind == CS_TABLE)
    {
        for (i = 0; i < 128; i++)
            if (c->to.hi[i] != 0)
            {
                c->rev[c->nrev].u = c->to.hi[i];
                c->rev[c->nrev++].b = (unsigned char) (i + 128);
            }
        qsort (c->rev, (size_t) c->nrev, sizeof (Reverse), rev_cmp);
    }
    return c;
}

gint
g_iconv_close (GIConv c)
{
    if (c != (GIConv) -1)
        g_free (c);
    return 0;
}

static int
to_byte (GIConv c, gunichar u)
{
    int lo = 0, hi = c->nrev;

    if (u < 0x80)
        return (int) u;
    while (lo < hi)
    {
        int m = (lo + hi) / 2;

        if (c->rev[m].u == u)
            return c->rev[m].b;
        if (c->rev[m].u < u)
            lo = m + 1;
        else
            hi = m;
    }
    return -1;
}

/* Look-alikes for characters which the target charset lacks */
static gunichar
similar (gunichar u)
{
    if (u >= 0x2550 && u <= 0x256C)     /* double lines -> single lines */
    {
        static const unsigned short single[] = {
            0x2500, 0x2502, 0x250C, 0x250C, 0x250C, 0x2510, 0x2510, 0x2510, 0x2514, 0x2514,
            0x2514, 0x2518, 0x2518, 0x2518, 0x251C, 0x251C, 0x251C, 0x2524, 0x2524, 0x2524,
            0x252C, 0x252C, 0x252C, 0x2534, 0x2534, 0x2534, 0x253C, 0x253C, 0x253C
        };
        return single[u - 0x2550];
    }
    if (u == 0x2502)
        return '|';
    if (u == 0x2500)
        return '-';
    if (u >= 0x250C && u <= 0x254F)
        return '+';
    switch (u)
    {
    case 0x2010: case 0x2011: case 0x2012: case 0x2013: case 0x2014: case 0x2212:
        return '-';
    case 0x2018: case 0x2019: case 0x201A: case 0x2032:
        return '\'';
    case 0x201C: case 0x201D: case 0x201E: case 0x2033:
        return '"';
    case 0x2022: case 0x25CF: case 0x2219:
        return 0x00B7;
    case 0x00B7: case 0x2714: case 0x2713:
        return '*';
    case 0x2039:
        return '<';
    case 0x203A:
        return '>';
    case 0x00A0: case 0x2009: case 0x202F:
        return ' ';
    case 0x25B2: case 0x2191:
        return '^';
    case 0x25BC: case 0x2193:
        return 'v';
    default:
        return 0;
    }
}

gsize
g_iconv (GIConv c, gchar **in, gsize *inleft, gchar **out, gsize *outleft)
{
    if (in == NULL || *in == NULL)
        return 0;
    while (*inleft > 0)
    {
        const guchar *s = (const guchar *) *in;
        gunichar u = 0;
        int n = 1, m = 1;
        gchar b[8];

        switch (c->from.kind)
        {
        case CS_UTF8:
            n = decode (s, *inleft, &u);
            break;
        case CS_UCS2LE:
        case CS_UCS2BE:
            n = *inleft < 2 ? -1 : 2;
            if (n == 2)
                u = c->from.kind == CS_UCS2LE ? s[0] | (s[1] << 8) : (s[0] << 8) | s[1];
            break;
        default:
            u = s[0];
            if (u >= 0x80)
            {
                u = c->from.hi != NULL ? c->from.hi[u - 0x80] : 0;
                if (u == 0)
                    n = 0;
            }
            break;
        }
        if (n < 0)
        {
            errno = EINVAL;
            return (gsize) -1;
        }
        if (n == 0)
        {
            if (c->ignore)
            {
                (*in)++;
                (*inleft)--;
                continue;
            }
            errno = EILSEQ;
            return (gsize) -1;
        }
        switch (c->to.kind)
        {
        case CS_UTF8:
            m = g_unichar_to_utf8 (u, b);
            break;
        case CS_UCS2LE:
        case CS_UCS2BE:
            m = 2;
            b[c->to.kind == CS_UCS2LE ? 0 : 1] = (gchar) (u & 0xFF);
            b[c->to.kind == CS_UCS2LE ? 1 : 0] = (gchar) ((u >> 8) & 0xFF);
            break;
        default:
            {
                int x = to_byte (c, u);

                if (x < 0)
                {
                    gunichar w = u;

                    while (x < 0 && (w = similar (w)) != 0)
                        x = to_byte (c, w);
                }
                if (x < 0 && c->translit)
                    x = '?';
                if (x < 0)
                {
                    if (!c->ignore)
                    {
                        errno = EILSEQ;
                        return (gsize) -1;
                    }
                    m = 0;
                }
                b[0] = (gchar) x;
            }
            break;
        }
        if (*outleft < (gsize) m)
        {
            errno = E2BIG;
            return (gsize) -1;
        }
        memcpy (*out, b, (size_t) m);
        *out += m;
        *outleft -= (gsize) m;
        *in += n;
        *inleft -= (gsize) n;
    }
    return 0;
}

gchar *
g_convert_with_iconv (const gchar *s, gssize len, GIConv c, gsize *nread, gsize *nwritten,
                      GError **err)
{
    gsize left = len < 0 ? strlen (s) : (gsize) len, room, cap = left * 4 + 8;
    gchar *in = (gchar *) s, *buf = (gchar *) g_malloc (cap), *out = buf;
    gsize r;

    /* no supported character needs more than four bytes of output per input byte */
    room = cap - 2;
    r = g_iconv (c, &in, &left, &out, &room);
    if (nread != NULL)
        *nread = (gsize) (in - s);
    if (r == (gsize) -1 && (errno != EINVAL || nread == NULL))
    {
        if (nwritten != NULL)
            *nwritten = 0;
        g_set_error (err, G_CONVERT_ERROR,
                     errno == EINVAL ? G_CONVERT_ERROR_PARTIAL_INPUT :
                     G_CONVERT_ERROR_ILLEGAL_SEQUENCE,
                     "Invalid byte sequence in conversion input");
        g_free (buf);
        return NULL;
    }
    out[0] = out[1] = '\0';
    if (nwritten != NULL)
        *nwritten = (gsize) (out - buf);
    return buf;
}

/* Only the UTF-8 screen code uses this, which the OS/2 port never selects */
gchar *
g_utf8_collate_key (const gchar *s, gssize len)
{
    return g_utf8_casefold (s, len);
}

/* The messages of the run-time library are in the codepage of the system already */
gchar *
g_locale_from_utf8 (const gchar *s, gssize len, gsize *nread, gsize *nwritten, GError **err)
{
    gsize n = len < 0 ? strlen (s) : (gsize) len;

    (void) err;
    if (nread != NULL)
        *nread = n;
    if (nwritten != NULL)
        *nwritten = n;
    return g_strndup (s, n);
}
