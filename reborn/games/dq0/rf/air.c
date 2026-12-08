/*
** air.c - (the house's rules, ../rshouse.h's) the air every body breathes (2026-10-31: HOUSE.md's bad air; step 12's).
** Blackdamp (stale air, too little in it to breathe) is felt at once, the breath short, then gasping, the legs going,
** death; whitedamp (a fire's or a blast's smoke: poison, no warning) builds up in the blood, a dose a minute (its
** strength squared), the head aching, then dizzy and sick, then the legs going, death, and clears as slowly in fresh
** air; firedamp only chokes when it's thick.  A flame's way in it told as the character comes into it (the miners' old
** warnings): burning low, a blue-edged bead, guttering out in blackdamp; a pale blue cap over it in firedamp; nothing
** in whitedamp.  Its words the ruleset's air_say's
*/

#include "../hub.h"
#include "../rs.h"
#include "../referee.h"
#include "../rshouse.h"

unsigned char air_st[2];                        /* (The character's air, every body's two bytes: AIR_*) */
unsigned char air_lv;
static unsigned char* ab;                       /* (The body at hand's: the character's air_st, or a creature's) */

static const char* const air_flame[12] = {      /* (A flame's way, by the air's kind and strength: blackdamp 1-3,
                                                **   whitedamp's nothing, firedamp 1-3) */
    " Your flame burns low.", " Your flame shrinks to a blue-edged bead.", " Your flame gutters and goes out.",
    0, 0, 0,
    " Your flame lengthens, a pale blue cap trembling over it.", " Your flame leaps up, its blue cap tall.", 0,
    " Your flame brightens again.", " The air ignites with a roar: a sheet of blue fire rolls along the roof!",
    " The air's too foul to keep your light burning."
};

/* The levels its breath costs it, by the blackdamp's strength and its minutes in it; by the whitedamp's doses (body
** ab's) */
static unsigned char __fastcall__ air_black (unsigned char s)
{
    static unsigned char m;

    m = ab[1] & AIR_MIN;
    if (s == 1) {
        return 1;                               /* (Short of breath: stale air never kills) */
    }
    if (s == 2) {
        return m >= 60 ? 9 : m >= 30 ? 6 : m >= 10 ? 4 : 2;
    }
    return m >= 5 ? 9 : m >= 2 ? 6 : 3;
}

static unsigned char air_white (void)
{
    static unsigned char co;

    co = ab[0];
    return co >= 180 ? 9 : co >= 120 ? 6 : co >= 60 ? 3 : co >= 30 ? 1 : 0;
}

/* Its breath's levels as last reckoned (body ab's) */
static unsigned char air_now (void)
{
    static unsigned char lv, w;

    lv = air_white ();
    if ((w = ab[1] >> 6) != 0 && (w = air_black (w)) > lv) {
        lv = w;
    }
    return lv;
}

/* The air's toll on body ab, every body's one rule (step 12's, one21c's: P2): m minutes in air q (its kind, strength;
** firedamp thick enough to choke on as blackdamp, a little); its breath's levels now (9: dead of it).  A minute's dose
** whitedamp's strength squared; its minutes past 255 change nothing (each held at its most) */
static const unsigned char air_sq[4] = { 0, 1, 4, 9 };
static unsigned char __fastcall__ air_toll (unsigned char q, unsigned m)
{
    static unsigned char k, s, n;
    static unsigned t;

    n = m > 255 ? 255 : m;
    k = AQ_KIND (q);
    s = AQ_STR (q);
    if (k == AQ_FIRE && s == 3) {
        k = AQ_BLACK;                           /* (Firedamp thick enough to choke on: as blackdamp, a little) */
        s = 2;
    }
    t = 0;
    if (k == AQ_BLACK) {
        t = (ab[1] & AIR_MIN) + n;
        if (t > AIR_MIN) {
            t = AIR_MIN;
        }
        t |= s << 6;
    }
    ab[1] = t;
    if (k == AQ_WHITE) {
        t = ab[0] + n * air_sq[s];
        if (t > 255) {
            t = 255;
        }
    } else {
        t = ab[0] > 2 * n ? ab[0] - 2 * n : 0;  /* (Clearing as slowly in fresh air) */
    }
    ab[0] = t;
    return air_now ();
}

/* The air each creature in the world breathes (the user's "a body in bad air ... is exposed while it's there",
** WORLD-MODEL.md's Ac4, 2026-12-07; B4, P2): RS_TIME's airs a (four bytes, AIRS_GET's) and its live bits, the
** creatures' states sts (two bytes each, by actor: the ruleset's to keep), m minutes; their toll the character's rule
** (no words: a creature's death the world's to tell).  The bits of those dead of it */
unsigned char __fastcall__ AIR_DENS (const unsigned char* a, unsigned char live, unsigned char* sts, unsigned m)
{
    static unsigned char k, q, d, b, l;
    static const unsigned char* p;

    p = a;
    l = live;
    for (k = d = 0, b = 1, ab = sts; k < NACTORS; ++k, ab += 2, b <<= 1) {
        q = *p;
        if (k & 1) {
            q >>= 4;
            ++p;
        }
        q = (q << 2 & 0x30) | (q & 3);          /* (AIRS_GET's) */
        if ((l & b) && (q | ab[0] | ab[1]) && air_toll (q, m) >= 9) {
            d |= b;
        }
    }
    return d;
}

#ifdef AIR_HELD
/* A creature's breath's levels as last reckoned (its state st, AIR_DENS's): its fatigue's, held, as the character's */
unsigned char __fastcall__ AIR_HELD (unsigned char* st)
{
    ab = st;
    return air_now ();
}
#endif

unsigned char __fastcall__ air_of (unsigned char q, unsigned char f, unsigned m)
{
    static const char* const said[10] = {
        " You breathe freely again.", " You're short of breath.", " You're gasping: the air's foul.",
        " Your head swims; your heart pounds.", " Your legs are failing you: you must get out of this air.",
        " Your head aches.", " You feel dizzy and sick.", " Your head clears.",
        " You can't get your breath: the dark takes you.", " The poisoned air overcomes you."
    };
    unsigned char k = AQ_KIND (q), s = AQ_STR (q), lv, o = 0, w;

    if (f & FLM_BURST) {
        air_say (air_flame[10]);                /* (The world's harm after it) */
        o = 6;
    } else if (f & FLM_OUT) {
        air_say (air_flame[11]);
        o = 2;
    } else if ((f & FLM_NEW) && (f & (FLM_LIT | FLM_LAMP))) {
        w = k == AQ_BLACK ? s - 1 : k == AQ_FIRE ? s + 5 : !k ? 9 : 3;
        if (w < 12 && air_flame[w] && (w != 9 || air_lv || (air_st[1] & AIR_MIN))) {
            air_say (air_flame[w]);             /* (Its warning; out of the blackdamp, its flame's brightening) */
            o = 2;
        }
    }
    ab = air_st;
    lv = air_toll (q, m);
    if (air_st[1] >> 6) {
        k = AQ_BLACK;                           /* (Its words a blackdamp's: thick firedamp's too) */
    }
    if (lv != air_lv) {
        w = lv > air_lv;
        if (lv >= 9) {
            air_say (said[air_st[0] >= 180 ? 9 : 8]);
            air_lv = lv;
            return o | 1;
        }
        air_say (said[!lv ? (air_st[0] ? 7 : 0) : k == AQ_BLACK ? (lv >= 6 ? 4 : lv >= 4 ? 3 : lv) :
            lv >= 6 ? 4 : lv >= 3 ? 6 : 5]);
        air_lv = lv;
        o |= w ? 6 : 2;
    }
    return o;
}
