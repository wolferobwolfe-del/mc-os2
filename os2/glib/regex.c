/*
   Minimal GLib-compatible API for the OS/2 port of GNU Midnight Commander:
   Perl-style regular expressions, matched by a backtracking virtual machine.

   Supported: literals and escapes, . [] [[:class:]] \d \D \w \W \s \S \h \b \B,
   anchors, capturing, non-capturing and atomic groups, inline flags,
   lookahead and lookbehind, greedy, lazy and possessive quantifiers,
   back references, \Q...\E.

   Copyright (C) 2026 The mc-os2 authors

   This file is part of the OS/2 port of the Midnight Commander, distributed
   under the terms of the GNU General Public License, version 3 or later.
 */
#include <config.h>
#include <ctype.h>
#include <glib.h>

#define MAX_GROUPS 100
#define MAX_REPEAT 1000
#define MAX_PROG 200000
#define MAX_STEPS 20000000

enum
{
    I_CHAR, I_ANY, I_SET, I_SPLIT, I_JMP, I_SAVE, I_BOL, I_EOL, I_BOS, I_EOS, I_EOSNL,
    I_WORDB, I_NWORDB, I_BACKREF, I_LOOK, I_ATOMIC, I_SUBEND, I_MARK, I_LOOPCHK, I_KEEP, I_MATCH
};

/* flags of I_LOOK */
#define LOOK_BEHIND 1
#define LOOK_NOT 2

typedef struct
{
    guchar op;
    guchar icase;
    guchar flag;                /* I_ANY: matches newline; I_LOOK: LOOK_* */
    gint x, y;
} Inst;

typedef struct
{
    guint32 bits[8];            /* the first 256 characters */
    gboolean negate;
    GArray *ranges;             /* pairs of gunichar above 255 */
    guint classes;              /* CLS_* applied to characters above 255 */
} Set;

#define CLS_WORD 1
#define CLS_DIGIT 2
#define CLS_SPACE 4
#define CLS_ALPHA 8
#define CLS_UPPER 16
#define CLS_LOWER 32
#define CLS_PUNCT 64
#define CLS_PRINT 128
#define CLS_NWORD 256
#define CLS_NDIGIT 512
#define CLS_NSPACE 1024

struct GRegex_
{
    GRegexCompileFlags flags;
    gboolean utf8;
    GArray *prog;               /* Inst */
    GPtrArray *sets;            /* Set */
    gint ngroups;
    gint nmarks;
};

struct GMatchInfo_
{
    gint count;
    gint n;
    gint *caps;
};

/* ---------------------------------------------------------------- compiler */

typedef struct
{
    GRegex *re;
    const gchar *p, *end, *start;
    guint cf;                   /* current flags */
    const gchar *err;
    gboolean literal;           /* inside \Q..\E */
    int depth;
} Comp;

static void parse_alt (Comp *c);

static gint
emit (Comp *c, int op, gint x, gint y)
{
    Inst i;

    if (c->re->prog->len >= MAX_PROG)
    {
        c->err = "regular expression is too large";
        return 0;
    }
    memset (&i, 0, sizeof (i));
    i.op = (guchar) op;
    i.icase = (c->cf & G_REGEX_CASELESS) != 0;
    i.x = x;
    i.y = y;
    g_array_append_vals (c->re->prog, &i, 1);
    return (gint) c->re->prog->len - 1;
}

#define INST(c,n) (((Inst *) (void *) (c)->re->prog->data) + (n))
#define HERE(c) ((gint) (c)->re->prog->len)

static void
set_free (gpointer p)
{
    Set *s = (Set *) p;

    if (s->ranges != NULL)
        g_array_free (s->ranges, TRUE);
    g_free (s);
}

static Set *
set_new (void)
{
    return g_new0 (Set, 1);
}

static void
set_range (Set *s, gunichar a, gunichar b)
{
    gunichar i;

    for (i = a; i <= b && i < 256; i++)
        s->bits[i >> 5] |= 1U << (i & 31);
    if (b > 255)
    {
        gunichar r[2];

        r[0] = MAX (a, 256);
        r[1] = b;
        if (s->ranges == NULL)
            s->ranges = g_array_new (FALSE, FALSE, sizeof (gunichar));
        g_array_append_vals (s->ranges, r, 2);
    }
}

static gboolean
in_class (gunichar c, guint cls, gboolean utf8)
{
    if (!utf8 && c > 127)
    {
        /* single byte text in the codepage of the process */
        int i = (int) (c & 0xFF);

        switch (cls)
        {
        case CLS_WORD:
        case CLS_ALPHA:
            return isalpha (i) != 0;
        case CLS_UPPER:
            return isupper (i) != 0;
        case CLS_LOWER:
            return islower (i) != 0;
        case CLS_PUNCT:
            return ispunct (i) != 0;
        case CLS_PRINT:
            return TRUE;
        default:
            return FALSE;
        }
    }
    if (c > 127)
        switch (cls)
        {
        case CLS_WORD:
            return g_unichar_isalnum (c);
        case CLS_ALPHA:
            return g_unichar_isalpha (c);
        case CLS_DIGIT:
            return FALSE;
        case CLS_SPACE:
            return g_unichar_isspace (c);
        case CLS_UPPER:
            return g_unichar_type (c) == G_UNICODE_UPPERCASE_LETTER;
        case CLS_LOWER:
            return g_unichar_type (c) == G_UNICODE_LOWERCASE_LETTER;
        case CLS_PUNCT:
            return g_unichar_ispunct (c);
        case CLS_PRINT:
            return g_unichar_isprint (c);
        default:
            return FALSE;
        }
    switch (cls)
    {
    case CLS_WORD:
        return g_ascii_isalnum ((int) c) || c == '_';
    case CLS_ALPHA:
        return g_ascii_isalpha ((int) c);
    case CLS_DIGIT:
        return g_ascii_isdigit ((int) c);
    case CLS_SPACE:
        return g_ascii_isspace ((int) c);
    case CLS_UPPER:
        return g_ascii_isupper ((int) c);
    case CLS_LOWER:
        return g_ascii_islower ((int) c);
    case CLS_PUNCT:
        return g_ascii_ispunct ((int) c);
    case CLS_PRINT:
        return g_ascii_isprint ((int) c);
    default:
        return FALSE;
    }
}

static void
set_class (Comp *c, Set *s, guint cls, gboolean neg)
{
    gunichar i;

    for (i = 0; i < 256; i++)
        if (in_class (i, cls, c->re->utf8) != neg)
            s->bits[i >> 5] |= 1U << (i & 31);
    if (!neg)
        s->classes |= cls;
    else if (cls == CLS_WORD)
        s->classes |= CLS_NWORD;
    else if (cls == CLS_DIGIT)
        s->classes |= CLS_NDIGIT;
    else
        s->classes |= CLS_NSPACE;
}

static gboolean
set_has (const Set *s, gunichar c)
{
    guint i;

    if (c < 256)
        return (s->bits[c >> 5] >> (c & 31)) & 1;
    if (s->ranges != NULL)
        for (i = 0; i + 1 < s->ranges->len; i += 2)
            if (c >= g_array_index (s->ranges, gunichar, i)
                && c <= g_array_index (s->ranges, gunichar, i + 1))
                return TRUE;
    for (i = CLS_WORD; i <= CLS_PRINT; i <<= 1)
        if ((s->classes & i) != 0 && in_class (c, i, TRUE))
            return TRUE;
    if ((s->classes & CLS_NWORD) != 0 && !in_class (c, CLS_WORD, TRUE))
        return TRUE;
    if ((s->classes & CLS_NDIGIT) != 0)
        return TRUE;
    return (s->classes & CLS_NSPACE) != 0 && !in_class (c, CLS_SPACE, TRUE);
}

static void
emit_set (Comp *c, Set *s)
{
    g_ptr_array_add (c->re->sets, s);
    emit (c, I_SET, (gint) c->re->sets->len - 1, 0);
}

static gunichar
next_char (Comp *c)
{
    gunichar u;

    if (c->re->utf8)
    {
        u = g_utf8_get_char_validated (c->p, (gssize) (c->end - c->p));
        if (u < 0x110000)
        {
            c->p = g_utf8_next_char (c->p);
            return u;
        }
    }
    return (guchar) *c->p++;
}

/* A character escape after the backslash; returns FALSE if it is not one */
static gboolean
char_escape (Comp *c, gunichar *out)
{
    gchar e = *c->p;
    gunichar v = 0;
    int i, d;

    switch (e)
    {
    case 'n': *out = '\n'; break;
    case 't': *out = '\t'; break;
    case 'r': *out = '\r'; break;
    case 'f': *out = '\f'; break;
    case 'a': *out = 7; break;
    case 'e': *out = 27; break;
    case 'c':
        c->p++;
        if (c->p >= c->end)
        {
            c->err = "\\c at end of pattern";
            return TRUE;
        }
        *out = (gunichar) (g_ascii_toupper (*c->p) ^ 64) & 0x7F;
        break;
    case 'x':
        c->p++;
        if (c->p < c->end && *c->p == '{')
        {
            for (c->p++; c->p < c->end && *c->p != '}'; c->p++)
            {
                d = g_ascii_xdigit_value (*c->p);
                if (d < 0 || v > 0x10FFFF)
                    break;
                v = v * 16 + (gunichar) d;
            }
            if (c->p >= c->end || *c->p != '}')
                c->err = "invalid \\x{} escape";
            else
                c->p++;
        }
        else
            for (i = 0; i < 2 && c->p < c->end && (d = g_ascii_xdigit_value (*c->p)) >= 0; i++, c->p++)
                v = v * 16 + (gunichar) d;
        *out = v;
        return TRUE;
    case '0':
        for (i = 0; i < 3 && c->p < c->end && *c->p >= '0' && *c->p <= '7'; i++, c->p++)
            v = v * 8 + (gunichar) (*c->p - '0');
        *out = v;
        return TRUE;
    default:
        if (g_ascii_isalnum (e))
            return FALSE;
        *out = next_char (c);
        return TRUE;
    }
    c->p++;
    return TRUE;
}

static gboolean
class_escape (gchar e, guint *cls, gboolean *neg)
{
    *neg = g_ascii_isupper (e);
    switch (g_ascii_tolower (e))
    {
    case 'd': *cls = CLS_DIGIT; return TRUE;
    case 'w': *cls = CLS_WORD; return TRUE;
    case 's': *cls = CLS_SPACE; return TRUE;
    default: return FALSE;
    }
}

static void
posix_class (Comp *c, Set *s, const gchar *n, gsize len)
{
    static const struct { const gchar *name; guint cls; } t[] = {
        {"alpha", CLS_ALPHA}, {"digit", CLS_DIGIT}, {"space", CLS_SPACE}, {"upper", CLS_UPPER},
        {"lower", CLS_LOWER}, {"punct", CLS_PUNCT}, {"print", CLS_PRINT}, {"word", CLS_WORD},
        {"graph", CLS_ALPHA | CLS_DIGIT | CLS_PUNCT}, {"alnum", CLS_ALPHA | CLS_DIGIT},
        {"blank", 0}, {"cntrl", 0}, {"xdigit", 0}
    };
    guint i, b;

    for (i = 0; i < G_N_ELEMENTS (t); i++)
        if (strlen (t[i].name) == len && strncmp (t[i].name, n, len) == 0)
        {
            for (b = 1; b <= CLS_PRINT; b <<= 1)
                if ((t[i].cls & b) != 0)
                    set_class (c, s, b, FALSE);
            if (t[i].cls == 0)
                switch (n[0])
                {
                case 'b':
                    set_range (s, ' ', ' ');
                    set_range (s, '\t', '\t');
                    break;
                case 'c':
                    set_range (s, 0, 31);
                    set_range (s, 127, 127);
                    break;
                default:
                    set_range (s, '0', '9');
                    set_range (s, 'a', 'f');
                    set_range (s, 'A', 'F');
                    break;
                }
            return;
        }
    c->err = "unknown POSIX class name";
}

static void
parse_set (Comp *c)
{
    Set *s = set_new ();
    gboolean first = TRUE;

    if (c->p < c->end && *c->p == '^')
    {
        s->negate = TRUE;
        c->p++;
    }
    while (c->err == NULL)
    {
        gunichar a, b;
        guint cls;
        gboolean neg;

        if (c->p >= c->end)
        {
            c->err = "missing terminating ] for character class";
            break;
        }
        if (*c->p == ']' && !first)
        {
            c->p++;
            break;
        }
        first = FALSE;
        if (*c->p == '[' && c->p + 1 < c->end && c->p[1] == ':')
        {
            const gchar *q = g_strstr_len (c->p + 2, (gssize) (c->end - c->p - 2), ":]");

            if (q != NULL)
            {
                posix_class (c, s, c->p + 2, (gsize) (q - c->p - 2));
                c->p = q + 2;
                continue;
            }
        }
        if (*c->p == '\\' && c->p + 1 < c->end)
        {
            c->p++;
            if (class_escape (*c->p, &cls, &neg))
            {
                c->p++;
                set_class (c, s, cls, neg);
                continue;
            }
            if (*c->p == 'b')
            {
                a = '\b';
                c->p++;
            }
            else if (*c->p >= '1' && *c->p <= '7')
            {
                int i;

                for (a = 0, i = 0; i < 3 && c->p < c->end && *c->p >= '0' && *c->p <= '7'; i++)
                    a = a * 8 + (gunichar) (*c->p++ - '0');
            }
            else if (!char_escape (c, &a))
                a = next_char (c);
        }
        else
            a = next_char (c);
        b = a;
        if (c->p + 1 < c->end && *c->p == '-' && c->p[1] != ']')
        {
            const gchar *save = c->p;

            c->p++;
            if (*c->p == '\\' && c->p + 1 < c->end)
            {
                c->p++;
                if (class_escape (*c->p, &cls, &neg))
                {
                    c->p = save;        /* the dash is literal */
                    b = a;
                }
                else if (!char_escape (c, &b))
                    b = next_char (c);
            }
            else
                b = next_char (c);
            if (c->p != save && b < a)
                c->err = "range out of order in character class";
        }
        if (c->err == NULL)
            set_range (s, a, b);
    }
    emit_set (c, s);
}

static guint
flag_letter (gchar x)
{
    switch (x)
    {
    case 'i': return G_REGEX_CASELESS;
    case 'm': return G_REGEX_MULTILINE;
    case 's': return G_REGEX_DOTALL;
    case 'x': return G_REGEX_EXTENDED;
    default: return 0;
    }
}

/* returns FALSE if nothing was compiled that a quantifier may follow */
static gboolean
parse_group (Comp *c)
{
    guint saved = c->cf;
    gint n = -1, at = -1;

    if (++c->depth > 200)
    {
        c->err = "parentheses are too deeply nested";
        return FALSE;
    }
    if (c->p < c->end && *c->p == '?')
    {
        gchar x;

        c->p++;
        x = c->p < c->end ? *c->p : '\0';
        if (x == '#')
        {
            while (c->p < c->end && *c->p != ')')
                c->p++;
            if (c->p >= c->end)
                c->err = "missing ) after (?# comment";
            else
                c->p++;
            c->depth--;
            return FALSE;
        }
        if (x == ':')
            c->p++;
        else if (x == '>')
        {
            c->p++;
            at = emit (c, I_ATOMIC, 0, 0);
        }
        else if (x == '=' || x == '!')
        {
            c->p++;
            at = emit (c, I_LOOK, 0, 0);
            INST (c, at)->flag = x == '!' ? LOOK_NOT : 0;
        }
        else if (x == '<' && c->p + 1 < c->end && (c->p[1] == '=' || c->p[1] == '!'))
        {
            at = emit (c, I_LOOK, 0, 0);
            INST (c, at)->flag = (guchar) (LOOK_BEHIND | (c->p[1] == '!' ? LOOK_NOT : 0));
            c->p += 2;
        }
        else if (x == '<' || x == 'P' || x == '\'')
        {
            /* a named group is captured by number only */
            const gchar close = x == '\'' ? '\'' : '>';

            while (c->p < c->end && *c->p != close && *c->p != ')')
                c->p++;
            if (x == '\'' && c->p < c->end)
                for (c->p++; c->p < c->end && *c->p != close; c->p++)
                    ;
            if (c->p >= c->end || *c->p != close)
                c->err = "syntax error in subpattern name";
            else
            {
                c->p++;
                n = ++c->re->ngroups;
            }
        }
        else
        {
            gboolean on = TRUE;

            for (; c->p < c->end && *c->p != ')' && *c->p != ':'; c->p++)
            {
                guint f = flag_letter (*c->p);

                if (*c->p == '-')
                    on = FALSE;
                else if (f == 0)
                {
                    c->err = "unrecognized character after (?";
                    break;
                }
                else
                    c->cf = on ? c->cf | f : c->cf & ~f;
            }
            if (c->p >= c->end)
                c->err = "missing )";
            if (c->err != NULL)
                return FALSE;
            if (*c->p++ == ')')
            {
                /* the setting lasts until the end of the enclosing group */
                c->depth--;
                return FALSE;
            }
        }
    }
    else
        n = ++c->re->ngroups;
    if (n >= MAX_GROUPS)
        c->err = "too many capturing groups";
    if (c->err != NULL)
        return FALSE;
    if (n >= 0)
        emit (c, I_SAVE, 2 * n, 0);
    parse_alt (c);
    if (c->err == NULL && (c->p >= c->end || *c->p != ')'))
        c->err = "missing )";
    if (c->err != NULL)
        return FALSE;
    c->p++;
    c->cf = saved;
    c->depth--;
    if (n >= 0)
        emit (c, I_SAVE, 2 * n + 1, 0);
    if (at >= 0)
    {
        emit (c, I_SUBEND, 0, 0);
        INST (c, at)->x = HERE (c);
    }
    return TRUE;
}

/* Append a copy of prog[from..to), moving jumps that point into it */
static void
copy_code (Comp *c, gint from, gint to)
{
    gint i, d = HERE (c) - from;

    for (i = from; i < to && c->err == NULL; i++)
    {
        Inst t = *INST (c, i);

        if (t.op == I_SPLIT || t.op == I_JMP || t.op == I_LOOK || t.op == I_ATOMIC)
        {
            if (t.x >= from && t.x <= to)
                t.x += d;
            if (t.op == I_SPLIT && t.y >= from && t.y <= to)
                t.y += d;
        }
        if (c->re->prog->len >= MAX_PROG)
            c->err = "regular expression is too large";
        else
            g_array_append_vals (c->re->prog, &t, 1);
    }
}

/* Make room for one instruction at the given place */
static void
insert_inst (Comp *c, gint at, int op)
{
    Inst t;
    gint i;

    memset (&t, 0, sizeof (t));
    t.op = (guchar) op;
    g_array_insert_vals (c->re->prog, (guint) at, &t, 1);
    for (i = at + 1; i < HERE (c); i++)
    {
        Inst *q = INST (c, i);

        if (q->op == I_SPLIT || q->op == I_JMP || q->op == I_LOOK || q->op == I_ATOMIC)
        {
            if (q->x >= at)
                q->x++;
            if (q->op == I_SPLIT && q->y >= at)
                q->y++;
        }
    }
}

static gboolean
quantifier (Comp *c, gint *lo, gint *hi)
{
    const gchar *q = c->p;
    gint a = 0, b;

    if (q >= c->end || c->literal)
        return FALSE;
    switch (*q)
    {
    case '*': *lo = 0; *hi = -1; c->p++; return TRUE;
    case '+': *lo = 1; *hi = -1; c->p++; return TRUE;
    case '?': *lo = 0; *hi = 1; c->p++; return TRUE;
    case '{': break;
    default: return FALSE;
    }
    q++;
    if (q >= c->end || !g_ascii_isdigit (*q))
        return FALSE;           /* a literal brace */
    for (; q < c->end && g_ascii_isdigit (*q); q++)
        a = MIN (a * 10 + *q - '0', 100000);
    b = a;
    if (q < c->end && *q == ',')
    {
        q++;
        b = -1;
        if (q < c->end && g_ascii_isdigit (*q))
            for (b = 0; q < c->end && g_ascii_isdigit (*q); q++)
                b = MIN (b * 10 + *q - '0', 100000);
    }
    if (q >= c->end || *q != '}')
        return FALSE;
    c->p = q + 1;
    if (a > MAX_REPEAT || b > MAX_REPEAT)
        c->err = "number too big in {} quantifier";
    else if (b >= 0 && b < a)
        c->err = "numbers out of order in {} quantifier";
    *lo = a;
    *hi = b;
    return TRUE;
}

static void
set_split (Comp *c, gint at, gint body, gint after, gboolean lazy)
{
    INST (c, at)->x = lazy ? after : body;
    INST (c, at)->y = lazy ? body : after;
}

static void
repeat (Comp *c, gint from, gint lo, gint hi, gboolean lazy)
{
    gint to = HERE (c), i, len = to - from;
    Inst *body;

    if (len == 0)
        return;
    /* keep the piece aside and rebuild the program from it */
    body = (Inst *) g_memdup2 (INST (c, from), (gsize) len * sizeof (Inst));
    if (lo == 0)
        g_array_set_size (c->re->prog, (guint) from);
    for (i = 1; i < lo; i++)
        copy_code (c, from, to);

#define PUT_BODY() \
    do { \
        gint at_ = HERE (c), j_; \
        for (j_ = 0; j_ < len && c->err == NULL; j_++) \
        { \
            Inst t_ = body[j_]; \
            if (t_.op == I_SPLIT || t_.op == I_JMP || t_.op == I_LOOK || t_.op == I_ATOMIC) \
            { \
                t_.x += at_ - from; \
                if (t_.op == I_SPLIT) \
                    t_.y += at_ - from; \
            } \
            if (c->re->prog->len >= MAX_PROG) \
                c->err = "regular expression is too large"; \
            else \
                g_array_append_vals (c->re->prog, &t_, 1); \
        } \
    } while (0)

    if (hi < 0)
    {
        /* L: split body,out; mark; body; loopchk; jmp L.  The check stops
           iterations which match the empty string */
        gint l = emit (c, I_SPLIT, 0, 0), b = HERE (c);
        gboolean simple = len == 1 && body[0].op <= I_SET;
        gint m = simple ? 0 : c->re->nmarks++;

        if (!simple)
            emit (c, I_MARK, m, 0);
        PUT_BODY ();
        if (!simple)
            emit (c, I_LOOPCHK, m, 0);
        emit (c, I_JMP, l, 0);
        if (c->err == NULL)
            set_split (c, l, b, HERE (c), lazy);
    }
    else
    {
        GArray *splits = g_array_new (FALSE, FALSE, sizeof (gint));
        guint k;

        for (i = lo; i < hi && c->err == NULL; i++)
        {
            gint s = emit (c, I_SPLIT, 0, 0);

            g_array_append_val (splits, s);
            PUT_BODY ();
        }
        for (k = 0; k < splits->len && c->err == NULL; k++)
        {
            gint s = g_array_index (splits, gint, k);

            set_split (c, s, s + 1, HERE (c), lazy);
        }
        g_array_free (splits, TRUE);
    }
#undef PUT_BODY
    g_free (body);
}

static gboolean
parse_atom (Comp *c)
{
    gunichar u;
    guint cls;
    gboolean neg;
    gint i;

    if (c->literal)
    {
        if (c->p + 1 < c->end && c->p[0] == '\\' && c->p[1] == 'E')
        {
            c->p += 2;
            c->literal = FALSE;
            return FALSE;
        }
        u = next_char (c);
        emit (c, I_CHAR, (gint) u, 0);
        return TRUE;
    }
    switch (*c->p)
    {
    case '(':
        c->p++;
        return parse_group (c);
    case '[':
        c->p++;
        parse_set (c);
        return TRUE;
    case '.':
        c->p++;
        i = emit (c, I_ANY, 0, 0);
        INST (c, i)->flag = (c->cf & G_REGEX_DOTALL) != 0;
        return TRUE;
    case '^':
        c->p++;
        emit (c, (c->cf & G_REGEX_MULTILINE) != 0 ? I_BOL : I_BOS, 0, 0);
        return TRUE;
    case '$':
        c->p++;
        emit (c, (c->cf & G_REGEX_MULTILINE) != 0 ? I_EOL : I_EOSNL, 0, 0);
        return TRUE;
    case '*':
    case '+':
    case '?':
        c->err = "nothing to repeat";
        return FALSE;
    case '\\':
        break;
    default:
        if ((c->cf & G_REGEX_EXTENDED) != 0)
        {
            if (g_ascii_isspace (*c->p))
            {
                c->p++;
                return FALSE;
            }
            if (*c->p == '#')
            {
                while (c->p < c->end && *c->p != '\n')
                    c->p++;
                return FALSE;
            }
        }
        u = next_char (c);
        emit (c, I_CHAR, (gint) u, 0);
        return TRUE;
    }

    c->p++;
    if (c->p >= c->end)
    {
        c->err = "\\ at end of pattern";
        return FALSE;
    }
    if (class_escape (*c->p, &cls, &neg))
    {
        Set *s = set_new ();

        c->p++;
        set_class (c, s, cls, neg);
        emit_set (c, s);
        return TRUE;
    }
    switch (*c->p)
    {
    case 'Q': c->p++; c->literal = TRUE; return FALSE;
    case 'E': c->p++; return FALSE;
    case 'b': c->p++; emit (c, I_WORDB, 0, 0); return TRUE;
    case 'B': c->p++; emit (c, I_NWORDB, 0, 0); return TRUE;
    case 'A': c->p++; emit (c, I_BOS, 0, 0); return TRUE;
    case 'z': c->p++; emit (c, I_EOS, 0, 0); return TRUE;
    case 'Z': c->p++; emit (c, I_EOSNL, 0, 0); return TRUE;
    case 'K': c->p++; emit (c, I_KEEP, 0, 0); return TRUE;
    case 'h':
    case 'H':
        {
            Set *s = set_new ();

            s->negate = *c->p == 'H';
            c->p++;
            set_range (s, ' ', ' ');
            set_range (s, '\t', '\t');
            emit_set (c, s);
            return TRUE;
        }
    default:
        break;
    }
    if (*c->p >= '1' && *c->p <= '9')
    {
        gint n = 0;

        while (c->p < c->end && g_ascii_isdigit (*c->p) && n < MAX_GROUPS)
            n = n * 10 + *c->p++ - '0';
        if (n >= MAX_GROUPS)
            c->err = "reference to non-existent subpattern";
        emit (c, I_BACKREF, n, 0);
        return TRUE;
    }
    if (!char_escape (c, &u))
    {
        c->err = "unrecognized character follows \\";
        return FALSE;
    }
    emit (c, I_CHAR, (gint) u, 0);
    return TRUE;
}

static void
parse_seq (Comp *c)
{
    while (c->err == NULL && c->p < c->end && (c->literal || (*c->p != '|' && *c->p != ')')))
    {
        gint from = HERE (c), lo, hi;
        gint groups = c->re->ngroups;

        (void) groups;
        if (!parse_atom (c))
            continue;
        while (c->err == NULL && quantifier (c, &lo, &hi))
        {
            gboolean lazy = FALSE, possessive = FALSE;

            if (c->p < c->end && *c->p == '?')
            {
                lazy = TRUE;
                c->p++;
            }
            else if (c->p < c->end && *c->p == '+')
            {
                possessive = TRUE;
                c->p++;
            }
            if (c->err != NULL)
                break;
            repeat (c, from, lo, hi, lazy != ((c->cf & G_REGEX_UNGREEDY) != 0));
            if (possessive && c->err == NULL)
            {
                insert_inst (c, from, I_ATOMIC);
                emit (c, I_SUBEND, 0, 0);
                INST (c, from)->x = HERE (c);
            }
        }
    }
}

static void
parse_alt (Comp *c)
{
    gint from = HERE (c);
    GArray *jumps = g_array_new (FALSE, FALSE, sizeof (gint));
    guint i;

    parse_seq (c);
    while (c->err == NULL && c->p < c->end && *c->p == '|')
    {
        gint j;

        c->p++;
        insert_inst (c, from, I_SPLIT);
        for (i = 0; i < jumps->len; i++)
            if (g_array_index (jumps, gint, i) >= from)
                g_array_index (jumps, gint, i)++;
        j = emit (c, I_JMP, 0, 0);
        INST (c, from)->x = from + 1;
        INST (c, from)->y = HERE (c);
        g_array_append_val (jumps, j);
        from = HERE (c);
        parse_seq (c);
    }
    if (c->err == NULL)
        for (i = 0; i < jumps->len; i++)
            INST (c, g_array_index (jumps, gint, i))->x = HERE (c);
    g_array_free (jumps, TRUE);
}

GRegex *
g_regex_new (const gchar *pat, GRegexCompileFlags cf, GRegexMatchFlags mf, GError **err)
{
    Comp c;
    GRegex *re = g_new0 (GRegex, 1);
    guint i;

    (void) mf;
    re->flags = cf;
    re->utf8 = (cf & G_REGEX_RAW) == 0;
    re->prog = g_array_new (FALSE, FALSE, sizeof (Inst));
    re->sets = g_ptr_array_new_with_free_func (set_free);
    memset (&c, 0, sizeof (c));
    c.re = re;
    c.start = c.p = pat;
    c.end = pat + strlen (pat);
    c.cf = cf;
    emit (&c, I_SAVE, 0, 0);
    parse_alt (&c);
    if (c.err == NULL && c.p < c.end)
        c.err = "unmatched parentheses";
    emit (&c, I_SAVE, 1, 0);
    emit (&c, I_MATCH, 0, 0);
    for (i = 0; c.err == NULL && i < re->prog->len; i++)
        if (g_array_index (re->prog, Inst, i).op == I_BACKREF
            && g_array_index (re->prog, Inst, i).x > re->ngroups)
            c.err = "reference to non-existent subpattern";
    if (c.err != NULL)
    {
        g_set_error (err, g_quark_from_static_string ("g-regex-error-quark"), 0,
                     "Error while compiling regular expression '%s' at char %d: %s", pat,
                     (int) (c.p - pat), c.err);
        g_regex_unref (re);
        return NULL;
    }
    return re;
}

void
g_regex_unref (GRegex *re)
{
    if (re == NULL)
        return;
    g_array_free (re->prog, TRUE);
    g_ptr_array_free (re->sets, TRUE);
    g_free (re);
}

GRegexCompileFlags
g_regex_get_compile_flags (const GRegex *re)
{
    return re->flags;
}

/* ----------------------------------------------------------------- matcher */

typedef struct
{
    gint pc;                    /* >= 0: where to resume; < 0: restore slot -pc-1 */
    gint val;
} Back;

typedef struct
{
    const GRegex *re;
    const gchar *s;
    gint len;
    gint *slot;                 /* captures, then loop marks */
    gint nslot;
    Back *stk;
    gint sp, cap;
    glong steps;
    gint keep;
    gboolean fail;              /* out of steps or memory */
} Run;

static void
push (Run *r, gint pc, gint val)
{
    if (r->sp == r->cap)
    {
        gint n = r->cap == 0 ? 256 : r->cap * 2;
        Back *b = g_try_renew (Back, r->stk, n);

        if (b == NULL)
        {
            r->fail = TRUE;
            return;
        }
        r->stk = b;
        r->cap = n;
    }
    r->stk[r->sp].pc = pc;
    r->stk[r->sp++].val = val;
}

static void
set_slot (Run *r, gint i, gint v)
{
    push (r, -i - 1, r->slot[i]);
    r->slot[i] = v;
}

static gunichar
char_at (const Run *r, gint pos, gint *n)
{
    guchar b = (guchar) r->s[pos];

    *n = 1;
    if (b >= 0x80 && r->re->utf8)
    {
        gunichar u = g_utf8_get_char_validated (r->s + pos, r->len - pos);

        if (u < 0x110000)
        {
            *n = g_utf8_skip[b];
            return u;
        }
    }
    return b;
}

static gunichar
fold (const Run *r, gunichar c)
{
    if (c < 128)
        return c >= 'A' && c <= 'Z' ? c + 32 : c;
    return r->re->utf8 ? g_unichar_tolower (c) : (gunichar) (guchar) tolower ((int) c);
}

static gunichar
unfold (const Run *r, gunichar c)
{
    if (c < 128)
        return c >= 'a' && c <= 'z' ? c - 32 : c;
    return r->re->utf8 ? g_unichar_toupper (c) : (gunichar) (guchar) toupper ((int) c);
}

static gboolean
word_at (const Run *r, gint pos)
{
    gint n;

    if (pos < 0 || pos >= r->len)
        return FALSE;
    if (r->re->utf8)
        while (pos > 0 && ((guchar) r->s[pos] & 0xC0) == 0x80)
            pos--;
    return in_class (char_at (r, pos, &n), CLS_WORD, r->re->utf8);
}

/* Run from pc at pos.  Returns the end position or -1; captures made on the
   successful path are kept, with their undo records left on the stack.  If
   must_end >= 0, a sub-expression has to end exactly there. */
static gint
run (Run *r, gint pc, gint pos, gint must_end)
{
    const Inst *prog = (const Inst *) (const void *) r->re->prog->data;
    const gint base = r->sp;

    while (TRUE)
    {
        const Inst *i = prog + pc;
        gboolean ok = TRUE;
        gint n;
        gunichar c;

        if (++r->steps > MAX_STEPS)
            r->fail = TRUE;
        if (r->fail)
            return -1;
        switch (i->op)
        {
        case I_CHAR:
            if (pos >= r->len)
                ok = FALSE;
            else
            {
                c = char_at (r, pos, &n);
                ok = c == (gunichar) i->x || (i->icase && fold (r, c) == fold (r, (gunichar) i->x));
                pos += n;
            }
            pc++;
            break;
        case I_ANY:
            ok = pos < r->len && (i->flag || r->s[pos] != '\n');
            if (ok)
            {
                char_at (r, pos, &n);
                pos += n;
            }
            pc++;
            break;
        case I_SET:
            if (pos >= r->len)
                ok = FALSE;
            else
            {
                const Set *s = (const Set *) g_ptr_array_index (r->re->sets, i->x);

                c = char_at (r, pos, &n);
                ok = set_has (s, c);
                if (!ok && i->icase)
                    ok = set_has (s, fold (r, c)) || set_has (s, unfold (r, c));
                if (s->negate)
                    ok = !ok;
                pos += n;
            }
            pc++;
            break;
        case I_SPLIT:
            push (r, i->y, pos);
            pc = i->x;
            break;
        case I_JMP:
            pc = i->x;
            break;
        case I_SAVE:
            set_slot (r, i->x, pos);
            pc++;
            break;
        case I_KEEP:
            r->keep = pos;
            pc++;
            break;
        case I_MARK:
            set_slot (r, 2 * (r->re->ngroups + 1) + i->x, pos);
            pc++;
            break;
        case I_LOOPCHK:
            /* an empty iteration leaves the loop instead of repeating */
            pc += r->slot[2 * (r->re->ngroups + 1) + i->x] == pos ? 2 : 1;
            break;
        case I_BOL:
            ok = pos == 0 || r->s[pos - 1] == '\n';
            pc++;
            break;
        case I_EOL:
            ok = pos == r->len || r->s[pos] == '\n';
            pc++;
            break;
        case I_BOS:
            ok = pos == 0;
            pc++;
            break;
        case I_EOS:
            ok = pos == r->len;
            pc++;
            break;
        case I_EOSNL:
            ok = pos == r->len || (pos == r->len - 1 && r->s[pos] == '\n');
            pc++;
            break;
        case I_WORDB:
        case I_NWORDB:
            ok = (word_at (r, pos - 1) != word_at (r, pos)) == (i->op == I_WORDB);
            pc++;
            break;
        case I_BACKREF:
            {
                gint a = r->slot[2 * i->x], b = r->slot[2 * i->x + 1], k;

                ok = a >= 0 && b >= a && pos + (b - a) <= r->len;
                for (k = 0; ok && k < b - a; k++)
                {
                    guchar p = (guchar) r->s[a + k], q = (guchar) r->s[pos + k];

                    ok = p == q || (i->icase && p < 128 && fold (r, p) == fold (r, q));
                }
                if (ok)
                    pos += b - a;
                pc++;
            }
            break;
        case I_ATOMIC:
            {
                /* drop the alternatives inside the group, keep undo records */
                gint mark = r->sp, e = run (r, pc + 1, pos, -1), k, w = mark;

                if (e < 0)
                    ok = FALSE;
                else
                {
                    for (k = mark; k < r->sp; k++)
                        if (r->stk[k].pc < 0)
                            r->stk[w++] = r->stk[k];
                    r->sp = w;
                    pos = e;
                    pc = i->x;
                }
            }
            break;
        case I_LOOK:
            {
                gint mark = r->sp, e = -1, k, w = mark;

                if ((i->flag & LOOK_BEHIND) == 0)
                    e = run (r, pc + 1, pos, -1);
                else
                    for (k = pos; k >= 0 && e < 0 && !r->fail; k--)
                        e = run (r, pc + 1, k, pos);
                ok = (e >= 0) != ((i->flag & LOOK_NOT) != 0);
                if (e >= 0)
                {
                    if (ok)
                    {
                        for (k = mark; k < r->sp; k++)
                            if (r->stk[k].pc < 0)
                                r->stk[w++] = r->stk[k];
                        r->sp = w;
                    }
                    else
                        while (r->sp > mark)
                        {
                            r->sp--;
                            if (r->stk[r->sp].pc < 0)
                                r->slot[-r->stk[r->sp].pc - 1] = r->stk[r->sp].val;
                        }
                }
                pc = i->x;
            }
            break;
        case I_SUBEND:
            if (must_end < 0 || pos == must_end)
                return pos;
            ok = FALSE;
            break;
        case I_MATCH:
            return pos;
        default:
            return -1;
        }

        if (!ok)
        {
            /* back to the latest alternative, undoing captures on the way */
            while (TRUE)
            {
                if (r->sp == base)
                    return -1;
                r->sp--;
                if (r->stk[r->sp].pc >= 0)
                    break;
                r->slot[-r->stk[r->sp].pc - 1] = r->stk[r->sp].val;
            }
            pc = r->stk[r->sp].pc;
            pos = r->stk[r->sp].val;
        }
    }
}

gboolean
g_regex_match_full (const GRegex *re, const gchar *s, gssize len, gint start,
                    GRegexMatchFlags mf, GMatchInfo **mi, GError **err)
{
    Run r;
    const Inst *first;
    gint pos, i, e = -1;
    GMatchInfo *m = NULL;

    memset (&r, 0, sizeof (r));
    r.re = re;
    r.s = s;
    r.len = len < 0 ? (gint) strlen (s) : (gint) len;
    r.nslot = 2 * (re->ngroups + 1) + re->nmarks;
    r.slot = g_new (gint, r.nslot);
    r.keep = -1;

    /* prog[0] saves the start; what follows may rule out positions cheaply */
    first = &g_array_index (re->prog, Inst, 1);

    for (pos = start; pos <= r.len && !r.fail; pos++)
    {
        if (first->op == I_CHAR && !first->icase && first->x < 128)
        {
            const gchar *q = (const gchar *) memchr (s + pos, first->x, (size_t) (r.len - pos));

            if (q == NULL)
                break;
            pos = (gint) (q - s);
        }
        else if (first->op == I_BOS && pos > 0)
            break;
        if (re->utf8 && pos > start && pos < r.len && ((guchar) s[pos] & 0xC0) == 0x80)
            continue;
        for (i = 0; i < r.nslot; i++)
            r.slot[i] = -1;
        r.sp = 0;
        r.keep = -1;
        e = run (&r, 0, pos, -1);
        if (e >= 0 || ((mf | re->flags) & G_REGEX_ANCHORED) != 0)
            break;
    }
    if (mi != NULL)
    {
        m = g_new0 (GMatchInfo, 1);
        m->n = re->ngroups + 1;
        m->caps = r.slot;
        if (e >= 0)
        {
            if (r.keep >= 0)
                m->caps[0] = r.keep;
            /* like PCRE, count up to the last group that took part */
            for (i = m->n; i > 0 && m->caps[2 * i - 1] < 0; i--)
                ;
            m->count = i;
        }
        *mi = m;
    }
    else
        g_free (r.slot);
    g_free (r.stk);
    if (r.fail)
        g_set_error (err, g_quark_from_static_string ("g-regex-error-quark"), 1,
                     "Regular expression is too complex for this text");
    return e >= 0;
}

gint
g_match_info_get_match_count (const GMatchInfo *m)
{
    return m->count;
}

gboolean
g_match_info_fetch_pos (const GMatchInfo *m, gint n, gint *start, gint *end)
{
    if (n < 0 || n >= m->count)
        return FALSE;
    if (start != NULL)
        *start = m->caps[2 * n];
    if (end != NULL)
        *end = m->caps[2 * n + 1];
    return TRUE;
}

void
g_match_info_free (GMatchInfo *m)
{
    if (m != NULL)
    {
        g_free (m->caps);
        g_free (m);
    }
}
