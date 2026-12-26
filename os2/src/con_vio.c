/*
   Text mode console (VIO, KBD and MOU calls) of the OS/2 port of
   GNU Midnight Commander.

   Copyright (C) 2026 The mc-os2 authors

   This file is part of the OS/2 port of the Midnight Commander, distributed
   under the terms of the GNU General Public License, version 3 or later.
 */
#define MCOS2_NATIVE_API
#include <config.h>
#define INCL_DOS
#define INCL_DOSERRORS
#define INCL_VIO
#define INCL_KBD
#define INCL_MOU
#include <os2.h>
#include "console.h"
#include "con_keys.h"

/* The console subsystems are 16-bit code.  What is passed to them must not
   cross a 64 KB boundary, so all of it lives in one tiled block. */
typedef struct
{
    VIOMODEINFO mode;
    VIOCURSORINFO cur;
    VIOINTENSITY intensity;
    KBDINFO kbd, kbd0;
    KBDKEYINFO key;
    MOUEVENTINFO mev;
    NOPTRRECT rect;
    USHORT wait, mask, fill;
    HMOU hmou;
    USHORT len;
    con_cell_t cells[0x3800];
} Shared;

static Shared *s = NULL;
static con_cell_t *user = NULL;
static int user_rows, user_cols;
static USHORT user_y, user_x;
static int rows = 25, cols = 80;
static int is_open = 0, mouse_open = 0, mouse_on = 0, hidden = 0;
static int cursor_y = 0, cursor_x = 0;

static int
get_shared (void)
{
    PVOID p;

    if (s != NULL)
        return 1;
    if (DosAllocMem (&p, sizeof (Shared), PAG_COMMIT | PAG_READ | PAG_WRITE | OBJ_TILE) != 0)
        return 0;
    s = (Shared *) p;
    return 1;
}

static void
read_mode (int *r, int *c)
{
    s->mode.cb = sizeof (VIOMODEINFO);
    *r = 25;
    *c = 80;
    if (VioGetMode (&s->mode, 0) == 0)
    {
        *r = s->mode.row;
        *c = s->mode.col;
    }
    /* the buffer holds this much, which is more than any text mode has */
    if (*c > 512)
        *c = 512;
    if (*r * *c > 0x3800)
        *r = 0x3800 / *c;
}

static void
bright_backgrounds (int on)
{
    s->intensity.cb = sizeof (VIOINTENSITY);
    s->intensity.type = 2;
    s->intensity.fs = (USHORT) (on ? 1 : 0);
    VioSetState (&s->intensity, 0);
}

static void
raw_keyboard (int on)
{
    if (on)
    {
        s->kbd.cb = sizeof (KBDINFO);
        KbdGetStatus (&s->kbd, 0);
        s->kbd0 = s->kbd;
        s->kbd.fsMask &= ~(KEYBOARD_ECHO_ON | KEYBOARD_ASCII_MODE);
        s->kbd.fsMask |= KEYBOARD_ECHO_OFF | KEYBOARD_BINARY_MODE;
        KbdSetStatus (&s->kbd, 0);
    }
    else if (s->kbd0.cb != 0)
        KbdSetStatus (&s->kbd0, 0);
}

static void
show_pointer (void)
{
    if (mouse_on && hidden)
    {
        MouDrawPtr (s->hmou);
        hidden = 0;
    }
}

static void
hide_pointer (void)
{
    if (mouse_on && !hidden)
    {
        s->rect.row = 0;
        s->rect.col = 0;
        s->rect.cRow = (USHORT) (rows - 1);
        s->rect.cCol = (USHORT) (cols - 1);
        MouRemovePtr (&s->rect, s->hmou);
        hidden = 1;
    }
}

int
con_open (void)
{
    if (is_open)
        return 1;
    if (!get_shared ())
        return 0;
    /* a missing diskette is an error code, not a popup */
    DosError (FERR_DISABLEHARDERR | FERR_ENABLEEXCEPTION);
    if (user == NULL)
        con_save_user ();
    is_open = 1;
    con_resume ();
    return 1;
}

void
con_resume (void)
{
    read_mode (&rows, &cols);
    raw_keyboard (1);
    bright_backgrounds (1);
}

void
con_suspend (void)
{
    con_mouse (0);
    bright_backgrounds (0);
    raw_keyboard (0);
}

void
con_close (void)
{
    if (!is_open)
        return;
    is_open = 0;
    con_suspend ();
    if (mouse_open)
    {
        MouClose (s->hmou);
        mouse_open = 0;
    }
    con_show_user ();
}

void
con_get_size (int *r, int *c)
{
    *r = rows;
    *c = cols;
}

void
con_put (int y, int x, const con_cell_t *cells, int n)
{
    if (n > 512)
        n = 512;
    hide_pointer ();
    memcpy (s->cells, cells, (size_t) n * sizeof (con_cell_t));
    VioWrtCellStr ((PCH) s->cells, (USHORT) (n * 2), (USHORT) y, (USHORT) x, 0);
}

void
con_flush (void)
{
    show_pointer ();
}

void
con_cursor (int y, int x)
{
    cursor_y = y;
    cursor_x = x;
    VioSetCurPos ((USHORT) y, (USHORT) x, 0);
}

void
con_beep (void)
{
    DosBeep (880, 60);
}

int
con_mouse (int on)
{
    if (on && !mouse_open)
    {
        if (MouOpen (NULL, &s->hmou) != 0)
            return 0;
        s->mask = MOUSE_MOTION | MOUSE_MOTION_WITH_BN1_DOWN | MOUSE_BN1_DOWN
            | MOUSE_MOTION_WITH_BN2_DOWN | MOUSE_BN2_DOWN | MOUSE_MOTION_WITH_BN3_DOWN
            | MOUSE_BN3_DOWN;
        MouSetEventMask (&s->mask, s->hmou);
        mouse_open = 1;
    }
    if (on && !mouse_on)
    {
        MouFlushQue (s->hmou);
        mouse_on = 1;
        hidden = 1;
        show_pointer ();
    }
    else if (!on && mouse_on)
    {
        hide_pointer ();
        mouse_on = 0;
    }
    return 1;
}

static int
poll_key (con_event_t *ev)
{
    int shift = 0, st, k;

    if (KbdCharIn (&s->key, IO_NOWAIT, 0) != 0 || (s->key.fbStatus & 0x40) == 0)
        return 0;
    st = s->key.fsState;
    if ((st & (KBDSTF_RIGHTSHIFT | KBDSTF_LEFTSHIFT)) != 0)
        shift |= SH_SHIFT;
    if ((st & KBDSTF_CONTROL) != 0)
        shift |= SH_CTRL;
    if ((st & KBDSTF_RIGHTALT) != 0)
        shift |= SH_ALTGR;
    else if ((st & KBDSTF_ALT) != 0)
        shift |= SH_ALT;
    k = con_translate (s->key.chChar, s->key.chScan, shift);
    if (k == -1)
        return 0;
    ev->type = CON_KEY;
    ev->key = k;
    return 1;
}

static int
poll_mouse (con_event_t *ev)
{
    int f;

    if (!mouse_on)
        return 0;
    s->wait = MOU_NOWAIT;
    /* an empty queue gives an event without a time */
    if (MouReadEventQue (&s->mev, &s->wait, s->hmou) != 0 || s->mev.time == 0)
        return 0;
    f = s->mev.fs;
    ev->type = CON_MOUSE;
    ev->x = s->mev.col;
    ev->y = s->mev.row;
    ev->buttons = ((f & (MOUSE_BN1_DOWN | MOUSE_MOTION_WITH_BN1_DOWN)) != 0 ? 1 : 0)
        | ((f & (MOUSE_BN2_DOWN | MOUSE_MOTION_WITH_BN2_DOWN)) != 0 ? 2 : 0)
        | ((f & (MOUSE_BN3_DOWN | MOUSE_MOTION_WITH_BN3_DOWN)) != 0 ? 4 : 0);
    return 1;
}

int
con_event (con_event_t *ev, int ms)
{
    unsigned long start = mcos2_msec ();
    int n = 0;

    while (1)
    {
        if (poll_key (ev) || poll_mouse (ev))
            return 1;
        if (ms >= 0 && mcos2_msec () - start >= (unsigned long) ms)
            return 0;
        /* there is no call which waits for the keyboard and the mouse */
        DosSleep (n < 50 ? 10 : 30);
        if (++n % 20 == 0)
        {
            int r, c;

            read_mode (&r, &c);
            if (r != rows || c != cols)
            {
                rows = r;
                cols = c;
                ev->type = CON_RESIZE;
                return 1;
            }
        }
    }
}

/* --------------------------------------------------------- the user screen */

int
con_has_user_screen (void)
{
    return 1;
}

void
con_save_user (void)
{
    int y;

    if (!get_shared ())
        return;
    hide_pointer ();
    read_mode (&user_rows, &user_cols);
    free (user);
    user = (con_cell_t *) malloc ((size_t) (user_rows * user_cols) * sizeof (con_cell_t));
    if (user == NULL)
        return;
    for (y = 0; y < user_rows; y++)
    {
        s->len = (USHORT) (user_cols * 2);
        VioReadCellStr ((PCH) s->cells, &s->len, (USHORT) y, 0, 0);
        memcpy (user + y * user_cols, s->cells, (size_t) user_cols * sizeof (con_cell_t));
    }
    s->wait = 0;
    s->fill = 0;
    VioGetCurPos (&s->wait, &s->fill, 0);
    user_y = s->wait;
    user_x = s->fill;
}

void
con_show_user (void)
{
    int y, r, c;

    if (user == NULL)
        return;
    hide_pointer ();
    read_mode (&r, &c);
    for (y = 0; y < r; y++)
    {
        int x;

        for (x = 0; x < c; x++)
            s->cells[x] = y < user_rows && x < user_cols ? user[y * user_cols + x] : 0x0720;
        VioWrtCellStr ((PCH) s->cells, (USHORT) (c * 2), (USHORT) y, 0, 0);
    }
    VioSetCurPos (user_y < r ? user_y : (USHORT) (r - 1), user_x, 0);
}

int
con_user_line (int y, con_cell_t *cells, int n)
{
    int x;

    if (user == NULL || y < 0 || y >= user_rows)
        return 0;
    for (x = 0; x < n; x++)
        cells[x] = x < user_cols ? user[y * user_cols + x] : 0x0720;
    return 1;
}

/* --------------------------------------------------------------- processes */

static int
redirect (const char *name, int fd)
{
    int f = open (name, O_WRONLY | O_CREAT | O_TRUNC | O_BINARY, S_IREAD | S_IWRITE), old;

    if (f < 0)
        return -1;
    old = dup (fd);
    dup2 (f, fd);
    close (f);
    return old;
}

int
con_run (const char *cmd, int flags, const char *out, const char *err)
{
    int o = -1, e = -1, r;
    const char *sh = mcos2_comspec ();

    (void) flags;               /* the user sees the output on the same screen */
    fflush (stdout);
    fflush (stderr);
    if (out != NULL)
        o = redirect (out, 1);
    if (err != NULL)
        e = redirect (err, 2);
    /* the child gets the usual popups for hardware errors */
    r = cmd == NULL ? spawnl (P_WAIT, sh, sh, NULL) : spawnl (P_WAIT, sh, sh, "/C", cmd, NULL);
    if (o >= 0)
    {
        dup2 (o, 1);
        close (o);
    }
    if (e >= 0)
    {
        dup2 (e, 2);
        close (e);
    }
    return r;
}

void
con_title (const char *title)
{
    (void) title;
}
