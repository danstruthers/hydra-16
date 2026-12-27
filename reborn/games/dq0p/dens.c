/*
** dens.c - (dq0p) the denizens the character sees (DUNGEON.md: perception as layers): their bodies the world's (the
** hub's actors), which of them are seen the senses' to decide (those on squares the character sees now, the look's
** marks), added to what it perceives (the senses' record, SIGHT_BANK: SEE_DENS at most), after each look and as the
** world asks (the hub's look, LK_DENS: their bodies changed).  One hidden (its state not 1: HOUSE.md's hiding oneself) isn't
** seen till it's found.
*/

#include <stddef.h>
#include <string.h>
#include "../dq0/hub.h"
#include "../dq0w/world.h"
#include "sight.h"
#include "light.h"

#define SACT            offsetof (struct actor, did)    /* (sense.c's the same) */
#define sact            (*(struct actor*) sactb)
extern unsigned char sactb[SACT];               /* (A body, copied out of the hub's header: sense.c's) */
static unsigned sig[NACTORS];                   /* (Each body as it was seen: its record, what it's doing) */
typedef char sden_fits[offsetof (struct actor, den) - offsetof (struct actor, x) == offsetof (struct sden, den) ? 1 : -1];
                                                /* (Its square, doing, name and record copied whole: the record its
                                                **   capital's, the user's designators) */

unsigned char low_far (void);                   /* (sense.c's, part den_senses's: a low body unlit, past the character's
                                                **   darkvision's cut for it) */

unsigned char dens_seen (void)
{
    static unsigned char k, n, ch, g;
    static unsigned char* p;
    static unsigned s;
    static struct actor* a;

    for (k = n = ch = 0, a = HUB->actor; k < NACTORS; ++k, ++a) {
        hub_map (0);
        s = 0;
        if (a->state == 1) {                    /* (Its body copied out only if it's one, not hidden: most aren't) */
            memcpy (&sact, a, SACT);
            if ((a->mood & AM_FOE) && sact.doing == DO_FIGHT) {
                sact.doing = DO_LEISURE + NPAST + 1;   /* (Fighting another actor: the look's "fighting.", one16's.
                                                **   Read here, the hub's header in the window: after at () it was
                                                **   the chunk's bytes, one21c's) */
            }
            g = HUB->agear[k] & ~AG_KNOWN;      /* (Its things at a look: the world's, AG_*; the hub in the window.
                                                **   Their being made isn't seen: AG_KNOWN the minds', one3's) */
            if (sact.sn == HUB->pc.sn && n < SEE_DENS && (p = at (sact.sn, sact.x, sact.y)) != 0 && (*p & T_VIS) &&
                !(sact.pos && (hub_map (0), HUB->pcsum.darkvision) && low_far ())) {
                hub_map (SIGHT_BANK);
                memcpy (&SIGHT->den[n], &sact.x, offsetof (struct sden, gear));
                SIGHT->den[n++].gear = g;
                s = 0x8000U | ((unsigned) (g & 7) << 12 ^ (unsigned) sact.doing << 8) | sact.den;   /* (Its doing up to
                                                **   20 since leisure's, 2026-10-31: mixed with its gear, not lost) */
            }
        }
        if (s != sig[k]) {
            sig[k] = s;
            ch = 1;
        }
    }
    hub_map (SIGHT_BANK);
    SIGHT->ndens = n;
    hub_map (0);
    return ch;
}
