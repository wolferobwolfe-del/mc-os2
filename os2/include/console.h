/*
   Console interface of the OS/2 port of GNU Midnight Commander.
   Implemented by con_vio.c (text mode), con_pm.c (Presentation Manager)
   and con_test.c (scripted tests on Windows).

   Copyright (C) 2026 The mc-os2 authors

   This file is part of the OS/2 port of the Midnight Commander, distributed
   under the terms of the GNU General Public License, version 3 or later.
 */
#ifndef MCOS2_CONSOLE_H
#define MCOS2_CONSOLE_H

/* a character in the low byte, its attribute in the high byte, as in video memory */
typedef unsigned short con_cell_t;

typedef enum
{
    CON_KEY = 1,
    CON_MOUSE,
    CON_RESIZE,
    CON_CLOSE                   /* the window is being closed */
} con_event_type_t;

typedef struct
{
    con_event_type_t type;
    int key;                    /* CON_KEY: character or KEY_*, with KEY_M_* modifiers */
    int x, y;                   /* CON_MOUSE: 0-based */
    int buttons;                /* 1 left, 2 right, 4 middle, 8 wheel up, 16 wheel down */
} con_event_t;

int con_open (void);
void con_close (void);
/* hand the screen over to other programs and take it back */
void con_suspend (void);
void con_resume (void);
void con_get_size (int *rows, int *cols);
void con_put (int y, int x, const con_cell_t *cells, int n);
void con_flush (void);
void con_cursor (int y, int x);
void con_beep (void);
/* wait up to ms milliseconds (-1: forever); returns 0 if nothing happened */
int con_event (con_event_t *ev, int ms);
int con_mouse (int on);
/* the screen as other programs left it */
int con_has_user_screen (void);
void con_save_user (void);
void con_show_user (void);
int con_user_line (int y, con_cell_t *cells, int n);
/* native command line and file names; NULL is an interactive command processor */
int con_run (const char *cmd, int flags, const char *out, const char *err);
/* the title of the window, if there is one of our own */
void con_title (const char *title);
/* con_pm.c: runs the program in a second thread and does not return */
int con_pm_main (int argc, char **argv, int (*prog) (int, char **));

#endif
