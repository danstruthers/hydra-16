/*
** demo.c - a small program on x16.h, in the X16's way: a layer of tiles, a sprite the arrow keys move, a note on the
** YM2151 while x is held, Esc to end.  node build.js prog sdk/c/x16 makes it: sdk/c/x16/x16.hyx.
** Start it at the Vera X's own keyboard: the keys held are that one's
*/

#include <stdlib.h>
#include "x16.h"

#define MAP         0x00000UL               /* Layer 1's map, 64 x 32 */
#define TILES       0x04000UL               /* Its tiles, 8 x 8, 16 colours: 32 bytes each */
#define BALL        0x08000UL               /* The sprite's image, 16 x 16, 16 colours: 128 bytes */

static void vram (uint32_t addr)            /* DATA0 at addr, stepping by 1 */
{
    VERA.control = 0;
    VERA.address = (unsigned) addr;
    VERA.address_hi = (uint8_t) (addr >> 16) | VERA_INC_1;
}

static void picture (void)
{
    static int x, y, dx, dy;
    static uint8_t i, j;

    vram (TILES);                           /* Tile 0 dark blue, tile 1 blue */
    for (i = 0; i < 64; ++i) {
        VERA.data0 = i < 32 ? 0x66 : 0xEE;
    }
    vram (MAP);
    for (i = 0; i < 32; ++i) {
        for (j = 0; j < 64; ++j) {
            VERA.data0 = (i ^ j) & 1;
            VERA.data0 = 0;
        }
    }
    x16_bank (1);                           /* The ball made in a RAM bank, then copied to VRAM */
    for (y = 0; y < 16; ++y) {
        for (x = 0; x < 16; ++x) {
            dx = 2 * x - 15;
            dy = 2 * y - 15;
            i = dx * dx + dy * dy < 240 ? 7 : 0;
            if (x & 1) {
                X16_BANK_RAM[8 * y + x / 2] |= i;
            } else {
                X16_BANK_RAM[8 * y + x / 2] = i << 4;
            }
        }
    }
    vram (BALL);
    for (i = 0; i < 128; ++i) {
        VERA.data0 = X16_BANK_RAM[i];
    }
}

static void ball (unsigned x, unsigned y)
{
    vram (VERA_SPRITES_BASE + 8);           /* (Sprite 0 is the console's cursor: any is free in a claim) */
    VERA.data0 = (uint8_t) (BALL >> 5);
    VERA.data0 = (uint8_t) (BALL >> 13);
    VERA.data0 = (uint8_t) x;
    VERA.data0 = x >> 8;
    VERA.data0 = (uint8_t) y;
    VERA.data0 = y >> 8;
    VERA.data0 = 0x0C;                      /* Before both layers */
    VERA.data0 = 0x50;                      /* 16 x 16 */
}

static void voice (void)                    /* Channel 0: its 4th operator alone, a plain tone, A at 440 Hz */
{
    x16_ym (0x20, 0xC7);
    x16_ym (0x28, 0x4A);
    x16_ym (0x58, 0x01);
    x16_ym (0x60, 0x7F);
    x16_ym (0x68, 0x7F);
    x16_ym (0x70, 0x7F);
    x16_ym (0x78, 0x10);
    x16_ym (0x98, 0x1F);
    x16_ym (0xF8, 0x0F);
}

int main (void)
{
    unsigned x = 152, y = 112;
    uint8_t joy, was = 0;

    if (!x16_start ("/sd/0/games/x16/", 2, 0x01, 0)) {
        return EXIT_FAILURE;
    }
    picture ();
    voice ();
    VERA.layer1.config = 0x12;              /* 64 x 32, 4 bits a pixel */
    VERA.layer1.mapbase = MAP >> 9;
    VERA.layer1.tilebase = (uint8_t) (TILES >> 11) << 2;
    videomode (VIDEOMODE_40x30);
    ball (x, y);
    x16_show (X16_LAYER1 | X16_SPRITES);

    while (1) {
        waitvsync ();
        ball (x, y);                        /* (First: the screen's being drawn already) */
        joy = joy_read (0);
        if (x16_escape ()) {
            x16_ym (0x08, 0);
            x16_ym_send ();
            x16_quit (EXIT_SUCCESS);
        }
        if ((joy & JOY_LEFT_MASK) && x > 0)     --x;
        if ((joy & JOY_RIGHT_MASK) && x < 304)  ++x;
        if ((joy & JOY_UP_MASK) && y > 0)       --y;
        if ((joy & JOY_DOWN_MASK) && y < 224)   ++y;
        if ((joy ^ was) & JOY_BTN_1_MASK) {
            x16_ym (0x08, joy & JOY_BTN_1_MASK ? 0x40 : 0);
        }
        was = joy;
    }
    return EXIT_SUCCESS;
}
