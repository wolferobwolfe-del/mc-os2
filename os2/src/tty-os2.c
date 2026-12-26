/*
   Screen, keyboard and mouse of the OS/2 port of GNU Midnight Commander.

   Implements what tty-slang.c, color-slang.c and the terminal part of key.c
   do on Unix, on top of the console interface in console.h.

   Copyright (C) 2026 The mc-os2 authors

   This file is part of the OS/2 port of the Midnight Commander, distributed
   under the terms of the GNU General Public License, version 3 or later.
 */
#include <config.h>

#include "lib/global.h"
#include "lib/strutil.h"
#include "lib/util.h"
#include "lib/tty/tty-internal.h"
#include "lib/tty/tty.h"
#include "lib/tty/color.h"
#include "lib/tty/color-internal.h"
#include "lib/tty/mouse.h"
#include "lib/tty/key.h"
#include "lib/tty/win.h"
#include "lib/widget.h"         /* mc_refresh(), quit */
#include "lib/vfs/vfs.h"        /* vfs_timeouts() */
#include "src/consaver/cons.saver.h"
#include "console.h"

#define MAX_PAIRS 1024

int reset_hp_softkeys = 0;
int mcos2_rows = 25, mcos2_cols = 80;

static con_cell_t *want = NULL; /* what mc has drawn */
static con_cell_t *have = NULL; /* what the console shows */
static gboolean *dirty_all = NULL;      /* rows which have to be sent as a whole */
static int cur_y = 0, cur_x = 0;
static unsigned char attr_of[MAX_PAIRS];
static unsigned char attr = 0x07;
static gboolean active = FALSE;
static gboolean resized = FALSE;
static gboolean no_delay_mode = FALSE;

/* ----------------------------------------------------------------- buffers */

static void
make_buffers (void)
{
    int i, n;

    con_get_size (&mcos2_rows, &mcos2_cols);
    n = mcos2_rows * mcos2_cols;
    g_free (want);
    g_free (have);
    g_free (dirty_all);
    want = g_new (con_cell_t, n);
    have = g_new (con_cell_t, n);
    dirty_all = g_new (gboolean, mcos2_rows);
    for (i = 0; i < n; i++)
        want[i] = have[i] = 0x0720;
    for (i = 0; i < mcos2_rows; i++)
        dirty_all[i] = TRUE;
}

/* like S-Lang, let the text run off the screen and show the visible part */
static void
put (int c)
{
    if (want != NULL && cur_y >= 0 && cur_y < mcos2_rows && cur_x >= 0 && cur_x < mcos2_cols)
        want[cur_y * mcos2_cols + cur_x] = (con_cell_t) ((c & 0xFF) | (attr << 8));
    cur_x++;
}

static int
line_char (int acs, gboolean single)
{
    static const struct { int acs, s, d; char ascii; } t[] = {
        {ACS_VLINE, MC_TTY_FRM_VERT, MC_TTY_FRM_DVERT, '|'},
        {ACS_HLINE, MC_TTY_FRM_HORIZ, MC_TTY_FRM_DHORIZ, '-'},
        {ACS_LTEE, MC_TTY_FRM_LEFTMIDDLE, MC_TTY_FRM_DLEFTMIDDLE, '+'},
        {ACS_RTEE, MC_TTY_FRM_RIGHTMIDDLE, MC_TTY_FRM_DRIGHTMIDDLE, '+'},
        {ACS_TTEE, MC_TTY_FRM_TOPMIDDLE, MC_TTY_FRM_DTOPMIDDLE, '+'},
        {ACS_BTEE, MC_TTY_FRM_BOTTOMMIDDLE, MC_TTY_FRM_DBOTTOMMIDDLE, '+'},
        {ACS_ULCORNER, MC_TTY_FRM_LEFTTOP, MC_TTY_FRM_DLEFTTOP, '+'},
        {ACS_LLCORNER, MC_TTY_FRM_LEFTBOTTOM, MC_TTY_FRM_DLEFTBOTTOM, '+'},
        {ACS_URCORNER, MC_TTY_FRM_RIGHTTOP, MC_TTY_FRM_DRIGHTTOP, '+'},
        {ACS_LRCORNER, MC_TTY_FRM_RIGHTBOTTOM, MC_TTY_FRM_DRIGHTBOTTOM, '+'},
        {ACS_PLUS, MC_TTY_FRM_CROSS, MC_TTY_FRM_CROSS, '+'}
    };
    size_t i;

    for (i = 0; i < G_N_ELEMENTS (t); i++)
        if (t[i].acs == acs)
        {
            int c = mc_tty_frm[single ? t[i].s : t[i].d];

            return c > 0 && c < 256 ? c : t[i].ascii;
        }
    return acs;
}

int
mc_tty_normalize_lines_char (const char *str)
{
    char *s;
    int c;

    if (str == NULL)
        return (int) ' ';
    s = mc_tty_normalize_from_utf8 (str);
    c = (unsigned char) s[0];
    /* a character which this codepage does not have at all */
    if (s[0] != '\0' && s[1] != '\0')
        c = '+';
    g_free (s);
    return c;
}

/* ------------------------------------------------------------ start and end */

void
tty_init (gboolean mouse_enable, gboolean is_xterm)
{
    (void) is_xterm;
    if (!con_open ())
    {
        fputs ("mc: cannot use this screen\n", stderr);
        exit (EXIT_FAILURE);
    }
    make_buffers ();
    if (mcos2_cols < 10 || mcos2_rows < 5)
    {
        con_close ();
        fprintf (stderr, "Screen size %dx%d is not supported.\n", mcos2_cols, mcos2_rows);
        exit (EXIT_FAILURE);
    }
    /* any value but "none" and "disabled" makes mc call enable_mouse() */
    use_mouse_p = mouse_enable ? MOUSE_XTERM_BUTTON_EVENT_TRACKING : MOUSE_DISABLED;
    active = TRUE;
    init_key_input_fd ();
    tty_enable_interrupt_key ();
}

void
tty_shutdown (void)
{
    if (!active)
        return;
    active = FALSE;
    con_close ();
}

void tty_enter_ca_mode (void) { }
void tty_exit_ca_mode (void) { }
void tty_raw_mode (void) { }
void tty_noraw_mode (void) { }
void tty_noecho (void) { }
void tty_keypad (gboolean set) { (void) set; }
int tty_baudrate (void) { return 115200; }
void tty_display_8bit (gboolean what) { (void) what; }
void tty_set_alt_charset (gboolean on) { (void) on; }
char *tty_tgetstr (const char *cap) { (void) cap; return NULL; }
void tty_create_winch_pipe (void) { }
void tty_destroy_winch_pipe (void) { }
void tty_nodelay (gboolean set) { no_delay_mode = set; }

void
tty_reset_prog_mode (void)
{
    if (!active)
        return;
    con_resume ();
    tty_change_screen_size ();
    tty_touch_screen ();
}

void
tty_reset_shell_mode (void)
{
    if (active)
        con_suspend ();
}

int
tty_reset_screen (void)
{
    return 0;
}

void
tty_change_screen_size (void)
{
    int r, c;

    con_get_size (&r, &c);
    if (r != mcos2_rows || c != mcos2_cols || want == NULL)
        make_buffers ();
}

void
tty_touch_screen (void)
{
    int i;

    for (i = 0; i < mcos2_rows; i++)
        dirty_all[i] = TRUE;
}

/* ------------------------------------------------------------------ output */

void
tty_gotoyx (int y, int x)
{
    cur_y = y;
    cur_x = x;
}

void
tty_getyx (int *py, int *px)
{
    *py = cur_y;
    *px = cur_x;
}

void
tty_print_char (int c)
{
    put (c >= ACS_VLINE && c <= ACS_PLUS ? line_char (c, TRUE) : c);
}

void
tty_print_alt_char (int c, gboolean single)
{
    put (line_char (c, single));
}

void
tty_print_anychar (int c)
{
    if (c > 255)
    {
        char u[UTF8_CHAR_LEN + 1];
        char *s;

        u[g_unichar_to_utf8 ((gunichar) c, u)] = '\0';
        s = mc_tty_normalize_from_utf8 (u);
        put (s[0] != '\0' && s[1] == '\0' ? s[0] : '.');
        g_free (s);
    }
    else
        put (is_printable (c) ? c : '.');
}

void
tty_print_string (const char *s)
{
    for (s = str_term_form (s); *s != '\0'; s++)
        put ((unsigned char) *s);
}

void
tty_printf (const char *fmt, ...)
{
    va_list ap;
    char *s, *p;

    va_start (ap, fmt);
    s = g_strdup_vprintf (fmt, ap);
    va_end (ap);
    for (p = s; *p != '\0'; p++)
        put ((unsigned char) *p);
    g_free (s);
}

void
tty_draw_hline (int y, int x, int ch, int len)
{
    int x1 = x;

    if (y < 0 || y >= LINES || x >= COLS)
        return;
    if (x < 0)
    {
        len += x;
        if (len <= 0)
            return;
        x = 0;
    }
    if (ch == 0)
        ch = ACS_HLINE;
    tty_gotoyx (y, x);
    while (len-- > 0)
        tty_print_char (ch);
    tty_gotoyx (y, x1);
}

void
tty_draw_vline (int y, int x, int ch, int len)
{
    int i;

    if (x < 0 || x >= COLS || y >= LINES)
        return;
    if (ch == 0)
        ch = ACS_VLINE;
    for (i = 0; i < len; i++)
    {
        tty_gotoyx (y + i, x);
        tty_print_char (ch);
    }
    tty_gotoyx (y, x);
}

void
tty_fill_region (int y, int x, int rows, int cols, unsigned char ch)
{
    int i, j;

    for (i = y; i < y + rows; i++)
    {
        tty_gotoyx (i, x);
        for (j = 0; j < cols; j++)
            put (ch);
    }
    tty_gotoyx (y, x);
}

void
tty_colorize_area (int y, int x, int rows, int cols, int color)
{
    int i, j;
    unsigned char a;

    if (!use_colors || color < 0 || color >= MAX_PAIRS)
        return;
    a = attr_of[color];
    for (i = MAX (y, 0); i < MIN (y + rows, LINES); i++)
        for (j = MAX (x, 0); j < MIN (x + cols, COLS); j++)
            want[i * COLS + j] = (con_cell_t) ((want[i * COLS + j] & 0xFF) | (a << 8));
}

void
tty_refresh (void)
{
    int y;

    if (!active || want == NULL)
        return;
    for (y = 0; y < mcos2_rows; y++)
    {
        con_cell_t *w = want + y * mcos2_cols, *h = have + y * mcos2_cols;
        int a = 0, b = mcos2_cols;

        if (!dirty_all[y])
        {
            while (a < b && w[a] == h[a])
                a++;
            while (b > a && w[b - 1] == h[b - 1])
                b--;
        }
        dirty_all[y] = FALSE;
        if (a < b)
        {
            con_put (y, a, w + a, b - a);
            memcpy (h + a, w + a, (size_t) (b - a) * sizeof (*w));
        }
    }
    con_cursor (CLAMP (cur_y, 0, mcos2_rows - 1), CLAMP (cur_x, 0, mcos2_cols - 1));
    con_flush ();
}

void
tty_beep (void)
{
    con_beep ();
}

/* ------------------------------------------------------------------ colors */

static int
pc_color (int c, int dflt)
{
    static const unsigned char ansi[8] = { 0, 4, 2, 6, 1, 5, 3, 7 };
    int r, g, b, m, bright;

    if (c < 0)
        return dflt;
    if (c < 16)
        return ansi[c & 7] | (c & 8);
    if ((c & (1 << 24)) != 0)
    {
        r = (c >> 16) & 0xFF;
        g = (c >> 8) & 0xFF;
        b = c & 0xFF;
    }
    else if (c < 232)
    {
        static const unsigned char level[6] = { 0, 95, 135, 175, 215, 255 };

        c -= 16;
        r = level[(c / 36) % 6];
        g = level[(c / 6) % 6];
        b = level[c % 6];
    }
    else
        r = g = b = 8 + ((c - 232) % 24) * 10;
    m = MAX (r, MAX (g, b));
    if (m < 48)
        return 0;
    if (m - MIN (r, MIN (g, b)) < 24)
        return m < 112 ? 8 : m < 208 ? 7 : 15;
    bright = m > 208 ? 8 : 0;
    return bright | (r * 2 > m ? 4 : 0) | (g * 2 > m ? 2 : 0) | (b * 2 > m ? 1 : 0);
}

void
tty_color_init_lib (gboolean disable, gboolean force)
{
    (void) force;
    mc_tty_color_disable = disable;
    use_colors = !disable;
}

void
tty_color_deinit_lib (void)
{
}

void
tty_color_try_alloc_lib_pair (tty_color_lib_pair_t *p)
{
    int fg, bg;

    if (p->pair_index >= MAX_PAIRS)
        return;
    switch (p->fg)
    {
    case SPEC_A_REVERSE:
        fg = 0;
        bg = 7;
        break;
    case SPEC_A_BOLD:
    case SPEC_A_UNDERLINE:
        fg = 15;
        bg = 0;
        break;
    case SPEC_A_BOLD_REVERSE:
        fg = 15;
        bg = 7;
        break;
    default:
        fg = pc_color (p->fg, 7);
        bg = pc_color (p->bg, 0);
        if ((p->attr & A_BOLD) != 0)
            fg |= 8;
        if ((p->attr & A_REVERSE) != 0)
        {
            int t = fg;

            fg = bg;
            bg = t;
        }
        break;
    }
    attr_of[p->pair_index] = (unsigned char) (fg | (bg << 4));
}

void
tty_setcolor (int color)
{
    attr = color >= 0 && color < MAX_PAIRS ? attr_of[color] : 0x07;
}

void
tty_lowlevel_setcolor (int color)
{
    tty_setcolor (color);
}

void
tty_set_normal_attrs (void)
{
    attr = 0x07;
}

gboolean
tty_use_256colors (GError **error)
{
    g_set_error (error, MC_ERROR, -1, "%s", "The OS/2 screen has only 16 colors.");
    return FALSE;
}

gboolean
tty_use_truecolors (GError **error)
{
    g_set_error (error, MC_ERROR, -1, "%s", "The OS/2 screen has only 16 colors.");
    return FALSE;
}

/* ------------------------------------------------------------------- input */

static con_event_t queued;
static gboolean have_queued = FALSE;
static con_event_t last_mouse;
static gboolean interrupted = FALSE;

/* Take the next event which mc has to know about */
static gboolean
fetch (int ms)
{
    if (have_queued)
        return TRUE;
    if (!con_event (&queued, ms))
        return FALSE;
    if (queued.type == CON_RESIZE)
    {
        resized = TRUE;
        return FALSE;
    }
    if (queued.type == CON_CLOSE)
    {
        /* the same as F10; mc asks if there is unsaved work */
        queued.type = CON_KEY;
        queued.key = KEY_F (10);
    }
    have_queued = TRUE;
    return TRUE;
}

gboolean
mcos2_input_idle (void)
{
    return !fetch (0);
}

int
tty_flush_input (void)
{
    have_queued = FALSE;
    while (fetch (0))
        have_queued = FALSE;
    return 0;
}

/* Returns a key, or -1.  Mouse events in the way are dropped: callers which
   want them use tty_get_event(). */
int
mcos2_get_key (int no_delay)
{
    while (TRUE)
    {
        if (!fetch (no_delay ? 0 : 250))
        {
            if (no_delay)
                return -1;
            continue;
        }
        have_queued = FALSE;
        if (queued.type == CON_KEY)
            return queued.key;
    }
}

int
tty_lowlevel_getch (void)
{
    return mcos2_get_key (no_delay_mode);
}

/* Translate to the events of the Linux console mouse server, as mc expects */
static gboolean
mouse_event (const con_event_t *e, Gpm_Event *ev)
{
    static gint64 last_up = 0;
    static int clicks = 0, click_x = -1, click_y = -1;
    int now = e->buttons & 7, before = last_mouse.buttons & 7;
    gboolean moved = e->x != last_mouse.x || e->y != last_mouse.y;
    int all = 0;

    ev->x = e->x + 1;
    ev->y = e->y + 1;
    if ((e->buttons & 24) != 0)
    {
        last_mouse.x = e->x;
        last_mouse.y = e->y;
        ev->buttons = (e->buttons & 8) != 0 ? GPM_B_UP : GPM_B_DOWN;
        ev->type = (enum Gpm_Etype) (GPM_DOWN | GPM_SINGLE);
        return TRUE;
    }
    last_mouse = *e;
    if (now == 0 && before == 0)
        return FALSE;
    all = now != 0 ? now : before;
    ev->buttons = ((all & 1) != 0 ? GPM_B_LEFT : 0) | ((all & 2) != 0 ? GPM_B_RIGHT : 0)
        | ((all & 4) != 0 ? GPM_B_MIDDLE : 0);
    if (before == 0)
    {
        if (e->x == click_x && e->y == click_y && last_up != 0
            && g_get_monotonic_time () - last_up < (gint64) double_click_speed * 1000)
            clicks = (clicks + 1) % 3;
        else
            clicks = 0;
        click_x = e->x;
        click_y = e->y;
        ev->type = GPM_DOWN;
    }
    else if (now == 0)
    {
        ev->type = (enum Gpm_Etype) (GPM_UP | (GPM_SINGLE << clicks));
        last_up = g_get_monotonic_time ();
    }
    else if (moved)
        ev->type = GPM_DRAG;
    else
        return FALSE;
    return TRUE;
}

/* The body of tty_get_event() */
int
mcos2_get_event (struct Gpm_Event *event, gboolean redo_event, gboolean block)
{
    static int dirty = 3;

    if (dirty == 3 || mcos2_input_idle ())
    {
        mc_refresh ();
        dirty = 1;
    }
    else
        dirty++;

    vfs_timeout_handler ();
    if (event->x > 0 && !redo_event)
        event->x = -1;

    while (TRUE)
    {
        int ms = -1, seconds = vfs_timeouts ();

        if (redo_event)
            ms = mou_auto_repeat;
        else if (seconds != 0)
            ms = seconds * 1000;
        if (!block || tty_got_winch ())
            ms = 0;
        if (!fetch (ms))
        {
            if (tty_got_winch () || !block)
                return EV_NONE;
            if (redo_event)
                return EV_MOUSE;
            continue;
        }
        if (queued.type == CON_KEY)
            return get_key_code (block ? 0 : 1);
        have_queued = FALSE;
        if (mouse_enabled && mouse_event (&queued, event))
            return EV_MOUSE;
        if (!block)
            return EV_NONE;
    }
}

gboolean
tty_got_winch (void)
{
    return resized;
}

void
tty_flush_winch (void)
{
    resized = FALSE;
}

void tty_start_interrupt_key (void) { mcos2_signal (SIGINT, SIG_IGN); }
void tty_enable_interrupt_key (void) { mcos2_signal (SIGINT, SIG_IGN); interrupted = FALSE; }
void tty_disable_interrupt_key (void) { }

/* mc asks this often while it works: Ctrl-C, Ctrl-G or Esc stop the work */
gboolean
tty_got_interrupt (void)
{
    static gint64 last = 0;
    gint64 now = g_get_monotonic_time ();

    if (now - last < 100000)
        return FALSE;
    last = now;
    if (fetch (0) && queued.type == CON_KEY)
    {
        int k = queued.key & ~KEY_M_CTRL;

        if (k == ESC_CHAR || k == ('c' & 31) || k == ('g' & 31))
        {
            have_queued = FALSE;
            return TRUE;
        }
    }
    return FALSE;
}

/* ------------------------------------------- what was on the screen before */

void
handle_console (console_action_t action)
{
    switch (action)
    {
    case CONSOLE_INIT:
        mc_global.tty.console_flag = con_has_user_screen ()? '\001' : '\0';
        break;
    case CONSOLE_SAVE:
        con_save_user ();
        break;
    case CONSOLE_RESTORE:
        con_show_user ();
        break;
    default:
        break;
    }
}

void
show_console_contents (int starty, unsigned char begin_line, unsigned char end_line)
{
    int y;

    for (y = begin_line; y <= end_line && starty < LINES; y++, starty++)
        if (starty >= 0 && !con_user_line (y, want + starty * COLS, COLS))
        {
            tty_set_normal_attrs ();
            tty_gotoyx (starty, 0);
            tty_fill_region (starty, 0, 1, COLS, ' ');
        }
}

int cons_saver_pid = 0;
