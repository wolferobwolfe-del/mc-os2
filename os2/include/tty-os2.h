#ifndef MC__TTY_OS2_H
#define MC__TTY_OS2_H

/* Screen library of the OS/2 port; stands in for tty-slang.h */

#define KEY_F(x) (1000 + x)

/* Line drawing objects: outside of the range of characters */
#define ACS_VLINE    0x200001
#define ACS_HLINE    0x200002
#define ACS_LTEE     0x200003
#define ACS_RTEE     0x200004
#define ACS_TTEE     0x200005
#define ACS_BTEE     0x200006
#define ACS_ULCORNER 0x200007
#define ACS_LLCORNER 0x200008
#define ACS_URCORNER 0x200009
#define ACS_LRCORNER 0x20000A
#define ACS_PLUS     0x20000B

#define COLS  mcos2_cols
#define LINES mcos2_rows

#define ENABLE_SHADOWS 1

enum
{
    KEY_BACKSPACE = 400,
    KEY_END, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT,
    KEY_HOME, KEY_A1, KEY_C1, KEY_NPAGE, KEY_PPAGE, KEY_IC,
    KEY_ENTER, KEY_DC, KEY_SCANCEL, KEY_BTAB
};

extern int reset_hp_softkeys;
extern int mcos2_rows, mcos2_cols;

/* color pair attributes */
#define A_BOLD      0x01
#define A_UNDERLINE 0x02
#define A_REVERSE   0x04
#define A_BLINK     0x08
#define A_ITALIC    0x10

enum
{
    COLOR_BLACK = 0, COLOR_RED, COLOR_GREEN, COLOR_YELLOW, COLOR_BLUE, COLOR_MAGENTA, COLOR_CYAN,
    COLOR_WHITE
};

struct Gpm_Event;
int mcos2_get_key (int no_delay);
int mcos2_get_event (struct Gpm_Event *event, gboolean redo_event, gboolean block);
gboolean mcos2_input_idle (void);

#endif
