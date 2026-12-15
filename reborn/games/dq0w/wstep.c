/*
** wstep.c - (dq0w) the step and its hazards, every actor's (the one-path plan's stage 2, ONE-PATH.md's 2.1 and 2.7;
** the user's, 2026-11-17: "the player and any agent's interaction with the world are handled the same, in all cases";
** the act audit's G1, G3, B9): a body's step onto a trap, the character's rule (wtrap.c's step and spring): a hidden one
** noticed in time (the referee's P_NOTICE_SIGHT, a passing glance's, its hiding the steps worse: it stops short, the trap
** known to its faction, as a search's find is: the user's, 2026-11-23) or set off (a pit fallen into, its spikes; a deadfall, a blade, darts
** dodged or struck by; gas resisted or choked on, senseless a while; an alarm's bell); a door's trap set off as it opens
** it (wdoor.c's, by the same parts); the world's harm to a body (the referee's RS_HARM, its actor: a fall's, a trap's,
** its wound a blow's, knocked senseless as a blow's, its rolls a round each: the user's K14), told as the fights' words
** are (E_FIGHT, FO_HURT: its wound, its fall senseless or dead, the minds' to take to heart); one in a pit climbs out a
** round at a time (the character's pit's climb: P_CLIMB, its depth, a slip back to its floor, a bad one a fall).
** A known trap is gone round, the denizens' walks' as the character's (dq0d's wet_ok): known to its faction (its own,
** as its lair's placed: own_traps; another's found), the user's, 2026-11-23.  A winged body over a floor's traps, pits
** and spilt oil (hz.s); its harm's wound tests its courage as a blow's (den_harm); its cry a noise (DE_CRY).
**
** Swapped part step's (../dq0/swap.inc: dq0w.cfg's SW_step), through its stubs: den_trap (dq0w.c's den_hz, the step's
** cheap test: a pit, a chunk with traps); part harm's den_harm (workpart.h's harm, an actor's); part trap_told's trap_beat
** (dq0w.c's work_told, an actor's).  Its locals on the C stack: a call to another part copies this one in again after it.
*/

#pragma local-strings (on)

#include <stddef.h>
#include <string.h>
#include <hydra.h>
#include "../dq0/hub.h"
#include "hub0.h"
#include "world.h"
#include "things.h"
#include "work.h"
#include "wbody.h"
#include "tstore.h"

#pragma code-name ("SW_step_CODE")
#pragma rodata-name ("SW_step_RODATA")
#pragma bss-name ("SW_step_RODATA")
#pragma static-locals (off)

extern unsigned char fring;                     /* (wfight.c's: the fights' ring's next) */
extern unsigned char bclimb[NACTORS];           /* (wbody.c's: each body's climb out of its pit so far, feet) */
#define LOUD_HURT       5                       /* (A cry of pain: a fight's din, wfight.c's LOUD_FIGHT (a word's 3 till
                                                **   2026-11-23, when it was told at any distance; heard now as any noise
                                                **   is, a word's never carried past the background: step2's, the house's) */
extern unsigned char pc_hit;                    /* (dq0w.c's: a hurt stops the character's long task, hard) */

#pragma code-name (push, "SW_harm_CODE")        /* (Part step's room) */
#pragma rodata-name (push, "SW_harm_RODATA")
#pragma bss-name (push, "SW_harm_RODATA")

static const char what_hurt[8][9] = { "fall\n\n", "fall\n\n", "spikes\n\n", "stones\n\n", "blade\n\n", "darts\n\n",
    "gas\n\n", "bell\n\n" };                    /* (A trap's strike, by its kind, TK_*: the fights' words' weapon) */
void s_den_died (void);

/* Body bd hurt by the world, told as a blow is (E_FIGHT, the ring's: no blow (fo: FO_HURT, FO_DROWNED), what it left it
** in (ff: FF_A_DEAD, FF_A_DOWN, FF_FLEES), the tenths it's out for, its words t (the ring's first line what hurt it,
** its third the referee's); seen, the UI's; the minds take it to heart, a death too (killed, dismay)), its cry where it's
** heard (cut short, dead: told only where it's heard, as any noise, the user's, 2026-11-23) */
static void __fastcall__ hurt_told (const char* t, unsigned out, unsigned char fo, unsigned char ff)
{
    struct fight* f;

    hub_map (DEN_BANK);
    f = FIGHT_AT + fring;
    memset (f, 0, sizeof *f);
    f->out = out;
    memcpy (f->att, bd.name, sizeof f->att);
    strcpy (f->text, t);
    hub_map (0);
    bev.kind = E_FIGHT;
    bev.who = bk + 1;
    E_FIGHT_DEF (bev) = 0;
    E_FIGHT_LOUD (bev) = LOUD_HURT;
    E_FIGHT_SX (bev) = bd.x;
    E_FIGHT_SY (bev) = bd.y;
    E_FIGHT_SN (bev) = bd.sn;
    E_FIGHT_OUT (bev) = fo;
    E_FIGHT_FF (bev) = ff;
    E_FIGHT_WORDS (bev) = fring | ef_seen (bk + 1);   /* (Seen where it is, as the trap's strike: dq0w.c's) */
    bev.t = HUB->now;
    hub_devent (&bev);
    fring = (fring + 1) % NFIGHTS;
    den_told (ff & FF_A_DEAD ? DE_CRYCUT : DE_CRY, LOUD_HURT, bd.x, bd.y);
}

/* The world's harm to a body (who: 0 the character, else body bd's actor, its entry plus 1), every cause's and every
** actor's, written once (the one-path rewrite's step 7, one15's: B4, harm is harm; P2): the referee's RS_HARM, its
** request made in the world's slot by the cause's caller (a, and the rest by it: rs.h's), by its sheet; by the trap's
** kind (TK_*: the words' "what hurt it", a strike's; a fall's and a burn's their own).  The character: told the UI
** (E_HARM: its band, knocked senseless, a fall's hold caught or water), its long task stopped (event's pc_hit), what it
** let go of and its fall (part limbs's harm_fx: its bearings too; by | BH_WORK, a work's, its long task the work's).
** An actor: its long task broken off, hard, as the
** character's; its courage tested as a blow's (its heart, shy: the user's, 2026-11-23); told as a blow is (E_FIGHT's
** FO_HURT), its legs as it leaves them, fallen prone, what it held let fall, bleeding; senseless till its time out (its
** shock rolls a round each as its time comes, the user's K14: a blow's way); dead, died's.  The tenths it's out for (0
** not); the character's fall with a hold caught, 0xFFFF */
unsigned __fastcall__ s_body_harm (unsigned char who, unsigned char by)
{
    struct req* r;
    const struct rs_effect* e;
    char t[sizeof ((struct fight*) 0)->text];
    unsigned char i, ff = 0, cd = 0, prone = 0, band, af, a, g, h;
    unsigned out;

    hub_map (0);
    r = &HUB->slot[SLOT_WORLD];
    r->kind = RS_HARM;
    r->actor = who;
    r->other = 0;
    a = RS_HARM_CAUSE (*r);
    g = a == HC_FALL ? RS_HARM_GROUND (*r) : 0;
    if (!who) {
        r = hub_ask (SLOT_WORLD);
        out = RS_HARM_OUT (*r);
        i = a == HC_FALL && RS_HARM_CAUGHT (*r) == 1;
        h = pc_hit;
        hband = RS_HARM_BAND (*r);
        event (E_HARM, 0, a | RS_HARM_BAND (*r) << 8 | (out ? E_OUT : 0) | (i ? E_CAUGHT : 0) | (g == GR_DEEP_WATER ?
            E_DEEP : g == GR_SHALLOW_WATER ? E_SHALLOW : 0));
        if (by & BH_WORK) {
            pc_hit = h;                         /* (A work's (a trap's, a window's): its long task the work's own, a
                                                **   pit's climb begun after it not stopped) */
        }
        harm_fx ();                             /* (What it dropped, fallen prone: part limbs's, slice 4.1b's) */
        hub_map (0);
        HUB->slot[SLOT_WORLD].state = REQ_FREE;
        return i ? 0xFFFF : out;
    }
    t_cut (who);                                /* (A wound stops its long task, hard, as the character's (pc_hit): the
                                                **   one-path plan's step 2, 2026-11-26) */
    hub_map (0);
    r->w2 |= HUB->folk[bk] ? RS_THEY : 0;       /* (A person's "their") */
    RS_HARM_HEART (*r) = bd.heart;              /* (Its courage tested as it's wounded, as a blow's: its heart, shy; */
    RS_HARM_SHY (*r) = bd.timid;                /*   the user's, 2026-11-23) */
    r = hub_ask (SLOT_WORLD);
    out = RS_HARM_OUT (*r);
    hband = band = RS_HARM_BAND (*r);
    af = RS_HARM_AF (*r);
    ff = RS_HARM_LEFT (*r) & FF_FLEES;
    for (i = 0, e = (const struct rs_effect*) RS_HARM_EFFECTS (*r); i < RS_EFFECTS && e->kind; ++i, ++e) {
        if (e->kind == X_WOUND) {
            bd.move = e->cond >> 12 & 7;        /* (How its legs move it now, C_MOVE's) */
        } else if (e->kind == X_DEATH) {
            ff |= FF_A_DEAD;
        } else if (e->kind == X_DROP) {
            cd = 1 + e->x[1];                   /* (Its weapon let fall: part den_things's) */
        } else if (e->kind == X_COND_ON && (e->cond & C_PRONE)) {
            prone = 1;
        }
    }
    strcpy (t, a == HC_FALL ? "fall\n\n" : a == HC_FIRE ? "fire\n\n" : what_hurt[by & 7]);   /* (What hurt it, the ring's
                                                **   first line) */
    i = strlen (t);
    strncpy (t + i, r->text, sizeof t - 1 - i);
    t[sizeof t - 1] = 0;
    r->state = REQ_FREE;
    if (af & AF_BLEEDING) {
        bleeds |= 1 << bk;
    }
    if (out) {
        bd.doing = DO_DOWN;                     /* (Senseless: it lies there till it comes round, a blow's way) */
        bd.ready = HUB->now + out;
        ff |= FF_A_DOWN;
        prone = 1;
    } else if (ff & FF_FLEES) {
        bd.doing = DO_FLEE;                     /* (Broken: it flees, a blow's way, wfight.c's) */
    } else if (af & AF_CAUTIOUS) {
        bd.ready += HUB->round;                 /* (Shaken: it holds back a round) */
    }
    if (prone) {
        bd.pos = POS_PRONE;
    }
    if (band || ff) {
        hurt_told (t, out, FO_HURT, ff);        /* (Its wound told, as a blow's: the fights' ring, E_FIGHT; its cry) */
    }
    if (prone && !(ff & ~FF_FLEES)) {
        limb_news (WB_FALLEN, (bk + 1) | 0x80);    /* (Fallen: seen, or heard near, as any fall) */
    }
    if (cd && !(ff & FF_A_DEAD)) {
        look_more (0, LM_ROPES);
        den_drop (cd - 1);                      /* (Its weapon on the floor, told: part den_things's) */
    }
    if (ff & FF_A_DEAD) {
        s_den_died ();
    }
    hub_map (0);
    return out;
}

/* A harm with no one behind it at body who (0 the character, else body bd's actor plus 1), its request made here: a
** strike (c HC_STRIKE: b its aspect | its place (Z_*) times 32, d its dice, w1 impact more) or a burn (c HC_FIRE: d its
** dice, at its head, the house's); by a trap's kind (its words): s_body_harm's, the tenths it's out for */
unsigned __fastcall__ s_harm_by (unsigned char who, unsigned char c, unsigned char b, unsigned char d, unsigned char w1)
{
    struct req* r;

    hub_map (0);
    r = &HUB->slot[SLOT_WORLD];
    RS_HARM_CAUSE (*r) = c;
    RS_HARM_ASPECT (*r) = b & 3;
    RS_HARM_DICE (*r) = d;
    RS_HARM_IMPACT (*r) = w1;
    RS_HARM_ZONE (*r) = c == HC_FIRE ? Z_HIGH : b >> 5;
    r->text[0] = 0;
    return s_body_harm (who, TK_DEADFALL);
}

/* The roof come down on body who as it digs (D_ROOF's, poor rock's: HOUSE.md's rock's kinds and hardness), every actor's
** (B4; P2: the dig deed's, one10's, its harm left to step 7): dodged (the referee's P_DODGE_HAZARD by its sheet, as a
** trap's), else a blunt strike from no one at its head and shoulders, 1d6 (the book's falling, Skills 8: 1d6 a ten feet's
** fall, stones off the roof a few feet over it), the referee's: the tenths it's out for (0 not) */
unsigned __fastcall__ s_roof_fall (unsigned char who)
{
    struct req* r;
    signed char g;

    hub_map (0);
    r = &HUB->slot[SLOT_WORLD];
    r->kind = RS_TEST;                          /* (In the world's slot, every actor's: the dig the world's work) */
    r->actor = who;
    RS_TEST_PURPOSE (*r) = P_DODGE_HAZARD;
    RS_TEST_HOW (*r) = 0;
    RS_TEST_STEPS (*r) = 0;
    r = hub_ask (SLOT_WORLD);
    g = RS_TEST_GRADE (*r);
    r->state = REQ_FREE;
    if (G_OK (g)) {
        return 0;                               /* (Out of its way in time, as from a trap's: the referee's) */
    }
    return s_harm_by (who, HC_STRIKE, AS_BLUNT | Z_HIGH << 5, 1, 0);
}

/* Body who knocked senseless t tenths with no wound (a gas choked on: B3, every cause of a knockout the same state, the
** user's K14; one15's), every actor's: its long task broken off, senseless (an actor's DO_DOWN; the character's the
** world's pc_out, nothing sensed till it comes round, the UI's), fallen prone, till its time's out (the character's the
** work's time, its caller's); the character's bearings astray as it comes round (part bearings's) */
void __fastcall__ s_knocked (unsigned char who, unsigned t)
{
    hub_map (0);
    if (who) {
        t_cut (who);
        hub_map (0);
        bd.doing = DO_DOWN;
        bd.pos = POS_PRONE;
        bd.ready = HUB->now + t;
        return;
    }
    pc_hit = 1;
    HUB->pc.doing = DO_DOWN;
    bearings_off (BO_OUT);                      /* (Prone, its black-out's time gone: part bearings's, slice 4.2's) */
    hub_map (0);
}

/* Body bd dead (a wound's, a trap's, a fall's, drowned, bled: every cause's), every actor's way, written once (died
** (who), one15's: wfight.c's died its copy before): gone from the dungeon, its remains where it lies, its things on
** them (part den_limbs's), let go of if it was held, its bleeding over, the world to look about again (its remains
** seen).  Told by its cause's words before (a blow's, a harm's, the bleeding's; drowned, den_drowned's).  Its body a
** carcass (items.h's: its meat's meals by its size, the kinds' traces' numbers', MEALS_OF's; when it died, its rot's): a
** kill's "so many meals (a rat a meal, a deer a week's), eaten where it lies, the rest left to rot" (B9, one19b's) */
static const unsigned char meals_of[7] = { 1, 1, 1, 3, 7, 21, 42 };   /* (By its size: none known, tiny and small a meal, smaller
                                                **   than a man three, a man seven, large (a deer) a week's, very large two
                                                **   weeks': the house's, tunable) */
void s_den_died (void)
{
    unsigned char k = ~(1 << bk);
    unsigned i, w;

    bd.state = 0;
    bleeds &= k;
    poisoned &= k;
    tox_dead &= k;
    daff[bk + 1] = 0;
    for (k = gany = 0; k <= NACTORS; ++k) {     /* (Every hold it was in let go, holding or held: one16b's) */
        if (k == bk + 1 || GRIP_OF (gh[k]) == bk + 1) {
            gh[k] = 0;
        }
        gany |= gh[k];
    }
    i = lay_body (bd.remains, bd.sn, bd.x, bd.y);
    if (i && bd.remains == KI_BODY) {
        hy_bank (ovbank[OVBANKS]);              /* (Its size, the traces' kinds' numbers: 0 none known) */
        k = THD->magic == TR_MAGIC && bd.kind < TKN->n ? TKN->size[bd.kind] : 0;
        hub_map (0);
        w = ((unsigned*) &HUB->now)[1];
        item_at (i)->fuel = meals_of[k < 7 ? k : 6];
        item_at (i)->size = w;
        item_at (i)->thick = w >> 8;
        hub_map (0);
    }
    den_strip (i);
    den_saw = 1;
}

/* Body bd drowned (part water's wade_t: sunk past its breath): told as a death (E_FIGHT's FO_DROWNED, dead: seen, "The
** bandit drowns."; the minds take it to heart, as any death; its cry cut short where it's heard), then died's */
void s_den_drowned (void)
{
    hurt_told ("water\n\n", 0, FO_DROWNED, FF_A_DEAD);
    s_den_died ();
}

#pragma code-name (pop)
#pragma rodata-name (pop)
#pragma bss-name (pop)

#pragma code-name (push, "SW_trap_told_CODE")   /* (Part step's room) */
#pragma rodata-name (push, "SW_trap_told_RODATA")
#pragma bss-name (push, "SW_trap_told_RODATA")

/* A trap's outcome for body bd (the world's work for an actor, wk.who: dq0w.c's work_told's, E_TRAP's w1, wtrap.c's
** trap_told): told if it's seen (E_BEAT's WB_TRAP: the limbs' news; a pit's fall heard near), but one noticed (the
** character not told, as a search's find); choked on its gas (knocked senseless by then: part harm's knocked, every
** actor's); an alarm's bell rung at its square (E_NOISE, as loud as any: the denizens hear it) */
void __fastcall__ s_trap_beat (unsigned char kind, unsigned w1)
{
    struct msg m;
    unsigned char o = w1 >> 8, k = w1 & 7;

    if (kind != E_TRAP || o == TO_NOTICED || o == TO_FOUND) {
        return;                                 /* (Its noise, an alarm's: told as its trap is, below) */
    }
    if (k == TK_ALARM) {
        hub_map (0);
        m.kind = E_NOISE;
        m.who = 0;
        E_NOISE_LOUD (m) = 9;
        E_NOISE_WHAT (m) = NZ_WORK;
        E_NOISE_SX (m) = wk.tx;
        E_NOISE_SY (m) = wk.ty;
        m.t = HUB->now;
        hub_event (&m);
    }
    if (o == TO_OPENED) {
        return;                                 /* (A pit's cover fallen in at a door: no one on it) */
    }
    limb_news (WB_TRAP | (unsigned) o << 8 | (unsigned) k << 12, (bk + 1) | (k <= TK_SPIKED || o == TO_CHOKED ? 0x80 : 0));
}

/* A lair of folk placed (I_KIT's KT_TRAPS, the minds' s_place; wlimbs.c's den_other): its faction (b) knows the traps
** set underfoot in its chunk from now on, its own (their knowers, TRAP_STATE's: the user's, 2026-11-23, "each faction
** knows its own traps"; a beast's lair's, the dead's, no one's) */
void __fastcall__ s_own_traps (const struct msg* m)
{
    struct trap* t;
    unsigned char i, kb = TRAP_KB (I_KIT_FACTION (*m)), sn = I_KIT_SN (*m);
    unsigned x = I_KIT_X (*m), y = I_KIT_Y (*m);

    for (i = 0; at (sn, x, y) && i < C->ntraps; ++i) {    /* (The chunk in the window again each time: change's leaves
                                                **   the hub there) */
        t = &C->trap[i];
        if (t->trigger != TT_DOOR && !(t->know & kb)) {
            change (sn, x - cx_ + t->x, y - cy_ + t->y, t->state, kb, TRAP_STATE);
        }
    }
    hub_map (0);
}

#pragma code-name (pop)
#pragma rodata-name (pop)
#pragma bss-name (pop)

#define BIG_BULK        20                      /* (A thing in the way: its bulk, pints, at least, dark_way's) */
#define HEAVY_BULK      60

/* Body bd hurried in the dark (no darkvision, its square ahead unlit to its senses), a thing in its way on square x, y
** (the first lying there big enough, BIG_BULK): the book's stumble roll, the character's rule (dark_way's tripped:
** P_STUMBLE by its sheet, steps the darkness's 4 worse, the thing's 2, a heavy one's 4; its hurry a jog's, none more);
** failed, fallen over it, prone where it stands, its step's time (btime) spent, told as any fall (WB_FALLEN): 1; else 0, on */
#pragma static-locals (push, on)                /* (Its locals the part's own: none wanted past its one call out) */
static unsigned char __fastcall__ den_trip (unsigned x, unsigned y)
{
    unsigned i;
    unsigned char k, b;

    i = 0;
    b = 0;
    while (!b && (i = items (i, IN_SQUARE, 0)) != 0) {
        if (ip->sn == bd.sn && ip->x == x && ip->y == y) {
            k = ip->kind;
            hub_map (KIND_BANK);
            if ((k = CATALOGUE[k].bulk) >= BIG_BULK) {
                b = k;
            }
        }
    }
    hub_map (0);
    if (!b || G_OK (act_test (bk + 1, P_STUMBLE, b >= HEAVY_BULK ? -8 : -6))) {
        return 0;
    }
    bd.pos = POS_PRONE;
    bd.ready += btime;
    limb_news (WB_FALLEN, (bk + 1) | 0x80);
    return 1;
}
#pragma static-locals (pop)

#pragma code-name (push, "SW_zones_CODE")    /* (Part zones, one16b's: engagement by mover, any pair's) */
#pragma rodata-name (push, "SW_zones_RODATA")
/* Body k's tactical advantage (the engage initiative test's, dq0w.c's s_engaged, any pair's: one16b's) over foe f (0 the
** character, else an actor's entry plus 1): backing away from the character (one not hostile to it), a step to the first
** square off out of its reach that it can walk (the one step's, wbody.c's den_step: its hazards too, no time of its own,
** told as a step is), 2; else (or cornered, or its foe an actor's) its blow first at it, an action more (its own round's
** time as it was), 1 */
unsigned char __fastcall__ s_den_first (unsigned char k, unsigned char f)
{
    unsigned char d, r = 1;

    BD_GET (k);
    for (d = 0, stc = ST_COARSE | ST_TELL; !f && bd.attitude > AT_HOSTILE && d < 4; ++d) {
        if (((unsigned char) (bd.x + dir_x[d] - bpx + 1) > 2 || (unsigned char) (bd.y + dir_y[d] - bpy + 1) > 2) &&
            den_step (H_OF (d)) == 2) {
            r = 2;
            break;
        }
    }
    zeng = 0;                                   /* (Its backing away no engaging of its own) */
    if (r == 1) {
        den_blow (f, Z_MID | FW_FIRST);
    }
    BD_PUT ();
    ++HUB->den_seq;
    return r;
}

/* ---- Body bd's dash past the character, or a noise where it stands (its I_GOTO, part den_bodies's den_intents': part
** den_bodies's room, one16b's): a dart of two squares at most, past it, a moment's (its two at a jog), told there; its
** landing's hazards the step's (one13's: none before): a trap there noticed or set off as its foot comes down, oil,
** rubble, water; or one told where it stands, a snore, a shout: not got up for, 2026-11-02.  1 to be told (its caller's
** told_den), 0 not */
static unsigned char __fastcall__ den_dash (const struct msg* m)
{
    unsigned char hd, d;
    unsigned ox, oy;

    if (I_GOTO_X (*m) != bd.x || I_GOTO_Y (*m) != bd.y) {
        hd = bearing ((int) (I_GOTO_X (*m) - bd.x), (int) (I_GOTO_Y (*m) - bd.y));
        ox = bd.x;                              /* (The world judges the landing, not the mind (one-path.md 3.1's 7,
                                                **   one13b's): the square past the character's, two from where it
                                                **   stands, its way on through it; the one step's from the character's
                                                **   square onto it, its legs, no one there, a square its body can step
                                                **   on, its hazards) */
        oy = bd.y;
        bd.x = I_GOTO_X (*m) - head_x[hd];
        bd.y = I_GOTO_Y (*m) - head_y[hd];
        stc = ST_DASH;
        d = bd.x == bpx && bd.y == bpy ? den_step (hd) : 0;
        if (d < 2 && bd.state) {
            bd.x = ox;                          /* (Refused, a moment's; or a trap there noticed or known: back where
                                                **   it was) */
            bd.y = oy;
            if (!d) {
                bd.ready += 10;
            }
        }
        if (d < 2) {
            return 0;
        }
    }
    return 1;
}

/* Body bd senseless (its doing DO_DOWN as its intent m came: part den_bodies's den_intents', its room, one16b's): but its
** coming or going (the character's robbery its own intent since one17b's), its time out come, its shock rolls due by
** now asked, as the character's are (senseless still, its next roll's, 2026-11-21); senseless till it comes round, it does
** nothing meanwhile, its mind's intent posted before it fell, or a rouse, no matter: it lies there, its doing kept
** (2026-10-29) */
static void __fastcall__ den_down (struct msg* m)
{
    if (m->kind == I_ENTER || m->kind == I_LEAVE) {
        return;
    }
    hub_map (0);
    if (bd.ready <= HUB->now) {
        bd.ready = HUB->now + out_still (bk + 1);
        hub_map (0);
    }
    if (bd.ready > HUB->now) {
        m->kind = I_WAIT;
        I_WAIT_TENTHS (*m) = 0;
        I_WAIT_DOING (*m) = I_WAIT_FACE (*m) = 0xFF;
    }
}

/* Body bd's step out of an enemy's zone (s its side | 0x80: 0 the character, else an actor's entry plus 1), its disengage
** (HOUSE.md's disengaging, the character's I_DISENGAGE, every actor's: one16b's): told seen, by the character's own words
** the other way round ("The bandit backs away from you.", fleeing "breaks away from": E_DEN's DE_BACKS, its foe and its
** flight in x[2]), its step's noise heard as ever */
static void __fastcall__ den_broke (unsigned char s)
{
    den_xs = 1 | (bd.doing == DO_FLEE ? DX_FLEE : 0) | (s & 0x7F) << 4;
    den_told (DE_BACKS, 1, bd.x, bd.y);
}
/* Body bd's rarer turns (part den_bodies's room, one16b's: one stub): op RA_DASH its dash (1 to be told), RA_DOWN its
** intent dim as it lies senseless; else op its step out of an enemy's zone (its side | 0x80), told */
unsigned char __fastcall__ s_den_rare (unsigned char op)
{
    if (op == RA_DASH) {
        return den_dash (&dim);
    }
    if (op == RA_LEAVE) {                      /* (Gone from the character's keeping: its bleeding, its toxin not asked
                                                **   for while it's away) */
        bd.state = 0;
        daff[bk + 1] = 0;
        op = ~(1 << bk);
        bleeds &= op;
        poisoned &= op;
        tox_dead &= op;
    } else if (op == RA_DOWN) {
        den_down (&dim);
    } else {
        den_broke (op);
    }
    return 0;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* Body bd's step its way d (from its square bd.x, bd.y), the step's hazards (hz.s's den_hz, as
** there's a pit, a trap, or it's hurried in the dark):
** DT_PIT, it's in a pit, a round's climb out (the character's: P_CLIMB, its depth its trap's power, 10 feet none
** known; a critical success 20 feet, a success 10, a failure 5 back, a slip off the wall back to its floor; a critical
** failure off it a fall, from as high as it got): 1 if it's in it still; DT_NOTICE, a set trap on the square ahead, by
** wtrap.c's step, the character's own (its work, wk.who its actor, the character's kept round it: the one noticing
** rule, one13's): known to it, its step refused (a refused step's wait); noticed in time, its step's time (wbody.c's btime),
** stopped short: 1; else set off as it comes down on it (told on it: the body there as it's done), 0, on;
** DT_TRIP, hurried in the dark (no darkvision, the square unlit to its senses: wbody.c's
** bfl), a thing in its way stumbled over, the character's rule (dark_way's tripped): 1 fallen */
unsigned char __fastcall__ s_den_trap (unsigned char op, unsigned char d)
{
    struct work keep;
    struct req* r;
    struct trap* t;
    unsigned char n, need;
    unsigned x = bd.x, y = bd.y, ox = x, oy = y;
    signed char g;

    if (op == DT_PIT) {
        at (bd.sn, bd.x, bd.y);
        for (need = 10, t = C->trap, n = C->ntraps; n; --n, ++t) {
            if (t->x == cx_ && t->y == cy_ && t->power) {
                need = t->power;
            }
        }
        d = bclimb[bk];                         /* (Its way of no more use: the climb so far) */
        g = act_test (bk + 1, P_CLIMB, 0);
        hub_map (0);
        bd.ready += HUB->round;
        if (g == G_BADLY && d) {
            bclimb[bk] = 0;                     /* (Its grip lost: a fall back to its floor, from as high as it got) */
            hub_map (0);
            r = &HUB->slot[SLOT_WORLD];
            r->a = HC_FALL;
            r->b = GR_FLOOR;
            r->c = HF_CLEAR | HF_HOLDS;
            r->w1 = d;
            r->w2 = 0;
            r->text[0] = 0;
            body_harm (bk + 1, 0);              /* (The world's harm, every actor's: part harm's) */
            return 1;
        }
        if (g < G_PASS && d) {
            bclimb[bk] = 0;                     /* (A slip: back on its floor, the climb begun again) */
            return 1;
        }
        d = g == G_WELL ? d + 20 : g == G_PASS ? d + 10 : 0;
        if (d < need) {
            bclimb[bk] = d;
            return 1;
        }
        bclimb[bk] = 0;                         /* (Out: its step onto the edge, its own time) */
        return 0;
    }
    x += head_x[d];
    y += head_y[d];
    if (op == DT_TRIP) {
        return den_trip (x, y);
    }
    memcpy (&keep, &wk, sizeof wk);
    memset (&wk, 0, offsetof (struct work, pq));
    wk.who = bk + 1;
    wk.sn = bd.sn;
    wk.what = W_STEP;
    wk.px = x;
    wk.py = y;
    wk.fx = bd.x;
    wk.fy = bd.y;
    bclimb[bk] = 0;
    hub_map (0);
    HUB->dgo = bd.gait + 1;                     /* (Its pace as it steps: the referee's noticing by it) */
    bd.x = x;                                   /* (On it as it's set off: told there, fallen in there) */
    bd.y = y;
    traps ();                                   /* (Noticed, or set off: wtrap.c's step, the character's own, by its sheet) */
    hub_map (0);
    HUB->dgo = 0;
    n = wk.out ? 2 : !wk.climb && wk.fx == ox && wk.fy == oy;   /* (Known: 2; noticed, where it was: 1; else set off) */
    memcpy (&wk, &keep, sizeof wk);
    hub_map (0);
    bd.x = ox;
    bd.y = oy;
    if (n && bd.state) {
        bd.ready += n == 1 ? btime : 10;        /* (Noticed: its step's time; known, refused: a moment's wait) */
        return 1;
    }
    return !bd.state;
}
