/*
** wlink.c - (dq0w) the links between strata crossed and the lights carried, every actor's by the character's rules
** (ONE-PATH.md's 2.1 and 2.7: the one-path plan's stage 2, climbing and links, lights, 2026-11-23; the act audit's A11,
** G-1, G-4, D1; the sense audit's S2, S3).
**
** A flight (a stairway, a ladder, a long slope): body bd's I_CLIMB (its mind's: an ally coming along with the character,
** a foe after it) crosses the flight joining its stratum to the one it means, the nearest within LINK_R squares of it,
** by the character's own rule (acts.h's FLIGHT_T: the drop between the floors, a step's time a foot on a stairway,
** twice on a ladder, halved down; a long slope walked), at its own step, its walk to the flight's foot a step a square;
** it comes out at the flight's other end, or beside it (someone there), and is told there as its step is (the act
** table's flight row: E_DEN DE_MOVED, seen or heard).  Its time all at once on its ready (an actor's work, as its door
** work's).  None within reach: 0, the caller's (an ally put beside the character, as before: a shaft's climb, a rope's,
** a fall, not yet any actor's: the climb's rounds by who, with an actor's fall, step1's).
**
** A light: body bd's I_LIGHT (its mind's: one that wants light, where its square's dark to it; or put out) lights a
** light of its own by the character's rules: one not lit and not spent (a lantern dry, a torch burnt out), the one in a
** hand first, else got out (into its hand, the off hand's: its time the fire-maker's getting out); a flame to light it
** from: a lit light of its own, or one lying lit within its reach (on its square or beside it, a sconce's), at once;
** else a fire-maker of its own (a tinderbox: its kind's tool "tinder", not found empty), its tries the act table's
** kindle row's (five seconds each, the referee's grope, by its sheet, 4 harder in the dark), each try's success one
** lighting off it, up to a minute's; none, it can't (AL_NOFIRE: its mind asks no more till its things change).  Lit,
** told seen (E_BEAT WB_LIGHTS: "The bandit lights its torch."), the hub's alight made again, the light layer near it out
** of date (E_LIGHT), the character's look made again if it's near.  Put out: each lit light it carries, told (WB_DOUSE,
** the character's rest's words), the act table's douse row's time each (an I_LIGHT's; a rest's, at once, as the
** character's rest_dark is).  Its lights burn down as any light does (part burning's burns_now, its own told as they go out).
**
** Swapped part den_lights's; the flight wflight.c's, part flight.
*/

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <hydra.h>
#include "../dq0/hub.h"
#include "hub0.h"
#include "world.h"
#include "things.h"
#include "work.h"
#include "wbody.h"
#include "acts.h"
#include "tprim.h"

#pragma local-strings (on)
#pragma code-name ("SW_den_lights_CODE")
#pragma rodata-name ("SW_den_lights_RODATA")

#define LAMP_NEAR       16                      /* (A lit actor this near the character: its look made again as its light
                                                **   moves, changes) */

extern unsigned lmx[NACTORS], lmy[NACTORS];    /* (dq0w.c's: where each lit one was last told, DL_MOVED's) */
extern unsigned char lms[NACTORS];
extern unsigned char ccomp;                     /* (things.c's: the compartment a thing's put in) */
void __fastcall__ s_den_lights (unsigned char op);

static unsigned __fastcall__ apart (int ax, int ay)
{
    ax = ax < 0 ? -ax : ax;
    ay = ay < 0 ? -ay : ay;
    return ax > ay ? ax : ay;
}

/* The light layer near body bd out of date (its light come, gone, moved: E_LIGHT at its square), and the character's
** look made again if it's near (the main loop's, den_saw) */
static void lit_news (void)
{
    struct msg lm;

    lm.kind = E_LIGHT;
    E_LIGHT_SN (lm) = bd.sn;
    E_LIGHT_SX (lm) = bd.x;
    E_LIGHT_SY (lm) = bd.y;
    hub_map (0);
    lm.t = HUB->now;
    hub_event (&lm);
    hub_map (0);
    if (bd.sn == HUB->pc_stratum && apart (bd.x - HUB->pc_x, bd.y - HUB->pc_y) <= LAMP_NEAR) {
        den_saw = 1;
    }
}

/* Thing i's way up to whoever has it: body bd's own (worn, held, hung from it, or in what it carries), 1; and in a
** carrier not a belt (its pack, a sack), 2 */
static unsigned char __fastcall__ bd_own (unsigned i)
{
    struct item* p;
    unsigned char in = 0, k;

    for (;;) {
        p = item_at (i);
        if (p->where != IW_ITEM) {
            break;
        }
        i = p->x;
        k = item_at (i)->kind;
        hub_map (KIND_BANK);
        if (!(CATALOGUE[k].flags & K_BELT)) {
            in = 1;
        }
    }
    return p->where == IW_DEN && (p->owner | p->hide << 8) == bd.did ? 1 + in : 0;
}

/* A light spent (a lantern dry, a torch burnt out: its fuel all burnt), thing i of kind k */
static unsigned char __fastcall__ spent (unsigned i, unsigned char k)
{
    struct item* p = item_at (i);

    return p->id && !p->fuel && burn_of (k);
}

unsigned char __fastcall__ den_hands (unsigned did);    /* (Part den_acts's: wthings.c) */
unsigned __fastcall__ den_home (unsigned n, unsigned char cr);
unsigned char __fastcall__ den_means (unsigned char ac);
void __fastcall__ den_fill (unsigned char e);   /* (Part refill's: things.c) */

unsigned __fastcall__ s_act_t (unsigned char ac);
#define row_of(ac)      s_act_t (ac)            /* (The act table's row ac's time: below, this part's) */

/* Body bd's thing n handled by the one handler (part handle's, every actor's: its way, its reach, its row's time on its
** ready; things.h's handle), its other c (a put's holder) */
static unsigned char __fastcall__ den_handle (unsigned char v, unsigned n, unsigned c)
{
    hwho = bk + 1;
    hc = c;
    ccomp = 0;
    return handle (v, n);
}

/* The hands a thing of kind k is held in (wlimbs.c's hand, an actor's things' rule): two-handed both, a shield or a light the
** left, else the right */
static unsigned char __fastcall__ hands_of (unsigned char k)
{
    unsigned char f;

    hub_map (KIND_BANK);
    f = CATALOGUE[k].flags;
    return f & K_TWO ? IH_BOTH : (f & K_LIGHT) || (CATALOGUE[k].craft == AP_WEAPON && (f & K_WEAR)) ? IH_LEFT : IH_RIGHT;
}

/* The hand thing n goes in made free on body bd (B5, the character's rule, things.c's s_room, every actor's): what holds
** it put by, not keep, a light lit never, a drawn weapon or a shield kept in a fight (engaged: one hostile to it beside it,
** the character or its foe): in its home (a sheath, a carrier of its family, its pack: den_home's; by the one handler,
** its reach and the put row), else hung on it or slung (worn: a shield, a two-hander, a light, the character's sling's 50
** tenths, 20 a light's); told (WB_STOWS: seen).  1 the hand free, 0 none to be had (a thing it holds with nowhere to
** go: a fire-maker used where it is, the character's rs_draw's) */
static unsigned char __fastcall__ hand_for (unsigned n, unsigned keep)
{
    struct actor* q;
    unsigned i, c;
    unsigned char k, f, eng, h = hands_of (item_at (n)->kind);

    hub_map (0);
    eng = bd.sn == HUB->pc_stratum && apart (bd.x - HUB->pc_x, bd.y - HUB->pc_y) <= 1 && bd.attitude == AT_HOSTILE;
    if (bd.foe) {
        q = &HUB->bodies[bd.foe];
        eng |= q->state && q->sn == bd.sn && apart (q->x - bd.x, q->y - bd.y) <= 1;
    }
    for (i = 0; (i = items (i, IN_DEN, 0)) != 0; ) {
        f = ip->flags;
        k = ip->kind;
        if (!(f & I_HELD) || i == keep || i == n || (ip->owner | ip->hide << 8) != bd.did || !(hands_of (k) & h)) {
            continue;
        }
        if ((f & I_LIT) || (eng && CATALOGUE[k].craft == AP_WEAPON)) {
            return 0;                           /* (A light lit, a drawn weapon or a shield in a fight, kept: B5, 2341) */
        }
        f = CATALOGUE[k].flags;
        if ((c = den_home (i, 0)) != 0) {
            if (den_handle (HV_PUT, i, c) != IR_OK) {
                return 0;
            }
        } else if (f & (K_WEAR | K_TWO | K_LIGHT)) {
            item_at (i)->flags = (item_at (i)->flags & ~I_HELD) | I_WORN;
            bd.ready += f & K_WEAR ? 50 : 20;   /* (Slung, hung on it: the character's) */
        } else {
            return 0;
        }
        limb_news (WB_STOWS | (unsigned) k << 8, bk + 1);   /* ("The bandit puts away its buckler.": seen) */
        i = 0;                                  /* (Again from the first: the next in that hand, a two-hander's both) */
    }
    return den_hands (bd.did) < (bd.body == BD_TWO ? 2 : 1);   /* (And a hand free at all: a hand holds one thing,
                                                **   whatever its kind's hand) */
}

/* Body bd's light to light: its own, not lit nor spent, the one in a hand first (the character's light's); lh its way
** (bd_own's: 1 on it, 2 in a carrier).  0 none */
static unsigned char lh;
static unsigned den_lamp (void)
{
    unsigned i, n = 0;
    unsigned char w, k, fl;

    for (i = 0; (i = items (i, IN_DEN | IN_ITEM, 0)) != 0; ) {
        k = ip->kind;
        fl = ip->flags;
        hub_map (KIND_BANK);
        if ((fl & I_LIT) || !(CATALOGUE[k].flags & K_LIGHT) || spent (i, k) || !(w = bd_own (i))) {
            continue;
        }
        if (!n || (fl & I_HELD)) {
            n = i;
            lh = w;
        }
    }
    return n;
}

void __fastcall__ den_putin (unsigned n, unsigned c, unsigned char cc);   /* (Part den_acts's: wthings.c) */

/* Body bd's fire-maker f put back where it came from (h: the kind of the thing it was in, kept in its slot's at across its
** tries, the game saved and all; 0 in hand before, kept: the character's rs_home), into one of its own of that kind, the
** put row's time: its reach paid as it was got out, the pack off for it on again after (the character's SE_BACKIN, the
** pack kept off the steps through) */
static void __fastcall__ den_back (unsigned f, unsigned char h)
{
    unsigned i;

    for (i = 0; h && (item_at (f)->flags & I_HELD) && (i = items (i, IN_DEN | IN_ITEM, 0)) != 0; ) {
        if (ip->kind == h && bd_own (i)) {
            den_putin (f, i, 0);
            bd.ready += row_of (AC_PUT);
            break;
        }
    }
    hub_map (0);
}

/* Its long task (the hub's dtask, DT_LIGHT: a try, at h its fire-maker's home's kind) begun or gone on, a kindle's time
** more, its end the world's (den_tasks's) */
static void __fastcall__ den_task (unsigned char h)
{
    bd.ready += row_of (AC_KINDLE);
    hub_map (0);
    HUB->dtask[bk].verb = DT_LIGHT;
    HUB->dtask[bk].at = h;
    t_due (HUB->dtask[bk].end = (unsigned) bd.ready);
}

/* Body bd's I_LIGHT (its mind's: LO_LIT, LO_OUT; I_LIGHT_END, the world's own), by the character's rules (the one light
** verb, one11's: its rules part light_rule's, every actor's; things.c's light the character's adapter, this an actor's).
** Put out: each lit light it carries, the douse row's time each.  Lit: its light (den_lamp's), a flame to light it from
** (lt_flame's: a lit one of its own or within its reach, lit by it with the kindle row's time, no test; else its
** fire-maker), its light got out into a hand first (the one handler's hold: its reach, its way opened and closed again
** if it's in a closed thing, Ac5; a hand made free for it, B5), its fire-maker the same, held as it lights (no hand to be
** had, used where it is: the character's rs_draw's); then its tries, its long task (the slot, step 2's: each the kindle
** row's time, the referee's test at its end, one lighting off the fire-maker as it catches; broken off by a blow or
** another deed, Ti2), the fire-maker put back where it came from as it's lit.  Refused (the act table's hands not its
** body's, B8; no light; no flame; no hand; locked with no key), nothing done and no time (Ti1); no flame, its mind asks
** no more till its things change (AL_NOFIRE).  Its mind chooses where (dq0d.c's lit_want: where it finds it dark) */
void __fastcall__ s_den_light (const struct msg* m)
{
    unsigned n, f;
    unsigned char h = 0, w, e = I_LIGHT_END (*m);

    if (I_LIGHT_LIT (*m) == LO_FILL) {
        if (den_means (AC_FILL)) {
            den_fill (e);                       /* (Filled: part refill's, things.c's s_den_fill, the character's rules) */
        }
        goto out;
    }
    if (I_LIGHT_LIT (*m) == LO_OUT) {           /* (Put out: each it carries, the douse row's time each) */
        if (den_means (AC_DOUSE)) {
            w = row_of (AC_DOUSE);
            for (n = 0; (n = items (n, IN_DEN | IN_ITEM, 0)) != 0; ) {
                if ((ip->flags & I_LIT) && bd_own (n) == 1) {
                    bd.ready += w;
                }
            }
            s_den_lights (DL_DOUSE);
        }
        goto out;
    }
    hub_map (0);
    if (e) {                                    /* (A try's end: its slot's) */
        if (HUB->dtask[bk].verb != DT_LIGHT) {
            return;
        }
        h = HUB->dtask[bk].at;
        HUB->dtask[bk].verb = 0;
    } else if (HUB->dtask[bk].verb || !den_means (AC_KINDLE) || (I_LIGHT_DARK (*m) && !unlit_at (bd.sn, bd.x, bd.y))) {
        return;                                 /* (At another long task (its mind posts none then); no hands for it:
                                                **   B8; its mind's condition, its square dark to it, not met: its
                                                **   senses' light where it stands as the deed's done, nothing done) */
    }
    hub_map (0);
    bd.ready = HUB->now;
    n = den_lamp ();
    w = lh;                                     /* (Its way: lh the part's, gone as another's copied in) */
    if (!n) {
        goto none;
    }
    if (!(f = lt_flame (bk + 1, n)) || (f != FL_LIT && (f & FL_SPENT))) {
        goto nofire;                            /* (No flame to be had: its mind asks no more till its things change) */
    }
    if (!e) {
        if (w == 2 && (!hand_for (n, 0) || den_handle (HV_HOLD, n, 0) != IR_OK)) {
            goto none;                          /* (No hand to be had for it, B5; locked with no key, Ac5) */
        }
        if (f != FL_LIT && !(item_at (f)->flags & I_HELD)) {
            h = item_at (f)->where == IW_ITEM ? item_at (item_at (f)->x)->kind : 0;
            if (hand_for (f, n)) {
                den_handle (HV_HOLD, f, 0);     /* (Got out into a hand, its reach; none, used where it is) */
            }
        }
    }
    if (f == FL_LIT) {
        bd.ready += row_of (AC_KINDLE);         /* (From a flame: one kindle's time, no test) */
    } else if (!item_at (f)->fuel) {
        item_at (f)->shut |= IS_SPENT;          /* (Found empty as it's used: known from now on) */
        den_back (f, h);
        goto nofire;
    } else if (!e || !lt_try (bk + 1, f)) {
        den_task (h);                           /* (A try begun, its test at its end; not caught, another, as the
                                                **   character's goes on) */
        return;
    } else {
        den_back (f, h);
    }
    f = n;
    item_at (f)->flags |= I_LIT;
    if (bd.state > 1) {
        bd.state = 1;                           /* (Out of hiding: a light lit, as the character's thing handled is) */
    }
    limb_news (WB_LIGHTS | (unsigned) item_at (f)->kind << 8, bk + 1);   /* ("The bandit lights its torch.": seen) */
    den_lsum (1);
    lit_news ();
    goto none;
nofire:
    hub_map (0);
    HUB->alight[bk] |= AL_NOFIRE;
none:
    den_lsum (0);
out:
    hub_map (0);
}

void __fastcall__ s_den_lights (unsigned char op)
{
    struct actor* q;
    unsigned i;
    unsigned char k, any = 0;

    if (op == DL_MOVED) {                       /* (Each actor carrying a light lit that's moved since: the light
                                                **   layer near it out of date, the character's look made again if it's
                                                **   near; the main loop's, as their bodies change) */
        for (k = 0; k < NACTORS; ++k) {
            hub_map (0);
            q = &HUB->actor[k];
            if (dlit[k] && (q->x != lmx[k] || q->y != lmy[k] || q->sn != lms[k])) {
                lmx[k] = q->x;
                lmy[k] = q->y;
                lms[k] = q->sn;
                BD_GET (k);
                lit_news ();
            }
        }
        return;
    }
    if (op == DL_DOUSE) {
        for (i = 0; (i = items (i, IN_DEN | IN_ITEM, 0)) != 0; ) {
            if ((ip->flags & I_LIT) && bd_own (i) == 1) {
                k = item_at (i)->kind;
                item_at (i)->flags &= ~I_LIT;
                limb_news (WB_DOUSE | (unsigned) k << 8, bk + 1);   /* ("The bandit puts out its torch.": seen) */
                any = 1;
            }
        }
    }
    den_lsum (op != DL_DOUSE);
    if (any || op == DL_OUT) {
        lit_news ();
    }
    hub_map (0);
}

/* ---- One light verb's rules (one11's, the one-path rewrite's step 5: one-path.md's 4.2), written once, by who (0 the
** character, else body bd): a row's time, a fire-maker's try (this part's); the flame it's lit from (part light_rule's,
** below).  The adapters: things.c's light and its reach's steps, the character's (the names, each step told);
** s_den_light above, an actor's (its slot) */

/* The act table's row ac's time (the catalogue's code's too: its bank no reader of the rows) */
unsigned __fastcall__ s_act_t (unsigned char ac)
{
    struct actq q;

    act_get (q, ac);
    return q.r.time;
}

/* A fire-maker's try, actor who's (acts.h's lt_try): the kindle row's test, the referee's (P_GROPE by its sheet: the
** character's, a creature's by its own dice), its steps 4 harder in the dark (the character's sight's dark; an actor's
** square unlit, unlit_at's); caught, one lighting off fire-maker f (none: the dark's test of the hands alone, a filling's
** spill's): 1.  The hub's header in the window after */
unsigned char __fastcall__ s_lt_try (unsigned char who, unsigned f)
{
    struct actq aq;
    unsigned char g;

    if (who) {
        g = unlit_at (bd.sn, bd.x, bd.y);
    } else {
        hub_map (SIGHT_BANK);
        g = SIGHT->dark;
    }
    act_get (aq, AC_KINDLE);
    hub_map (0);
    HUB->slot[SLOT_WORLD].kind = RS_TEST;
    if ((HUB->slot[SLOT_WORLD].actor = who) != 0) {
        HUB->slot[SLOT_WORLD].other = RS_ASKER;
    }
    RS_TEST_PURPOSE (HUB->slot[SLOT_WORLD]) = aq.r.test;
    RS_TEST_HOW (HUB->slot[SLOT_WORLD]) = 0;
    RS_TEST_STEPS (HUB->slot[SLOT_WORLD]) = aq.r.steps - (g ? 4 : 0);
    hub_ask (SLOT_WORLD);
    g = G_OK (RS_TEST_GRADE (HUB->slot[SLOT_WORLD]));
    HUB->slot[SLOT_WORLD].state = REQ_FREE;
    if (g && f) {
        --item_at (f)->fuel;
    }
    hub_map (0);
    return g;
}


/* ==== Part light_rule (one11's): the flame a light's lit from, by who (part den_lights's room) */
#pragma code-name (push, "SW_light_rule_CODE")
#pragma rodata-name (push, "SW_light_rule_RODATA")

/* The flame actor who lights its light n from (acts.h's lt_flame): a lit thing (not n) of its own (in a hand, worn, in
** what it carries), or lying within its reach (on its square or beside it, in a sconce there, on a surface; not down in a
** pit but from its own square: the character's in_reach, the take rule's), FL_LIT; else a fire-maker of its own (its
** kind's tool "tinder"), one not known empty first, its number (| FL_SPENT known empty); 0 none.  The hub's header in the
** window after */
#pragma bss-name (push, "SW_light_rule_RODATA")  /* (lt_flame's, the part's own: it calls no part) */
static unsigned lx, ly, lkey;
static unsigned char lsn;
#pragma bss-name (pop)
unsigned __fastcall__ s_lt_flame (unsigned char who, unsigned n)
{
    struct item* p;
    const unsigned char* t;
    unsigned i, j, fm = 0;
    unsigned char k;

    hub_map (0);
    lkey = TO_KEY (who);
    if (who) {
        lsn = bd.sn;
        lx = bd.x;
        ly = bd.y;
    } else {
        lsn = HUB->pc_stratum;
        lx = HUB->pc_x;
        ly = HUB->pc_y;
    }
    for (i = 0; (i = items (i, IN_SQUARE | IN_ACTOR | IN_DEN | IN_ITEM | IN_PORTAL, 0)) != 0; ) {
        if (i == n) {
            continue;
        }
        k = ip->kind;
        if (!(ip->flags & I_LIT)) {
            hub_map (KIND_BANK);
            if (!strcmp (CATALOGUE[k].tool, "tinder") && t_holder (i) == lkey && (!fm || (item_at (fm)->shut & IS_SPENT))) {
                fm = i;
            }
            continue;
        }
        if (t_holder (i) == lkey) {
            return FL_LIT;
        }
        for (j = i; (p = item_at (j))->where == IW_ITEM; j = p->x) {
        }
        if ((p->where == IW_SQUARE || p->where == IW_PORTAL) && p->sn == lsn && p->x - lx + 1 <= 2 && p->y - ly + 1 <= 2 &&
            ((p->x == lx && p->y == ly) || !(t = at (lsn, p->x, p->y)) || TILE (*t) != T_PIT)) {
            return FL_LIT;
        }
    }
    hub_map (0);
    return !fm ? 0 : item_at (fm)->shut & IS_SPENT ? fm | FL_SPENT : fm;
}

#pragma rodata-name (pop)
#pragma code-name (pop)
