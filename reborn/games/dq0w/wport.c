/*
** wport.c - (dq0w) one path for every actor (Phase 3C, 2026-11-02: DUNGEON.md's one path for every actor; DECISIONS.md's
** the command interpreter's common structure, the user's of 2026-11-02): a denizen's mind posts the character's own
** intents (I_PORTAL: a its PA_*, w1 w2 the door's square; I_TAKE), and the world carries them out by the character's
** code.  A door worked by body bd (wbody.c's part den_bodies calls it, the body copied out): the work's parts the character's
** (wdoor.c's doors, wblow.c's blows: work.h's wk, its who the actor's), the character's own work kept round it (a
** battering under way, its blows' count), the referee asked of the actor (its sheet), nothing told the UI by the parts
** but its outcome (wk.out, or an opening's wk.open): a portcullis's and a battering's told here as the denizens' event
** (E_PORTAL:den's PO_RAISED ...: seen, by its name; heard, a crash); a door's by wdoor.c itself, every actor's alike (the act
** table's rows, acts.h's act_noise: the one-path plan's stage 1, 2026-11-19).  The timed work as wdig.c's: forcing
** begun (its strain heard, the body busy its ten seconds) and made as its mind posts it again (t 1), the test then; a
** battering a blow a post (t the blows so far, a dozen at most: its mind's).  A denizen opens and shuts doors (not
** windows, nor portcullises: the house's, as yet), lifts and sets a bar on its side, unlocks and locks one with its
** key, forces and batters one; it never springs a door's trap (the house's, for review), nor picks a lock.
**
** And the doors' keys, every actor's (HOUSE.md's keys that fit): a locked door's key fits it alone (DOOR_KEY, its
** stratum and square in the key's size and thick); each locked door of a lair's chunk has one, made with the lair's
** own things (I_KIT's KT_LAIR, with its first denizen: the key its own, on it); door_key looks for one on the work's
** actor (the character, or body bd).
**
** All of it swapped part den_doors's (../dq0/swap.inc: dq0w.cfg's SW_den_doors), called through its stubs (bank.s's).
*/

#include <stddef.h>
#include <string.h>
#include <hydra.h>
#include "../dq0/hub.h"
#include "hub0.h"
#include "world.h"
#include "work.h"
#include "wbody.h"
#include "things.h"
#include "acts.h"

#pragma local-strings (on)
unsigned char __fastcall__ handout (const struct msg* m);   /* (Part empty's: wempty.c, every actor's) */
unsigned __fastcall__ den_lvl (unsigned c, unsigned char from);   /* (Part den_acts's: a reach's time, every actor's) */
#pragma code-name ("SW_den_doors_CODE")
#pragma rodata-name ("SW_den_doors_RODATA")             /* (No data of its own: its locals on the C stack, as it calls other
                                                **   parts, which copy this one in again after) */

#define FORCE_T         100                     /* (Forcing's ten seconds: wdoor.c's) */
#define KEYS_MAX        2                       /* (A lair's doors' keys, at most) */


/* A thing of kind k carried by actor who (0 the character: on it, or in what it carries, on_pc's; else body bd: its
** own, held or in what it carries, IW_DEN at the last): a key only if it fits lock id (its size and thick: a thing's
** its id; 0 the work's door's, DOOR_KEY of wk's sn, px, py; 0xFFFF any key, the lid deed's "none fits").  Its number, or 0.  Every actor's tools by one rule (a door's key, a lid's, lockpicks:
** the one-path plan's stage 2, closures, 2026-11-21; a door's key, s_door_key, and den_pry's own loop, a lid's, before;
** an actor's door key then only held, not in its pouch); the hub's header in the window after */
#pragma code-name (push, "SW_lid_CODE")         /* (The one senders': part lid's, the lid deed's, one7's; part robbery's, part
                                                **   den_doors's room, before) */
#pragma rodata-name (push, "SW_lid_RODATA")
unsigned __fastcall__ s_tool_of (unsigned char who, unsigned char k, unsigned id)
{
    unsigned i;
    unsigned char r = 0;

    if (!id) {
        id = DOOR_KEY (wk.sn, wk.px, wk.py);
    }
    for (i = 0; !r && (i = items (i, IN_ACTOR | IN_ITEM | IN_DEN, 0)) != 0; ) {
        if (ip->kind != k || (k == KI_KEY && id != 0xFFFF && (ip->size | ip->thick << 8) != id)) {
            continue;
        }
        r = t_holder (i) == TO_KEY (who);       /* (Its own, however deep: tprim.c's) */
    }
    hub_map (0);
    return r ? i : 0;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

static unsigned __fastcall__ apart (int ax, int ay)
{
    if (ax < 0) {
        ax = -ax;
    }
    if (ay < 0) {
        ay = -ay;
    }
    return ax > ay ? ax : ay;
}

/* Body bd's widest bar to hand (one it carries, or one lying within its reach: its square or beside it, the take
** rule's), not one in a door's brackets: its width, 0 none (the character's own rule, things.c's bar_hand: carried or
** in reach, the widest).  put: that one set in the door's brackets, on bd's square (beside the door, its bar's side:
** IW_PORTAL, as the character's is).  A denizen's bar, the act audit's G-5, 2026-11-21; the hub's header in the window
** after */
static unsigned char __fastcall__ den_bar (unsigned char put)
{
    unsigned i, j, best = 0;
    unsigned char w = 0;

    for (i = 0; (i = items (i, IN_SQUARE | IN_ITEM | IN_DEN, 0)) != 0; ) {
        if (ip->kind != KI_BAR || (ip->size & 15) <= w) {
            continue;
        }
        if ((j = t_holder (i)) == bd.did || (j == T_NONE && ip->sn == bd.sn && apart (ip->x - bd.x, ip->y - bd.y) <= 1)) {   /* (Its
                                                **   own, or lying within its reach: ip its holder's, t_holder's walk up) */
            best = i;
            w = item_at (i)->size & 15;
        }
    }
    if (put && best) {
        ip = item_at (best);
        ip->where = IW_PORTAL;
        ip->sn = bd.sn;
        ip->x = bd.x;
        ip->y = bd.y;
        ip->flags &= ~(I_HELD | I_WORN | I_HIDDEN);
    }
    hub_map (0);
    return w;
}

/* Body bd did what, how loud (its low six bits): told at square x, y (the dug one, a door's, or its own), whether the
** character sees it now (the senses' marks: that square's; DT_SEEN, a dug square as it was seen, before it changed;
** DT_DOOR, a door's work, the body's own square's too), what lies between (E_DEN's x[3]: the rock carries a pick's knock,
** whatever the air does, a square of wall for each four between them, the house's; from the body, or a door's work's
** from the door); the hub's header in the window after.  What it did: an E_DEN's DE_* (a sound, or an act the
** character's same act has no event of the one set for), or DEN_TOLD's (hub.h's) an act of the one set's, every
** actor's (step 11's (c), one20f): a door, a portcullis or a window worked its E_PORTAL, a timed work begun its E_TASK
** TE_BEGUN, a dig its E_DIG, the character's own outcome, each its den form (msgs.def's), in E_DEN's witness frame.  The
** one sender of a denizen's door work and a tunneller's and a builder's (wdig.c's, part den_dig's, through its stub: each
** its own copy before, 2026-11-11, narration as data's stage 3; here, not part den_dig: its bank dq0w.rop's, read in only
** at ropes_in); its event on the C stack */
/* The one viewpoint (the character's, of body bd's act at square x, y, by loud's DT_*): seen, the low bit; how far
** between them (a square for each four, 15 at most) the bits above.  den_told's, every actor's act.  The body itself
** seen by beat_seen's rule, the senses' own rules of perception (an act at its own square, or a door's worked from
** beside it: hold round 4's P1); another square (a door's, a square dug or built) by its mark, T_VIS */
static unsigned char __fastcall__ pov (unsigned x, unsigned y, unsigned char loud)
{
    unsigned char* p;
    unsigned e;
    unsigned char s, own;

    e = loud & DT_DOOR ? apart (x - bpx, y - bpy) >> 2 : apart (bd.x - bpx, bd.y - bpy) >> 2;
    own = x == bd.x && y == bd.y;
    p = at (bd.sn, x, y);
    s = (!own && p && (*p & T_VIS)) || (loud & DT_SEEN);
    if (own || (loud & DT_DOOR)) {
        s |= beat_seen (bk + 1) == 1;
    }
    return s | (e > 15 ? 15 : e) << 1;
}

unsigned char den_xs = 1;                       /* (wbody.h's) */
unsigned char den_out;                          /* (wbody.h's) */

void __fastcall__ s_den_told (unsigned what, unsigned char loud, unsigned x, unsigned y)
{
    struct msg m;
    unsigned char s, k = what >> 8;

    E_DEN_SX (m) = x;
    E_DEN_SY (m) = y;
    s = pov (x, y, loud);
    E_DEN_BETWEEN (m) = s >> 1;
    E_DEN_SEEN (m) = (s & den_xs & 1) | (den_xs & ~1);   /* (A fight's, a disengage's: its foe, its own bits; the foe
                                                **   unseen, not seen: one16b's) */
    den_xs = 1;
    m.who = bk + 1;
    m.kind = E_DEN;
    E_DEN_DKIND (m) = bd.kind;
    if (k) {                                    /* (An act of the one set's: its den form, its outcome in E_DEN's kind's
                                                **   place, its a E_TASK:den's lt, E_PORTAL:den's shutters) */
        m.kind = k & DEN_TASK ? E_TASK : k & ~DEN_W;
        E_DEN_DKIND (m) = what;
        what = k & DEN_TASK ? k & ~DEN_TASK : (k & DEN_W) != 0;
    }
    E_DEN_DE (m) = what;
    E_DEN_LOUD (m) = loud & ~(DT_SEEN | DT_DOOR);
    E_DEN_SN (m) = bd.sn;
    hub_map (0);
    m.t = HUB->now;
    hub_devent (&m);
}

/* Anyone but body bk on square x, y: the character, where its move ends, another body (wbody.c's) */
static unsigned char __fastcall__ taken (unsigned x, unsigned y)
{
    struct actor* q = HUB->actor;
    unsigned char k;

    hub_map (0);
    if ((x == bpx && y == bpy) || (x == HUB->pc_tx && y == HUB->pc_ty)) {
        return 1;
    }
    for (k = 0; k < NACTORS; ++k, ++q) {
        if (k != bk && q->state && q->x == x && q->y == y) {
            return 1;
        }
    }
    return 0;
}

static void __fastcall__ den_portal (const struct msg* m);
void __fastcall__ door_keys (const struct msg* m);    /* (Part robbery's, below: s_door_keys) */

/* Body bd's rarer intents (part den_bodies's room): up or down a flight to stratum x[2] (I_CLIMB: part flight's, every actor's,
** the one-path plan's, 2026-11-23); none within its reach, an ally come along with the character, beside it at w1 w2
** (a shaft's climb, a rope's, a fall: not yet any actor's); a light of its own lit or put out (I_LIGHT: part den_lights's);
** a robbery, a round's work (I_ROB); its door work (I_PORTAL); a lair's doors' keys (I_KIT's KT_LAIR, part den_limbs's: no
** body) */
void __fastcall__ s_den_more (const struct msg* m)
{
    if (m->kind == I_TREAD) {
        swim_still (SS_DEN);                    /* (Made for the surface, under water: its swim tested now, the
                                                **   character's tread, part water's: step 12's) */
        bd.ready += 10;
    } else if (m->kind == I_LIGHT) {
        den_light (m);
    } else if (m->kind == I_CLIMB) {
        den_flight (m);                         /* (Part flight's: wflight.c) */
    } else if (m->kind == I_ROB || m->kind >= I_FETCH) {
        hub_map (0);
        if (m->kind >= I_EAT) {
            feed_act (m);                       /* (Its meal, its drink: part feed's, every eater's, one18's) */
        } else if (m->kind >= I_EMPTY) {
            handout (m);                        /* (Its thing's things put out, a thing put down on a square, its things
                                                **   handled: the character's own code, wempty.c's, wthings.c's; part
                                                **   14's till 2026-11-23, its room) */
        } else if (m->kind >= I_DROP) {
            den_take (m);                       /* (The things' rest, by the character's rules, their own time: part take_rule's) */
        } else {
            den_rob (m);                        /* (A robbery, judged and its round spent there, every robber's and every
                                                **   victim's (one17's); an errand its act's own, the act table's rows:
                                                **   wfetch.c's, the one-path plan's stage 2, 2026-11-23) */
        }
    } else if (m->kind == I_KIT) {
        door_keys (m);
    } else if (m->kind == I_TAKE) {
        den_take (m);                           /* (A thing taken up by the take rule: part errands's) */
    } else if (m->kind == I_RISE) {             /* (Its position, its mind's: lain down to sleep a moment's; up, the
                                                **   Rise's round, wlimbs.c's den_legs: 2026-11-02) */
        if (I_RISE_POS (*m) & POS_HIDE) {
            hid_op (HO_DEN | (I_RISE_POS (*m) & 7));   /* (Hiding oneself: part hide_self's) */
        } else if (I_RISE_POS (*m) != POS_STANDING) {
            if (I_RISE_POS (*m) == POS_PRONE && dlit[bk]) {
                den_lights (DL_DOUSE);          /* (Lain down to sleep: a rest puts a burning light out first, every
                                                **   actor's, the user's, 2026-11-17: part den_acts's) */
            }
            bd.pos = I_RISE_POS (*m);
            bd.ready += 10;
        } else if (bd.pos) {
            den_legs ();
        }
    } else {
        den_portal (m);
    }
}

/* Body bd's door work (its intent, m: I_PORTAL's a PA_*, w1 w2 the door's square, beside it, the four ways; t's low
** bit its long task's end, the world's: wbody.c's den_tasks, as it falls due): the one door deed, every actor's (the
** one-path plan's step 3, 2026-11-27): the character's routing, parts and rules (dq0w.c's work, d | WK_DEN), this its
** actor's slot alone (the hub's dtask: begun, its end, a battering's carry).  Timed work (a lock picked or turned by its
** key, a door forced, a portcullis raised, its bars bent, a pane worked out: the parts' wk.task) begun as the
** character's is, its long task its dtask, done by the world at its end, the test made then; a battering a blow at a
** time, its first at once, the next as the last's time is up, given up by the character's own rules (wblow.c's: a
** dozen, four that make no mark, the striker too hurt).  Refused, no act and no time, as the character's (Ti1): a door
** not beside it (out of reach: its mind walks it over first, Ac2), none there or hidden, or no hands for an act that
** wants them (the act table's hands, a beast's: B8; battering its body's own means).  Before, its own routing, the
** character's work kept round it (wk, pc_task's done, act.cut) and a flat ten tenths refused */
static void __fastcall__ den_portal (const struct msg* m)
{
    struct portal* q;
    unsigned char d, what = I_PORTAL_ACT (*m), o, was = 0, loud = 0, fin, n;
    unsigned de = 0;
    unsigned x = I_PORTAL_X (*m), y = I_PORTAL_Y (*m);

    hub_map (0);
    n = HUB->dtask[bk].at;
    if ((fin = I_PORTAL_STEP (*m) & 1) != 0 && (HUB->dtask[bk].verb != what + 1 ||
        (int) (HUB->dtask[bk].end - (unsigned) HUB->now) > 0)) {
        return;                                 /* (Its end, but none under way, or its time not up: the end the
                                                **   world's, at its time) */
    }
    HUB->dtask[bk].verb = 0;                    /* (Its long task, if it had one, done now, or begun again below) */
    for (d = 0; d < 4 && (bd.x + dir_x[d] != x || bd.y + dir_y[d] != y); ++d) {
    }
    if (d == 4 || what == PA_SEARCH || what == PA_DISARM || what == PA_CHECK || what == PA_THROUGH ||
        (bd.body != BD_TWO && what != PA_BREAK)) {
        return;                                 /* (Out of reach; a search's, a trap's, a climb's: their own deeds; no
                                                **   hands: refused, no time) */
    }
    if (at (bd.sn, x, y) && (q = portal_at (cx_, cy_)) != 0) {
        was = q->state;
    }
    wk.link = what == PA_BAR ? den_bar (0) : 0; /* (The widest bar to hand, its width: the character's own rule,
                                                **   things.c's bar_hand) */
    wk.plan = !fin;                             /* (Begun: its time, its strain heard, its test at its end; its end:
                                                **   the test made now, no time more but what came of it) */
    for (;;) {
        wk.n = DT_BLOWS (n);                    /* (A battering's carry, its slot's) */
        wk.was = n & DT_MARKED ? 0xFF : 0;
        wk.hb = 0;
        wk.hw = n & DT_STOPPED ? E_STOPPED : 0;
        if (work (what, x, y, d | WK_DEN)) {
            wk.who = wk.plan = 0;
            return;                             /* (No door there: refused, no time) */
        }
        if (wk.what != W_BLOW || !wk.plan) {
            break;
        }
        wk.plan = 0;                            /* (A battering begun: its first blow at once, as the character's comes
                                                **   as it's free) */
        n = 0;
    }
    wk.who = wk.plan = 0;                       /* (The work the character's again, its who 0: the world's other tests'
                                                **   actor, ask_w's, as wsearch.c's and wstep.c's leave it) */
    if (!fin && (wk.task == LT_PICK || wk.task == LT_KEY)) {
        wk.tt += den_lvl (tool_of (bk + 1, wk.task == LT_KEY ? KI_KEY : KI_LOCKPICKS, 0), 1);   /* (Its lockpicks, its
                                                **   key, got out first, their reach spent with the work, every actor's:
                                                **   the character's rs_for's, B5, one8's) */
    }
    hub_map (0);
    if (wk.what == W_BLOW) {
        de = DE_BATTERS;
        loud = 7;
        HUB->dtask[bk].at = d | wk.n << 2 | ((wk.pq.harm >> wk.hs & wk.hm) != wk.was ? DT_MARKED : 0) |
            (wk.hw & E_STOPPED ? DT_STOPPED : 0);
        wk.task = 1;                            /* (Its next blow as this one's time is up) */
    } else {
        if (wk.out == PO_REBARRED) {
            den_bar (1);                        /* (Its bar set in the door's brackets) */
        }
        hub_map (0);
        HUB->dtask[bk].at = d;
    }
    spend (bk + 1, wk.tt);                      /* (Its time, its tool's reach with it: a minute at most before, one8's) */
    hub_map (0);                                /* (The hub's header: the door's work leaves a chunk's bank in the window) */
    if (wk.task) {
        HUB->dtask[bk].verb = what + 1;         /* (Its long task: done at its time's end, the world's) */
        t_due (HUB->dtask[bk].end = (unsigned) HUB->now + (unsigned) wk.tt);
    }
    o = wk.open ? wk.open : wk.out;
    if (o == PO_BROKE_DOWN) {                   /* (A door's, a portcullis's, a window's work told by their parts,
                                                **   every actor's, by the act table's rows: 2026-11-19, a portcullis's
                                                **   and a window's 2026-11-21; a battering's here) */
        de = DEN_TOLD (E_PORTAL, PO_BROKE_DOWN);   /* (Told as the character's is: its E_PORTAL, step 11's (c)) */
        loud = 8;
    }
    if (at (bd.sn, x, y) && (q = portal_at (cx_, cy_)) != 0 && q->state != was) {
        den_saw = 1;                            /* (The world to look about again: what the door shows, or hides) */
    }
    if (de) {
        s_den_told (de, loud | DT_DOOR, x, y);    /* (Seen if the door or the body is: the one sender, above) */
    }
    hub_map (0);
}

/* The keys of a lair's locked doors (I_KIT's KT_LAIR: m's t its first denizen's number, w1 w2 its lair's home
** square, x[2] its stratum): each locked door of the home's chunk (a lock it can be locked by) a key (KEYS_MAX at
** most), that denizen's own (IW_DEN, filed at its home).  Each key after a look for a line in hand (ui_long's): given
** way, the keys made so far kept (kit_off's count, wbody.h's KO_KEY), the rest made as it's asked again; all made, kit_off's
** KO_KEYS (each some 400,000 cycles of the item store's, a climb's first letter's window as played, cmd2's, 2026-11-26) */
#pragma code-name (push, "SW_den_doors_CODE")   /* (Part den_doors's again, one7's: part robbery's room for the lid deed;
                                                **   its room, one1's, till then) */
#pragma rodata-name (push, "SW_den_doors_RODATA")
void __fastcall__ s_door_keys (const struct msg* m)
{
    unsigned px[KEYS_MAX], py[KEYS_MAX];
    struct portal* q;
    unsigned i, x0, y0, id;
    unsigned char n = 0, k;

    if (!at (I_KIT_SN (*m), I_KIT_X (*m), I_KIT_Y (*m))) {
        hub_map (0);
        kit_off = KO_KEYS;
        return;
    }
    x0 = I_KIT_X (*m) - cx_;                    /* (The chunk's first square) */
    y0 = I_KIT_Y (*m) - cy_;
    for (k = C->nportals, q = C->portal; k && n < KEYS_MAX; --k, ++q) {
        if (q->kind == PK_DOOR && (q->state & PS_LOCKED) && q->lock && !(q->state & PS_HIDDEN)) {
            px[n] = x0 + q->x;
            py[n++] = y0 + q->y;
        }
    }
    for (k = kit_off / KO_KEY; k < n; ++k) {
        if (ui_long ()) {
            return;                             /* (Given way: the keys so far kept, kit_off's) */
        }
        if (!(i = lay_body (KI_KEY, I_KIT_SN (*m), I_KIT_X (*m), I_KIT_Y (*m)))) {
            break;
        }
        ip = item_at (0);                       /* (Made its own, as an outfit's things are: its number, its make) */
        id = ++ip->x;
        ip = item_at (i);
        ip->id = id;
        ip->quality = 4;
        ip->mat = MT_IRON;
        ip->dur = ip->dur_max = 60;
        id = DOOR_KEY (I_KIT_SN (*m), px[k], py[k]);
        ip->where = IW_DEN;
        ip->owner = (unsigned char) I_KIT_ID (*m);
        ip->hide = I_KIT_ID (*m) >> 8;
        ip->size = (unsigned char) id;
        ip->thick = id >> 8;
        hub_map (0);
        kit_off += KO_KEY;
    }
    kit_off = KO_KEYS;
}
#pragma code-name (pop)
#pragma rodata-name (pop)
