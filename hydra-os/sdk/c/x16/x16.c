/*
** x16.c - a Commander X16 program's libraries, on HydraOS (x16.h)
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "x16.h"

#define PATH        128
#define CHUNK       512
#define YM_MAX      64

static int bank0;                           /* The first of this task's banks */
static const char* home;
static char path[PATH];
static unsigned char buf[CHUNK];

/* ---- The start and the end */

int __fastcall__ x16_start (const char* dir, uint8_t banks, uint8_t ym, uint16_t psg)
{
    unsigned r;
    uint8_t ch;

    home = dir;
    if (banks && (bank0 = hy_banks_alloc (banks)) < 0) {
        perror ("RAM banks");
        return 0;
    }
    if (vera_claim (0) < 0) {
        perror ("the Vera X");
        return 0;
    }
    VERA.control = 0;
    VERA.display.video &= 0x0F;             /* (The console's layers off) */
    VERA.layer0.hscroll = VERA.layer0.vscroll = 0;
    VERA.layer1.hscroll = VERA.layer1.vscroll = 0;
    if ((ym && snd_claim (ym) < 0) || (psg && snd_claim_psg (psg) < 0)) {
        vera_release ();
        perror ("the sound channels");
        return 0;
    }
    for (ch = 0; ch < 8; ++ch) {            /* The channels as after a reset: keyed off, their registers clear */
        if (ym & (1 << ch)) {
            x16_ym (0x08, ch);
            for (r = 0x38 + ch; r < 0x100; r += 8) {
                x16_ym (r, r >= 0xE0 ? 0x0F : 0);
            }
        }
    }
    x16_ym_send ();
    if (kbhit ()) {                         /* (The keys raw from here) */
        cgetc ();
    }
    joy_read (0);                           /* (Its file opened now, not in the first frame) */
    waitvsync ();
    return 1;
}

void __fastcall__ x16_quit (int code)
{
    while (kbhit ()) {                      /* (What was typed to the program: not the shell's) */
        cgetc ();
    }
    vera_release ();
    exit (code);
}

/* ---- RAM banks and files */

void __fastcall__ x16_bank (uint8_t b)
{
    hy_bank ((unsigned char) (bank0 + b));
}

/* A file open past its first skip bytes: as it's named, or in the program's directory */
static int find (const char* name, uint8_t skip)
{
    int fd = open (name, O_RDONLY);

    if (fd < 0 && home && strlen (home) + strlen (name) < PATH) {
        strcpy (path, home);
        strcat (path, name);
        fd = open (path, O_RDONLY);
    }
    if (fd < 0 || (skip && read (fd, buf, skip) != skip)) {
        perror (name);
        if (fd >= 0) {
            close (fd);
        }
        return -1;
    }
    return fd;
}

static int done (int fd, int n, const char* name)
{
    if (n < 0) {
        perror (name);
    }
    close (fd);
    return n == 0;
}

int __fastcall__ x16_load_vram (const char* name, uint32_t addr, uint8_t skip)
{
    int fd = find (name, skip), n;

    if (fd < 0) {
        return 0;
    }
    while ((n = read (fd, buf, CHUNK)) > 0) {
        if (vera_write (addr, buf, n) < 0) {
            n = -1;
            break;
        }
        addr += n;
    }
    return done (fd, n, name);
}

int __fastcall__ x16_load_bank (const char* name, uint8_t b, uint8_t skip)
{
    int fd = find (name, skip), n;
    unsigned at = 0, part;

    if (fd < 0) {
        return 0;
    }
    while ((n = read (fd, buf, CHUNK)) > 0) {
        part = 0x2000 - at;                 /* (After 2 bytes skipped, a piece can go over a bank's end) */
        if (part > n) {
            part = n;
        }
        x16_bank (b);
        memcpy (X16_BANK_RAM + at, buf, part);
        at += part;
        if (at == 0x2000) {
            x16_bank (++b);
            at = n - part;
            memcpy (X16_BANK_RAM, buf + part, at);
        }
    }
    return done (fd, n, name);
}

/* ---- The screen */

static unsigned began;                      /* The line the turn began at */

/* The line the scan is at (0-511; 511 for the last few of its 525) */
static unsigned line (void)
{
    static uint8_t low, high;

    do {                                    /* (Its bit 8 is bit 6 of IEN: the two read as one) */
        high = VERA.irq_enable & 0x40;
        low = VERA.irq_raster;
    } while ((VERA.irq_enable & 0x40) != high);
    return high ? low | 0x100 : low;
}

unsigned x16_lines (void)
{
    static unsigned now;

    now = line ();
    if (now < began) {
        now += 525;
    }
    return now - began;
}

void waitvsync (void)
{
    x16_ym_send ();
    vera_wait_frame ();
    began = line ();
}

signed char __fastcall__ videomode (signed char mode)
{
    static const uint8_t scale[7][2] = {
        {128, 128}, {128, 64}, {64, 128}, {64, 64}, {64, 32}, {32, 64}, {32, 32}
    };
    static signed char now;
    signed char was = now;

    if (mode < 0 || mode > VIDEOMODE_20x15) {
        return -1;
    }
    VERA.control = 0;
    VERA.display.hscale = scale[mode][0];
    VERA.display.vscale = scale[mode][1];
    now = mode;
    return was;
}

void __fastcall__ x16_show (uint8_t what)
{
    VERA.control = 0;
    VERA.display.video = (VERA.display.video & 0x0F) | what;
}

unsigned char __fastcall__ vera_sprites_enable (unsigned char mode)
{
    unsigned char was;

    VERA.control = 0;
    was = VERA.display.video;
    VERA.display.video = mode ? was | X16_SPRITES : was & ~X16_SPRITES;
    return (was & X16_SPRITES) != 0;
}

/* ---- The keys held, as the X16's keyboard joystick has them */

static uint8_t escape;

unsigned char __fastcall__ joy_read (unsigned char joystick)
{
    static unsigned char keys[VID_KEYS], mods, joy;
    static int n;

    if (joystick) {
        return 0;
    }
    joy = escape = 0;
    if ((n = vid_keys (&mods, keys)) < 0) {
        return 0;
    }
    if (mods & HY_MOD_CTRL)     joy |= JOY_BTN_1_MASK;
    if (mods & HY_MOD_ALT)      joy |= JOY_BTN_2_MASK;
    if (mods & HY_MOD_SHIFT)    joy |= JOY_BTN_3_MASK;
    while (n-- > 0) {
        switch (keys[n]) {
            case 'x':           joy |= JOY_BTN_1_MASK; break;
            case 'z':           joy |= JOY_BTN_2_MASK; break;
            case CH_ENTER:      joy |= JOY_BTN_4_MASK; break;
            case CH_CURS_UP:    joy |= JOY_UP_MASK;    break;
            case CH_CURS_DOWN:  joy |= JOY_DOWN_MASK;  break;
            case CH_CURS_LEFT:  joy |= JOY_LEFT_MASK;  break;
            case CH_CURS_RIGHT: joy |= JOY_RIGHT_MASK; break;
            case CH_ESC:        escape = 1;            break;
        }
    }
    return joy;
}

unsigned char x16_escape (void)
{
    return escape;
}

/* ---- The YM2151: one write to the driver a frame, not one a register: each write's a system call */

static unsigned char ym[2 * YM_MAX], ymn;

void x16_ym_send (void)
{
    if (ymn) {
        snd_writes (ym, ymn >> 1);
        ymn = 0;
    }
}

void __fastcall__ x16_ym (uint8_t reg, uint8_t val)
{
    ym[ymn] = reg;
    ym[ymn + 1] = val;
    if ((ymn += 2) == sizeof ym) {
        x16_ym_send ();
    }
}
