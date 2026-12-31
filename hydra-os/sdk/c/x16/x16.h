/*
** x16.h - for a Commander X16 program in C brought to the Hydra: what cc65's cx16.h and its libraries gave it that
** HydraOS does another way.  Copy x16.h and x16.c into the program's folder, and include x16.h for cx16.h, cbm.h and
** joystick.h.  How it's done: docs/09-programming/x16.md.  (demo.c is a small program on it.)
**
** VERA, vpoke, vpeek and the VERA_INC_* are vera.h's, as on the X16.  An X16 program's own header named vera.h needs
** another name: this one is the Hydra's.
*/

#ifndef X16_H
#define X16_H

#include <stdint.h>
#include <conio.h>
#include <hydra.h>
#include <vera.h>
#include <snd.h>

/* ---- The start and the end */

/* The chip and channels claimed, the RAM banks allocated, the keys raw: 1, or 0 with why on stderr.  dir: where the
** program's files are if they aren't in the current directory ("/sd/0/games/mine/").  banks: the X16's RAM banks it
** uses, counted from 0.  ym: the YM2151's channels, bit n channel n; psg: the VERA's PSG's voices, bit n voice n */
int __fastcall__ x16_start (const char* dir, uint8_t banks, uint8_t ym, uint16_t psg);

/* Back to the shell: the keys typed to the program dropped, the screen the console's again */
void __fastcall__ x16_quit (int code);

/* ---- RAM banks: the X16's window is $A000-$BFFF, the Hydra's $8000-$9FFF */

#define X16_BANK_RAM        HY_BANK_WINDOW                      /* BANK_RAM */
void __fastcall__ x16_bank (uint8_t b);                         /* RAM_BANK = b */

/* ---- Files: 1, or 0 with why on stderr.  skip: bytes to pass over (2: an X16 file's load address) */

int __fastcall__ x16_load_vram (const char* name, uint32_t addr, uint8_t skip);
int __fastcall__ x16_load_bank (const char* name, uint8_t b, uint8_t skip);     /* On into the banks after b */

/* ---- The screen */

void waitvsync (void);                                          /* The YM2151's writes sent, then the next frame */

#define VIDEOMODE_80x60     0x00                                /* As cx16.h has them */
#define VIDEOMODE_80x30     0x01
#define VIDEOMODE_40x60     0x02
#define VIDEOMODE_40x30     0x03
#define VIDEOMODE_40x15     0x04
#define VIDEOMODE_20x30     0x05
#define VIDEOMODE_20x15     0x06
signed char __fastcall__ videomode (signed char mode);          /* The scale only: the layers are the program's */

#define X16_LAYER0          0x10                                /* DC_VIDEO's bits */
#define X16_LAYER1          0x20
#define X16_SPRITES         0x40
void __fastcall__ x16_show (uint8_t what);                      /* These on, the others off */
unsigned char __fastcall__ vera_sprites_enable (unsigned char mode);            /* What it was */

/* A frame's 525 lines gone by since waitvsync came back: 60,140 cycles at 3.58 MHz, 115 a line.  Compare it with a
** limit before work that can wait for the next frame (more than 524 lines: not seen, it starts again) */
unsigned x16_lines (void);

/* ---- The joystick: joy_read (0) is the keyboard's, with the X16's keys.  There are no others */

#define JOY_BTN_1_MASK      0x80                                /* A: x, or Ctrl */
#define JOY_BTN_2_MASK      0x40                                /* B: z, or Alt */
#define JOY_BTN_3_MASK      0x20                                /* Select: Shift */
#define JOY_BTN_4_MASK      0x10                                /* Start: Enter */
#define JOY_UP_MASK         0x08
#define JOY_DOWN_MASK       0x04
#define JOY_LEFT_MASK       0x02
#define JOY_RIGHT_MASK      0x01
unsigned char __fastcall__ joy_read (unsigned char joystick);
unsigned char x16_escape (void);                                /* Esc held as joy_read last looked */

/* ---- The YM2151: a register's write, kept and sent to the sound driver with the rest at the next waitvsync */

void __fastcall__ x16_ym (uint8_t reg, uint8_t val);
void x16_ym_send (void);                                        /* Now */

#endif
