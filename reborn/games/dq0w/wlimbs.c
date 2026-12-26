/*
** wlimbs.c - (dq0w) the hands and limbs (slice 4.1b; the user's, 2026-10-21: "if you have a limb injury, it should
** affect that limbs usefulness ... the HM fumble rules should be followed for hand and arm wounds and dropping anything
** held in the hand on that side"): what a hand lets go of, fumbled (the referee's X_DROP: the book's, Skills 21, onto a
** neighbouring square or its own), told; what's to hand told the referee after (RS_EQUIP); a harm's effects (a fall's,
** a trap's: what it dropped, a leg's stumble laying it prone).
**
** And the denizens' limbs (part den_limbs's): its weapon's word, its legs at a move's start (stuck, prone); and their things
** (part den_things's, the outfits' gear, 2026-10-27): made as a lair's placed, told the referee, a weapon drawn before a blow,
** let fall (the referee's X_DROP, a creature's: on the floor, seen, taken up again in its reach, its turn), on its body
** as it dies.
**
** All of it swapped parts limbs's, den_limbs's and den_things's (../dq0/swap.inc: dq0w.cfg's SW_limbs, SW_den_limbs, SW_den_things), called through their
** stubs (bank.s's).
*/

#include <string.h>
#include <dice.h>
#include <hydra.h>
#include "../dq0/hub.h"
#include "hub0.h"
#include "world.h"
#include "things.h"
#include "wbody.h"
#include "trace.h"
#include "outfit.h"
#include "acts.h"


unsigned char den_eq_all;                       /* (s_den_equip's: told even with no things of its own left, its
                                                **   last let go of: wshoot.c's fire, a throw's; else, none, the
                                                **   bestiary's, untold) */

#pragma local-strings (on)
#pragma code-name ("SW_limbs_CODE")
#pragma rodata-name ("SW_limbs_RODATA")

unsigned __fastcall__ weight_in (unsigned where, unsigned x);  /* (Part things's, things.c's) */

static struct msg lm;                           /* (An event told) */

/* What's to hand told the referee at once (RS_EQUIP 2, as the UI's to_hand tells it a thing handled): the keys of the
** tools the character still carries, however deep, each after its mark (held: its hand's, < the left, > the right, *
** both; + worn; a space neither) and with its quality (things.c's tools); their weight, its load (weight_in's): a
** robbery's, a thing let go of */
void s_equip_now (void)
{
    static const char hmark[4] = "><>*";
    static char wb[12];
    static unsigned i;
    static unsigned char kind, f, n, h, hh, mh, wr, sz;
    unsigned char w;
    struct req* r;

    hub_map (0);
    r = &HUB->slot[SLOT_WORLD];
    r->text[0] = 0;
    mh = HUB->pcsum.limbs & LB_LEFT ? IH_LEFT : IH_RIGHT;
    for (hh = 0, i = 0; (i = items (i, IN_ACTOR | IN_ITEM, 0)) != 0; ) {
        kind = ip->kind;
        f = ip->flags;
        n = ip->quality;
        h = ip->sn & IH_BOTH;
        wr = ip->wear;
        sz = ip->size;
        w = ip->where;
        if (!on_pc (i)) {                       /* (On it, however deep; a pack off for a handling, its still) */
            continue;
        }
        if ((f & I_HELD) && w != IW_ITEM) {
            hh |= h ? h : mh;                   /* (The hands that hold something) */
        }
        hub_map (KIND_BANK);                     /* (Its key after its mark, its quality after it) */
        memcpy (wb + 1, CATALOGUE[kind].tool, sizeof CATALOGUE[0].tool);
        kind = CATALOGUE[kind].craft;
        hub_map (0);
        if (wb[1] && strlen (r->text) < REQ_TEXT - sizeof wb) {
            wb[0] = f & I_HELD ? hmark[h] : f & I_WORN ? '+' : ' ';
            h = strlen (wb);
            wb[h] = '0' + n;
            wb[h + 1] = 0;
            if (kind == AP_WEAPON) {            /* (Its version, its edge: as tools' in things.c, 2026-11-03) */
                wb[h + 1] = sz == WV_HEAVY ? 'H' : sz ? 'L' : 'M';
                wb[h + 2] = "NEEEDDDD"[wr >> 5];
                wb[h + 3] = 0;
            }
            strcat (r->text, wb);
        }
    }
    i = weight_in (IW_ACTOR, 0);
    hub_map (0);
    r->kind = RS_EQUIP;
    r->actor = 0;
    RS_EQUIP_HOW (*r) = 2;
    RS_EQUIP_LOAD (*r) = i;
    RS_EQUIP_HELD (*r) = hh;
    HUB->pc_clank = 0xFF;                       /* (Its armour weighed again as it next moves: part legs's, slice 4.5's) */
    hub_ask (SLOT_WORLD)->state = REQ_FREE;
}

/* The limbs' news (E_BEAT's w, WB_* and more; b whose, 0 the character, else the actor's entry plus 1), in the
** denizens' ring (a fight's: after its blows' words) */
static void __fastcall__ not_up (unsigned char att);
void __fastcall__ s_limb_news (unsigned w, unsigned char b)
{
    if (w == LN_NOT_UP) {
        not_up (b);                             /* (A failed try to get up: strike's, below) */
        return;
    }
    hub_map (0);
    lm.kind = E_BEAT;
    lm.who = 0;
    E_BEAT_SENSED (lm) = beat_seen (b);  /* (Where it happens, now: dq0w.c's) */
    hub_map (0);
    E_BEAT_WHOSE (lm) = b;
    lm.w1 = w;
    lm.t = HUB->now;
    hub_devent (&lm);
}

/* A prone attacker tried to get up for its blow and is still down (the referee's O_RISE, RS_ATTACK_DOWN: wfight.c's
** strike; att the attacker, 0 the character, else body bd's entry plus 1, or another actor's): its round spent, told.
** The character with no leg to stand on: no blow to come, a prone one's round its getting up; its fight over, its round
** out, the player's to say what next: a crawl, a throw (2026-11-04).  A creature's told once as it lies there: the
** round's spent every time, its words not (2026-11-02).  Part limbs's, limb_news's LN_NOT_UP (strike's, part
** fight_blows's, till one16d's: its room) */
static void __fastcall__ not_up (unsigned char att)
{
    unsigned char me = bk + 1;

    if (!att && (HUB->pcsum.limbs & (LB_LEG_L | LB_LEG_R)) == (LB_LEG_L | LB_LEG_R)) {
        s_limb_news (WB_NOT_UP | 0x100, 0);
        act.cut = 1;
        return;
    }
    if (me != att || !(bd.move & BM_NOT_UP)) {
        s_limb_news (WB_NOT_UP, att);
    }
    if (me == att) {
        bd.move |= BM_NOT_UP;
    }
}

/* What the character holds in hands h (rs.h's DH_*: the referee's X_DROP's) let go of, fumbled: each on the floor where
** the book's die puts it (Skills 21: a d10, 1-6 the square that way, north, northeast, southeast, south, southwest,
** northwest, if it can lie there; 7-10 its own), told (E_BEAT's WB_DROP, its kind; in the denizens' ring, ring 1, after
** a blow's words, else the world's: a harm's, after its words); the referee told what's to hand, its light anew, the
** world to look about again (it seen lying there) */
void __fastcall__ s_drop_held (unsigned char h, unsigned char ring)
{
    static const unsigned char way[6] = { H_N, H_NE, H_SE, H_S, H_SW, H_NW };
    static unsigned i, x, y;
    static unsigned char k, d, n, sn, mh, bk;
    unsigned char* q;
    struct item* p;

    hub_map (0);
    mh = HUB->pcsum.limbs & LB_LEFT ? IH_LEFT : IH_RIGHT;
    sn = HUB->pc.sn;
    bk = h & 0x80;                              /* (Broken: its pieces, not the thing, where it falls: the book's, 2026-11-03) */
    for (n = 0, i = 0; (i = items (i, IN_X | IN_ACTOR, 0)) != 0; ) {
        if (!(ip->flags & I_HELD) || !((ip->sn & IH_BOTH ? ip->sn & IH_BOTH : mh) & h)) {
            continue;
        }
        k = ip->kind;
        wkey (WD_FALL, i);                      /* (Its dice its own: the thing's, the moment's; the hub's bank in) */
        x = HUB->pc.x;
        y = HUB->pc.y;
        if ((d = 1 + wroll (10)) <= 6) {       /* (Beside it, that way, if it's open floor: dice (1, 10)'s roll, without
                                                **   dice.c in the main RAM, 2026-10-27) */
            d = way[d - 1];
            q = at (sn, x + head_x[d], y + head_y[d]);
            if (q && (TILE (*q) == T_FLOOR || TILE (*q) == T_CORR || TILE (*q) == T_STEPS)) {
                x += head_x[d];
                y += head_y[d];
            }
        }
        p = item_at (i);
        p->where = IW_SQUARE;
        p->sn = sn;
        p->x = x;
        p->y = y;
        p->flags &= ~(I_HELD | I_WORN);
        if (bk) {
            p->kind = KI_WRECK;
        }
        hub_map (0);
        if (fstrike == SK_OF (k)) {
            fstrike = SK_BEST;           /* (What struck let go of: what's in its hands now strikes, the fight's
                                                **   next blow) */
        }
        lm.kind = E_BEAT;
        lm.who = lm.a = 0;
        E_BEAT_WHOSE (lm) = 0;             /* (The character's: else the actor's plus 1) */
        lm.w1 = E_BEAT_LIMB_W1 (bk ? WB_BROKE : WB_DROP, k);
        lm.t = HUB->now;
        if (ring) {
            hub_devent (&lm);
        } else {
            hub_event (&lm);
        }
        ++n;
    }
    if (n) {
        light_now ();                           /* (A light let go of, still lit where it lies) */
        s_equip_now ();
        den_saw = 1;                            /* (The world to look about again: it seen lying there) */
    }
    hub_map (0);
}

/* A harm's effects (the referee's RS_HARM reply, the world's slot, as it's answered: a fall's, a trap's), the
** character's: what its hands let go of (X_DROP, an arm's fumble), fallen prone (a leg's stumble: an X_WOUND's
** C_PRONE), the world's body's position (the hub's pc_pos); a fall, its bearings shaken (part bearings's, slice 4.2's) */
void s_harm_fx (void)
{
    static const struct rs_effect* e;
    static unsigned char k, h, pr;

    hub_map (0);
    e = (const struct rs_effect*) RS_HARM_EFFECTS (HUB->slot[SLOT_WORLD]);
    for (h = pr = k = 0; k < RS_EFFECTS && e->kind; ++k, ++e) {
        if (e->target) {
            continue;
        }
        if (e->kind == X_DROP) {
            h |= e->x[0];
        }
        pr |= (e->cond & C_PRONE) != 0;
    }
    if (pr) {
        HUB->pc.pos = POS_PRONE;
        lm.kind = E_BEAT;                       /* ("You fall.") */
        lm.who = lm.a = lm.b = 0;
        lm.w1 = WB_FALLEN;
        lm.t = HUB->now;
        hub_event (&lm);
    }
    bearings_off (0);                           /* (A fall's, its bearings shaken: part bearings's, slice 4.2's, the
                                                **   harm's request read before what's let go of is told the referee) */
    if (h) {
        s_drop_held (h, 0);
    }
}

/* ==== Part den_limbs: the denizens' limbs (slice 4.1b; the brief's: "The same rules for every actor with hands and legs: a
** denizen's fumble drops its weapon (the world's floor, seen and taken up), a useless leg hops or crawls as the
** character's does (a quadruped on three good legs at half its move, the book's), a prone denizen gets up (its round).
** A creature's own parts (bites, claws) are not dropped."): body bd's (wbody.h's) weapon let fall, its word the
** referee's, its kind the catalogue's of that name, where the book's die puts it (as the character's: Skills 21),
** kept as the body's to take up again in its reach, its turn (the referee's RS_REARM, O_REARM); its legs at a move's
** start.  Its own part, the main RAM's room; and a denizen's things' making asked (part den_things's once, 2026-10-29: its
** room, a shield readied) */
#pragma code-name (push, "SW_den_limbs_CODE")
#pragma rodata-name (push, "SW_den_limbs_RODATA")

static char dword[8];                           /* (Its weapon let fall, in a word: the referee's) */

/* Its weapon's word: line n of a fight's reply's text t (the hub's: 0 the attacker's weapon, 1 the defender's) */
void __fastcall__ s_den_word (const char* t, unsigned char n)
{
    unsigned char k;

    hub_map (0);
    if (n && (t = strchr (t, '\n')) != 0) {
        ++t;
    }
    for (k = 0; t && *t && *t != '\n' && k < sizeof dword - 1; ++k) {
        dword[k] = *t++;
    }
    dword[k] = 0;
}

/* Its legs at a move's start (a step, a dash): stuck (its move C_STUCK: no leg to stand on, nor arms enough), no move;
** prone, up first, its round (the book's Rise: told, WB_RISEN), no move yet, unless it crawls (C_CRAWLS: its legs
** won't bear it as they should, it goes on on its belly).  1 if there's no move (the caller's moment more) */
unsigned char s_den_legs (void)
{
    if (bd.move & 4) {
        return 1;
    }
    if (bd.pos == POS_PRONE && !(bd.move & 2)) {
        hub_map (0);
        bd.pos = POS_STANDING;
        bd.move &= ~BM_NOT_UP;
        bd.ready += HUB->round;
        limb_news (WB_RISEN, bk + 1);
        return 1;
    }
    return 0;
}

/* A denizen's things made (I_KIT's, the denizens' ring's, part den_bodies's: its lair placed): drawn and made (part outfit's), but
** for dq0 -K (the tests': none of theirs) */
/* A section m asks for (I_KIT's a: its role's, its lair's) in the outfits' index for its kind (its entry "#" or "&" and
** its number, outfits.js's: the index read in, the character's outfit's, as the game began), or its personal things
** (KT_PURSE: its kind's or its standing's): 1, or 0 (none, or no index: a kind with no things of its own, part outfit not
** called) */
#pragma bss-name (push, "SW_den_limbs_RODATA")  /* (Its locals its part's own: no part swapped in while it runs) */
static unsigned char hn, hf, rl, rh, ll, lh;
static unsigned char* hq;
#pragma bss-name (pop)
static unsigned char __fastcall__ has_role (const struct msg* m)
{
    unsigned w;

    hub_map (CAT_BANK);
    if ((OF_INDEX[0] | OF_INDEX[1] << 8) != 0x464F) {
        return 0;
    }
    if ((hf = I_KIT_DRAW (*m)) & KT_PURSE) {
        return 1;
    }
    w = '#' * 31 + I_KIT_DKIND (*m);            /* (Its role's entry and its lair's, their two bytes each: worked out once,
                                                **   not for each entry, the index walked a byte at a time; some 70,000
                                                **   cycles a kit before, dq0felled's "d" as played: speed11's) */
    rl = w;
    rh = w >> 8;
    w = '&' * 31 + I_KIT_DKIND (*m);
    ll = w;
    lh = w >> 8;
    for (hn = OF_INDEX[3], hq = OF_INDEX + 4; hn; --hn, hq += 5) {
        if (((hf & KT_ROLE) && hq[0] == rl && hq[1] == rh) || ((hf & KT_LAIR) && hq[0] == ll && hq[1] == lh)) {
            return 1;
        }
    }
    return 0;
}

/* Its lair's locked doors' keys (part den_doors's door_keys: made with its first denizen's lair, before its kit, filed on
** it in nothing) put where a creature carries a key, the pouch on its belt, as its kit's made, part outfit's (T1,
** T5: dq0kit's dids 18 and 20 had an iron key on them, in nothing, till fix3, 2026-11-25); none, they lie at its
** home, its faction's */
static void keys_home (void)
{
    unsigned i = 0, b = 0, c = 0;

    while ((i = items (i, IN_DEN, 0)) != 0) {
        if ((ip->owner | ip->hide << 8) == ost.did && ip->kind == KI_BELT) {
            b = i;                              /* (Its belt: worn, the outfits' own) */
        }
    }
    while (b && (i = items (i, IN_X | IN_ITEM, b)) != 0) {
        if (ip->kind == KI_POUCH) {
            c = i;                              /* (The pouch on it) */
        }
    }
    while ((i = items (i, IN_DEN, 0)) != 0) {
        if (ip->kind == KI_KEY && !(ip->flags & (I_HELD | I_WORN)) && (ip->owner | ip->hide << 8) == ost.did) {
            ip->owner = ost.fac;                /* (None: at its home, its faction's) */
            ip->where = IW_SQUARE;
            if (c) {
                ip->where = IW_ITEM;            /* (In its pouch: room there for the smallest thing) */
                ip->x = c;
                ip->owner = ip->y = ip->sn = 0;
            }
            ip->hide = 0;
        }
    }
}

void kit_give (void);                           /* (Part kit_run's, jobs.s: asked only in its call, kit_s) */
extern unsigned char kit_s;

/* Each body's long task whose time is up (the hub's dtask: the one-path plan's step 2, one long-task slot per actor,
** 2026-11-26) done by the world, as the character's is (dq0w.c's work_done, batter_on): a door's timed work's end, its
** test made then (wport.c's den_portal, its intent's t 1), a battering's next blow; its mind posted it again before.
** As one falls due (t_end, dq0w.c's den_due), at the turns pace before the minds' turn at that clock (turns_run's);
** the soonest of those left then (t_end, t_live).  A spell of digging's end (DT_DIG) the same: its feet reckoned, wdig.c's
** (its mind posted it again before: OPEN.md's OP3, one2's).  A lock's timed work on a robbery's way (DT_LID, one7's) its
** robbery again.  A fire-maker's try (DT_LIGHT, one11's) its light again.  A wound bound (DT_TEND, one18b's) its roll */
void s_den_tasks (void)
{
    struct msg e;
    unsigned char k, v, d;

    for (k = 0; k < NACTORS; ++k) {
        hub_map (0);
        if (!(v = HUB->dtask[k].verb) || (int) (HUB->dtask[k].end - (unsigned) HUB->now) > 0) {
            continue;
        }
        if (!HUB->actor[k].state) {
            HUB->dtask[k].verb = 0;             /* (Gone: none) */
            continue;
        }
        e.who = k + 1;
        if (v == DT_DIG) {
            I_KIT_DRAW (e) = KT_DIG;            /* (A spell of digging's end: its feet reckoned, wdig.c's) */
            I_KIT_DOING (e) = DIG_END;
            e.kind = I_KIT;
            if (look_more (1, LM_ROPES) == IR_OK) {   /* (Part den_dig read in, as a post's is: not yet, its end
                                                **   left due, the next pass's) */
                den_dig (&e);
            }
            continue;
        }
        BD_GET (k);
        if (v == DT_LID) {                      /* (A lock's timed work on a robbery's way, its end: the robbery again, its
                                                **   first lock's test made now (pr_end, wfight.c's den_pry), the rest taken;
                                                **   the character beside it no longer helpless, none: its mind's anew) */
            HUB->dtask[k].verb = 0;
            d = HUB->dtask[k].at;               /* (Its victim still helpless, asleep, at rest, beside it: the robbery's
                                                **   own judge, every victim's, one17's; no contest again, pr_end's) */
            pr_end = d & (PR_PICKED | PR_FORCED);
            e.kind = I_ROB;
            I_ROB_PURSE (e) = d & PR_QUIET ? RB_PURSE : 0;
            I_ROB_VICTIM (e) = VIC_OF (d);
            den_more (&e);
            pr_end = 0;
        } else if (v == DT_TEND) {              /* (A wound bound, its end: the referee's roll, part feed's, every
                                                **   tender's; one18b's) */
            HUB->dtask[k].verb = 0;
            e.kind = I_TEND;
            I_TEND_TN (e) = TG_END;
            den_more (&e);
        } else if (v == DT_LIGHT || v == DT_FILL) {   /* (A fire-maker's try's end, a filling's: its light again, its
                                                **   test made now, wlink.c's den_light; one11's) */
            e.kind = I_LIGHT;
            I_LIGHT_LIT (e) = v == DT_LIGHT ? LO_LIT : LO_FILL;
            I_LIGHT_END (e) = 1;
            den_more (&e);
        } else {
            e.kind = I_PORTAL;
            I_PORTAL_ACT (e) = v - 1;
            d = HUB->dtask[k].at & 3;
            I_PORTAL_X (e) = bd.x + dir_x[d];
            I_PORTAL_Y (e) = bd.y + dir_y[d];
            I_PORTAL_STEP (e) = 1;
            den_more (&e);
        }
        BD_PUT ();
        ++HUB->den_seq;
    }
    for (t_live = k = 0; k < NACTORS; ++k) {    /* (The soonest of those under way, the main loop's look) */
        hub_map (0);
        if (HUB->dtask[k].verb) {
            t_due (HUB->dtask[k].end);
        }
    }
}

void __fastcall__ s_den_other (const struct msg* m)
{
    if (I_KIT_DRAW (*m) == KT_TRAPS) {
        own_traps (m);                          /* (A lair of folk placed: its chunk's traps its faction's, part trap_told's,
                                                **   2026-11-23) */
        return;
    }
    if (I_KIT_DRAW (*m) & KT_DIG) {
        if (look_more (1, LM_ROPES) != IR_OK) {   /* (Part den_dig read in, the first time: things.c's; a piece
                                                **   at a time, giving way to a line in hand, the rest as it's asked
                                                **   again, cmd2's, 2026-11-26) */
            if (kit_s) {
                kit_give ();
            }
            kit_off |= KO_GAVE;
            return;
        }
        den_dig (m);                            /* (Not things: a tunneller's dig, part den_dig's, slice 4.11's) */
        return;
    }
    hub_map (0);
    if (HUB->gear & GE_OLD) {
        return;                                 /* (dq0 -K's, the tests': none of theirs) */
    }
    if (ui_long ()) {
        kit_off |= KO_GAVE;                     /* (A command come: its answer first, this intent left in the ring: all
                                                **   of it a million cycles and more, the card's reads in it, on whichever
                                                **   answer it fell, the user's D17, 2026-11-03: wbody.c's) */
        return;
    }
    if ((I_KIT_DRAW (*m) & KT_LAIR) && !(kit_off & KO_KEYS)) {
        den_more (m);                           /* (Its lair's locked doors' keys, its first denizen's: part den_doors's; once,
                                                **   the kit drawn again if a command comes between: kit_off) */
        if (!(kit_off & KO_KEYS)) {
            if (kit_s) {
                kit_give ();
            }                                   /* (Given way between its keys: the rest as it's asked again) */
            kit_off |= KO_GAVE;
            return;
        }
    }
    if (has_role (m)) {
        ost.did = I_KIT_ID (*m);
        ost.hx = I_KIT_X (*m);
        ost.hy = I_KIT_Y (*m);
        ost.hsn = I_KIT_SN (*m);
        ost.fac = I_KIT_FACTION (*m);
        ost.kit = 0;
        hub_map (0);
        if (!ui_long ()) {
            it_need (ost.hsn, (ost.hx - STRATUM (ost.hsn).x0) >> CW_BITS, (ost.hy - STRATUM (ost.hsn).y0) >> CW_BITS);
            hub_map (0);
            if (!ui_long ()) {                  /* (Looked at before each of its long steps: the chunk's things read in,
                                                **   the file opened and its index read, 700,000 cycles behind a
                                                **   first letter, 2026-11-04) */
                den_kit (m);
            } else {
                ost.kit = 2;
            }
        } else {
            ost.kit = 2;
        }
        if (ost.kit == 2) {
            if (kit_s) {
                kit_give ();
            }
            kit_off |= KO_GAVE;                 /* (Given way to a command: its intent left in the ring, wbody.c's) */
            return;
        }
        keys_home ();
    }
    kit_off = 0;
}

/* The mint of the people of the oldest era of the lair's stratum (its first layer's: the theme's era and its mint of
** that era), 0 none (no era said, or one still held: today's coins): old coins', the dead's lairs' (part outdraw's, as the first is drawn, 2026-10-29) */
unsigned char s_old_mint (void)
{
    unsigned char k = ost.hsn < TSTRATA ? ost.hsn : TSTRATA - 1, era, n;

    hub_map (THEME_BANK);
    if ((era = THEME->layer[k][0].era) != 0 && THEME->era[era - 1].end != EN_HELD) {
        for (n = THEME->nmints, k = 0; k < n; ++k) {
            if (THEME->mint[k].era == era) {
                return k + 1;
            }
        }
    }
    return 0;
}

/* Body bd dead (wfight.c's died: its remains, body, put down where it fell, or 0 none): its things on it (worn, hung
** from it: on its body, what's in them with them), what it held let fall where it lies; its own no longer (the
** body's, the floor's: anyone's to take).  Part den_limbs's (part den_things's till 2026-10-30, its room) */
void __fastcall__ s_den_strip (unsigned body)
{
    unsigned i;
    unsigned char f;

    for (i = 0; bd.did && (i = items (i, IN_DEN, 0)) != 0; ) {
        if ((ip->owner | ip->hide << 8) != bd.did) {
            continue;
        }
        f = ip->flags;
        ip->owner = ip->hide = 0;
        ip->flags = f & ~(I_HELD | I_WORN | I_LOOT);
        if ((f & I_HELD) || !body) {
            ip->where = IW_SQUARE;
            ip->sn = bd.sn;
            ip->x = bd.x;
            ip->y = bd.y;
        } else {
            ip->where = IW_ITEM;
            ip->x = body;
        }
    }
    hub_map (0);
}

/* Its weapon let fall still lying in its reach (its square or beside it), a hand to be had for it (B5, the one hands
** rule's plan, part den_acts's den_free: OPEN.md's H1, one12's): 1, to take it up (its turn); gone (taken, moved off),
** or no hand for it (another weapon handed it in a fight, kept), forgotten: anyone's, its mind's to take as any thing */
unsigned char s_den_reach (void)
{
    unsigned i = bd.dropped & ~DR_OWN;
    struct item* p = item_at (i);

    if (p->kind == bd.arm && p->where == IW_SQUARE && p->sn == bd.sn && (unsigned) (p->x - bd.x + 1) <= 2 &&
        (unsigned) (p->y - bd.y + 1) <= 2 && (!(bd.dropped & DR_OWN) || den_free (i, GR_PLAN))) {
        hub_map (0);
        return 1;
    }
    hub_map (0);
    bd.arm = 0;
    return 0;
}

#pragma code-name (pop)
#pragma rodata-name (pop)

void den_equip (void);
#pragma code-name (push, "SW_den_drop_CODE")    /* (Part den_things's room, 2026-11-03) */
#pragma rodata-name (push, "SW_den_drop_RODATA")
#pragma bss-name (push, "SW_den_drop_RODATA")
/* Its weapon on the floor (dword's kind: none of that name, nothing), beside it or where it stands (a d10: 1-6 the
** square that way, if it's open floor), kept as its (bd's arm, dropped), told (E_BEAT's WB_DROP, its kind, its b the
** body's: the denizens' ring, after the blow's words), the world to look about again.  A weapon of its own in its hand
** (the outfits' gear) that thing (dropped | DR_OWN), the referee told it's gone from its hand */
void __fastcall__ s_den_drop (unsigned char den_brk)   /* (Broken as it's let fall: 1 its weapon, 2 its shield) */
{
    static const unsigned char way[6] = { H_N, H_NE, H_SE, H_S, H_SW, H_NW };
    unsigned char k, d;
    unsigned x = bd.x, y = bd.y, i;
    unsigned char* q;

    for (i = 0; bd.did && (i = items (i, IN_DEN, 0)) != 0; ) {   /* (Its own weapon in hand; or broken, its shield) */
        if ((ip->owner | ip->hide << 8) == bd.did && (ip->flags & I_HELD)) {
            k = ip->kind;
            hub_map (KIND_BANK);
            if (CATALOGUE[k].craft == AP_WEAPON && (CATALOGUE[k].flags & (K_HAND | K_WEAR)) == (den_brk == 2 ? K_HAND | K_WEAR : K_HAND)) {
                break;
            }
        }
    }
    hub_map (KIND_BANK);
    for (k = 1; k < NKINDS && strcmp (CATALOGUE[k].name, dword); ++k) {
    }
    hub_map (0);
    if (i) {
        k = item_at (i)->kind;
        hub_map (0);
    } else if (k >= NKINDS) {
        return;
    }
    wkey (WD_DROP, bd.did);                     /* (Its dice its own: the denizen's, the moment's) */
    if ((d = 1 + wroll (10)) <= 6) {           /* (dice (1, 10)'s) */
        d = way[d - 1];
        q = at (bd.sn, x + head_x[d], y + head_y[d]);
        if (q && (TILE (*q) == T_FLOOR || TILE (*q) == T_CORR || TILE (*q) == T_STEPS)) {
            x += head_x[d];
            y += head_y[d];
        }
    }
    if (i) {                                    /* (Its own: that thing on the floor, its chunk's things in the store) */
        it_need (bd.sn, (x - STRATUM (bd.sn).x0) >> CW_BITS, (y - STRATUM (bd.sn).y0) >> CW_BITS);
        ip = item_at (i);
        ip->where = IW_SQUARE;
        ip->sn = bd.sn;
        ip->x = x;
        ip->y = y;
        ip->owner = ip->hide = 0;
        ip->flags &= ~I_HELD;
        if (den_brk) {
            ip->kind = KI_WRECK;                /* (Its pieces where it fell: its kind no more bd.arm, not taken up again) */
        }
        hub_map (0);
        bd.dropped = i | DR_OWN;
        bd.arm = k;
    } else if ((bd.dropped = lay_body (k, bd.sn, x, y)) != 0) {
        bd.arm = k;
    } else {
        return;
    }
    limb_news ((den_brk ? WB_BROKE : WB_DROP) | (unsigned) k << 8, bk + 1);
    den_saw = 1;
    if (i) {
        den_eq_all = 1;                         /* (Told, though it was the last it had) */
        den_equip ();
    }
}

#pragma bss-name (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part den_things: the denizens' things (the outfits' gear, 2026-10-27), and a weapon let fall and taken up again (part
** 51's once: its room) */
#pragma code-name (push, "SW_den_things_CODE")
#pragma rodata-name (push, "SW_den_things_RODATA")

/* ---- The denizens' things (the outfits' gear, 2026-10-27: DENIZENS.md's gear; items.h's IW_DEN): made as a lair's
** placed (I_KIT's, the world's draw), filed at its lair's home, the actor's while it is one (its did: the hub's), told
** the referee as it comes near and as they change (RS_EQUIP's, the actor's), a weapon drawn from its belt before it
** strikes, on its body as it dies.  Their data the image's (each of these calls no part after it sets it: zeros each
** time it's copied in) */
#pragma bss-name (push, "SW_den_things_RODATA")


static struct kind dk;                          /* (A thing's kind, copied out) */
static unsigned ki;                             /* (Its thing at hand, kit_next's) */

/* Kind k's record copied out (dk) */
static void __fastcall__ dkind (unsigned char k)
{
    hub_map (KIND_BANK);
    memcpy (&dk, CATALOGUE + (k < NKINDS ? k : 0), sizeof dk);
}

/* Body bd's next thing of its own after i (worn, held, hung from it: IW_DEN, its number its did), ip its record: 0 none
** (none of its own: a beast, dq0 -K's) */
static unsigned __fastcall__ kit_next (unsigned i)
{
    if (bd.did) {
        while ((i = items (i, IN_DEN, 0)) != 0) {
            if ((ip->owner | ip->hide << 8) == bd.did) {
                return i;
            }
        }
    }
    return 0;
}

/* A weapon to strike with (dk its kind's: a weapon's craft, held in a hand, not worn: not a shield, not a bow) */
static unsigned char weapon (void)
{
    return dk.craft == AP_WEAPON && (dk.flags & (K_HAND | K_WEAR)) == K_HAND;
}

/* The hand a thing of its own is held in (dk its kind's): two-handed both, a shield or a light the left, else the
** right (items.h's IW_DEN) */
static unsigned char hand (void)
{
    return dk.flags & K_TWO ? IH_BOTH : (dk.flags & K_LIGHT) || (dk.craft == AP_WEAPON && (dk.flags & K_WEAR)) ?
        IH_LEFT : IH_RIGHT;
}

/* Thing i (ip) made body bd's own again: filed at its lair's home (IW_DEN), held if held is 1 */
static void __fastcall__ filed (unsigned i, unsigned char held)
{
    struct item* p = item_at (i);

    p->where = IW_DEN;
    p->sn = bd.hsn;
    p->x = bd.hx;
    p->y = bd.hy;
    p->owner = bd.did;
    p->hide = bd.did >> 8;
    if (held) {
        p->flags |= I_HELD;
    }
    hub_map (0);
}

/* Kind k a thing to throw (held, 1 in hand): 2 one made to be thrown (a taburi, a shorkana), 1 a dagger, a knife, a
** spear, a hatchet, an axe in hand (thrown if another weapon's kept), 0 neither (wshoot.c's to_throw's rule) */
static unsigned char __fastcall__ throwing (unsigned char k, unsigned char held)
{
    return k == KI_TABURI || k == KI_SHORKANA ? 2 : held && (k == KI_DAGGER || k == KI_KNIFE || k == KI_SPEAR ||
        k == KI_HATCHET || k == KI_AXE);
}

/* What body bd holds and wears told the referee (RS_EQUIP 2, the actor's: the keys of its things held and worn, each
** after its mark, < the left hand, > the right, * both, + worn, with its quality after it, as the character's), if it
** has things of its own (else the bestiary's, as before) */
void s_den_equip (void)
{
    static const char hmark[4] = " <>*";
    static char wb[12];
    static unsigned char f, n, h, k, ag, nw, th;
    static unsigned i;
    static struct item* q;
    struct req* r;

    hub_map (0);
    HUB->slot[SLOT_WORLD].text[0] = 0;
    ag = nw = th = 0;                           /* (The hub's agear as it was till it's made: none seen half made) */
    if (!(ki = kit_next (0)) && (!den_eq_all || !bd.did)) {   /* (Its first: ip its record, its bank in the window;
                                                **   none, and none of its own ever (a beast's), the
                                                **   bestiary's, untold) */
        den_eq_all = 0;
        hub_map (0);
        HUB->agear[bk] = AG_KNOWN;
        return;
    }
    den_eq_all = 0;                             /* (Its last let go of: its hands told empty, 2026-11-20) */
    for (; ki; ki = kit_next (ki)) {
        f = ip->flags;
        n = ip->quality;
        dkind (k = ip->kind);
        if ((unsigned char) (k - KI_SLING) <= KI_CROSSBOW - KI_SLING) {
            ag |= AG_SHOOTS;                    /* (A launcher: its mind's to shoot, slice 4.7's) */
        }
        ag |= k == KI_PICK ? AG_PICK : k == KI_SHOVEL || k == KI_SPADE || k == KI_MATTOCK ? AG_SPADE : 0;  /* (A tunneller's tools: its mind's to dig,
                                                **   slice 4.11's) */
        if (weapon ()) {                        /* (A weapon held, or one it put up: wshoot.c's to_throw's count, its
                                                **   things to throw, 2026-10-30) */
            ++nw;
            th |= throwing (k, f & I_HELD);
        }
        if ((f & (I_HELD | I_WORN)) && weapon ()) {     /* (How it looks: armed, armoured, the hub's agear) */
            ag |= AG_ARMED;
        } else if ((f & (I_WORN | I_HIDDEN)) == I_WORN && dk.craft == AP_ARMOUR) {
            ag |= AG_ARMOUR | ((dk.mat == MT_IRON || dk.mat == MT_STEEL) && dk.bulk >= 8 ? AG_MAIL : 0);
        }
        if (!dk.tool[0] || !(f & (I_HELD | I_WORN))) {
            continue;
        }
        h = hand ();
        memcpy (wb + 1, dk.tool, sizeof dk.tool);
        wb[0] = f & I_HELD ? hmark[h] : '+';
        k = strlen (wb);
        wb[k] = '0' + n;
        wb[k + 1] = ip->wear < 32 ? 0 : ip->wear >= 128 ? 'D' : 'E';   /* (Dulled, dull: the referee's, a blow's edge) */
        wb[k + 2] = 0;
        hub_map (0);
        r = &HUB->slot[SLOT_WORLD];
        if (strlen (r->text) < REQ_TEXT - sizeof wb) {
            strcat (r->text, wb);
        }
    }
    for (i = 0; (!(ag & AG_ARMED) || (th == 1 && nw < 2)) && (i = items (i, IN_ITEM, 0)) != 0; ) {
        k = ip->kind;                           /* (A weapon at its belt, in its carrier there or hung from it: looked
                                                **   for till it's armed, or, a thing to throw in hand, till another
                                                **   weapon's found; not every thing in the store each time, the
                                                **   answers' time on the denizens' path, 2026-10-30) */
        if ((q = item_at (ip->x))->where == IW_ITEM) {
            q = item_at (q->x);
        }
        if (q->where == IW_DEN && (q->owner | q->hide << 8) == bd.did) {
            dkind (k);
            if (weapon ()) {
                ag |= AG_ARMED;
                ++nw;
                th |= throwing (k, 0);
            }
            if ((unsigned char) (k - KI_SLING) <= KI_CROSSBOW - KI_SLING) {
                ag |= AG_SHOOTS;                /* (A sling at its belt) */
            }
        }
    }
    if ((th & 2) || (th && nw > 1)) {
        ag |= AG_SHOOTS;                        /* (A thing to throw: its mind's to throw it, as a shot, wshoot.c's
                                                **   to_throw's, 2026-10-30) */
    }
    den_lsum (1);                               /* (Its lights, as its things are now: the hub's alight) */
    hub_map (0);
    HUB->agear[bk] = ag | AG_KNOWN;             /* (Made: the minds may read it now) */
    r = &HUB->slot[SLOT_WORLD];
    r->kind = RS_EQUIP;
    r->actor = bk + 1;
    RS_EQUIP_HOW (*r) = 2;
    RS_EQUIP_LOAD (*r) = RS_EQUIP_HELD (*r) = 0;
    hub_ask (SLOT_WORLD)->state = REQ_FREE;
}

/* Body bd come into the world's keeping (I_ENTER's, m: part den_bodies's, its body's from its record): on its feet, walking,
** its legs the referee's; its things in the store (its lair's home's chunk read in, if it's out: an actor far from
** home), the referee told them */
void den_keep (void);                           /* (Part world_keep's: wgame.c) */
void __fastcall__ s_den_enter (const struct msg* m)
{
    unsigned char eq;

    bd.state = 1;
    bd.sn = I_ENTER_SN (*m);
    bd.x = I_ENTER_X (*m);
    bd.y = I_ENTER_Y (*m);
    bd.ready = I_ENTER_READY (*m);
    den_came ();
    bd.step = I_ENTER_STEP (*m);
    bd.pos = bd.doing == DO_DOWN ? POS_PRONE : POS_STANDING;   /* (Senseless still, as it was left: lying there) */
    bd.gait = GA_WALK;
    bd.move = I_ENTER_LEGS (*m);
    bd.arm = 0;
    eq = 1 << bk;
    bleeds = I_ENTER_BLEEDING (*m) ? bleeds | eq : bleeds & ~eq;
    poisoned = I_ENTER_POISONED (*m) ? poisoned | eq : poisoned & ~eq;    /* (A toxin in it: its course asked each
                                                **   minute, one15b's) */
    tox_dead &= ~eq;
    daff[bk + 1] = 0;                               /* (Its want and its rations begun the referee's, put in the UI bank as
                                                **   it's enlisted: the minds', one19's) */
    DLIGHT[bk] = 0;                             /* (Its lights none till its things are told: s_den_lsum's) */
    dlit[bk] = 0;
    HUB->dig_t[bk] = HUB->dtask[bk].verb = 0;   /* (Its entry's, the world's, its last actor's no longer: its mind told
                                                **   nothing seen, eaten nor begun, no long task) */
    eq = bd.did && !(bd.did & DID_BEAST) && !(HUB->gear & GE_OLD);   /* (dq0 -K's: none of their own; a beast's none
                                                **   made, its home not read in for them) */
    HUB->agear[bk] = eq ? 0 : AG_KNOWN;         /* (Its things as its gear makes them, a beast's none: GAME-CRITIQUE.md's
                                                **   3.5, 2026-11-17; not known till they're made, the minds wait for
                                                **   it, AG_KNOWN: none to make, known at once) */
    if (dkeep_n && bd.did) {
        den_keep ();                            /* (Its long task as a game carried on kept it: on, its end at its time:
                                                **   part world_keep's, wgame.c; one2's, Ti3) */
    }
    if (eq) {
        it_need (bd.hsn, (bd.hx - STRATUM (bd.hsn).x0) >> CW_BITS, (bd.hy - STRATUM (bd.hsn).y0) >> CW_BITS);
        s_den_equip ();
    }
    if (at (bd.sn, bd.x, bd.y) && C->air) {
        wade ((unsigned) (bk + 1) << 8);        /* (Come in a chunk with a pocket of bad air: the air it breathes where
                                                **   it stands, as a step's (part water's), every body's, step 12's) */
    }
    hub_map (0);
}

/* Body bd about to strike, its hands empty of a weapon (a denizen at its ease keeps its sheathed, or hung from its
** belt, DENIZENS.md's gear): the best on its belt (in a carrier hung there, or hung there itself: the worthiest) drawn
** into its main hand, its round's (the book's grope; the caller's time), told (WB_DRAWS, its kind), the referee told:
** 1; a weapon in one hand, a shield slung on its back taken in the other, its round's the same (WB_READIES,
** 2026-10-29): 1; else 0 (a weapon in hand and its shield too, or none, its own let fall, none on its belt, no things
** of its own).  A weapon it put up (on it, not in hand: a spear slung as it took its bow) the first drawn.  Want not 0
** (2026-10-30: wshoot.c's, a launcher or a thing to throw): a thing of its own of that kind taken in hand from its back,
** its belt, its carrier, its round's; told (WB_READIES a launcher, WB_DRAWS a thing to throw), the referee told: 1; none
** of that kind, 0.  Each into the hands it wants by the one hands rule (B5, part den_acts's den_free: what's in that
** hand put by, a light lit and a drawn weapon or a shield in a fight kept; none to be had, 0: OPEN.md's H1, one12's,
** a shield readied with a blade in each hand before) */
unsigned char __fastcall__ s_den_draws (unsigned char want)
{
    static unsigned i, best, top;
    static struct item* p;
    static unsigned char k, w;
    unsigned b;
    unsigned char r, g;

    w = want;
    if ((bd.arm && (bd.dropped & DR_OWN)) || !kit_next (0)) {    /* (Its own let fall: it takes that up again, its turn: RS_REARM) */
        return 0;
    }
    if (w) {
        goto take;
    }
    for (ki = 0; (ki = kit_next (ki)) != 0; ) {
        if (ip->flags & I_HELD) {
            dkind (ip->kind);
            if (weapon ()) {
                break;
            }
        }
    }
    if (ki) {                                   /* (A weapon in hand, in one: a shield slung on its back taken in its
                                                **   other hand, its round's; told, WB_READIES, 2026-10-29) */
        if (dk.flags & K_TWO) {
            return 0;
        }
        for (best = 0, i = 0; (i = kit_next (i)) != 0; ) {
            k = ip->flags;
            dkind (ip->kind);
            if (dk.craft == AP_WEAPON && (dk.flags & (K_WEAR | K_TWO)) == K_WEAR) {
                if (k & I_HELD) {
                    return 0;                   /* (In hand already) */
                }
                if ((k & (I_WORN | I_HIDDEN)) == I_WORN) {
                    best = i;
                }
            }
        }
        r = WB_READIES;
    } else {
take:
        for (best = 0, ki = 0; (ki = kit_next (ki)) != 0; ) {
            if ((ip->flags & (I_HELD | I_WORN | I_HIDDEN)) == I_WORN) {
                dkind (k = ip->kind);           /* (On it, not in hand: slung, put up) */
                if (w ? k == w : weapon ()) {
                    best = ki;
                }
            }
        }
        for (top = 0, i = 0; !best && (i = items (i, IN_ITEM, 0)) != 0; ) {
            k = ip->kind;
            p = item_at (ip->x);                /* (What it's in: the belt, or a carrier on it) */
            if (p->where == IW_ITEM) {
                p = item_at (p->x);
            }
            if (p->where != IW_DEN || (p->owner | p->hide << 8) != bd.did || !(p->flags & I_WORN)) {
                continue;
            }
            dkind (k);
            if (w ? k == w : weapon () && dk.value >= top) {
                top = dk.value;
                best = i;
            }
        }
        r = w && (unsigned char) (item_at (best)->kind - KI_SLING) <= KI_CROSSBOW - KI_SLING ? WB_READIES : WB_DRAWS;
    }
    if (!(b = best) || !den_free (b, 0)) {
        hub_map (0);
        return 0;                               /* (None; or no hand to be had for it: nothing done) */
    }
    p = item_at (b);                            /* (The part's own data its image's again, den_free's part come and
                                                **   gone: b and r the C stack's) */
    k = p->kind;
    if (dfight && !w) {                         /* (Engaged: drawn a grope, the book's, every actor's (HOUSE.md's grope, the
                                                **   character's s_fumble_try; one16b's): failed, its round wasted, nothing
                                                **   drawn.  Its kind the C stack's: a part called) */
        g = k;
        if (!G_OK (act_test (bk + 1, P_GROPE, 0))) {
            limb_news (WB_FUMBLES | (unsigned) g << 8, bk + 1);
            return 1;
        }
        p = item_at (b);
        k = g;
    }
    if (p->where == IW_ITEM) {
        filed (b, 1);
    } else {
        p->flags = (p->flags & ~I_WORN) | I_HELD;
        hub_map (0);
    }
    limb_news (r | (unsigned) k << 8, bk + 1);
    s_den_equip ();
    return 1;
}

#pragma bss-name (pop)

/* Its weapon taken up again (its turn: the referee's O_REARM, asked for only with a hand to be had: s_den_reach's): its
** hand made free (B5, part den_acts's den_free, the one hands rule: OPEN.md's H1, one12's; none after all, left where it
** lies, anyone's), gone from the floor (its record free; its own, in its hand again, the referee told), told (WB_PICKS,
** its kind), the world to look about again */
void s_den_took (void)
{
    unsigned char k = bd.arm, own = bd.dropped >> 8 & DR_OWN >> 8;


    if (own) {
        if (!den_free (bd.dropped & ~DR_OWN, 0)) {
            bd.arm = 0;
            return;
        }
        filed (bd.dropped & ~DR_OWN, 1);
    } else {
        item_at (bd.dropped)->kind = 0;
        hub_map (0);
    }
    limb_news (WB_PICKS | (unsigned) k << 8, bk + 1);
    bd.arm = 0;
    den_saw = 1;
    if (own) {
        s_den_equip ();
    }
}

/* ---- An actor's lights (the one-path plan's lights, 2026-11-23: wlink.c's, part den_lights, its own lights lit, put out) */

/* Thing i's way up to whoever has it: body bd's own (worn, held, hung from it, or in what it carries), 1; and in a
** carrier not a belt (its pack, a sack), 2 (wlink.c's the same) */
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

/* Body bd's lights into the hub's alight (its carried light's reach, the brightest lit one it carries: in a hand, worn,
** hung from its belt; AL_KIT a light of its own it could light, not spent; AL_NOFIRE kept, unless nf), and dlit (its
** things told the referee, s_den_equip's; a light lit, put out, burnt out, wlink.c's) */
void __fastcall__ s_den_lsum (unsigned char nf)
{
    unsigned i;
    unsigned char r = 0, kit = 0, w, f, k, l;
    struct item* p;

    if (bd.did) {
        for (i = 0; (i = items (i, IN_DEN | IN_ITEM, 0)) != 0; ) {
            f = ip->flags;
            k = ip->kind;
            hub_map (KIND_BANK);
            l = CATALOGUE[k].light;
            if (!(CATALOGUE[k].flags & K_LIGHT) || !(w = bd_own (i))) {
                continue;
            }
            if (!(f & I_LIT)) {
                p = item_at (i);
                kit |= !p->id || p->fuel || !burn_of (k);   /* (Not spent: a lantern dry, a torch burnt out) */
            } else if (w == 1 && l > r) {
                r = l;
            }
        }
    }
    hub_map (0);
    DLIGHT[bk] = (r > AL_REACH ? AL_REACH : r) | (kit ? AL_KIT : 0) | (nf ? 0 : DLIGHT[bk] & AL_NOFIRE);
    dlit[bk] = r;
}

#pragma code-name (pop)
#pragma rodata-name (pop)
