/*
   Minimal GLib-compatible API for the OS/2 port of GNU Midnight Commander:
   .ini style key files.  Comments and the order of keys are preserved.

   Copyright (C) 2026 The mc-os2 authors

   This file is part of the OS/2 port of the Midnight Commander, distributed
   under the terms of the GNU General Public License, version 3 or later.
 */
#include <config.h>
#include <glib.h>

typedef struct Item
{
    gchar *key;                 /* NULL: a comment or an empty line, kept in value */
    gchar *value;
    struct Item *next;
} Item;

typedef struct Group
{
    gchar *name;                /* NULL: what precedes the first group */
    Item *items;
    struct Group *next;
} Group;

struct GKeyFile_
{
    Group *groups;
};

#define KF_ERROR g_quark_from_static_string ("g-key-file-error-quark")

enum { KF_UNKNOWN_ENCODING, KF_PARSE, KF_NOT_FOUND, KF_KEY_NOT_FOUND, KF_GROUP_NOT_FOUND, KF_INVALID_VALUE };

static void
free_items (Item *i)
{
    while (i != NULL)
    {
        Item *n = i->next;

        g_free (i->key);
        g_free (i->value);
        g_free (i);
        i = n;
    }
}

static void
clear (GKeyFile *k)
{
    while (k->groups != NULL)
    {
        Group *g = k->groups;

        k->groups = g->next;
        free_items (g->items);
        g_free (g->name);
        g_free (g);
    }
}

GKeyFile *
g_key_file_new (void)
{
    GKeyFile *k = g_new0 (GKeyFile, 1);

    k->groups = g_new0 (Group, 1);
    return k;
}

void
g_key_file_free (GKeyFile *k)
{
    if (k != NULL)
    {
        clear (k);
        g_free (k);
    }
}

static Group *
find_group (GKeyFile *k, const gchar *name)
{
    Group *g;

    for (g = k->groups; g != NULL; g = g->next)
        if (g->name != NULL && strcmp (g->name, name) == 0)
            return g;
    return NULL;
}

static Group *
need_group (GKeyFile *k, const gchar *name)
{
    Group *g = find_group (k, name), **p;

    if (g == NULL)
    {
        for (p = &k->groups; *p != NULL; p = &(*p)->next)
            ;
        *p = g = g_new0 (Group, 1);
        g->name = g_strdup (name);
    }
    return g;
}

static Item *
find_item (Group *g, const gchar *key)
{
    Item *i;

    if (g != NULL)
        for (i = g->items; i != NULL; i = i->next)
            if (i->key != NULL && strcmp (i->key, key) == 0)
                return i;
    return NULL;
}

static void
add_item (Group *g, gchar *key, gchar *value)
{
    Item **p = &g->items, **at, *i = g_new0 (Item, 1);

    i->key = key;
    i->value = value;
    /* new keys go before the empty lines which separate the groups */
    for (at = p; *p != NULL; p = &(*p)->next)
        if ((*p)->key != NULL || (*p)->value[0] != '\0')
            at = &(*p)->next;
    if (key == NULL)
        at = p;
    i->next = *at;
    *at = i;
}

gboolean
g_key_file_load_from_data (GKeyFile *k, const gchar *data, gsize len, GKeyFileFlags f, GError **err)
{
    const gchar *end, *e;
    Group *g;
    Item **tail;

    if (len == (gsize) -1)
        len = strlen (data);
    end = data + len;
    clear (k);
    g = k->groups = g_new0 (Group, 1);
    tail = &g->items;
    if (len >= 3 && memcmp (data, "\357\273\277", 3) == 0)
        data += 3;
    for (; data < end; data = e + 1)
    {
        gchar *line, *p, *q;

        e = (const gchar *) memchr (data, '\n', (size_t) (end - data));
        if (e == NULL)
            e = end;
        line = g_strndup (data, (gsize) (e - data));
        p = line + strlen (line);
        if (p > line && p[-1] == '\r')
            p[-1] = '\0';
        for (p = line; *p == ' ' || *p == '\t'; p++)
            ;
        if (*p == '\0' || *p == '#')
        {
            if ((f & G_KEY_FILE_KEEP_COMMENTS) != 0)
            {
                *tail = g_new0 (Item, 1);
                (*tail)->value = g_strdup (line);
                tail = &(*tail)->next;
            }
        }
        else if (*p == '[' && (q = strrchr (p, ']')) != NULL)
        {
            Group **gp;

            *q = '\0';
            g = find_group (k, p + 1);
            if (g == NULL)
            {
                for (gp = &k->groups; *gp != NULL; gp = &(*gp)->next)
                    ;
                *gp = g = g_new0 (Group, 1);
                g->name = g_strdup (p + 1);
            }
            for (tail = &g->items; *tail != NULL; tail = &(*tail)->next)
                ;
        }
        else if ((q = strchr (p, '=')) != NULL && q != p && g->name != NULL)
        {
            Item *old;
            gchar *v = q + 1;

            *q = '\0';
            g_strchomp (p);
            while (*v == ' ' || *v == '\t')
                v++;
            old = find_item (g, p);
            if (old != NULL)
            {
                g_free (old->value);
                old->value = g_strdup (v);
            }
            else
            {
                *tail = g_new0 (Item, 1);
                (*tail)->key = g_strdup (p);
                (*tail)->value = g_strdup (v);
                tail = &(*tail)->next;
            }
        }
        else
        {
            g_set_error (err, KF_ERROR, KF_PARSE,
                         "Key file contains line '%s' which is not a key-value pair, group, "
                         "or comment", line);
            g_free (line);
            return FALSE;
        }
        g_free (line);
    }
    return TRUE;
}

gboolean
g_key_file_load_from_file (GKeyFile *k, const gchar *name, GKeyFileFlags f, GError **err)
{
    gchar *data;
    gsize len;
    gboolean ok;

    if (!g_file_get_contents (name, &data, &len, err))
        return FALSE;
    ok = g_key_file_load_from_data (k, data, len, f, err);
    g_free (data);
    return ok;
}

gchar *
g_key_file_to_data (GKeyFile *k, gsize *len, GError **err)
{
    GString *s = g_string_new ("");
    Group *g;
    Item *i;

    (void) err;
    for (g = k->groups; g != NULL; g = g->next)
    {
        if (g->name != NULL)
        {
            if (s->len > 1 && !(s->str[s->len - 1] == '\n' && s->str[s->len - 2] == '\n'))
                g_string_append_c (s, '\n');
            g_string_append_printf (s, "[%s]\n", g->name);
        }
        for (i = g->items; i != NULL; i = i->next)
        {
            if (i->key != NULL)
            {
                g_string_append (s, i->key);
                g_string_append_c (s, '=');
            }
            g_string_append (s, i->value);
            g_string_append_c (s, '\n');
        }
    }
    if (len != NULL)
        *len = s->len;
    return g_string_free (s, FALSE);
}

gchar **
g_key_file_get_groups (GKeyFile *k, gsize *n)
{
    GPtrArray *a = g_ptr_array_new ();
    Group *g;

    for (g = k->groups; g != NULL; g = g->next)
        if (g->name != NULL)
            g_ptr_array_add (a, g_strdup (g->name));
    if (n != NULL)
        *n = a->len;
    g_ptr_array_add (a, NULL);
    return (gchar **) g_ptr_array_free (a, FALSE);
}

gchar **
g_key_file_get_keys (GKeyFile *k, const gchar *name, gsize *n, GError **err)
{
    Group *g = find_group (k, name);
    GPtrArray *a;
    Item *i;

    if (n != NULL)
        *n = 0;
    if (g == NULL)
    {
        g_set_error (err, KF_ERROR, KF_GROUP_NOT_FOUND, "Key file does not have group '%s'", name);
        return NULL;
    }
    a = g_ptr_array_new ();
    for (i = g->items; i != NULL; i = i->next)
        if (i->key != NULL)
            g_ptr_array_add (a, g_strdup (i->key));
    if (n != NULL)
        *n = a->len;
    g_ptr_array_add (a, NULL);
    return (gchar **) g_ptr_array_free (a, FALSE);
}

gboolean
g_key_file_has_group (GKeyFile *k, const gchar *g)
{
    return find_group (k, g) != NULL;
}

gboolean
g_key_file_has_key (GKeyFile *k, const gchar *g, const gchar *key, GError **err)
{
    (void) err;
    return find_item (find_group (k, g), key) != NULL;
}

static const gchar *
raw (GKeyFile *k, const gchar *name, const gchar *key, GError **err)
{
    Group *g = find_group (k, name);
    Item *i;

    if (g == NULL)
    {
        g_set_error (err, KF_ERROR, KF_GROUP_NOT_FOUND, "Key file does not have group '%s'", name);
        return NULL;
    }
    i = find_item (g, key);
    if (i == NULL)
    {
        g_set_error (err, KF_ERROR, KF_KEY_NOT_FOUND, "Key file does not have key '%s' in group '%s'",
                     key, name);
        return NULL;
    }
    return i->value;
}

gchar *
g_key_file_get_value (GKeyFile *k, const gchar *g, const gchar *key, GError **err)
{
    return g_strdup (raw (k, g, key, err));
}

void
g_key_file_set_value (GKeyFile *k, const gchar *name, const gchar *key, const gchar *v)
{
    Group *g = need_group (k, name);
    Item *i = find_item (g, key);
    gchar *nv = g_strdup (v);

    if (i != NULL)
    {
        g_free (i->value);
        i->value = nv;
    }
    else
        add_item (g, g_strdup (key), nv);
}

/* Undo the escapes; stops at a separator if it is not '\0' */
static gchar *
unescape (const gchar **ps, gchar sep)
{
    const gchar *s = *ps;
    GString *r = g_string_new ("");

    for (; *s != '\0' && (sep == '\0' || *s != sep); s++)
    {
        if (*s != '\\' || s[1] == '\0')
        {
            g_string_append_c (r, *s);
            continue;
        }
        s++;
        switch (*s)
        {
        case 's': g_string_append_c (r, ' '); break;
        case 'n': g_string_append_c (r, '\n'); break;
        case 't': g_string_append_c (r, '\t'); break;
        case 'r': g_string_append_c (r, '\r'); break;
        case '\\': g_string_append_c (r, '\\'); break;
        default:
            if (sep == '\0' || *s != sep)
                g_string_append_c (r, '\\');
            g_string_append_c (r, *s);
            break;
        }
    }
    *ps = s;
    return g_string_free (r, FALSE);
}

static void
escape (GString *r, const gchar *s, gchar sep)
{
    gboolean lead = TRUE;

    for (; *s != '\0'; s++)
    {
        switch (*s)
        {
        case ' ': g_string_append (r, lead ? "\\s" : " "); continue;
        case '\t': g_string_append (r, lead ? "\\t" : "\t"); continue;
        case '\n': g_string_append (r, "\\n"); break;
        case '\r': g_string_append (r, "\\r"); break;
        case '\\': g_string_append (r, "\\\\"); break;
        default:
            if (sep != '\0' && *s == sep)
                g_string_append_c (r, '\\');
            g_string_append_c (r, *s);
            break;
        }
        lead = FALSE;
    }
}

gchar *
g_key_file_get_string (GKeyFile *k, const gchar *g, const gchar *key, GError **err)
{
    const gchar *v = raw (k, g, key, err);

    return v == NULL ? NULL : unescape (&v, '\0');
}

void
g_key_file_set_string (GKeyFile *k, const gchar *g, const gchar *key, const gchar *v)
{
    GString *r = g_string_new ("");

    escape (r, v, '\0');
    g_key_file_set_value (k, g, key, r->str);
    g_string_free (r, TRUE);
}

static gboolean
to_boolean (const gchar *v, const gchar *key, GError **err)
{
    gchar *t = g_strstrip (g_strdup (v));
    gboolean yes = strcmp (t, "true") == 0 || strcmp (t, "1") == 0;

    if (!yes && strcmp (t, "false") != 0 && strcmp (t, "0") != 0)
        g_set_error (err, KF_ERROR, KF_INVALID_VALUE, "Value '%s' of key '%s' is not a boolean", v,
                     key);
    g_free (t);
    return yes;
}

static gint
to_integer (const gchar *v, const gchar *key, GError **err)
{
    gchar *e;
    long n;

    errno = 0;
    n = strtol (v, &e, 10);
    while (g_ascii_isspace (*e))
        e++;
    if (e == v || *e != '\0' || errno == ERANGE)
    {
        g_set_error (err, KF_ERROR, KF_INVALID_VALUE, "Value '%s' of key '%s' is not a number", v,
                     key);
        return 0;
    }
    return (gint) n;
}

gboolean
g_key_file_get_boolean (GKeyFile *k, const gchar *g, const gchar *key, GError **err)
{
    const gchar *v = raw (k, g, key, err);

    return v != NULL && to_boolean (v, key, err);
}

void
g_key_file_set_boolean (GKeyFile *k, const gchar *g, const gchar *key, gboolean v)
{
    g_key_file_set_value (k, g, key, v ? "true" : "false");
}

gint
g_key_file_get_integer (GKeyFile *k, const gchar *g, const gchar *key, GError **err)
{
    const gchar *v = raw (k, g, key, err);

    return v == NULL ? 0 : to_integer (v, key, err);
}

void
g_key_file_set_integer (GKeyFile *k, const gchar *g, const gchar *key, gint v)
{
    gchar b[16];

    g_snprintf (b, sizeof (b), "%d", v);
    g_key_file_set_value (k, g, key, b);
}

gchar **
g_key_file_get_string_list (GKeyFile *k, const gchar *g, const gchar *key, gsize *n, GError **err)
{
    const gchar *v = raw (k, g, key, err);
    GPtrArray *a;

    if (n != NULL)
        *n = 0;
    if (v == NULL)
        return NULL;
    a = g_ptr_array_new ();
    while (*v != '\0')
    {
        g_ptr_array_add (a, unescape (&v, ';'));
        if (*v == ';')
            v++;
    }
    if (n != NULL)
        *n = a->len;
    g_ptr_array_add (a, NULL);
    return (gchar **) g_ptr_array_free (a, FALSE);
}

void
g_key_file_set_string_list (GKeyFile *k, const gchar *g, const gchar *key, const gchar *const v[],
                            gsize n)
{
    GString *r = g_string_new ("");
    gsize i;

    for (i = 0; i < n && v[i] != NULL; i++)
    {
        escape (r, v[i], ';');
        g_string_append_c (r, ';');
    }
    g_key_file_set_value (k, g, key, r->str);
    g_string_free (r, TRUE);
}

static gint *
number_list (GKeyFile *k, const gchar *g, const gchar *key, gsize *n, GError **err, gboolean flags)
{
    gchar **v = g_key_file_get_string_list (k, g, key, n, err);
    gint *r;
    guint i, c;

    if (v == NULL)
        return NULL;
    c = g_strv_length (v);
    r = g_new0 (gint, c + 1);
    for (i = 0; i < c; i++)
    {
        GError *e = NULL;

        r[i] = flags ? to_boolean (v[i], key, &e) : to_integer (v[i], key, &e);
        if (e != NULL)
        {
            g_propagate_error (err, e);
            g_free (r);
            r = NULL;
            if (n != NULL)
                *n = 0;
            break;
        }
    }
    g_strfreev (v);
    return r;
}

gboolean *
g_key_file_get_boolean_list (GKeyFile *k, const gchar *g, const gchar *key, gsize *n, GError **err)
{
    return number_list (k, g, key, n, err, TRUE);
}

gint *
g_key_file_get_integer_list (GKeyFile *k, const gchar *g, const gchar *key, gsize *n, GError **err)
{
    return number_list (k, g, key, n, err, FALSE);
}

void
g_key_file_set_boolean_list (GKeyFile *k, const gchar *g, const gchar *key, gboolean v[], gsize n)
{
    GString *r = g_string_new ("");
    gsize i;

    for (i = 0; i < n; i++)
        g_string_append (r, v[i] ? "true;" : "false;");
    g_key_file_set_value (k, g, key, r->str);
    g_string_free (r, TRUE);
}

void
g_key_file_set_integer_list (GKeyFile *k, const gchar *g, const gchar *key, gint v[], gsize n)
{
    GString *r = g_string_new ("");
    gsize i;

    for (i = 0; i < n; i++)
        g_string_append_printf (r, "%d;", v[i]);
    g_key_file_set_value (k, g, key, r->str);
    g_string_free (r, TRUE);
}

gboolean
g_key_file_remove_key (GKeyFile *k, const gchar *name, const gchar *key, GError **err)
{
    Group *g = find_group (k, name);
    Item **p, *i;

    if (raw (k, name, key, err) == NULL)
        return FALSE;
    for (p = &g->items; (*p)->key == NULL || strcmp ((*p)->key, key) != 0; p = &(*p)->next)
        ;
    i = *p;
    *p = i->next;
    i->next = NULL;
    free_items (i);
    return TRUE;
}

gboolean
g_key_file_remove_group (GKeyFile *k, const gchar *name, GError **err)
{
    Group **p, *g = find_group (k, name);

    if (g == NULL)
    {
        g_set_error (err, KF_ERROR, KF_GROUP_NOT_FOUND, "Key file does not have group '%s'", name);
        return FALSE;
    }
    for (p = &k->groups; *p != g; p = &(*p)->next)
        ;
    *p = g->next;
    free_items (g->items);
    g_free (g->name);
    g_free (g);
    return TRUE;
}
