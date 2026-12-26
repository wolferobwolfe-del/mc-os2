/*
   Presentation Manager window of the OS/2 port of GNU Midnight Commander.

   The main thread owns the window and its message queue, mc runs in a second
   thread.  They share the contents of the screen and a queue of events.

   Copyright (C) 2026 The mc-os2 authors

   This file is part of the OS/2 port of the Midnight Commander, distributed
   under the terms of the GNU General Public License, version 3 or later.
 */
#define MCOS2_NATIVE_API
#include <config.h>
#define INCL_DOS
#define INCL_DOSERRORS
#define INCL_WIN
#define INCL_GPI
#define INCL_SHLWINSTDFONT
#include <os2.h>
#include <process.h>
#include "console.h"
#include "con_keys.h"
#include "mcpm.h"

#define MAX_ROWS 150
#define MAX_COLS 400
#define MIN_ROWS 10
#define MIN_COLS 40
#define MAX_FONTS 32
#define LCID_FONT 1L

#define UM_PAINT (WM_USER + 1)  /* something on the screen has changed */
#define UM_SHOW (WM_USER + 2)
#define UM_TITLE (WM_USER + 3)
#define UM_CURSOR (WM_USER + 4)
#define UM_DONE (WM_USER + 5)   /* mc has ended */

#define PROFILE_APP "Midnight Commander/2"

typedef struct
{
    LONG match, width, height, descender;
    USHORT codepage, registry;
    char face[FACESIZE];
} font_t;

static HAB hab;
static HWND frame = NULLHANDLE, client = NULLHANDLE;
static HPS hps = NULLHANDLE;
static HMTX screen_lock;
static HEV wake, done;

/* shared by both threads, protected by the lock */
static con_cell_t screen[MAX_ROWS][MAX_COLS];
static struct
{
    short from, to;             /* changed columns, empty if from > to */
} dirty[MAX_ROWS];
static int rows = 25, cols = 80;
static int cursor_y = 0, cursor_x = 0;
static BOOL paint_posted = FALSE;
static con_event_t *queue = NULL;
static int queue_size = 0, queue_head = 0, queue_len = 0;
static char title[300];

/* used by the main thread only */
static font_t fonts[MAX_FONTS];
static int n_fonts = 0, font = 0;
static LONG cw = 8, ch = 16;
static int buttons = 0, mouse_x = -1, mouse_y = -1;
static BOOL has_focus = FALSE;
static BOOL marking = FALSE, marked = FALSE;
static int mark_y0, mark_x0, mark_y1, mark_x1;

static BOOL mouse_on = FALSE;

static int (*program) (int, char **);
static int prog_argc;
static char **prog_argv;
static char out_name[CCHMAXPATH];
static HQUEUE term_queue = NULLHANDLE;
static char term_name[64];

static const LONG palette[16] = {
    0x000000, 0x0000AA, 0x00AA00, 0x00AAAA, 0xAA0000, 0xAA00AA, 0xAA5500, 0xAAAAAA,
    0x555555, 0x5555FF, 0x55FF55, 0x55FFFF, 0xFF5555, 0xFF55FF, 0xFFFF55, 0xFFFFFF
};

/* ------------------------------------------------------------------ events */

static void
enter (void)
{
    DosRequestMutexSem (screen_lock, SEM_INDEFINITE_WAIT);
}

static void
leave (void)
{
    DosReleaseMutexSem (screen_lock);
}

/* with the lock held */
static void
add_event (const con_event_t *e)
{
    if (queue_len > 0)
    {
        con_event_t *last = &queue[(queue_head + queue_len - 1) % queue_size];

        /* only the newest position and the newest size are of interest */
        if ((e->type == CON_MOUSE && last->type == CON_MOUSE && e->buttons == last->buttons
             && (e->buttons & 24) == 0 && queue_len > 1
             && queue[(queue_head + queue_len - 2) % queue_size].type == CON_MOUSE
             && queue[(queue_head + queue_len - 2) % queue_size].buttons == e->buttons) || (e->type == CON_RESIZE
                                                            && last->type == CON_RESIZE)
            || (e->type == CON_CLOSE && last->type == CON_CLOSE))
        {
            *last = *e;
            return;
        }
    }
    if (queue_len == queue_size)
    {
        int n = queue_size == 0 ? 64 : queue_size * 2, i;
        con_event_t *q = (con_event_t *) malloc ((size_t) n * sizeof (con_event_t));

        if (q == NULL)
            return;
        for (i = 0; i < queue_len; i++)
            q[i] = queue[(queue_head + i) % queue_size];
        free (queue);
        queue = q;
        queue_size = n;
        queue_head = 0;
    }
    queue[(queue_head + queue_len) % queue_size] = *e;
    queue_len++;
}

static void
send_event (con_event_type_t type, int key, int x, int y, int b)
{
    con_event_t e;

    e.type = type;
    e.key = key;
    e.x = x;
    e.y = y;
    e.buttons = b;
    enter ();
    add_event (&e);
    leave ();
    DosPostEventSem (wake);
}

/* ------------------------------------------------------------------- fonts */

/* The fixed fonts which contain the line drawing characters */
static void
find_fonts (HPS ps)
{
    static const char *const faces[] = { "System VIO", "System Monospaced" };
    int f;

    for (f = 0; f < 2 && n_fonts == 0; f++)
    {
        LONG want = 0, n, i;
        FONTMETRICS *m;

        n = GpiQueryFonts (ps, QF_PUBLIC, (PCSZ) faces[f], &want, sizeof (FONTMETRICS), NULL);
        if (n <= 0 || n == GPI_ALTERROR)
            continue;
        m = (FONTMETRICS *) malloc ((size_t) n * sizeof (FONTMETRICS));
        if (m == NULL)
            continue;
        want = n;
        GpiQueryFonts (ps, QF_PUBLIC, (PCSZ) faces[f], &want, sizeof (FONTMETRICS), m);
        for (i = 0; i < n && n_fonts < MAX_FONTS; i++)
        {
            font_t t;
            int k;

            if ((m[i].fsType & FM_TYPE_FIXED) == 0 || (m[i].fsDefn & FM_DEFN_OUTLINE) != 0)
                continue;
            t.match = m[i].lMatch;
            t.width = m[i].lAveCharWidth;
            t.height = m[i].lMaxBaselineExt;
            t.descender = m[i].lMaxDescender;
            t.codepage = m[i].usCodePage;
            t.registry = m[i].idRegistry;
            strcpy (t.face, m[i].szFacename);
            for (k = 0; k < n_fonts; k++)
                if (fonts[k].width == t.width && fonts[k].height == t.height)
                    break;
            if (k < n_fonts)
                continue;
            /* sort by height, then by width */
            for (k = n_fonts; k > 0 && (fonts[k - 1].height > t.height
                                        || (fonts[k - 1].height == t.height
                                            && fonts[k - 1].width > t.width)); k--)
                fonts[k] = fonts[k - 1];
            fonts[k] = t;
            n_fonts++;
        }
        free (m);
    }
}

static int
nearest_font (LONG w, LONG h)
{
    int i, best = 0;
    LONG d = 0x7FFFFFFF;

    for (i = 0; i < n_fonts; i++)
    {
        LONG x = abs ((int) (fonts[i].width - w)) + abs ((int) (fonts[i].height - h));

        if (x < d)
        {
            d = x;
            best = i;
        }
    }
    return best;
}

static void
use_font (HPS ps)
{
    FATTRS a;

    memset (&a, 0, sizeof (a));
    a.usRecordLength = sizeof (a);
    a.usCodePage = (USHORT) WinQueryCp (WinQueryWindowULong (client, QWL_USER));
    if (n_fonts > 0)
    {
        a.lMatch = fonts[font].match;
        a.idRegistry = fonts[font].registry;
        a.lMaxBaselineExt = fonts[font].height;
        a.lAveCharWidth = fonts[font].width;
        strcpy (a.szFacename, fonts[font].face);
        cw = fonts[font].width;
        ch = fonts[font].height;
    }
    else
    {
        a.lMaxBaselineExt = ch;
        a.lAveCharWidth = cw;
        strcpy (a.szFacename, "System VIO");
    }
    GpiSetCharSet (ps, LCID_DEFAULT);
    GpiDeleteSetId (ps, LCID_FONT);
    GpiCreateLogFont (ps, NULL, LCID_FONT, &a);
    GpiSetCharSet (ps, LCID_FONT);
}

/* ---------------------------------------------------------------- painting */

static BOOL
is_marked (int y, int x)
{
    int y0 = min (mark_y0, mark_y1), y1 = max (mark_y0, mark_y1);
    int x0 = min (mark_x0, mark_x1), x1 = max (mark_x0, mark_x1);

    return marked && y >= y0 && y <= y1 && x >= x0 && x <= x1;
}

static void
draw_cells (int y, int x, const con_cell_t *cells, int n, LONG height)
{
    char text[MAX_COLS];
    int i = 0;

    while (i < n)
    {
        int a = cells[i] >> 8, k = 0;
        BOOL m = is_marked (y, x + i);
        POINTL p;
        RECTL r;

        while (i + k < n && (cells[i + k] >> 8) == a && is_marked (y, x + i + k) == m)
        {
            text[k] = (char) (cells[i + k] & 0xFF);
            if (text[k] == '\0')
                text[k] = ' ';
            k++;
        }
        if (m)
            a = ((a & 0x0F) << 4) | (a >> 4);
        r.xLeft = (x + i) * cw;
        r.xRight = r.xLeft + k * cw;
        r.yTop = height - y * ch;
        r.yBottom = r.yTop - ch;
        p.x = r.xLeft;
        p.y = r.yBottom + (n_fonts > 0 ? fonts[font].descender : 3);
        GpiSetColor (hps, palette[a & 0x0F]);
        GpiSetBackColor (hps, palette[(a >> 4) & 0x0F]);
        GpiCharStringPosAt (hps, &p, &r, CHS_OPAQUE | CHS_CLIP, k, (PCH) text, NULL);
        i += k;
    }
}

static LONG
client_height (void)
{
    RECTL r;

    WinQueryWindowRect (client, &r);
    return r.yTop;
}

static void
draw_changes (void)
{
    static con_cell_t line[MAX_COLS];
    LONG height = client_height ();
    int y;

    enter ();
    paint_posted = FALSE;
    leave ();
    if (has_focus)
        WinShowCursor (client, FALSE);
    for (y = 0; y < MAX_ROWS; y++)
    {
        int from, n;

        enter ();
        if (y >= rows)
        {
            leave ();
            break;
        }
        from = dirty[y].from;
        n = min ((int) dirty[y].to, cols - 1) - from + 1;
        if (n > 0)
            memcpy (line, &screen[y][from], (size_t) n * sizeof (con_cell_t));
        dirty[y].from = MAX_COLS;
        dirty[y].to = -1;
        leave ();
        if (n > 0)
            draw_cells (y, from, line, n, height);
    }
    if (has_focus)
        WinShowCursor (client, TRUE);
}

static void
draw_all (const RECTL *clip)
{
    static con_cell_t line[MAX_COLS];
    RECTL r;
    LONG height;
    int y, r1, c1;

    WinQueryWindowRect (client, &r);
    height = r.yTop;
    enter ();
    r1 = rows;
    c1 = cols;
    leave ();
    for (y = 0; y < r1; y++)
    {
        if (height - y * ch <= clip->yBottom || height - (y + 1) * ch >= clip->yTop)
            continue;
        enter ();
        memcpy (line, screen[y], (size_t) c1 * sizeof (con_cell_t));
        leave ();
        draw_cells (y, 0, line, c1, height);
    }
    /* what is left at the right and at the bottom */
    if (r.xRight > c1 * cw)
    {
        RECTL e = r;

        e.xLeft = c1 * cw;
        WinFillRect (hps, &e, palette[0]);
    }
    if (height > r1 * ch)
    {
        RECTL e = r;

        e.yTop = height - r1 * ch;
        WinFillRect (hps, &e, palette[0]);
    }
}

static void
place_cursor (ULONG how)
{
    LONG y, x;

    if (!has_focus)
        return;
    enter ();
    y = cursor_y;
    x = cursor_x;
    leave ();
    WinCreateCursor (client, x * cw, client_height () - (y + 1) * ch, cw, max (2, ch / 8),
                     how | (how == CURSOR_SETPOS ? 0 : CURSOR_SOLID | CURSOR_FLASH), NULL);
}

/* --------------------------------------------------------------- clipboard */

static void
copy_block (void)
{
    int y, y0 = min (mark_y0, mark_y1), y1 = max (mark_y0, mark_y1);
    int x0 = min (mark_x0, mark_x1), x1 = max (mark_x0, mark_x1);
    PVOID mem;
    char *p;

    if (DosAllocSharedMem (&mem, NULL, (ULONG) ((y1 - y0 + 1) * (x1 - x0 + 3) + 1),
                           PAG_COMMIT | PAG_READ | PAG_WRITE | OBJ_GIVEABLE) != 0)
        return;
    p = (char *) mem;
    enter ();
    for (y = y0; y <= y1; y++)
    {
        char *start = p;
        int x;

        for (x = x0; x <= x1; x++)
        {
            char c = (char) (screen[y][x] & 0xFF);

            *p++ = c == '\0' ? ' ' : c;
        }
        while (p > start && p[-1] == ' ')
            p--;
        if (y != y1)
        {
            *p++ = '\r';
            *p++ = '\n';
        }
    }
    *p = '\0';
    leave ();
    if (WinOpenClipbrd (hab))
    {
        WinEmptyClipbrd (hab);
        if (!WinSetClipbrdData (hab, (ULONG) mem, CF_TEXT, CFI_POINTER))
            DosFreeMem (mem);
        WinCloseClipbrd (hab);
    }
    else
        DosFreeMem (mem);
}

static void
paste (void)
{
    if (WinOpenClipbrd (hab))
    {
        const char *p = (const char *) WinQueryClipbrdData (hab, CF_TEXT);

        if (p != NULL)
        {
            con_event_t e;

            memset (&e, 0, sizeof (e));
            e.type = CON_KEY;
            enter ();
            for (; *p != '\0'; p++)
                if (*p != '\r')
                {
                    e.key = (unsigned char) *p;
                    add_event (&e);
                }
            leave ();
            DosPostEventSem (wake);
        }
        WinCloseClipbrd (hab);
    }
}

/* ------------------------------------------------------------- frame, menu */

static void
set_client_size (int r, int c)
{
    RECTL q;
    SWP swp;
    LONG sw = WinQuerySysValue (HWND_DESKTOP, SV_CXSCREEN);
    LONG sh = WinQuerySysValue (HWND_DESKTOP, SV_CYSCREEN);
    LONG w, h, top;

    WinQueryWindowPos (frame, &swp);
    q.xLeft = q.yBottom = 0;
    q.xRight = c * cw;
    q.yTop = r * ch;
    WinCalcFrameRect (frame, &q, FALSE);
    w = min (q.xRight - q.xLeft, sw);
    h = min (q.yTop - q.yBottom, sh);
    /* the upper left corner stays, if everything is still visible then */
    top = min (swp.y + swp.cy, sh);
    WinSetWindowPos (frame, NULLHANDLE, max (0, min (swp.x, sw - w)), max (0, top - h), w, h,
                     SWP_MOVE | SWP_SIZE);
}

static void
check_font_item (BOOL on)
{
    HWND menu = WinWindowFromID (frame, FID_MENU);

    WinSendMsg (menu, MM_SETITEMATTR, MPFROM2SHORT (IDM_FONT0 + font, TRUE),
                MPFROM2SHORT (MIA_CHECKED, on ? MIA_CHECKED : 0));
}

static void
fill_font_menu (void)
{
    HWND menu = WinWindowFromID (frame, FID_MENU);
    MENUITEM mi;
    int i;

    memset (&mi, 0, sizeof (mi));
    if (!(BOOL) SHORT1FROMMR (WinSendMsg (menu, MM_QUERYITEM, MPFROM2SHORT (IDM_FONTS, TRUE),
                                         MPFROMP (&mi))))
        return;
    menu = mi.hwndSubMenu;
    WinSendMsg (menu, MM_DELETEITEM, MPFROM2SHORT (IDM_NOFONT, FALSE), 0);
    for (i = 0; i < n_fonts; i++)
    {
        char t[32];

        memset (&mi, 0, sizeof (mi));
        mi.iPosition = MIT_END;
        /* a second column when there are many */
        mi.afStyle = (USHORT) (MIS_TEXT | (i != 0 && i % 16 == 0 ? MIS_BREAK : 0));
        mi.id = (USHORT) (IDM_FONT0 + i);
        sprintf (t, "%ld x %ld", (long) fonts[i].height, (long) fonts[i].width);
        WinSendMsg (menu, MM_INSERTITEM, MPFROMP (&mi), MPFROMP (t));
    }
    check_font_item (TRUE);
}

static void
save_settings (void)
{
    struct
    {
        LONG w, h, x, y;
        LONG r, c;
    } d;
    SWP swp;

    if (!WinQueryWindowPos (frame, &swp))
        return;
    if ((swp.fl & (SWP_MINIMIZE | SWP_MAXIMIZE)) != 0)
    {
        swp.x = WinQueryWindowUShort (frame, QWS_XRESTORE);
        swp.y = WinQueryWindowUShort (frame, QWS_YRESTORE);
        swp.cy = WinQueryWindowUShort (frame, QWS_CYRESTORE);
        swp.cx = WinQueryWindowUShort (frame, QWS_CXRESTORE);
    }
    {
        RECTL q;

        q.xLeft = q.yBottom = 0;
        q.xRight = swp.cx;
        q.yTop = swp.cy;
        WinCalcFrameRect (frame, &q, TRUE);
        d.r = (q.yTop - q.yBottom) / ch;
        d.c = (q.xRight - q.xLeft) / cw;
    }
    d.w = cw;
    d.h = ch;
    d.x = swp.x;
    d.y = swp.y + swp.cy;
    PrfWriteProfileData (HINI_USERPROFILE, (PCSZ) PROFILE_APP, (PCSZ) "Window", &d, sizeof (d));
}

static void
load_settings (void)
{
    LONG d[6];
    ULONG n = sizeof (d);
    int r = 25, c = 80;

    font = nearest_font (WinQuerySysValue (HWND_DESKTOP, SV_CXSCREEN) >= 1024 ? 10 : 8,
                         WinQuerySysValue (HWND_DESKTOP, SV_CXSCREEN) >= 1024 ? 18 : 16);
    if (PrfQueryProfileData (HINI_USERPROFILE, (PCSZ) PROFILE_APP, (PCSZ) "Window", d, &n)
        && n == sizeof (d))
    {
        font = nearest_font (d[0], d[1]);
        r = (int) max (MIN_ROWS, min (MAX_ROWS, d[4]));
        c = (int) max (MIN_COLS, min (MAX_COLS, d[5]));
        WinSetWindowPos (frame, NULLHANDLE, d[2], d[3], 0, 0, SWP_MOVE);
    }
    else
        WinSetWindowPos (frame, NULLHANDLE, 40,
                         WinQuerySysValue (HWND_DESKTOP, SV_CYSCREEN) - 40, 0, 0, SWP_MOVE);
    use_font (hps);
    set_client_size (r, c);
}

static void
select_font (int i)
{
    if (i < 0 || i >= n_fonts || i == font)
        return;
    check_font_item (FALSE);
    font = i;
    check_font_item (TRUE);
    use_font (hps);
    set_client_size (rows, cols);
    /* also when the size of the window did not change */
    WinPostMsg (client, WM_SIZE, 0, 0);
    WinInvalidateRect (client, NULL, FALSE);
}

static void
resized (void)
{
    RECTL q;
    SWP swp;
    int r, c, y;
    BOOL changed;

    WinQueryWindowPos (frame, &swp);
    if ((swp.fl & SWP_MINIMIZE) != 0)
        return;
    WinQueryWindowRect (client, &q);
    if (q.xRight <= 0 || q.yTop <= 0)
        return;
    r = (int) max (MIN_ROWS, min (MAX_ROWS, q.yTop / ch));
    c = (int) max (MIN_COLS, min (MAX_COLS, q.xRight / cw));
    marked = marking = FALSE;
    enter ();
    changed = r != rows || c != cols;
    if (changed)
    {
        for (y = 0; y < MAX_ROWS; y++)
        {
            int x;

            for (x = y < rows ? cols : 0; x < MAX_COLS; x++)
                screen[y][x] = 0x0720;
        }
        rows = r;
        cols = c;
    }
    leave ();
    if (changed)
        send_event (CON_RESIZE, 0, 0, 0, 0);
    place_cursor (0);
    WinInvalidateRect (client, NULL, FALSE);
}

/* ------------------------------------------------------------------ dialogs */

/* What mc wrote to its standard output, for example with --help or --version */
static MRESULT EXPENTRY
output_proc (HWND h, ULONG msg, MPARAM mp1, MPARAM mp2)
{
    if (msg == WM_INITDLG)
    {
        WinSendDlgItemMsg (h, IDC_OUTPUT, MLM_SETTEXTLIMIT, MPFROMLONG (-1), 0);
        WinSetDlgItemText (h, IDC_OUTPUT, (PCSZ) PVOIDFROMMP (mp2));
        return 0;
    }
    return WinDefDlgProc (h, msg, mp1, mp2);
}

static void
show_output (void)
{
    FILE *f;
    char *t;
    size_t n;

    fflush (stdout);
    fflush (stderr);
    f = fopen (out_name, "r");
    if (f == NULL)
        return;
    t = (char *) malloc (32000);
    if (t != NULL)
    {
        n = fread (t, 1, 31999, f);
        t[n] = '\0';
        if (strspn (t, " \r\n\t") != n)
            WinDlgBox (HWND_DESKTOP, WinIsWindowVisible (frame) ? frame : HWND_DESKTOP,
                       output_proc, NULLHANDLE, IDD_OUTPUT, t);
        free (t);
    }
    fclose (f);
}

/* ------------------------------------------------------------------- window */

static void
mouse (MPARAM mp1, int b, BOOL shift)
{
    LONG px = (SHORT) SHORT1FROMMP (mp1), py = (SHORT) SHORT2FROMMP (mp1);
    LONG height = client_height ();
    int x = (int) max (0, min (cols - 1, px / cw));
    int y = (int) max (0, min (rows - 1, (height - 1 - py) / ch));

    if (px < 0)
        x = 0;
    if (py >= height)
        y = 0;

    if (b == 1 && buttons == 0 && (shift || !mouse_on))
    {
        /* mark a block for the clipboard */
        marking = TRUE;
        marked = FALSE;
        mark_y0 = mark_y1 = y;
        mark_x0 = mark_x1 = x;
        WinSetCapture (HWND_DESKTOP, client);
        WinInvalidateRect (client, NULL, FALSE);
        return;
    }
    if (marking)
    {
        if (b == 0)
        {
            marking = FALSE;
            WinSetCapture (HWND_DESKTOP, NULLHANDLE);
            if (marked)
                copy_block ();
        }
        else if (y != mark_y1 || x != mark_x1)
        {
            marked = TRUE;
            mark_y1 = y;
            mark_x1 = x;
            WinInvalidateRect (client, NULL, FALSE);
        }
        return;
    }
    if (marked && b != 0 && buttons == 0)
    {
        marked = FALSE;
        WinInvalidateRect (client, NULL, FALSE);
    }

    if (b == buttons && x == mouse_x && y == mouse_y)
        return;
    if (b != 0 && buttons == 0)
        WinSetCapture (HWND_DESKTOP, client);
    else if (b == 0 && buttons != 0)
        WinSetCapture (HWND_DESKTOP, NULLHANDLE);
    if (mouse_on && (b != 0 || buttons != 0))
        send_event (CON_MOUSE, 0, x, y, b);
    buttons = b;
    mouse_x = x;
    mouse_y = y;
}

static void
key (MPARAM mp1, MPARAM mp2)
{
    USHORT f = SHORT1FROMMP (mp1);
    int shift = 0, k, i;

    if ((f & (KC_KEYUP | KC_DEADKEY)) != 0)
        return;
    if ((f & KC_INVALIDCOMP) != 0)
    {
        WinAlarm (HWND_DESKTOP, WA_WARNING);
        return;
    }
    if ((f & KC_SHIFT) != 0)
        shift |= SH_SHIFT;
    if ((f & KC_CTRL) != 0)
        shift |= SH_CTRL;
    if ((f & KC_ALT) != 0)
        shift |= SH_ALT;
    if ((WinGetKeyState (HWND_DESKTOP, VK_ALTGRAF) & 0x8000) != 0)
        shift |= SH_ALTGR;
    k = con_translate_pm ((f & KC_VIRTUALKEY) != 0 ? SHORT2FROMMP (mp2) : 0, SHORT1FROMMP (mp2),
                          (f & KC_CHAR) != 0, CHAR4FROMMP (mp1), shift);
    if (k == -1)
        return;
    if (marked && !marking)
    {
        marked = FALSE;
        WinInvalidateRect (client, NULL, FALSE);
    }
    for (i = max (1, (int) CHAR3FROMMP (mp1)); i > 0; i--)
        send_event (CON_KEY, k, 0, 0, 0);
}

static MRESULT EXPENTRY
window_proc (HWND h, ULONG msg, MPARAM mp1, MPARAM mp2)
{
    BOOL shift = (WinGetKeyState (HWND_DESKTOP, VK_SHIFT) & 0x8000) != 0;

    switch (msg)
    {
    case WM_CREATE:
        {
            SIZEL z;
            HDC dc = WinOpenWindowDC (h);

            z.cx = z.cy = 0;
            client = h;
            WinSetWindowULong (h, QWL_USER, WinQueryWindowULong (h, QWL_HMQ));
            hps = GpiCreatePS (hab, dc, &z, PU_PELS | GPIF_DEFAULT | GPIT_MICRO | GPIA_ASSOC);
            GpiCreateLogColorTable (hps, 0, LCOLF_RGB, 0, 0, NULL);
            GpiSetBackMix (hps, BM_OVERPAINT);
            find_fonts (hps);
            return 0;
        }

    case WM_DESTROY:
        GpiSetCharSet (hps, LCID_DEFAULT);
        GpiDestroyPS (hps);
        break;

    case WM_ERASEBACKGROUND:
        return (MRESULT) FALSE;

    case WM_PAINT:
        {
            RECTL r;

            WinBeginPaint (h, hps, &r);
            draw_all (&r);
            WinEndPaint (hps);
            return 0;
        }

    case UM_PAINT:
        draw_changes ();
        return 0;

    case UM_CURSOR:
        place_cursor (CURSOR_SETPOS);
        return 0;

    case UM_SHOW:
        WinSetWindowPos (frame, HWND_TOP, 0, 0, 0, 0, SWP_SHOW | SWP_ACTIVATE | SWP_ZORDER);
        return 0;

    case UM_TITLE:
        {
            char t[sizeof (title)];

            enter ();
            strcpy (t, title);
            leave ();
            WinSetWindowText (frame, (PCSZ) t);
            return 0;
        }

    case UM_DONE:
        if (WinIsWindowVisible (frame))
            save_settings ();
        show_output ();
        WinShowWindow (frame, FALSE);
        DosPostEventSem (done);
        return 0;

    case WM_SIZE:
        resized ();
        break;

    case WM_SETFOCUS:
        has_focus = SHORT1FROMMP (mp2) != 0;
        if (has_focus)
        {
            place_cursor (0);
            WinShowCursor (h, TRUE);
        }
        else
            WinDestroyCursor (h);
        break;

    case WM_TRANSLATEACCEL:
        /* F1, F10, Alt and the like belong to mc */
        return (MRESULT) FALSE;

    case WM_CHAR:
        key (mp1, mp2);
        return (MRESULT) TRUE;

    case WM_BUTTON1DOWN:
    case WM_BUTTON1DBLCLK:
    case WM_BUTTON2DOWN:
    case WM_BUTTON2DBLCLK:
    case WM_BUTTON3DOWN:
    case WM_BUTTON3DBLCLK:
        if (WinQueryFocus (HWND_DESKTOP) != h)
            WinSetFocus (HWND_DESKTOP, h);
        mouse (mp1, buttons | (msg == WM_BUTTON1DOWN || msg == WM_BUTTON1DBLCLK ? 1 :
                               msg == WM_BUTTON2DOWN || msg == WM_BUTTON2DBLCLK ? 2 : 4), shift);
        return (MRESULT) TRUE;

    case WM_BUTTON1UP:
        mouse (mp1, buttons & ~1, shift);
        return (MRESULT) TRUE;
    case WM_BUTTON2UP:
        mouse (mp1, buttons & ~2, shift);
        return (MRESULT) TRUE;
    case WM_BUTTON3UP:
        mouse (mp1, buttons & ~4, shift);
        return (MRESULT) TRUE;

    case WM_MOUSEMOVE:
        if (marking)
            mouse (mp1, 1, shift);
        else if (buttons != 0)
            mouse (mp1, buttons, shift);
        break;                  /* sets the pointer */

    case WM_VSCROLL:
        /* mouse drivers send this for the wheel */
        if (SHORT2FROMMP (mp2) == SB_LINEUP || SHORT2FROMMP (mp2) == SB_LINEDOWN
            || SHORT2FROMMP (mp2) == SB_PAGEUP || SHORT2FROMMP (mp2) == SB_PAGEDOWN)
        {
            POINTL p;
            BOOL up = SHORT2FROMMP (mp2) == SB_LINEUP || SHORT2FROMMP (mp2) == SB_PAGEUP;

            WinQueryPointerPos (HWND_DESKTOP, &p);
            WinMapWindowPoints (HWND_DESKTOP, h, &p, 1);
            if (mouse_on)
                send_event (CON_MOUSE, 0, (int) max (0, min (cols - 1, p.x / cw)),
                            (int) max (0, min (rows - 1, (client_height () - 1 - p.y) / ch)),
                            up ? 8 : 16);
        }
        return 0;

    case WM_INITMENU:
        if (SHORT1FROMMP (mp1) == IDM_EDIT)
        {
            ULONG info;
            BOOL text = WinQueryClipbrdFmtInfo (hab, CF_TEXT, &info);
            HWND menu = HWNDFROMMP (mp2);

            WinEnableMenuItem (menu, IDM_COPY, marked);
            WinEnableMenuItem (menu, IDM_PASTE, text);
        }
        break;

    case WM_COMMAND:
        switch (SHORT1FROMMP (mp1))
        {
        case IDM_COPY:
            if (marked)
                copy_block ();
            break;
        case IDM_COPYALL:
            mark_y0 = mark_x0 = 0;
            mark_y1 = rows - 1;
            mark_x1 = cols - 1;
            copy_block ();
            break;
        case IDM_PASTE:
            paste ();
            break;
        case IDM_SIZE25:
            set_client_size (25, 80);
            break;
        case IDM_SIZE40:
            set_client_size (40, 100);
            break;
        case IDM_SIZE50:
            set_client_size (50, 132);
            break;
        case IDM_EXIT:
            send_event (CON_CLOSE, 0, 0, 0, 0);
            break;
        case IDM_HELP:
            send_event (CON_KEY, con_translate_pm (VK_F1, 0, 0, 0, 0), 0, 0, 0);
            break;
        case IDM_ABOUT:
            WinMessageBox (HWND_DESKTOP, frame, (PCSZ)
                           "GNU Midnight Commander 4.8.33\nPresentation Manager version for OS/2\n\n"
                           "Copyright (C) 1996-2025 the Free Software Foundation\n"
                           "OS/2 port (C) 2026 the mc-os2 authors\n\n"
                           "This program comes with ABSOLUTELY NO WARRANTY. It is free software, "
                           "distributed under the GNU General Public License, version 3 or later.",
                           (PCSZ) "About Midnight Commander", 0, MB_OK | MB_INFORMATION | MB_MOVEABLE);
            break;
        default:
            select_font (SHORT1FROMMP (mp1) - IDM_FONT0);
        }
        return 0;

    case WM_CLOSE:
        /* mc asks about files which are not saved, as for F10 */
        send_event (CON_CLOSE, 0, 0, 0, 0);
        return 0;
    }
    return WinDefWindowProc (h, msg, mp1, mp2);
}

/* ------------------------------------------- the interface seen by the rest */

static void
request_paint (void)
{
    BOOL post;

    enter ();
    post = !paint_posted;
    paint_posted = TRUE;
    leave ();
    if (post && !WinPostMsg (client, UM_PAINT, 0, 0))
        paint_posted = FALSE;
}

int
con_open (void)
{
    DosError (FERR_DISABLEHARDERR | FERR_ENABLEEXCEPTION);
    WinPostMsg (client, UM_SHOW, 0, 0);
    return 1;
}

void con_close (void) { }
void con_suspend (void) { }
void con_resume (void) { }
int con_has_user_screen (void) { return 0; }
void con_save_user (void) { }
void con_show_user (void) { }

int
con_user_line (int y, con_cell_t *cells, int n)
{
    (void) y;
    (void) cells;
    (void) n;
    return 0;
}

void
con_get_size (int *r, int *c)
{
    enter ();
    *r = rows;
    *c = cols;
    leave ();
}

void
con_put (int y, int x, const con_cell_t *cells, int n)
{
    if (y < 0 || y >= MAX_ROWS || x < 0 || x >= MAX_COLS || n <= 0)
        return;
    n = min (n, MAX_COLS - x);
    enter ();
    memcpy (&screen[y][x], cells, (size_t) n * sizeof (con_cell_t));
    if (x < dirty[y].from)
        dirty[y].from = (short) x;
    if (x + n - 1 > dirty[y].to)
        dirty[y].to = (short) (x + n - 1);
    leave ();
}

void
con_flush (void)
{
    request_paint ();
}

void
con_cursor (int y, int x)
{
    BOOL moved;

    enter ();
    moved = y != cursor_y || x != cursor_x;
    cursor_y = y;
    cursor_x = x;
    leave ();
    if (moved)
        WinPostMsg (client, UM_CURSOR, 0, 0);
}

void
con_beep (void)
{
    DosBeep (880, 60);
}

void
con_title (const char *t)
{
    enter ();
    strncpy (title, t, sizeof (title) - 1);
    title[sizeof (title) - 1] = '\0';
    leave ();
    WinPostMsg (client, UM_TITLE, 0, 0);
}

int
con_mouse (int on)
{
    mouse_on = on != 0;
    return 1;
}

int
con_event (con_event_t *ev, int ms)
{
    unsigned long start = mcos2_msec ();

    while (TRUE)
    {
        ULONG n;
        unsigned long used;

        enter ();
        if (queue_len > 0)
        {
            *ev = queue[queue_head];
            queue_head = (queue_head + 1) % queue_size;
            queue_len--;
            leave ();
            return 1;
        }
        DosResetEventSem (wake, &n);
        leave ();
        used = mcos2_msec () - start;
        if (ms >= 0 && used >= (unsigned long) ms)
            return 0;
        DosWaitEventSem (wake, ms < 0 ? SEM_INDEFINITE_WAIT : (ULONG) ms - used);
    }
}

/* Text mode programs get windows of their own.  A program whose output is wanted
   runs in a window which is not visible. */
int
con_run (const char *cmd, int flags, const char *out, const char *err)
{
    STARTDATA sd;
    ULONG session = 0;
    PID pid = 0;
    APIRET rc;
    char object[CCHMAXPATH], *args = NULL;
    BOOL wait = (flags & MCOS2_RUN_NOWAIT) == 0;
    BOOL hide = (flags & MCOS2_RUN_HIDDEN) != 0;
    char head[60];

    if (cmd != NULL)
    {
        size_t n = strlen (cmd) + 40 + (out != NULL ? strlen (out) : 0)
            + (err != NULL ? strlen (err) : 0);

        args = (char *) malloc (n);
        if (args == NULL)
            return -1;
        strcpy (args, "/C ");
        if (out != NULL || err != NULL)
        {
            /* the parentheses make the redirection valid for all parts of the command */
            strcat (args, "(");
            strcat (args, cmd);
            strcat (args, ")");
            if (out != NULL)
                sprintf (args + strlen (args), " >\"%s\"", out);
            if (err != NULL)
                sprintf (args + strlen (args), " 2>\"%s\"", err);
        }
        else
            strcat (args, cmd);
        if ((flags & MCOS2_RUN_PAUSE) != 0)
            strcat (args, " & pause");
    }

    if (wait && term_queue == NULLHANDLE)
    {
        PTIB tib;
        PPIB pib;

        DosGetInfoBlocks (&tib, &pib);
        sprintf (term_name, "\\QUEUES\\MCPM\\%lu", (unsigned long) pib->pib_ulpid);
        if (DosCreateQueue (&term_queue, QUE_FIFO | QUE_CONVERT_ADDRESS, (PCSZ) term_name) != 0)
        {
            term_queue = NULLHANDLE;
            free (args);
            return -1;
        }
    }

    strncpy (head, cmd == NULL ? "OS/2 Window" : cmd[0] == '@' ? cmd + 1 : cmd, sizeof (head) - 1);
    head[sizeof (head) - 1] = '\0';

    memset (&sd, 0, sizeof (sd));
    sd.Length = sizeof (sd);
    sd.Related = (USHORT) (wait ? SSF_RELATED_CHILD : SSF_RELATED_INDEPENDENT);
    sd.FgBg = (USHORT) (hide ? SSF_FGBG_BACK : SSF_FGBG_FORE);
    sd.TraceOpt = SSF_TRACEOPT_NONE;
    sd.PgmTitle = (PSZ) head;
    sd.PgmName = (PSZ) mcos2_comspec ();
    sd.PgmInputs = (PBYTE) args;
    sd.TermQ = (PBYTE) (wait ? term_name : NULL);
    sd.InheritOpt = SSF_INHERTOPT_PARENT;
    sd.SessionType = SSF_TYPE_WINDOWABLEVIO;
    sd.PgmControl = (USHORT) (hide ? SSF_CONTROL_INVISIBLE : SSF_CONTROL_VISIBLE);
    sd.ObjectBuffer = (PSZ) object;
    sd.ObjectBuffLen = sizeof (object);
    object[0] = '\0';
    rc = DosStartSession (&sd, &session, &pid);
    free (args);
    /* "started in the background" is no failure */
    if (rc != 0 && rc != ERROR_SMG_START_IN_BACKGROUND)
        return -1;
    if (!wait)
        return 0;

    while (TRUE)
    {
        REQUESTDATA rd;
        ULONG len;
        PVOID data = NULL;
        BYTE prio;
        USHORT id, code;

        if (DosReadQueue (term_queue, &rd, &len, &data, 0, DCWW_WAIT, &prio, 0) != 0)
            return -1;
        if (data == NULL || len < 2 * sizeof (USHORT))
            continue;
        id = ((PUSHORT) data)[0];
        code = ((PUSHORT) data)[1];
        DosFreeMem (data);
        if (id == (USHORT) session)
            return code;
    }
}

/* ---------------------------------------------------------------- start, end */

/* Runs in the thread of mc, however it ends */
static void
finish (void)
{
    if (client != NULLHANDLE && WinPostMsg (client, UM_DONE, 0, 0))
        DosWaitEventSem (done, SEM_INDEFINITE_WAIT);
    freopen ("NUL", "w", stdout);
    freopen ("NUL", "w", stderr);
    DosDelete ((PCSZ) out_name);
}

static void
run_program (void *arg)
{
    (void) arg;
    exit (program (prog_argc, prog_argv));
}

/* There is no terminal: keep what is printed, and show it at the end */
static void
catch_output (void)
{
    const char *tmp = getenv ("TMP");
    PTIB tib;
    PPIB pib;

    DosGetInfoBlocks (&tib, &pib);
    if (tmp == NULL || strlen (tmp) > sizeof (out_name) - 20)
        tmp = ".";
    sprintf (out_name, "%s\\mcp%05lx.out", tmp, (unsigned long) pib->pib_ulpid & 0xFFFFFUL);
    freopen (out_name, "w", stdout);
    freopen (out_name, "a", stderr);
}

int
con_pm_main (int argc, char **argv, int (*prog) (int, char **))
{
    ULONG flags = FCF_TITLEBAR | FCF_SYSMENU | FCF_MENU | FCF_SIZEBORDER | FCF_MINMAX
        | FCF_TASKLIST | FCF_ICON;
    HMQ hmq;
    QMSG q;
    int y, x;

    program = prog;
    prog_argc = argc;
    prog_argv = argv;

    hab = WinInitialize (0);
    hmq = WinCreateMsgQueue (hab, 200);
    if (hmq == NULLHANDLE)
        return 1;
    DosCreateMutexSem (NULL, &screen_lock, 0, FALSE);
    DosCreateEventSem (NULL, &wake, 0, FALSE);
    DosCreateEventSem (NULL, &done, 0, FALSE);
    for (y = 0; y < MAX_ROWS; y++)
    {
        dirty[y].from = MAX_COLS;
        dirty[y].to = -1;
        for (x = 0; x < MAX_COLS; x++)
            screen[y][x] = 0x0720;
    }

    WinRegisterClass (hab, (PCSZ) "McPmClient", window_proc, 0, sizeof (ULONG));
    frame = WinCreateStdWindow (HWND_DESKTOP, 0, &flags, (PCSZ) "McPmClient",
                                (PCSZ) "Midnight Commander", 0, NULLHANDLE, ID_FRAME, &client);
    if (frame == NULLHANDLE)
    {
        WinMessageBox (HWND_DESKTOP, HWND_DESKTOP, (PCSZ) "The window could not be created.",
                       (PCSZ) "Midnight Commander", 0, MB_OK | MB_ERROR | MB_MOVEABLE);
        return 1;
    }
    load_settings ();
    fill_font_menu ();
    resized ();
    enter ();
    queue_len = 0;              /* mc asks for the size when it starts */
    leave ();

    catch_output ();
    atexit (finish);
    if (_beginthread (run_program, NULL, 2 * 1024 * 1024, NULL) == -1)
    {
        client = NULLHANDLE;
        return 1;
    }

    while (TRUE)
    {
        if (WinGetMsg (hab, &q, NULLHANDLE, 0, 0))
            WinDispatchMsg (hab, &q);
        else
        {
            /* The system is being shut down.  mc has to ask about files which are not saved. */
            WinCancelShutdown (hmq, FALSE);
            send_event (CON_CLOSE, 0, 0, 0, 0);
        }
    }
}
