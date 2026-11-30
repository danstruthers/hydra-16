/*
** wthings.c - (dq0w) a denizen's things handled by the character's own rules and the act table's rows (the one-path
** plan's stage 2, things and robbery, 2026-11-23: ONE-PATH.md's 2.1 and 2.7, the act audit's C1, C6, C9, G-9, G-10,
** G-11): its errands, I_ROB's a (FE_STOW ... FE_HAND, I_ROB:fetch's fields), through wempty.c's handout (part empty),
** each the character's handling's rule and its row's time on its ready, told as it's seen (E_BEAT:things, the limbs'
** news's way: its square in the character's sight):
**   FE_STOW   its thing put away: coins into its purse (a pouch hanging from its belt they fit in: things.c's s_purse),
**             a thing of a carrier's family into that carrier, else its pack (things.c's stow: the room, the weight,
**             the form, closed: the catalogue's o_fits, the character's); the put row, and its reach (part reach's: a
**             pack on the back off and on again, a container's level);
**   FE_PUT    its thing put in or on another (w1; w2 1 on it), lying within its reach (the take rule's square, not
**             down in a pit) or its own: o_fits' rule, its compartment by the prep (things.c's cfor); refused closed,
**             full, on a lid that's up, as the character's is; the put row and the reach;
**   FE_DON    its thing worn: a wearable alone (the user's: "wear" only wearables), where it's worn by the character's
**             rule (part worn's worn_at, every actor's: one of a kind worn the one way, a place with room for one worn in
**             more than one, its place kept in its record's size, one8's); the don row;
**   FE_DOFF   its worn thing taken off: into a hand if one's free, else at its feet (the character's rule: its pack
**             before, one9's); the doff row;
**   FE_DRAG   a heavy thing beside it shoved or dragged a square: wdrag.c's drag, the character's, its request's copy
**             (TO_DEN; w2 1 a drag);
**   FE_HAND   its thing in hand handed to actor w1 less 1 beside it: the receiver's take rule (its hands, what it
**             lifts: wtake.c's takes, every handing's), the give row;
**   FE_HOLD   its thing taken in hand from where it carries it (the character's hold): the hold row and its reach.
** Each refused if its body lacks the means its act row wants (the act table's hands, every actor's: B5, B8; a beast's
** mouth a hand to carry, not to put, wear or drag), and a refusal costs nothing (Ti1: a second before, one8's).
** And body bd's carry (s_den_carry: the character's s_carry, every actor's): a thing it's taken, coins to its purse,
** else a hand if one's free (or asked first), else its pack: wtake.c's take, the take rule's thing put where it goes.
** No mind posts these errands yet: the minds' to choose (the user's "what a mind chooses stays the mind's").  Each
** errand's deed is part handle's handler (things.c's: the one handler a verb, every actor's, the character's too, one9's);
** this part its slot's adapter (its own thing, within its reach, told as it's seen).
**
** All of it swapped part den_acts's (../dq0/swap.inc: dq0w.cfg's SW_den_acts), through its stubs.  Its locals the C stack's or
** the part's own but re-read after a call into another part (the part's image is copied in again as it returns).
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
#include "acts.h"

#pragma code-name ("SW_den_acts_CODE")
#pragma rodata-name ("SW_den_acts_RODATA")
#pragma bss-name ("SW_den_acts_RODATA")

#define TPRIM_ABOUT                             /* (t_about, this part's own copy: tprim.h's) */
#include "tprim.h"
unsigned char __fastcall__ in_shut (unsigned i);   /* (things.c's: thing i's compartment in what holds it closed) */

extern struct ireq iq;                          /* (things.c's: the request's copy) */
unsigned __fastcall__ weight_of (unsigned i);   /* (Part things's) */
unsigned char __fastcall__ fits_c (unsigned n, unsigned c);   /* (Part things's: o_fits, ccomp's compartment) */
extern unsigned char ccomp;                     /* (things.c's: the compartment a thing's put in) */
extern struct comp crow;                        /* (things.c's: a compartment's row, comp_of's) */
unsigned char __fastcall__ comp_of (unsigned k, unsigned char c);
unsigned char __fastcall__ icomp (unsigned i);  /* (things.c's: thing i's compartment in what holds it, crow its row) */
unsigned char drag (void);                      /* (Part drag's: wdrag.c) */
void den_equip (void);                          /* (Part den_things's, wlimbs.c's: body bd's things told the referee) */
extern unsigned char den_eq_all;

#define own(i)          (t_holder (i) == bd.did)  /* (Thing i body bd's own, however deep: tprim.c's) */

/* ---- A hand, every actor's (B5: a hand holds one thing; OPEN.md's H1, one12's): the one rule every getting into an
** actor's hand passes through, however the thing reaches it: the take rule's carry (s_den_carry), a hold (part handle's
** h_hold), a thing taken off (h_doff), a handing's receiver (s_takes, h_hand) and its giver's getting it out (part
** den_errands's FE_HAND), a weapon drawn or a shield readied from a sheath, a belt or a sling (wlimbs.c's s_den_draws),
** a weapon taken up again (s_den_took, the referee's O_REARM: asked for only if a hand's to be had, s_den_reach) or
** taken up (wtake.c's got), a light lit (wlink.c's s_den_light).  The character's is its hands' marks (things.c's
** hand_for, part work_done's: every getting into its hands passes there), the same rule */
unsigned __fastcall__ s_den_home (unsigned n, unsigned char cr);

/* The hands a thing of kind k wants on actor a: both, a two-handed thing (the catalogue's K_TWO, as the outfits, the
** referee's marks and wlimbs.c's hand read it) on a body with two; else one */
static unsigned char __fastcall__ wants (unsigned char k, const struct actor* a)
{
    hub_map (KIND_BANK);
    k = (CATALOGUE[k].flags & K_TWO) && a->body == BD_TWO ? 2 : 1;
    hub_map (0);
    return k;
}

/* The hands actor a (a copy, or bd) has free: its hands (a folk's two, a beast's mouth one) less what it holds, a
** two-handed thing both; thing n aside (one already in its hand) */
static unsigned char __fastcall__ hands_free (unsigned n, const struct actor* a)
{
    unsigned i = 0;
    unsigned char k, u = 0;

    while (a->did && (i = items (i, IN_DEN, 0)) != 0) {
        if ((ip->owner | ip->hide << 8) == a->did && (ip->flags & I_HELD) && i != n) {
            u += wants (ip->kind, a);
        }
    }
    hub_map (0);
    k = a->body == BD_TWO ? 2 : 1;
    return u < k ? k - u : 0;
}

/* Whether actor a has the hands thing n wants free as its hands are (nothing done) */
unsigned char __fastcall__ s_den_grip (unsigned n, const struct actor* a)
{
    return !((int) hands_free (n, a) < (int) wants (item_at (n)->kind, a));   /* (< alone, signed: the runtime's
                                                **   lt, in the main RAM's already; not ge's, uge's nor ult's too) */
}

/* ---- Part den_free's (one12's: part den_acts's room, and its copy's time on every carry and take): the hands made
** free, called only where a hand's to be had (a weapon drawn or taken up, a shield readied, a spare got out to hand,
** a light lit); its own copies of wants and hands_free, the grip and the home through their stubs */
#pragma code-name (push, "SW_den_free_CODE")
#pragma rodata-name (push, "SW_den_free_RODATA")
unsigned char __fastcall__ den_grip (unsigned n, const struct actor* a);
unsigned __fastcall__ den_home (unsigned n, unsigned char cr);

static unsigned char __fastcall__ wants_f (unsigned char k)
{
    hub_map (KIND_BANK);
    k = (CATALOGUE[k].flags & K_TWO) && bd.body == BD_TWO ? 2 : 1;
    hub_map (0);
    return k;
}

static unsigned char __fastcall__ free_f (unsigned n)
{
    unsigned i = 0;
    unsigned char k, u = 0;

    while (bd.did && (i = items (i, IN_DEN, 0)) != 0) {
        if ((ip->owner | ip->hide << 8) == bd.did && (ip->flags & I_HELD) && i != n) {
            u += wants_f (ip->kind);
        }
    }
    hub_map (0);
    k = bd.body == BD_TWO ? 2 : 1;
    return u < k ? k - u : 0;
}

/* The hands a thing of kind k is held in (an actor's things' rule, wlimbs.c's hand): two-handed both, a shield or a
** light the left, else the right; the kinds' bank in the window */
static unsigned char __fastcall__ hands_of (unsigned char k)
{
    unsigned char f;

    hub_map (KIND_BANK);
    f = CATALOGUE[k].flags;
    return f & K_TWO ? IH_BOTH : (f & K_LIGHT) || (CATALOGUE[k].craft == AP_WEAPON && (f & K_WEAR)) ? IH_LEFT : IH_RIGHT;
}

/* The hands thing n wants made free on body bd (B5, the character's rule, things.c's s_room, every actor's: "a hand
** freed by kind", one11's for a light, now every getting into a hand's): what's held in the hand it suits put by, but
** keep, a light lit, and a drawn weapon or a shield in a fight (engaged: one hostile to it beside it, the character or
** its foe; 2341), kept: in its home (a sheath, a carrier of its family, the purse, its pack: den_home's; by the one
** handler, its reach and the put row), else hung on it or slung (worn: a shield, a two-hander, a light; a weapon put up
** for other arms, a spear as a bow's taken, 2026-10-30's; the character's sling's 50 tenths, 20 another's), told
** (WB_STOWS); one with nowhere to go kept; no more put by than its hands want.  Then its hands free, 1; else 0, and
** nothing done (Ti1: refused at no time, its plan first).  keep | GR_PLAN: nothing done, whether they would be */
unsigned char __fastcall__ s_den_free (unsigned n, unsigned keep)
{
    struct actor* q;
    unsigned i, c;
    unsigned char k, f, w, nw, eng, h, fr = 0, pl = (keep & GR_PLAN) != 0;

    if (den_grip (n, &bd)) {
        return 1;
    }
    if (!pl && !s_den_free (n, keep | GR_PLAN)) {
        return 0;                               /* (Not to be had: nothing put by, no time) */
    }
    keep &= ~GR_PLAN;
    h = hands_of (k = item_at (n)->kind);
    nw = CATALOGUE[k].craft == AP_WEAPON;      /* (Arms taken up for others: a weapon held may be hung on it,
                                                **   2026-10-30's) */
    hub_map (0);
    eng = bd.sn == HUB->pc_stratum && (unsigned) (bd.x - HUB->pc_x + 1) <= 2 && (unsigned) (bd.y - HUB->pc_y + 1) <= 2 &&
        bd.attitude == AT_HOSTILE;
    if (bd.foe) {
        q = &HUB->bodies[bd.foe];
        eng |= q->state && q->sn == bd.sn && (unsigned) (q->x - bd.x + 1) <= 2 && (unsigned) (q->y - bd.y + 1) <= 2;
    }
    for (i = 0; (i = items (i, IN_DEN, 0)) != 0; ) {
        f = ip->flags;
        k = ip->kind;
        if (!(f & I_HELD) || i == keep || i == n || (ip->owner | ip->hide << 8) != bd.did || !(hands_of (k) & h) ||
            (f & I_LIT) || (eng && CATALOGUE[k].craft == AP_WEAPON)) {
            continue;                           /* (Not in that hand; a light lit, a drawn weapon or a shield in a
                                                **   fight, kept: B5, 2341) */
        }
        f = CATALOGUE[k].flags;
        w = nw && CATALOGUE[k].craft == AP_WEAPON;
        if (!(c = den_home (i, 0)) && !w && !(f & (K_WEAR | K_TWO | K_LIGHT))) {
            continue;                           /* (Nowhere to go: kept) */
        }
        if (pl) {
            fr += wants_f (k);               /* (Its hands, were it put by) */
            continue;
        }
        if (c) {
            hwho = bk + 1;
            hc = c;
            ccomp = 0;
            if (handle (HV_PUT, i) != IR_OK) {
                continue;
            }
        } else {
            item_at (i)->flags = (item_at (i)->flags & ~I_HELD) | I_WORN;
            bd.ready += f & K_WEAR ? 50 : 20;   /* (Slung, hung on it: the character's) */
        }
        limb_news (WB_STOWS | (unsigned) k << 8, bk + 1);   /* ("The bandit puts away its buckler.": seen) */
        if (den_grip (n, &bd)) {
            break;                              /* (Enough: no more put by than its hands want, one12's) */
        }
        i = 0;                                  /* (Again from the first: the next in that hand, a two-hander's both) */
    }
    return pl ? !((int) free_f (n) + fr < (int) wants_f (item_at (n)->kind)) : den_grip (n, &bd);
}

#pragma rodata-name (pop)
#pragma code-name (pop)

/* Thing n held by actor a (a copy, or bd: filed at its lair's home, as its things are) */
void __fastcall__ s_den_hold (unsigned n, const struct actor* a, unsigned char f)
{
    struct item* p = item_at (n);

    p->where = IW_DEN;
    p->sn = a->hsn;
    p->x = a->hx;
    p->y = a->hy;
    p->owner = a->did;
    p->hide = a->did >> 8;
    p->flags = (p->flags & ~(I_HELD | I_WORN | I_HIDDEN | I_TENDED)) | f;
    hub_map (0);
}

/* Thing n put in thing c, its compartment cc (ccomp's: o_fits' crow its row) */
void __fastcall__ s_den_putin (unsigned n, unsigned c, unsigned char cc)
{
    struct item* p;

    if (cc) {
        comp_of (item_at (c)->kind, cc);
    }
    p = item_at (n);
    p->where = IW_ITEM;
    p->x = c;
    p->y = cc ? IC_MARK | crow.prep << 4 | cc : 0;
    p->flags &= ~(I_HELD | I_WORN | I_HIDDEN | I_TENDED);
    hub_map (0);
}

/* Told as it's seen: its square in the character's sight (E_BEAT:things, w the beat and its thing's kind, o the
** other's) */
void __fastcall__ s_den_seen (unsigned w, unsigned o)
{
    struct msg m;
    unsigned char* p = at (bd.sn, bd.x, bd.y);

    if (p && (*p & T_VIS)) {
        hub_map (0);
        m.kind = E_BEAT;
        m.who = 0;
        E_BEAT_WHOSE (m) = bk + 1;
        m.w1 = w;
        m.w2 = o;
        m.t = HUB->now;
        hub_devent (&m);
    }
    hub_map (0);
    ++HUB->den_seq;
}

/* The act table's row ac's time */
static unsigned __fastcall__ row_t (unsigned char ac)
{
    struct actq q;

    act_get (q, ac);
    return q.r.time;
}

/* The reach to container c (in it, put away: part reach's, every actor's), its time; the character's owed reach kept */
unsigned __fastcall__ s_den_lvl (unsigned c, unsigned char from)
{
    unsigned t, kt = rtime, ko = roff;
    unsigned char ks = rsteps, kb = rbody, kr = rs_ok;

    rtime = roff = 0;
    rsteps = rbody = 0;
    rs_ok = 0;
    if (from) {
        reach_from (c);
    } else {
        reach_to (c);
    }
    t = rtime;
    rtime = kt;
    roff = ko;
    rsteps = ks;
    rbody = kb;
    rs_ok = kr;
    return t;
}

/* Where thing n goes put away on body bd (things.c's stow and s_purse, the character's): coins into a pouch hanging
** from its belt they fit in; a thing of a family into its carrier there (a sword its scabbard: a stow's, not a carry's,
** cr 0); else (but coins carried, cr 2, a hand to take them) its pack worn, if it fits.  Its number, or 0 */
static unsigned __fastcall__ home_of (unsigned n, unsigned char cr, unsigned did)
{
    struct about a;
    unsigned b, i;
    unsigned char k, f, fm, sl;

    t_about (did, &a);                          /* (Its belt, its pack: tprim.h's) */
    k = item_at (n)->kind;
    hub_map (KIND_BANK);
    fm = CATALOGUE[k].form;
    sl = CATALOGUE[k].slots;
    ccomp = 0;
    if ((b = a.belt) != 0) {
        for (i = 0; (i = items (i, IN_X | IN_ITEM, b)) != 0; ) {
            if (i == n) {
                continue;
            }
            k = ip->kind;
            hub_map (KIND_BANK);
            f = CATALOGUE[k].flags;
            if ((f & (K_CONTAINER | K_HANG)) == (K_CONTAINER | K_HANG) &&
                (CATALOGUE[k].slots ? !cr && CATALOGUE[k].slots == sl : (fm & (KF_SMALL | KF_COUNT)) == (KF_SMALL | KF_COUNT)) &&
                !fits_c (n, i)) {
                return i;                       /* (Its family's carrier; coins, a pouch with room: s_purse's) */
            }
        }
    }
    if (cr != 2 && (b = a.pack) != 0 && b != n && !fits_c (n, b)) {
        return b;
    }
    return 0;
}

unsigned __fastcall__ s_den_home (unsigned n, unsigned char cr)
{
    return home_of (n, cr, bd.did);
}

/* Thing n carried by body bd (the character's s_carry, every actor's: the take rule's thing, wtake.c's): coins into its
** purse (s_purse's); else, hand_first 0 or no hand free, its pack if it fits; else in a hand, if one's free.  1 put
** away (its reach's time on its ready), 2 held, 0 neither (its hands full, no room) */
unsigned char __fastcall__ s_den_carry (unsigned n, unsigned char hand_first)
{
    unsigned c;
    unsigned char h;

    h = s_den_grip (n, &bd);
    if ((c = s_den_home (n, hand_first && h ? 2 : 1)) != 0) {
        s_den_putin (n, c, 0);
        bd.ready += s_den_lvl (c, 0);            /* (Put away: its reach, part reach's) */
        return 1;
    }
    if (!h) {
        return 0;
    }
    s_den_hold (n, &bd, I_HELD);
    return 2;
}

/* Room for thing n on actor did, its hands full (the take rule's, wtake.c's, a receiver's too: its purse for coins, its
** pack): its number, or 0 */
unsigned __fastcall__ s_den_room (unsigned n, unsigned did)
{
    return home_of (n, 1, did);
}

/* Whether body bd has the means act row ac wants (the act table's hands, read for every actor: B5, B8): a folk's two
** hands; a beast's mouth stands in for one in a carry (a thing taken up, taken out, held, handed over), not to put a
** thing in or on another, nor to open a lid */
unsigned char __fastcall__ s_den_means (unsigned char ac)
{
    struct actq q;

    act_get (q, ac);
    return q.r.hands <= (bd.body == BD_TWO ? 2 : ac == AC_TAKE || ac == AC_TAKEOUT || ac == AC_HOLD || ac == AC_GIVE);
}

/* Thing i taken by body bd (wtake.c's take, the take rule's: lying, or in a thing within its reach, H17's at any
** depth): its time (s_den_tt's, a weapon's taken into its hand by wtake.c's got too) on its ready (the take row's, or the takeout row's out of a thing, and its reach, part reach's, a
** level each; a worn kind stripped from a body, the strip row's more: the character's own, things.c's s_moved), then
** carried (s_den_carry: coins to its purse, a hand first, else its pack), told as it's seen (snatched up; taken from
** the thing it was in; an ally's fetch, tell 0, by its own words, wfetch.c's) */
unsigned __fastcall__ s_den_tt (unsigned i)
{
    const struct item* p = item_at (i);
    unsigned char k = p->kind, b, o;

    if (p->where != IW_ITEM) {
        hub_map (0);
        return row_t (AC_TAKE);
    }
    o = item_at (p->x)->kind;                   /* (Out of a thing: the takeout row, its reach a level each) */
    hub_map (KIND_BANK);
    b = (o == KI_BODY || o == KI_BONES) && (CATALOGUE[k].flags & K_WEAR);
    hub_map (0);
    return row_t (AC_TAKEOUT) + s_den_lvl (i, 1) + (b ? row_t (AC_STRIP) : 0);
}

unsigned char __fastcall__ s_den_got (unsigned i, unsigned char tell)
{
    const struct item* p = item_at (i);
    unsigned o = p->where == IW_ITEM ? item_at (p->x)->kind : 0;
    unsigned char k = item_at (i)->kind, r;

    hub_map (0);
    if (o) {
        hwho = bk + 1;                          /* (Out of a thing: part handle's, every actor's, its way, its time, its
                                                **   carry) */
        r = handle (HV_TAKE, i) == IR_OK;
    } else {
        bd.ready += s_den_tt (i);               /* (Its time: the take's) */
        r = s_den_carry (i, 1);
    }
    if (!tell) {
    } else if (o) {
        s_den_seen (WB_TAKES | (unsigned) k << 8, o);
    } else {
        s_den_seen (WB_PICKS | (unsigned) k << 8, 0);
    }
    return r;
}

/* ==== Part den_errands's (part den_acts full): the errands' rest, worn, taken off, handed over; through part den_acts's stubs */
#pragma code-name ("SW_den_errands_CODE")
#pragma rodata-name ("SW_den_errands_RODATA")
#pragma bss-name ("SW_den_errands_RODATA")

unsigned char __fastcall__ den_free (unsigned n, unsigned keep);
unsigned char __fastcall__ den_means (unsigned char ac);
unsigned __fastcall__ den_room (unsigned n, unsigned did);
unsigned __fastcall__ den_home (unsigned n, unsigned char cr);
void __fastcall__ den_putin (unsigned n, unsigned c, unsigned char cc);
void __fastcall__ den_hold (unsigned n, const struct actor* a, unsigned char f);
void __fastcall__ den_seen (unsigned w, unsigned o);
unsigned __fastcall__ den_lvl (unsigned c, unsigned char from);
unsigned char __fastcall__ den_carry (unsigned n, unsigned char hand_first);
void __fastcall__ den_robbed (unsigned char purse);   /* (Part den_store's: the character's robbery) */
void __fastcall__ den_stash (const struct msg* q);  /* (Part den_store's: a robber's takings put by at its lair) */

/* The act table's row ac's time (part den_errands's own) */
static unsigned __fastcall__ row_u (unsigned char ac)
{
    struct actq q;

    act_get (q, ac);
    return q.r.time;
}

/* Body bd's errand done by part handle's handler v (things.h's handle: the one handler a verb, every actor's) */
static unsigned char __fastcall__ errand_do (unsigned char v, unsigned n)
{
    hwho = bk + 1;
    return handle (v, n);
}

/* Thing c lying within body bd's reach (on its square or beside it, not down in a pit from its edge: the take rule's) */
static unsigned char __fastcall__ reachable (unsigned c)
{
    const struct item* p;
    unsigned char r;

    for (p = item_at (c); p->where == IW_ITEM; p = item_at (p->x)) {
    }
    r = p->where == IW_SQUARE && p->sn == bd.sn && (unsigned) (p->x - bd.x + 1) <= 2 && (unsigned) (p->y - bd.y + 1) <= 2 &&
        ((p->x == bd.x && p->y == bd.y) || TILE (*at (bd.sn, p->x, p->y)) != T_PIT);
    hub_map (0);
    return r;
}

/* Its thing in hand handed to actor a less 1 beside it (FE_HAND): part handle's, the receiver's take rule and the give
** row; never to itself (the code review's finding 4, 2026-11-24: its own hands' thing "handed" to them).  Handed, the
** receiver's things told the referee and its mind (its agear: den_equip as that body, the giver's put by and taken up
** again; one12's: a fellow armed went on looking unarmed to the giver's mind, which handed it another, and the
** receiver, its hands full, handed one back: "The bandit hands their dagger to the bandit." told twice in
** dq0denerrands) */
static unsigned char __fastcall__ hand (unsigned n, unsigned char a)
{
    struct actor q;
    unsigned char r, k = bk;

    if (!a || a > NACTORS || a == bk + 1 || !own (n) || !(item_at (n)->flags & I_HELD)) {
        hub_map (0);
        return IR_NO;
    }
    hub_map (0);
    memcpy (&q, &HUB->actor[a - 1], sizeof q);
    if (!q.state || q.sn != bd.sn || (unsigned) (q.x - bd.x + 1) > 2 || (unsigned) (q.y - bd.y + 1) > 2) {
        return IR_NOT_HERE;
    }
    hc = a;
    if ((r = errand_do (HV_HAND, n)) == IR_OK) {
        BD_PUT ();
        BD_GET (a - 1);
        den_eq_all = 1;
        den_equip ();
        BD_PUT ();
        BD_GET (k);
    }
    return r;
}

/* The thing of its own an errand's done with, the world's to choose (t 0: its mind's, the user's, 2026-11-23): FE_STOW
** its loot held (coins, jewels, its takings: no weapon, no light); FE_DON the armour it carries, not worn, worth more than
** the best it wears and of a kind it doesn't wear (the most worth: TW_ARMOUR's "better", the world's); FE_HAND (FE_PASS's,
** need PN_*) a spare its fellow needs, a weapon (PN_ARMS) or a light not lit (PN_LIGHT), one of two at least of its
** own, one not in hand first.  Its number, or 0 */
static unsigned __fastcall__ choose (unsigned char e, unsigned char need)
{
    unsigned i = 0, w = 0, v, best = 0, bv = 0;
    unsigned char k, f, c, l, kf, n = 0, ok;

    if (!bd.did) {
        return 0;
    }
    while (e == FE_DON && (i = items (i, IN_DEN, 0)) != 0) {    /* (The best it wears, its worth) */
        if (ip->owner == (unsigned char) bd.did && ip->hide == bd.did >> 8 && (ip->flags & I_WORN)) {
            k = ip->kind;
            hub_map (KIND_BANK);
            if (CATALOGUE[k].craft == AP_ARMOUR && CATALOGUE[k].value > w) {
                w = CATALOGUE[k].value;
            }
        }
    }
    for (i = 0; (i = items (i, IN_DEN | IN_ITEM, 0)) != 0; ) {
        k = ip->kind;
        f = ip->flags;
        hub_map (KIND_BANK);
        c = CATALOGUE[k].craft;
        v = CATALOGUE[k].value;
        l = CATALOGUE[k].light;
        kf = CATALOGUE[k].flags;
        ok = CATALOGUE[k].form & KF_COUNT;
        ok = e == FE_STOW ? (f & I_HELD) && c != AP_WEAPON && !l && ((f & I_LOOT) || k == KI_PENNIES || k == KI_FARTHINGS ||
            k == KI_CROWNS || c == AP_JEWEL) : e == FE_DON ? !(f & I_WORN) && c == AP_ARMOUR && (kf & K_WEAR) && v > w &&
            v > bv : e != FE_HAND ? 0 : need == PN_ARMS ? c == AP_WEAPON && (kf & (K_HAND | K_WEAR)) == K_HAND && !ok : need == PN_LIGHT && l;
        if (!ok || !own (i) || (e == FE_DON && worn_at (i, bk + 1))) {   /* (Not one it can wear: one of a kind worn,
                                                **   the don's own rule, part worn's; its scan of its own before, one8's) */
            continue;
        }
        if (e != FE_HAND) {
            best = i;                           /* (Loot: the first; armour: the most worth) */
            bv = v;
            if (e == FE_STOW) {
                break;
            }
            continue;
        }
        ++n;                                    /* (A spare: one of two, not lit, one not in hand first) */
        if (!(item_at (i)->flags & I_LIT) && (!best || !(f & I_HELD))) {
            best = i;
        }
    }
    hub_map (0);
    return e != FE_HAND || n >= 2 ? best : 0;
}

/* Body bd's errand (its intent m, I_ROB with a FE_STOW ... FE_HAND, FE_HOLD: t its thing, w1 w2 the other and how; t
** 0, the world's to choose, choose's: nothing to do, nothing done, no time; FE_STASH, its takings put by at its lair):
** the result (IR_*), told as it's seen if done; refused (its act row's means not its body's, B8: a beast's mouth
** puts nothing in a thing, wears nothing, drags nothing), nothing done and no time, as the character's (Ti1; a second's
** pause before, one8's) */
static const unsigned char fe_ac[] = { AC_PUT, AC_PUT, AC_DON, AC_DOFF, AC_DRAG, AC_GIVE, 0xFF, 0xFF, AC_HOLD };   /* (FE_STOW
                                                **   ... FE_HOLD's rows: FE_ROBBED, FE_STASH none) */
unsigned char __fastcall__ s_den_things (const struct msg* m)
{
    struct ireq k;
    struct item was;
    unsigned n = I_ROB_THING (*m), o = 0, t, w = 0;
    unsigned char e = I_ROB_ERRAND (*m), r, b, h;

    if (e == FE_STASH) {
        den_stash (m);                          /* (Part den_store's) */
        return IR_OK;
    }
    if (e >= FE_STOW && (b = fe_ac[e - FE_STOW]) != 0xFF && !den_means (b)) {
        return IR_NO;
    }
    if (!n && (e == FE_STOW || e == FE_DON || e == FE_HAND)) {
        if (!(n = choose (e, I_ROB_Y (*m)))) {
            return IR_NONE;
        }
        memcpy (&was, item_at (n), sizeof was);
        if (e == FE_HAND && !(was.flags & I_HELD)) {
            if (!den_free (n, 0)) {
                return IR_FULL;                 /* (Got out to hand: a hand for it first, B5's rule, one12's; none, no
                                                **   time) */
            }
            for (o = n; item_at (o)->where == IW_ITEM && !in_shut (o); o = item_at (o)->x) {
            }
            if ((o = item_at (o)->where == IW_ITEM ? was.x : 0) != 0 &&
                (w = way_open (o, bk + 1 | icomp (n) << 4)) == WAY_NO) {
                return IR_NO;                   /* (In one closed at any level, got out by its way first, Ac5's for
                                                **   every getting out, one10's; one locked, its key not carried: no
                                                **   way, no time) */
            }
            t = row_u (AC_TAKEOUT) + den_lvl (n, 1);   /* (Got out first, to hand: the takeout row, its reach; spent if
                                                **   it's handed, Ti1) */
            den_hold (n, &bd, I_HELD);
            if ((r = hand (n, I_ROB_X (*m))) != IR_OK) {
                memcpy (item_at (n), &was, sizeof was);   /* (Not taken: put back where it was) */
                hub_map (0);
                if (o) {
                    way_close (o, w);           /* (Closed again, no time: Ti1) */
                }
                return r;
            }
            hub_map (0);
            bd.ready += t;
            if (o) {
                way_close (o, w | WAY_DONE);
            }
            den_eq_all = 1;
            den_equip ();
            den_seen (WB_HANDS_TO | (unsigned) was.kind << 8, I_ROB_X (*m));
            return IR_OK;
        }
    }
    h = (item_at (n)->flags & I_HELD) != 0;
    b = item_at (n)->kind;
    hub_map (0);
    switch (e) {
    case FE_STOW:                               /* (Put away: its home, the purse, its family's carrier, its pack) */
        ccomp = 0;
        r = !own (n) || (item_at (n)->flags & I_WORN) || !(hc = den_home (n, 0)) ? IR_NO : errand_do (HV_PUT, n);
        b = WB_STOWS;
        break;
    case FE_PUT:                                /* (In or on another, its own or lying within its reach) */
        o = I_ROB_X (*m);
        hc = o;
        ccomp = I_ROB_Y (*m) ? HC_ON : HC_IN;
        r = !own (n) || (item_at (n)->flags & I_WORN) ? IR_NO : !own (o) && !reachable (o) ? IR_NOT_HERE : errand_do (HV_PUT, n);
        o = item_at (o)->kind | (I_ROB_Y (*m) ? 0x100 : 0);
        b = WB_PUTS;
        break;
    case FE_DON:
        r = own (n) ? errand_do (HV_DON, n) : IR_NO;
        b = WB_DONS;
        break;
    case FE_DOFF:
        r = own (n) ? errand_do (HV_DOFF, n) : IR_NO;
        b = WB_DOFFS;
        break;
    case FE_DRAG:                               /* (wdrag.c's, the character's own, in a request copy of its own: the
                                                **   character's kept on the C stack, wempty.c's handout's way) */
        memcpy (&k, &iq, sizeof iq);
        iq.kind = IO_DRAG;
        iq.to = TO_DEN | (I_ROB_Y (*m) ? DG_PULL : DG_PUSH);
        iq.item = n;
        r = drag ();
        memcpy (&iq, &k, sizeof iq);
        hub_map (0);
        return r;                               /* (Told by its noise: E_DEN DE_DRAGS) */
    case FE_ROBBED:                             /* (Robbed by the character: part den_store's) */
        den_robbed (I_ROB_PURSE (*m) & RB_PURSE);
        return IR_OK;
    case FE_HAND:
        r = hand (n, I_ROB_X (*m));
        o = I_ROB_X (*m);
        b = WB_HANDS_TO;
        break;
    case FE_HOLD:
        r = own (n) ? errand_do (HV_HOLD, n) : IR_NO;
        b = WB_HOLDS;
        h = 1;
        break;
    default:
        return IR_NO;
    }
    if (r != IR_OK) {
        hub_map (0);
        return r;
    }
    if (h || e == FE_DON || e == FE_DOFF) {
        den_eq_all = 1;
        den_equip ();                           /* (What it holds and wears told the referee: the character's equip_now) */
    }
    den_seen (b | (unsigned) item_at (n)->kind << 8, o);
    return r;
}

/* ==== Part den_store's (parts den_acts and den_errands full): a thing put away, put in or on another; through part den_acts's stubs */
#pragma code-name ("SW_den_store_CODE")
#pragma rodata-name ("SW_den_store_RODATA")
#pragma bss-name ("SW_den_store_RODATA")

/* ---- The character's robbery (the one-path plan's stage 2, things and robbery, 2026-11-23: ONE-PATH.md's 2.7, the
** character robbing and filching a living denizen; the denizens' own robbery, wfight.c's s_den_rob, the other way
** about) */
unsigned char __fastcall__ carry (unsigned n, unsigned char hand_first);   /* (Part things's: the character's) */
unsigned char __fastcall__ icomp (unsigned i);  /* (things.c's: thing i's compartment in what holds it, crow its row) */
void light_now (void);                          /* (Part serve's) */
void den_equip (void);
extern unsigned char den_eq_all;
#define told(how, kind) (evb = E_TASK_FETCHED_B (bk + 1, (how)), event (E_TASK, 0, E_TASK_FETCHED_W1 (kind)),                          ++HUB->den_seq)

/* Body bd robbed by the character beside it (FE_ROBBED: the minds' SW_ROB, one senseless; SW_FILCH, one asleep or
** senseless, purse 1, its coins alone): what it holds but a light lit, and its coins wherever it keeps them that the
** character can get into (wfight.c's den_pry, the robber's own reach, the lid deed: its lockpicks, a lock forced but a
** filch's; got_at's before, a lock left shut: one-path.md 5's divergence 5, one7's), each carried by the character's own carry (things.c's s_carry: coins its purse, a
** hand, else its pack), else set down at its feet; each told (E_TASK TE_FETCHED FT_STOLEN: "You take the bandit's
** dagger."), none FT_BARE; what's to hand told the referee, the character's and the robbed one's */
void __fastcall__ s_den_robbed (unsigned char purse)
{
    struct item* p;
    unsigned i;
    unsigned char k, f, n = 0, ok = rs_ok, r = 0;

    rs_ok = 0;                                  /* (The character's carry by its own rule, no steps of a request's) */
    for (i = 0; (i = items (i, IN_DEN | IN_ITEM, 0)) != 0; ) {
        k = ip->kind;
        f = ip->flags;
        if ((k != KI_PENNIES && k != KI_FARTHINGS && k != KI_CROWNS && (purse || (f & (I_HELD | I_LIT)) != I_HELD)) ||
            !own (i) || (r = den_pry (0, i, purse ? PR_QUIET : 0)) != 1) {
            if (r == 2) {
                break;                          /* (A lock's timed work begun on its way: the rest at its end, the
                                                **   character's slot's) */
            }
            continue;                           /* (Not wanted; not its; where the hand can't get at it) */
        }
        p = item_at (i);
        p->flags &= ~(I_HELD | I_WORN | I_LOOT);
        p->owner = p->hide = 0;                 /* (No longer its: the character's now) */
        if (!carry (i, 1)) {
            hub_map (0);
            t_down (i, HUB->pc_stratum, HUB->pc_x, HUB->pc_y);   /* (No room: at the character's feet, tprim.c's) */
        }
        hub_map (0);
        told (FT_STOLEN, k);
        ++n;
    }
    rs_ok = ok;
    hub_map (0);
    if (!n) {
        if (r != 2) {
            told (FT_BARE, 0);                  /* (Nothing got: none to take; not a lock's work begun, its own words) */
        }
        return;
    }
    equip_now ();                               /* (What's to hand now, and its load: the referee's, the character's) */
    light_now ();
    den_eq_all = 1;
    den_equip ();                               /* (And the robbed one's) */
}

/* A lock's timed work on the character's robbery's way done (its slot's end, Ti2: wfight.c's den_pry, the lid deed's;
** dq0w.c's work_done): its robbery of body k again, its first lock's test made now (pr_end, f's PR_*), the rest taken; the
** one robbed no longer helpless (awake and free), none: its player's anew.  A robber's own, wlimbs.c's
** den_tasks (one7's, 2026-11-28) */
void __fastcall__ s_rob_on (unsigned char k, unsigned char f)
{
    BD_GET (k);
    if (bd.state && (bd.doing == DO_DOWN || bd.doing == DO_SLEEP || (HUB->pc_grip & 0x0F) == bk + 1)) {   /* (Still
                                                **   helpless: senseless, asleep, held; beside it still so) */
        pr_end = f & (PR_PICKED | PR_FORCED);
        s_den_robbed (f & PR_QUIET ? RB_PURSE : 0);
        pr_end = 0;
    }
    BD_PUT ();
    ++HUB->den_seq;
}

/* Body bd home with its takings (FE_STASH, its mind's: the user's C10, 2026-11-23, a robbery's carried on its body till
** its lair): each thing of its own marked its takings (items.h's I_LOOT, however deep) put down at x, y (I_ROB's w1 w2:
** its lair's home square on its stratum; or, that square not to be had, where it stands), in its faction's hoard there
** (how RB_HOARD, by its leader's home: the hoard's container, OW_HOARD | its faction), hidden there (RB_HIDE, its kind
** hides its things: the conceal row's test by its sheet, its minute, the first thing's hiding all of theirs: HOUSE.md's
** the robbers' takings, the character's own hiding of a thing), else lying there (s_den_rob's before, at the robbery);
** what it holds told the referee after */
void __fastcall__ s_den_stash (const struct msg* q)
{
    struct item* p;
    struct actq aq;
    unsigned i, x, y, box;
    unsigned char how, fac, hd = 0, n = 0, h = 0, sh, ft = 1;
    unsigned char* s;

    x = I_ROB_X (*q);
    y = I_ROB_Y (*q);
    how = I_ROB_KEEP (*q);
    fac = I_ROB_FACTION (*q);
    s = at (bd.sn, x, y);
    if (!s || !(TILE (*s) == T_FLOOR || TILE (*s) == T_CORR) ||
        !it_need (bd.sn, (x - STRATUM (bd.sn).x0) >> CW_BITS, (y - STRATUM (bd.sn).y0) >> CW_BITS)) {
        x = bd.x;
        y = bd.y;
        how = how == RB_HOARD ? RB_HOARD : 0;  /* (Its home no floor, a way's square: its hoard still the one near) */
    }
    for (box = 0, i = 0; how == RB_HOARD && (i = items (i, IN_SQUARE, 0)) != 0; ) {
        if (ip->owner == (OW_HOARD | fac) && ip->sn == bd.sn && (unsigned) (ip->x - x + 16) <= 32 &&
            (unsigned) (ip->y - y + 16) <= 32) {
            box = i;                            /* (Its faction's hoard, by its leader's home: the takings in it) */
            break;
        }
    }
    for (i = 0; (i = items (i, IN_DEN | IN_ITEM, 0)) != 0; ) {
        if (!(ip->flags & I_LOOT) || !own (i)) {
            continue;
        }
        p = item_at (i);
        h |= p->flags & I_HELD;
        p->where = IW_SQUARE;
        p->sn = bd.sn;
        p->x = x;
        p->y = y;
        p->owner = p->hide = 0;
        p->flags &= ~(I_HELD | I_WORN | I_LOOT);
        if (box) {                              /* (Its room: the weight it bears, what it keeps, the character's rule,
                                                **   its lid lifted for it and let down again; a hoard full, what's left
                                                **   lies by it: the code review's finding 5, past its room till
                                                **   2026-11-24, T2) */
            sh = item_at (box)->shut;
            item_at (box)->shut = 0;
            ccomp = 0;
            ft = fits_c (i, box);
            item_at (box)->shut = sh;
            hub_map (0);
        }
        if (box && !ft) {
            p = item_at (i);
            p->where = IW_ITEM;
            p->x = box;
            p->y = 0;
        } else if (how == RB_HIDE) {
            if (!hd) {                          /* (Its stash concealed, the first thing put by: the conceal row) */
                act_get (aq, AC_CONCEAL);
                hd = act_test (bk + 1, aq.r.test, aq.r.steps);
                hd = 0x80 | HIDE_OF ((signed char) hd);
                bd.ready += aq.r.time;
                p = item_at (i);
            }
            p->flags = (p->flags & ~I_KNOWN) | I_HIDDEN;   /* (Its stash at its home: found by searching) */
            p->hide = hd & 0x7F;
        }
        ++n;
    }
    hub_map (0);
    if (n) {
        ++HUB->den_seq;
        if (h) {
            den_eq_all = 1;
            den_equip ();                       /* (What it holds now, told the referee) */
        }
    }
}
