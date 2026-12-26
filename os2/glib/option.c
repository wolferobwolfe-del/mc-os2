/*
   Minimal GLib-compatible API for the OS/2 port of GNU Midnight Commander:
   command line options.

   Copyright (C) 2026 The mc-os2 authors

   This file is part of the OS/2 port of the Midnight Commander, distributed
   under the terms of the GNU General Public License, version 3 or later.
 */
#include <config.h>
#include <glib.h>

struct GOptionGroup_
{
    gchar *name, *desc, *help;
    GArray *entries;            /* GOptionEntry */
    gpointer u;
    GDestroyNotify d;
};

struct GOptionContext_
{
    gchar *params, *summary, *description;
    gboolean ignore_unknown;
    GPtrArray *groups;          /* the main group comes first */
};

GOptionGroup *
g_option_group_new (const gchar *name, const gchar *desc, const gchar *help, gpointer u,
                    GDestroyNotify d)
{
    GOptionGroup *g = g_new0 (GOptionGroup, 1);

    g->name = g_strdup (name);
    g->desc = g_strdup (desc);
    g->help = g_strdup (help);
    g->entries = g_array_new (FALSE, FALSE, sizeof (GOptionEntry));
    g->u = u;
    g->d = d;
    return g;
}

static void
group_free (gpointer p)
{
    GOptionGroup *g = (GOptionGroup *) p;

    if (g->d != NULL)
        g->d (g->u);
    g_free (g->name);
    g_free (g->desc);
    g_free (g->help);
    g_array_free (g->entries, TRUE);
    g_free (g);
}

void
g_option_group_add_entries (GOptionGroup *g, const GOptionEntry *e)
{
    for (; e->long_name != NULL; e++)
        g_array_append_vals (g->entries, e, 1);
}

void
g_option_group_set_translation_domain (GOptionGroup *g, const gchar *d)
{
    (void) g;
    (void) d;
}

GOptionContext *
g_option_context_new (const gchar *params)
{
    GOptionContext *c = g_new0 (GOptionContext, 1);

    c->params = g_strdup (params);
    c->groups = g_ptr_array_new_with_free_func (group_free);
    return c;
}

void
g_option_context_free (GOptionContext *c)
{
    g_ptr_array_free (c->groups, TRUE);
    g_free (c->params);
    g_free (c->summary);
    g_free (c->description);
    g_free (c);
}

void
g_option_context_set_summary (GOptionContext *c, const gchar *s)
{
    g_free (c->summary);
    c->summary = g_strdup (s);
}

void
g_option_context_set_description (GOptionContext *c, const gchar *s)
{
    g_free (c->description);
    c->description = g_strdup (s);
}

void
g_option_context_set_ignore_unknown_options (GOptionContext *c, gboolean v)
{
    c->ignore_unknown = v;
}

void
g_option_context_set_main_group (GOptionContext *c, GOptionGroup *g)
{
    g_ptr_array_insert (c->groups, 0, g);
}

void
g_option_context_add_group (GOptionContext *c, GOptionGroup *g)
{
    g_ptr_array_add (c->groups, g);
}

gchar *
g_option_context_get_help (GOptionContext *c, gboolean main_help, GOptionGroup *only)
{
    GString *s = g_string_new ("");
    guint i, j;

    (void) main_help;
    g_string_append_printf (s, "Usage:\n  mc [OPTION...] %s\n",
                            c->params != NULL ? c->params : "");
    if (c->summary != NULL)
        g_string_append_printf (s, "\n%s\n", c->summary);
    g_string_append (s, "\nHelp Options:\n  -h, --help                 Show help options\n");
    for (i = 0; i < c->groups->len; i++)
    {
        GOptionGroup *g = (GOptionGroup *) g_ptr_array_index (c->groups, i);

        if (only != NULL && only != g)
            continue;
        g_string_append_printf (s, "\n%s\n", g->desc);
        for (j = 0; j < g->entries->len; j++)
        {
            const GOptionEntry *e = &g_array_index (g->entries, GOptionEntry, j);
            gchar *l;

            if (e->long_name[0] == '\0' || (e->flags & G_OPTION_FLAG_HIDDEN) != 0)
                continue;
            l = g_strdup_printf ("%s--%s%s%s", "", e->long_name,
                                 e->arg_description != NULL ? "=" : "",
                                 e->arg_description != NULL ? e->arg_description : "");
            if (e->short_name != '\0')
                g_string_append_printf (s, "  -%c, %-22s", e->short_name, l);
            else
                g_string_append_printf (s, "  %-26s", l);
            g_string_append_printf (s, " %s\n", e->description != NULL ? e->description : "");
            g_free (l);
        }
    }
    if (c->description != NULL)
        g_string_append_printf (s, "\n%s\n", c->description);
    return g_string_free (s, FALSE);
}

static const GOptionEntry *
find_entry (GOptionContext *c, const gchar *name, gsize len, gchar shrt)
{
    guint i, j;

    for (i = 0; i < c->groups->len; i++)
    {
        GOptionGroup *g = (GOptionGroup *) g_ptr_array_index (c->groups, i);

        for (j = 0; j < g->entries->len; j++)
        {
            const GOptionEntry *e = &g_array_index (g->entries, GOptionEntry, j);

            if (shrt != '\0' ? e->short_name == shrt
                : strlen (e->long_name) == len && len != 0
                && strncmp (e->long_name, name, len) == 0)
                return e;
        }
    }
    return NULL;
}

static gboolean
wants_value (const GOptionEntry *e)
{
    return e->arg != G_OPTION_ARG_NONE
        && !(e->arg == G_OPTION_ARG_CALLBACK && (e->flags & G_OPTION_FLAG_NO_ARG) != 0);
}

static gboolean
apply (const GOptionEntry *e, const gchar *shown, const gchar *v, GError **err)
{
    switch (e->arg)
    {
    case G_OPTION_ARG_NONE:
        *(gboolean *) e->arg_data = (e->flags & G_OPTION_FLAG_REVERSE) == 0;
        return TRUE;
    case G_OPTION_ARG_STRING:
    case G_OPTION_ARG_FILENAME:
        *(gchar **) e->arg_data = g_strdup (v);
        return TRUE;
    case G_OPTION_ARG_INT:
        *(gint *) e->arg_data = atoi (v);
        return TRUE;
    case G_OPTION_ARG_CALLBACK:
        return ((GOptionArgFunc) e->arg_data) (shown, v, NULL, err);
    default:
        g_set_error (err, G_OPTION_ERROR, 0, "Unsupported option %s", shown);
        return FALSE;
    }
}

gboolean
g_option_context_parse (GOptionContext *c, gint *argc, gchar ***argv, GError **err)
{
    gchar **v = *argv;
    int i, n = 1;
    gboolean only_files = FALSE;

    for (i = 1; i < *argc; i++)
    {
        gchar *a = v[i];

        if (only_files || a[0] != '-' || a[1] == '\0')
        {
            v[n++] = a;
            continue;
        }
        if (a[1] == '-')
        {
            const gchar *eq = strchr (a, '='), *val = NULL;
            gsize len = eq != NULL ? (gsize) (eq - a - 2) : strlen (a + 2);
            const GOptionEntry *e;

            if (a[2] == '\0')
            {
                only_files = TRUE;
                continue;
            }
            if (strcmp (a, "--help") == 0 || strncmp (a, "--help-", 7) == 0)
            {
                gchar *h = g_option_context_get_help (c, TRUE, NULL);

                printf ("%s", h);
                fflush (stdout);
                exit (0);
            }
            e = find_entry (c, a + 2, len, '\0');
            if (e == NULL)
            {
                if (c->ignore_unknown)
                {
                    v[n++] = a;
                    continue;
                }
                g_set_error (err, G_OPTION_ERROR, 0, "Unknown option %s", a);
                return FALSE;
            }
            if (wants_value (e))
            {
                if (eq != NULL)
                    val = eq + 1;
                else if (i + 1 < *argc)
                    val = v[++i];
                else
                {
                    g_set_error (err, G_OPTION_ERROR, 1, "Missing argument for %s", a);
                    return FALSE;
                }
            }
            if (!apply (e, a, val, err))
                return FALSE;
            continue;
        }
        for (a++; *a != '\0'; a++)
        {
            const GOptionEntry *e = find_entry (c, NULL, 0, *a);
            const gchar *val = NULL;
            gchar shown[3];

            shown[0] = '-';
            shown[1] = *a;
            shown[2] = '\0';
            if (e == NULL)
            {
                if (*a == 'h' || *a == '?')
                {
                    gchar *h = g_option_context_get_help (c, TRUE, NULL);

                    printf ("%s", h);
                    fflush (stdout);
                    exit (0);
                }
                g_set_error (err, G_OPTION_ERROR, 0, "Unknown option %s", shown);
                return FALSE;
            }
            if (wants_value (e))
            {
                if (a[1] != '\0')
                    val = a + 1;
                else if (i + 1 < *argc)
                    val = v[++i];
                else
                {
                    g_set_error (err, G_OPTION_ERROR, 1, "Missing argument for %s", shown);
                    return FALSE;
                }
            }
            if (!apply (e, shown, val, err))
                return FALSE;
            if (val != NULL)
                break;
        }
    }
    v[n] = NULL;
    *argc = n;
    return TRUE;
}
