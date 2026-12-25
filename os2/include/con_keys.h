/* Translation of OS/2 and PC BIOS key codes into the key codes of mc.
   Shared by the text mode console and the scripted test console. */
#ifndef MCOS2_CON_KEYS_H
#define MCOS2_CON_KEYS_H

#define SH_SHIFT 1
#define SH_CTRL 2
#define SH_ALT 4                /* the left Alt key; the right one is AltGr */
#define SH_ALTGR 8

int con_translate (int chr, int scan, int shift);
int con_translate_pm (int vk, int chr, int is_char, int scan, int shift);

#endif
