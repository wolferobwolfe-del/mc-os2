/*
   Scripted console for testing the OS/2 port of GNU Midnight Commander on
   Windows.  It is not part of the OS/2 programs.

   MC_TEST_SCRIPT names a file with one command per line:
     key SCAN CHAR SHIFT   a key as the OS/2 keyboard driver reports it (hex)
     text ...              type a text
     mouse X Y BUTTONS     mouse event, 0-based
     size ROWS COLS        resize the screen
     dump [TITLE]          append the screen to MC_TEST_OUT
     attr Y X N            append the attributes of N cells
     close                 close the window
   At the end of the script the program is stopped.

   Copyright (C) 2026 The mc-os2 authors

   This file is part of the OS/2 port of the Midnight Commander, distributed
   under the terms of the GNU General Public License, version 3 or later.
 */
#define MCOS2_NATIVE_API
#include <config.h>
#include <process.h>
#include <io.h>
#include <fcntl.h>
#include "console.h"
#include "con_keys.h"

static int rows = 25, cols = 80;
static con_cell_t scr[200][300];
static int cy, cx;
static FILE *script, *out;
static char typed[512];
static const char *text = "";
static char line[512];

int con_open (void)
{
    const char *s = getenv ("MC_TEST_SCRIPT"), *o = getenv ("MC_TEST_OUT");

    script = s != NULL ? fopen (s, "r") : NULL;
    out = fopen (o != NULL ? o : "mctest.out", "w");
    return script != NULL && out != NULL;
}
void con_close (void) { fprintf (out, "[closed]\n"); fflush (out); }
void con_suspend (void) { fprintf (out, "[suspend]\n"); }
void con_resume (void) { fprintf (out, "[resume]\n"); }
void con_get_size (int *r, int *c) { *r = rows; *c = cols; }
void con_put (int y, int x, const con_cell_t *cells, int n)
{
    if (y < 0 || x < 0 || y >= rows || x + n > cols)
        fprintf (out, "[BAD PUT %d %d %d]\n", y, x, n);
    else
        memcpy (&scr[y][x], cells, (size_t) n * sizeof (con_cell_t));
}
void con_flush (void) { }
void con_cursor (int y, int x) { cy = y; cx = x; }
void con_beep (void) { fprintf (out, "[beep]\n"); }
int con_mouse (int on) { (void) on; return 1; }
int con_has_user_screen (void) { return getenv ("MC_TEST_PM") == NULL; }
void con_save_user (void) { fprintf (out, "[save user]\n"); }
void con_show_user (void) { fprintf (out, "[show user]\n"); }
int con_user_line (int y, con_cell_t *cells, int n)
{
    int i;

    for (i = 0; i < n; i++)
        cells[i] = (con_cell_t) (0x0700 | ('0' + y % 10));
    return 1;
}

static void
dump (const char *title)
{
    int y, x;

    fprintf (out, "--- %s (cursor %d,%d)\n", title, cy, cx);
    for (y = 0; y < rows; y++)
    {
        for (x = 0; x < cols; x++)
        {
            int c = scr[y][x] & 0xFF;

            fputc (c < 32 ? '?' : c, out);
        }
        fputc ('\n', out);
    }
    fflush (out);
}

int
con_event (con_event_t *ev, int ms)
{
    int a, b, c;

    if (ms == 0)
        return 0;
    if (*text != '\0')
    {
        ev->type = CON_KEY;
        ev->key = con_translate ((unsigned char) *text++, 2, 0);
        return 1;
    }
    while (fgets (line, sizeof (line), script) != NULL)
    {
        line[strcspn (line, "\r\n")] = '\0';
        if (strncmp (line, "text ", 5) == 0)
        {
            text = strcpy (typed, line + 5);
            return con_event (ev, ms);
        }
        if (sscanf (line, "key %x %x %x", &a, &b, &c) == 3)
        {
            ev->type = CON_KEY;
            ev->key = con_translate (b, a, c);
            if (ev->key == -1)
            {
                fprintf (out, "[no such key: %s]\n", line);
                continue;
            }
            return 1;
        }
        if (sscanf (line, "mouse %d %d %d", &a, &b, &c) == 3)
        {
            ev->type = CON_MOUSE;
            ev->x = a;
            ev->y = b;
            ev->buttons = c;
            return 1;
        }
        if (sscanf (line, "size %d %d", &a, &b) == 2)
        {
            rows = a;
            cols = b;
            ev->type = CON_RESIZE;
            return 1;
        }
        if (strncmp (line, "attr", 4) == 0 && sscanf (line, "attr %d %d %d", &a, &b, &c) == 3)
        {
            fprintf (out, "[attr %d,%d:", a, b);
            while (c-- > 0)
                fprintf (out, " %02X", scr[a][b++] >> 8);
            fprintf (out, "]\n");
        }
        if (strncmp (line, "dump", 4) == 0)
            dump (line + 4);
        if (strcmp (line, "close") == 0)
        {
            ev->type = CON_CLOSE;
            return 1;
        }
    }
    fprintf (out, "[end of script]\n");
    fclose (out);
    exit (99);
    return 0;
}

int
con_run (const char *cmd, int flags, const char *o, const char *e)
{
    int so = -1, se = -1, r, f;

    fprintf (out, "[run %d <%s> out=%s err=%s]\n", flags, cmd != NULL ? cmd : "(shell)",
             o != NULL ? "file" : "-", e != NULL ? "file" : "-");
    fflush (out);
    if (cmd == NULL)
        return 0;
    if (cmd[0] == '@')
        cmd++;
    fflush (stdout);
    if (o != NULL && (f = open (o, O_WRONLY | O_CREAT | O_TRUNC | O_BINARY, 0600)) >= 0)
    {
        so = dup (1);
        dup2 (f, 1);
        close (f);
    }
    if (e != NULL && (f = open (e, O_WRONLY | O_CREAT | O_TRUNC | O_BINARY, 0600)) >= 0)
    {
        se = dup (2);
        dup2 (f, 2);
        close (f);
    }
    r = system (cmd);
    if (so >= 0)
    {
        dup2 (so, 1);
        close (so);
    }
    if (se >= 0)
    {
        dup2 (se, 2);
        close (se);
    }
    fprintf (out, "[run result %d]\n", r);
    return r;
}

void
con_title (const char *title)
{
    (void) title;
}
