/*
** tire.c - (dq0harn, overlay 7) a creature's body: its fatigue (2026-10-31, every actor's tiring: HOUSE.md's fights),
** by the character's rules (sheet.c's o_spent: a level 6000 units, strenuous work 2 a tenth, rest a unit a tenth and
** then a level each ten minutes), kept in a bank of the referee's beside the sheets (fb, dq0harn.h's struct bbody, by
** the same number), reckoned at need by the clock, never ticked: each round of a fight charged as strenuous work (the
** book's second variant, a level each five minutes of it), the time since its last round rest.
*/

#pragma code-name ("OV7CODE")
#pragma rodata-name ("OV7RODATA")

#include <string.h>
#include <harn.h>
#include "../dq0/hub.h"
#include "../dq0/rs.h"
#include "dq0harn.h"
#include "../dq0/referee.h"
#include "../dq0/rshouse.h"

struct bbody bb;
#define LEVEL   6000

/* Sheet n's body brought up to now (bb): w tenths of strenuous work ending now (a round of a fight; no more than the
** time since it was last reckoned, so a round's charged once, its own blow and one at it), the time before it rest (its
** exertion worn off first, then a level each ten minutes, its want's never); 1 if a level more */
unsigned char __fastcall__ o_tire (unsigned char n, unsigned w)
{
    unsigned t;
    unsigned char up = 0;

    bread (fb, (struct bbody*) 0x8000 + n, &bb, sizeof bb);
    if (bb.at) {
        t = tnow <= bb.at ? 0 : tnow - bb.at >= 60000U ? 60000U : (unsigned) (tnow - bb.at);    /* (A hundred minutes or
                                                **   more: ten levels rested off, all it has as a rule) */
        if (w > t) {
            w = t;
        }
        t -= w;
        if (t >= bb.ex) {
            for (t -= bb.ex, bb.ex = 0; t >= LEVEL && bb.fl > BW_FL (bb.wfl); t -= LEVEL) {
                --bb.fl;
            }
        } else {
            bb.ex -= t;
        }
    }
    bb.at = tnow;
    for (bb.ex += 2 * w; bb.ex >= LEVEL; bb.ex -= LEVEL) {
        if (bb.fl < 99) {
            ++bb.fl;
            up = 1;
        }
    }
    return up;
}

/* Actor who's round of a fight charged (strenuous work, a round's) and kept: 1 if it's a level more tired */
unsigned char __fastcall__ o_worked (unsigned char who)
{
    unsigned char n = aden[(who - 1) & 7], up = o_tire (n, 100);

    bwrite (fb, (struct bbody*) 0x8000 + n, &bb, sizeof bb);
    return up;
}

/* ---- Its want (one19's: WORLD-MODEL.md's B9, "The ruleset keeps every body's hunger and thirst, as it keeps its
** fatigue; the minds read it"), by the character's rules (rf/want.c's: its minutes of hunger and of thirst, a meal eight
** hours off, a pint six, a ration begun three meals; vigorous work twice the want; the levels, the fatigue they bring,
** death of them), kept in its body (bb's h, t, as of wat), reckoned at need, never ticked */

#pragma code-name ("OV11CODE")                /* (Overlay 11's: every body's want, the house's and its keeping) */
#pragma rodata-name ("OV11RODATA")
#define BB(n)           ((struct bbody*) 0x8000 + (unsigned char) (n))
static unsigned mn;                             /* (The clock's minute now, its low 16 bits) */
static unsigned char wm, wd;                    /* (The meals eaten, | 0x80 a ration begun, and the pints drunk) */

/* Its want (bb) brought to now (mn): the minutes since it was reckoned the more (twice at vigorous work, vig), its meals
** and pints off (wm, wd); its fatigue the more by its levels risen (fewer, rested off as the rest is: o_tire's);
** WANT_DIES dead of it */
static unsigned char __fastcall__ want_body (unsigned char vig)
{
    unsigned n = mn - bb.wat;
    unsigned char k;

    bb.wat = mn;
    if (bb.wfl & BW_NONE) {
        bb.h = bb.t = 0;                        /* (The dead want nothing) */
        return 0;
    }
    if (vig) {
        n = want_add (n, n);
    }
    bb.h = want_add (bb.h, n);
    bb.t = want_add (bb.t, n);
    if (wm & 0x80) {
        bb.wfl |= BW_MEALS;                     /* (A ration begun: three meals) */
    }
    for (k = wm & 15; k; --k) {
        bb.h = want_less (bb.h, WANT_MEAL);
        if (bb.wfl & BW_MEALS) {
            bb.wfl -= 16;
        }
    }
    for (k = wd; k; --k) {
        bb.t = want_less (bb.t, WANT_PINT);
    }
    want_till = 0xFFFF;
    k = want_fl_of (want_lv (bb.h, bb.t));
    if (BW_FL (k) > BW_FL (bb.wfl)) {
        bb.fl += BW_FL (k) - BW_FL (bb.wfl);    /* (The levels more, as the character's want's, want.c's) */
    }
    bb.wfl = (bb.wfl & ~15) | BW_FL (k);
    return k & WANT_DIES;
}

/* The clock's high word's low byte m minutes ago (the minds' NOW_U: their reading, their records' ate and drank) */
static unsigned char __fastcall__ ago (unsigned m)
{
    return (unsigned char) ((tnow - (unsigned long) m * 600) >> 16);
}

/* The minutes since the clock's high word's low byte was u, the latest such (a record's ate, drank) */
static unsigned __fastcall__ mins_of (unsigned char u)
{
    return (unsigned) (((unsigned long) (unsigned char) ((unsigned char) (tnow >> 16) - u) << 16 | (unsigned) tnow) / 600);
}

/* Sheet n's want as it's an actor (RS_NEW_ACTOR, r a copy; n | 0x100 a new creature, rested): its record's (x[0], x[1]: the
** clocks' high words as its hunger and its thirst were none, the minds' records', its fending's away from the world; c
** 1 it wants nothing, the dead), its own exact minutes kept where they say the same (its want since it was last an
** actor); its fatigue by it.  The reply its want (w2, as the record's) and its meals left of a ration begun (c, its
** own: kept with it, the save's beasts.dat) */
void __fastcall__ o_want_new (unsigned n, struct req* r)
{
    unsigned m;

    mn = (unsigned) (tnow / 600);
    bread (fb, BB (n), &bb, sizeof bb);
    if (n & 0x100) {
        memset (&bb, 0, sizeof bb);
        bb.wat = mn;
    }
    m = mn - bb.wat;                            /* (Its time away: its own want on by it, no fatigue of it) */
    bb.h = want_add (bb.h, m);
    bb.t = want_add (bb.t, m);
    bb.wat = mn;
    bb.wfl = r->c ? bb.wfl | BW_NONE : bb.wfl & ~BW_NONE;
    if (ago (bb.h) != RS_NEW_ACTOR_RATE (*r)) {
        bb.h = mins_of (RS_NEW_ACTOR_RATE (*r));
    }
    if (ago (bb.t) != RS_NEW_ACTOR_RDRANK (*r)) {
        bb.t = mins_of (RS_NEW_ACTOR_RDRANK (*r));
    }
    wm = wd = 0;
    want_body (0);
    r->w2 = ago (bb.h) | (unsigned) ago (bb.t) << 8;   /* (Its want in w2, not a and b: one19b's) */
    r->c = (bb.wfl & BW_MEALS) >> 4;
    bwrite (fb, BB (n), &bb, sizeof bb);
}

/* RS_TIME's for the actors (r a copy, after the character's: want.c's), the world's bodies' time or an actor's meal or
** drink (other the eater): each in the world (x[31]'s bits) its want brought to now (twice at vigorous work, its body's
** x[23 + k]), the eater's meals and pints off (x[14]: | 0x80 a ration begun; x[15]); the reply each one's want (x[14 +
** k], x[24 + k]: the clocks' high words as its hunger and its thirst were none, the minds' reading), the eater's meals
** left of a ration begun (x[0]); those dead of it w1's and x[1]'s, as a bleeder's.  Reckoned at need, as its fatigue is
** (no ask of its own: the bodies' time's watches, its minutes while one bleeds, a meal; the minds' reading a clock, never
** behind), so the world's requests and their dice are as they were */
void __fastcall__ want_dens (struct req* r)
{
    unsigned char k, live = r->x[31], e = r->other, ml = RS_TIME_MEAL (*r), dr = RS_TIME_DRINK (*r) & 0x3F, vig = 0;

    mn = (unsigned) (tnow / 600);
    for (k = 0; k < NACTORS; ++k) {
        vig |= (TB_ABOUT (RS_TIME_BODY (*r)[k]) == 2) << k;
    }
    RS_TIME_STARVED (*r) = 0;
    for (k = 0; k < NACTORS; ++k) {
        if (!(live & 1 << k)) {
            continue;
        }
        wm = wd = 0;
        if (e == k + 1) {
            wm = ml;
            wd = dr;
        }
        bread (fb, BB (aden[k]), &bb, sizeof bb);
        if (want_body (vig & 1 << k)) {
            RS_TIME_DEAD (*r) |= 1 << k;        /* (Dead of it: told as a death, the world's) */
            RS_TIME_STARVED (*r) |= 1 << k;
            sheet_get (aden[k]);
            bs.state = HARN_DEAD;
            sheet_put (aden[k]);
        }
        bwrite (fb, BB (aden[k]), &bb, sizeof bb);
        r->x[14 + k] = ago (bb.h);
        r->x[24 + k] = ago (bb.t);
        if (e == k + 1) {
            RS_TIME_LEFT (*r) = (bb.wfl & BW_MEALS) >> 4;
        }
    }
}
