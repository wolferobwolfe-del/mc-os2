/*
   Keyboard translation for the OS/2 port of GNU Midnight Commander.

   Copyright (C) 2026 The mc-os2 authors

   This file is part of the OS/2 port of the Midnight Commander, distributed
   under the terms of the GNU General Public License, version 3 or later.
 */
#include <config.h>
#include "lib/global.h"
#include "lib/tty/tty.h"
#include "lib/tty/key.h"
#include "con_keys.h"

static const struct
{
    unsigned char scan;
    int key;
} ext[] = {
    /* plain cursor keys and what Ctrl and Alt turn them into */
    {0x47, KEY_HOME}, {0x48, KEY_UP}, {0x49, KEY_PPAGE}, {0x4B, KEY_LEFT}, {0x4D, KEY_RIGHT},
    {0x4F, KEY_END}, {0x50, KEY_DOWN}, {0x51, KEY_NPAGE}, {0x52, KEY_IC}, {0x53, KEY_DC},
    {0x77, KEY_M_CTRL | KEY_HOME}, {0x8D, KEY_M_CTRL | KEY_UP}, {0x84, KEY_M_CTRL | KEY_PPAGE},
    {0x73, KEY_M_CTRL | KEY_LEFT}, {0x74, KEY_M_CTRL | KEY_RIGHT}, {0x75, KEY_M_CTRL | KEY_END},
    {0x91, KEY_M_CTRL | KEY_DOWN}, {0x76, KEY_M_CTRL | KEY_NPAGE}, {0x92, KEY_M_CTRL | KEY_IC},
    {0x93, KEY_M_CTRL | KEY_DC}, {0x94, KEY_M_CTRL | '\t'},
    {0x97, KEY_M_ALT | KEY_HOME}, {0x98, KEY_M_ALT | KEY_UP}, {0x99, KEY_M_ALT | KEY_PPAGE},
    {0x9B, KEY_M_ALT | KEY_LEFT}, {0x9D, KEY_M_ALT | KEY_RIGHT}, {0x9F, KEY_M_ALT | KEY_END},
    {0xA0, KEY_M_ALT | KEY_DOWN}, {0xA1, KEY_M_ALT | KEY_NPAGE}, {0xA2, KEY_M_ALT | KEY_IC},
    {0xA3, KEY_M_ALT | KEY_DC}, {0xA5, KEY_M_ALT | '\t'},
    {0x0F, KEY_M_SHIFT | '\t'}, {0x0E, KEY_M_ALT | KEY_BACKSPACE}, {0x1C, KEY_M_ALT | '\n'},
    {0xA6, KEY_M_ALT | '\n'}, {0x03, 0 | KEY_M_CTRL}, {0x01, KEY_M_ALT | ESC_CHAR},
    {0x37, KEY_M_ALT | '*'}, {0x4A, KEY_M_ALT | '-'}, {0x4E, KEY_M_ALT | '+'},
    {0x90, KEY_M_CTRL | '+'}, {0x8E, KEY_M_CTRL | '-'}, {0x96, KEY_M_CTRL | '*'},
    {0x95, KEY_M_CTRL | '/'}, {0xA4, KEY_M_ALT | '/'},
    {0x85, KEY_F (11)}, {0x86, KEY_F (12)}, {0x87, KEY_M_SHIFT | KEY_F (11)},
    {0x88, KEY_M_SHIFT | KEY_F (12)}, {0x89, KEY_M_CTRL | KEY_F (11)},
    {0x8A, KEY_M_CTRL | KEY_F (12)}, {0x8B, KEY_M_ALT | KEY_F (11)}, {0x8C, KEY_M_ALT | KEY_F (12)}
};

int
con_translate (int chr, int scan, int shift)
{
    size_t i;

    if (chr == 0 || (chr == 0xE0 && scan != 0))
    {
        /* an extended key */
        if (scan >= 0x3B && scan <= 0x44)
            return KEY_F (scan - 0x3A) | ((shift & SH_SHIFT) != 0 ? KEY_M_SHIFT : 0);
        if (scan >= 0x54 && scan <= 0x5D)
            return KEY_M_SHIFT | KEY_F (scan - 0x53);
        if (scan >= 0x5E && scan <= 0x67)
            return KEY_M_CTRL | KEY_F (scan - 0x5D);
        if (scan >= 0x68 && scan <= 0x71)
            return KEY_M_ALT | KEY_F (scan - 0x67);
        for (i = 0; i < G_N_ELEMENTS (ext); i++)
            if (ext[i].scan == scan)
            {
                int k = ext[i].key;

                if ((shift & SH_SHIFT) != 0)
                    k |= KEY_M_SHIFT;
                /* Alt+Ctrl and the like */
                if ((shift & SH_CTRL) != 0)
                    k |= KEY_M_CTRL;
                return k;
            }
        if ((shift & (SH_ALT | SH_ALTGR)) != 0 || scan < 0x40)
        {
            /* Alt + a character key: only the position is known */
            static const char row1[] = "qwertyuiop[]", row2[] = "asdfghjkl;'`", row3[] = "\\zxcvbnm,./";
            static const char srow1[] = "QWERTYUIOP{}", srow2[] = "ASDFGHJKL:\"~", srow3[] = "|ZXCVBNM<>?";
            static const char dig[] = "1234567890-=", sdig[] = "!@#$%^&*()_+";
            const gboolean s = (shift & SH_SHIFT) != 0;
            int c = 0;

            if (scan >= 0x10 && scan <= 0x1B)
                c = (s ? srow1 : row1)[scan - 0x10];
            else if (scan >= 0x1E && scan <= 0x29)
                c = (s ? srow2 : row2)[scan - 0x1E];
            else if (scan >= 0x2B && scan <= 0x35)
                c = (s ? srow3 : row3)[scan - 0x2B];
            else if (scan == 0x39)
                c = ' ';
            if (c != 0)
                return KEY_M_ALT | c;
        }
        if (scan >= 0x78 && scan <= 0x83)
            return KEY_M_ALT | ((shift & SH_SHIFT) != 0 ? "!@#$%^&*()_+" : "1234567890-=")[scan - 0x78];
        return -1;
    }
    /* grey keys, which mc tells from the ones on the main block */
    if (chr == '+' && scan == 0x4E)
        return KEY_KP_ADD;
    if (chr == '-' && scan == 0x4A)
        return KEY_KP_SUBTRACT;
    if (chr == '*' && scan == 0x37)
        return KEY_KP_MULTIPLY;
    if (scan == 0x0E)
        return KEY_BACKSPACE | ((shift & SH_CTRL) != 0 ? KEY_M_CTRL : 0)
            | ((shift & SH_ALT) != 0 ? KEY_M_ALT : 0);
    if (chr == '\r' || (chr == '\n' && scan == 0x1C) || (chr == '\n' && scan == 0xE0))
        return '\n' | ((shift & SH_CTRL) != 0 ? KEY_M_CTRL : 0)
            | ((shift & SH_SHIFT) != 0 ? KEY_M_SHIFT : 0) | ((shift & SH_ALT) != 0 ? KEY_M_ALT : 0);
    if (chr == '\t')
        return '\t' | ((shift & SH_SHIFT) != 0 ? KEY_M_SHIFT : 0)
            | ((shift & SH_CTRL) != 0 ? KEY_M_CTRL : 0);
    if (chr == ' ' && (shift & SH_CTRL) != 0)
        return KEY_M_CTRL;      /* XCTRL (' ') */
    if ((shift & SH_ALT) != 0 && (shift & SH_ALTGR) == 0)
        return KEY_M_ALT | chr;
    return chr;
}

/* The same for the keyboard messages of the Presentation Manager.  VK is a virtual key or 0,
   IS_CHAR tells that CHR can be used as it is; with Ctrl and Alt it is the unmodified key. */
int
con_translate_pm (int vk, int chr, int is_char, int scan, int shift)
{
    /* VK_BACKSPACE = 5 to VK_ENTER = 0x1E */
    static const int keys[] = {
        KEY_BACKSPACE, '\t', '\t', '\n', 0, 0, 0, 0, 0, 0, ESC_CHAR, 0, KEY_PPAGE, KEY_NPAGE,
        KEY_END, KEY_HOME, KEY_LEFT, KEY_UP, KEY_RIGHT, KEY_DOWN, 0, KEY_IC, KEY_DC, 0, 0, '\n'
    };
    int mod = ((shift & SH_SHIFT) != 0 ? KEY_M_SHIFT : 0) | ((shift & SH_CTRL) != 0 ? KEY_M_CTRL : 0)
        | ((shift & (SH_ALT | SH_ALTGR)) == SH_ALT ? KEY_M_ALT : 0);
    int k = 0;

    /* digits of the numeric keypad are characters */
    if (!is_char || chr < ' ')
    {
        if (vk >= 0x20 && vk <= 0x37)
            return mod | KEY_F (vk - 0x1F);
        if (vk >= 5 && vk < 5 + (int) G_N_ELEMENTS (keys))
            k = keys[vk - 5];
        if (vk == 7)
            mod |= KEY_M_SHIFT;
        if (k == ESC_CHAR)
            mod &= KEY_M_ALT;
        if (k != 0)
            return mod | k;
        if (vk != 0 && vk != 0x10)
            return -1;
    }
    if (chr == 0 && vk != 0x10)
        return -1;
    if (vk == 0x10 || chr == ' ')
        return (mod & KEY_M_CTRL) != 0 ? KEY_M_CTRL : (mod & KEY_M_ALT) | ' ';
    if (!is_char || (mod & (KEY_M_ALT | KEY_M_CTRL)) != 0)
    {
        if ((shift & SH_ALTGR) != 0 && is_char)
            return chr;
        if ((mod & KEY_M_CTRL) != 0)
        {
            if (scan == 0x4E || scan == 0x4A || scan == 0x37 || chr < '@' || chr > 0x7E)
                return mod | chr;
            chr &= 0x1F;
            return (mod & KEY_M_ALT) | (chr == 0 ? KEY_M_CTRL : chr);
        }
        return (mod & KEY_M_ALT) | chr;
    }
    if (chr == '+' && scan == 0x4E)
        return KEY_KP_ADD;
    if (chr == '-' && scan == 0x4A)
        return KEY_KP_SUBTRACT;
    if (chr == '*' && scan == 0x37)
        return KEY_KP_MULTIPLY;
    return chr;
}
