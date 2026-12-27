/*
** tprim.c - the things' primitives (the one-path plan's envelope: one-path.md's 3.4, step 0, 2026-11-26): who holds a
** thing (t_holder, thold.s's, the main RAM's: the owner's test the store's loops ask of every thing), a thing let lie on a square
** (t_down, part shaft's: the shaft's head asked as it lies, sky_ask's part), what an actor has about it (t_about:
** tprim.h's, a part's own copy).  The one code for the character and every denizen: the two ways a thing is filed as an
** actor's (IW_ACTOR, IW_DEN) are known here and in tprim.h alone, each actor named by its key (T_PC, a did)
*/

#pragma local-strings (on)

#include <stddef.h>
#include <string.h>
#include <hydra.h>
#include "../dq0/hub.h"
#include "hub0.h"
#include "world.h"
#include "things.h"
#include "wbody.h"
#include "tprim.h"

unsigned char __fastcall__ sky_ask (unsigned w);    /* (Part shaft's: a thing let fall on a shaft's head) */

/* (t_holder, on_pc: thold.s's, in assembly, the main RAM's room) */

#pragma code-name (push, "SW_shaft_CODE")
#pragma rodata-name (push, "SW_shaft_RODATA")

void __fastcall__ s_t_down (unsigned i, unsigned char sn, unsigned x, unsigned y)
{
    struct item* p = item_at (i);

    if (p->where == IW_DEN) {
        p->owner = p->hide = 0;                 /* (A denizen's own no longer: its number gone) */
    }
    p->where = IW_SQUARE;
    p->sn = sn;
    p->x = x;
    p->y = y;
    p->flags = (p->flags & ~(I_HELD | I_WORN | I_LOOT | I_HIDDEN | I_TENDED)) | I_KNOWN;
    sky_ask (i);                                /* (On a shaft's head: it falls) */
}

#pragma code-name (pop)
#pragma rodata-name (pop)
