/*
** hydra.h - the Hydra-16's own calls and constants for C programs (cc65 -t none, with hydra.lib and hydra.cfg: the
** C SDK, sdk/c/README.md): the kernel's and the C library's (hydrabase.h, the base's: ../base/sdk/c/include), and
** HydraOS's here: the windows, and conio's keys and colours (conio.h: the console, an ANSI terminal, its keys raw).
** HydraOS has system() too (stdlib.h): a command line for rc -c.
*/

#ifndef _HYDRA_H
#define _HYDRA_H

#include <hydrabase.h>

/* ---- The window's chrome (W4): its title, its status line, any line of its wctl ("chrome screen off" ...).  Each a
** write: 0, or -1 (errno) */

int __fastcall__ hy_wlabel (const char* s);                 /* Its title (OSC 2's too; "": its program's name again) */
int __fastcall__ hy_wstatus (const char* s);                /* Its status line (the footer's %s): 55 characters */
int __fastcall__ hy_wctl (const char* s);                   /* A line to its wctl (55 characters) */

#define HY_WGROUP           1                               /* hy_wnew's: the window in a group of its own */
int __fastcall__ hy_wnew (unsigned char flags);             /* A window made (not shown), in this one's group (wctl's
                                                            **   new; HY_WGROUP: new group): its number, its files
                                                            **   #cN (#cN/cons ...; $console's, #kN, on the screen), or -1.  It goes with its last
                                                            **   cons closed (the new-window command's: a program in
                                                            **   one) */

/* ---- conio's keys (cgetc): the console's raw codes for the terminal's cursor and function keys */

#define CH_CURS_UP          HY_KEY_UP
#define CH_CURS_DOWN        HY_KEY_DOWN
#define CH_CURS_LEFT        HY_KEY_LEFT
#define CH_CURS_RIGHT       HY_KEY_RIGHT
#define CH_HOME             HY_KEY_HOME
#define CH_END              HY_KEY_END
#define CH_INS              HY_KEY_INS
#define CH_DEL              HY_KEY_DEL
#define CH_PAGE_UP          HY_KEY_PGUP
#define CH_PAGE_DOWN        HY_KEY_PGDN
#define CH_F1               HY_KEY_F1                       /* (F1-F12: HY_KEY_F1 + 0-11) */
#define CH_F2               HY_KEY_F2
#define CH_F3               HY_KEY_F3
#define CH_F4               HY_KEY_F4
#define CH_F5               HY_KEY_F5
#define CH_F6               HY_KEY_F6
#define CH_F7               HY_KEY_F7
#define CH_F8               HY_KEY_F8
#define CH_F9               HY_KEY_F9
#define CH_F10              HY_KEY_F10
#define CH_RESIZE           HY_KEY_RESIZE                   /* (The window's size changed: screensize has the new one) */
#define CH_FOCUS            HY_KEY_FOCUS                    /* (The focus moved in its group: the window's number next) */
#define CH_MOD              HY_KEY_MOD                      /* (consctl's keys mods: a modified key, its modifiers next,
                                                            **   HY_MOD_*, then the key) */
#define HY_MOD_SHIFT        1
#define HY_MOD_ALT          2
#define HY_MOD_CTRL         4
#define CH_ENTER            '\n'
#define CH_ESC              0x1B

/* ---- conio's colours (textcolor, bgcolor): the terminal's 8, and their bright 8 */

#define COLOR_BLACK         0
#define COLOR_RED           1
#define COLOR_GREEN         2
#define COLOR_YELLOW        3
#define COLOR_BLUE          4
#define COLOR_MAGENTA       5
#define COLOR_CYAN          6
#define COLOR_WHITE         7
#define COLOR_GRAY          8
#define COLOR_LIGHTRED      9
#define COLOR_LIGHTGREEN    10
#define COLOR_LIGHTYELLOW   11
#define COLOR_LIGHTBLUE     12
#define COLOR_LIGHTMAGENTA  13
#define COLOR_LIGHTCYAN     14
#define COLOR_BRIGHTWHITE   15

#endif
