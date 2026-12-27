/*
** wshoot.c - (dq0w) missiles (slice 4.7: DUNGEON.md's fights complete; HarnMaster's Combat 15-17, the referee's
** RS_MISSILE): a shot or a throw at an actor, every actor's by the same code, the character's (I_ATTACK's AIM_SHOT, a
** round's, fought on as a blow is: part engage's) and a denizen's (its intent's, I_ATTACK's AIM_SHOT: its mind's, as it
** senses the character with a launcher of its own and a shot to be had); a launcher loaded ("nock an arrow", "load the
** crossbow": I_LOAD); the missiles gathered again where they fell (I_GATHER).
**
** A shot's launcher (a sling, a bow, a crossbow: in hand) and its missile (the launcher's loaded one, or one of its
** family carried: a quiver's arrows by the ten, a bolt case's bolts, a pouch's stones; one not handy, in the pack, its
** reach owed: things.c's), or a thing thrown (in hand); the range in squares, its band by the book's ranges (reach_of:
** the short's squares, each band twice the last; a thing thrown by the catalogue's throws), the long and the extreme
** none for a launcher under a ceiling (the book's restricted ranges: everywhere underground, HOUSE.md's); a clear line
** (a missile's, line.inc's: the squares the shooter's eye's line goes through, no floor above it; they let missiles
** through: the floor, an open door or a portcullis's bars, an arrow slit, a window without glass or with its shutters
** open; one that stands in it the line's end, unless the target's as far beyond it again: the book's firing over,
** Combat 15); the target behind cover (a slit or a window it stands beside, the shot through
** it: MS_COVER); aware of it or not (a denizen that hasn't sensed the character; the character not seeing the shooter:
** MS_UNAWARE).  Then the referee asked (wfight.c's blow, the missile's settings in mshot: its words, what it did, the
** fight told as a blow's, FW_MISSILE), and the missile where it falls: a hit or a block at the target's feet, a miss
** on past it along the line (a square to four, short of what stops it), a wild one somewhere near; an arrow or a bolt
** broken by its chance (kinds.c's snaps, a bolt's the house's: lost), a thing thrown moved itself; known to the
** character.  (A miss's stray at one beside its mark, the book's, MS_STRAY: the referee's, the world's left for
** the room.)  Its time a round (a bow's load and loose, a sling's; a crossbow's load a round more: the
** book's, Combat 8's missile attack options), the loading alone its half.
**
** Swapped parts missiles's and gather's (dq0w.cfg's SW_missiles, SW_gather: overlay 20's), called through their stubs (bank.s's: shot_op,
** gath_op).  Their locals on the C stack, but the line's own (no part called while they're used: their bytes the
** image's), the main RAM's room
*/

#include <stddef.h>
#include <string.h>
#include <dice.h>
#include <hydra.h>
#include "../dq0/hub.h"
#include "hub0.h"
#include "world.h"
#include "things.h"
#include "wbody.h"
#include "line.h"

#pragma local-strings (on)

unsigned char pshoot;                           /* (The character's fight a missile's: part engage's, I_ATTACK's AIM_SHOT) */
extern const unsigned char throws[];            /* (kinds.c's, the catalogue's bank's) */
unsigned char __fastcall__ on_pc (unsigned i);  /* (Part things's) */
unsigned __fastcall__ bulk_in (unsigned x);     /* (Part things's: what's in x, its bulk) */
unsigned __fastcall__ bulk_of (unsigned i);     /* (Part things's: thing i's bulk) */
void cat_map (void);                            /* (things.c's: the catalogue's bank in the window) */
unsigned char __fastcall__ mfire (unsigned char att, unsigned char def, unsigned char z, unsigned char sn,
    unsigned sx, unsigned sy, unsigned tx, unsigned ty, unsigned thr, unsigned char tk);    /* (Part missiles's) */

/* The launchers by kind, from KI_SLING: a sling, the bows, a crossbow; their missiles' family */
#define IS_LAUNCHER(k)  ((unsigned char) ((k) - KI_SLING) <= KI_CROSSBOW - KI_SLING)
#define BANDS           2                       /* (The bands a launcher's allowed under a ceiling: short, medium) */
#define FAM_OF(k)       ((k) == KI_SLING ? FM_SHOT : (k) == KI_CROSSBOW ? FM_BOLT : FM_ARROW)

/* What an actor has to shoot with (arms'): its launcher (sl_item, held: sl_held) and a missile for it (sm_item: the
** launcher's loaded one, or the handiest of its family carried); the main RAM's (kept through the parts called: items
** calls part game_files's items_begin, which puts a part's image back as it was) */
static unsigned sl_item, sm_item;
static unsigned char sl_kind, sl_held;

#pragma code-name (push, "SW_missiles_CODE")
#pragma rodata-name (push, "SW_missiles_RODATA")

/* A missile's short range, in squares (the book's Combat 16 Missile Data Table's; a thing thrown, the catalogue's) */
static unsigned char __fastcall__ reach_of (unsigned char k)
{
    static const unsigned char r[5] = { 15, 20, 25, 30, 20 };   /* (Sling, shortbow, longbow, hartbow, crossbow) */

    if (IS_LAUNCHER (k)) {
        return r[k - KI_SLING];
    }
    cat_map ();
    k = throws[k < KI_COUNT ? k : 0];
    hub_map (0);
    return k;
}

static unsigned char __fastcall__ span (int dx, int dy)
{
    dx = dx < 0 ? -dx : dx;
    dy = dy < 0 ? -dy : dy;
    return dx > dy ? (dx > 255 ? 255 : dx) : (dy > 255 ? 255 : dy);
}

/* ---- The line of fire (lof: no part called: line.inc's line in this part, ln_pass in the main RAM) */
#pragma bss-name (push, "SW_missiles_RODATA")
static unsigned char lsn, lme, ltgt, ld, lcover, lback;
#pragma bss-name (pop)

/* Someone at ln_x, ln_y on sn (the character, an actor) but the shooter and the target (me, tgt: an actor's entry, 0xFE
** the character): 1 */
static unsigned char __fastcall__ someone (unsigned char sn, unsigned char me, unsigned char tgt)
{
    struct actor* a = HUB->actor;
    unsigned char k;

    hub_map (0);
    if (me != 0xFE && tgt != 0xFE && sn == HUB->pc.sn && ln_x == HUB->pc.x && ln_y == HUB->pc.y) {
        return 1;
    }
    for (k = 0; k < NACTORS; ++k, ++a) {
        if (k != me && k != tgt && a->state && a->sn == sn && a->x == ln_x && a->y == ln_y) {
            return 1;
        }
    }
    return 0;
}

/* (line.inc's ln_way for a missile's line: someone in its n-th square (from the target, lback), the target not as far
** beyond again) */
static unsigned char __fastcall__ in_way (unsigned char n)
{
    return ld < 2 * (lback ? ld - n : n) && someone (lsn, lme, ltgt);
}

/* The line from sx, sy to tx, ty on sn, a missile's (line.inc's: the squares the eye's line goes through, drawn from
** the character's end if it's at either, from its eyes by its body's position, as its look's; else from the
** shooter's): 0 clear (lcover: the target behind cover, beside a slit or a window the line comes through), SH_LINE
** (rock, a wall, a door shut, glass, closed shutters, a floor above the line), SH_WAY (someone in it, the target not
** as far beyond again) */
static unsigned char __fastcall__ lof (unsigned char sn, unsigned sx, unsigned sy, unsigned tx, unsigned ty,
    unsigned char me, unsigned char tgt)
{
    unsigned char r;

    lsn = sn;
    lme = me;
    ltgt = tgt;
    ld = span ((int) (tx - sx), (int) (ty - sy));
    hub_map (0);
    ln_eye = me == 0xFE || tgt == 0xFE ? LN_EYES (HUB->pc.pos) : LN_EYE;
    ln_way = in_way;
    r = (lback = tgt == 0xFE) != 0 ? line (sn, tx, ty, sx, sy, LN_FIRE) : line (sn, sx, sy, tx, ty, LN_FIRE);
    ln_way = 0;
    lcover = (lback ? ln_first : ln_last) == 2 && ln_n > 1;
    return r == LN_WAY ? SH_WAY : r ? SH_LINE : 0;
}

/* ---- What an actor shoots with (arms: the character's, who 0; body bd's, its own, its did's things, IW_DEN, and
** what's in them), sl_item ...: 1 a launcher (sl_kind its kind), 2 one in hand, 0 none */
#define mine(i, who)    (t_holder (i) == TO_KEY (who))   /* (tprim.c's) */

static unsigned char __fastcall__ arms (unsigned char who)
{
    unsigned i, best = 0;
    unsigned char f, k, h = 0xFF, mk;

    sl_item = sm_item = 0;
    sl_held = 0;
    for (i = 0; (i = items (i, IN_ACTOR | IN_ITEM | IN_DEN, 0)) != 0; ) {
        k = ip->kind;
        f = ip->flags;
        if (IS_LAUNCHER (k) && (!sl_item || ((f & I_HELD) && !sl_held)) && mine (i, who)) {
            sl_item = i;
            sl_kind = k;
            sl_held = (f & I_HELD) != 0;
        }
    }
    if (!sl_item) {
        hub_map (0);
        return 0;
    }
    if (item_at (sl_item)->shut & IS_NOCKED) {
        sm_item = sl_item;                      /* (Loaded: its missile in it) */
        hub_map (0);
        return 1 + sl_held;
    }
    mk = sl_kind == KI_SLING ? KI_STONES : sl_kind == KI_CROSSBOW ? KI_BOLTS : KI_ARROWS;
    for (i = 0; (i = items (i, IN_ACTOR | IN_ITEM | IN_DEN, 0)) != 0; ) {
        if (ip->kind == mk && mine (i, who)) {   /* (Carried loose on it too, an actor's as the character's: one17's) */
            f = who ? 0 : handy (i) != 0;       /* (The handiest: in a quiver, on the belt, before the pack's) */
            if (f < h) {
                h = f;
                best = i;
            }
        }
    }
    sm_item = best;
    hub_map (0);
    return 1 + sl_held;
}

/* ---- A shot (or a throw) by att (0 the character, else an actor's entry plus 1; body bd the denizen in it) at def,
** its aim z, from sx, sy at tx, ty on sn: its launcher's (sl_*, sm_item) or the thing thrown (thr, its kind tk): its
** range, its line, the referee asked (part fight_blows's blow), its missile taken and fallen.  0 if it was shot, or if the
** shooter's turn went getting up or taking up its weapon; else why not (SH_*) */
unsigned char __fastcall__ s_mfire (unsigned char att, unsigned char def, unsigned char z, unsigned char sn,
    unsigned sx, unsigned sy, unsigned tx, unsigned ty, unsigned thr, unsigned char tk)
{
    unsigned char d = span ((int) (tx - sx), (int) (ty - sy)), band, out, mk, c;
    struct item* p;

    mk = thr ? tk : sl_kind;
    c = reach_of (mk);
    if (thr && (z & AIM_HARD)) {
        c <<= 1;                                /* (Thrown hard: twice as far, 10 less, as a throw at a thing: HOUSE.md's) */
    }
    for (band = 0; band < 4 && d > (unsigned) (c << band); ++band) {
    }
    if (band >= (thr ? 4 : BANDS)) {
        return SH_RANGE;
    }
    if ((out = lof (sn, sx, sy, tx, ty, att ? att - 1 : 0xFE, def ? def - 1 : 0xFE)) != 0) {
        return out;
    }
    if (def) {                                  /* (Its mark aware of it, by the defender's side, whoever shoots: an actor
                                                **   about, not roaming unaware; the character sees its shooter: one17's) */
        hub_map (0);
        c = (def == bk + 1 ? bd.doing : HUB->actor[(def - 1) & 7].doing) == DO_ROAM;
    } else {
        c = !(*at (sn, sx, sy) & T_VIS);
    }
    hub_map (0);
    mshot.kind = mk;
    mshot.band = band;
    mshot.flags = (lcover ? MS_COVER : 0) | (c ? MS_UNAWARE : 0) | (thr && (z & AIM_HARD) ? MS_HARD : 0);
    bev.who = att;                              /* (The shooter, any actor: part blow_go's den_blow's, a stray's way) */
    den_blow (def, (z & ~AIM_HARD) | AIM_FIRE);               /* (Part fight_blows's blow, the missile's: how it came out, told, bev's) */
    if ((out = bev.x[1]) == 0xFF || out == O_RISE || out == O_REARM) {
        return out == 0xFF ? SH_CANT : 0;       /* (None struck; or its turn went getting up, taking up its weapon) */
    }
    if (!thr) {
        p = item_at (sm_item);                  /* (Its missile: the launcher unloaded, or one from the lot) */
        if (sm_item == sl_item) {
            p->shut &= ~IS_NOCKED;
        } else if (p->qty > 1) {
            --p->qty;
        } else {
            p->kind = 0;
        }
    }
    return 0;                                   /* (Where it falls the caller's, part shots's: mfall, a call less deep,
                                                **   2026-10-30) */
}

/* ---- The part's calls */

/* Whether the character can shoot at actor k (k its entry plus 1: fighting on's, part engage's fight_reach, pshoot's): 2
** if it can (within range, seen, a clear line, a missile to hand), 1 if it's senseless (the same), 0 not (a thing
** thrown: one throw, no fighting on); within z bands of its range (the auto-target range, the hub's pc_auto), 0 all it
** may (2026-10-30) */
static unsigned char __fastcall__ shot_reach (unsigned char k, unsigned char z)
{
    struct actor* a = &HUB->actor[(k - 1) & 7];
    unsigned char d, sn;
    unsigned tx, ty;

    hub_map (0);
    if (!k || !a->state || (sn = a->sn) != HUB->pc.sn || !IS_LAUNCHER (SK_KIND (fstrike))) {
        return 0;
    }
    d = a->doing == DO_DOWN ? 1 : 2;
    tx = a->x;
    ty = a->y;
    if (!arms (0) || !sm_item || !(*at (sn, tx, ty) & T_VIS)) {
        return 0;
    }
    hub_map (0);
    if (span ((int) (tx - HUB->pc.x), (int) (ty - HUB->pc.y)) > (unsigned) (reach_of (sl_kind) << ((z && z < BANDS ? z :
        BANDS) - 1)) ||
        lof (sn, HUB->pc.x, HUB->pc.y, tx, ty, 0xFE, (k - 1) & 7)) {
        d = 0;
    }
    hub_map (0);
    return d;
}

/* What body bd throws (slice 4.7's left, 2026-10-30: HOUSE.md's the denizens throwing): a thing made to be thrown (a
** taburi, a shorkana: the book's), in hand or at its belt; else a dagger, a knife, a spear, a hatchet, an axe in its hand,
** if it keeps another weapon to fight with; in hand the first.  Its thing (*tk its kind), or 0 none */
static unsigned __fastcall__ to_throw (unsigned char* tk)
{
    unsigned i, best = 0;
    unsigned char k, f, s, top = 0, nw = 0;

    for (i = 0; (i = items (i, IN_DEN | IN_ITEM, 0)) != 0; ) {
        k = ip->kind;
        f = ip->flags & I_HELD;
        if (!mine (i, 1)) {
            continue;
        }
        hub_map (KIND_BANK);
        s = CATALOGUE[k].craft == AP_WEAPON && (CATALOGUE[k].flags & (K_HAND | K_WEAR)) == K_HAND;
        if (!s) {
            continue;
        }
        ++nw;
        s = k == KI_TABURI || k == KI_SHORKANA ? 3 + (f != 0) : f && (k == KI_DAGGER || k == KI_KNIFE || k == KI_SPEAR ||
            k == KI_HATCHET || k == KI_AXE) ? 2 : 0;
        if (s > top) {
            top = s;
            best = i;
            *tk = k;
        }
    }
    return top > 2 || (top && nw > 1) ? best : 0;
}

/* Part missiles's calls: SO_ARMS what an actor shoots with (arms', k who: 0 the character, 1 body bd); SO_REACH whether the
** character can shoot at k (its entry plus 1), within z bands; SO_DEN what body bd has to shoot or throw (part shots's
** den_shot, in one look: the part's swap once, 2026-10-30), DS_*: its launcher with a missile for it (sl_*, sm_item),
** in hand or not, or its launcher spent in its hand (to let fall) and a thing to throw (sm_item, its kind sl_kind: none
** of a launcher's then), in hand or to draw; DS_LINE, a shot at its mark k (0 the character, else an actor's entry plus
** 1, any actor: one17's) from where it stands (on its stratum; in range: a launcher's bands, a thing thrown's short and
** medium; a clear line); SO_FOE part shots's pc_shot's */
unsigned char __fastcall__ s_shot_op (unsigned char op, unsigned char k, unsigned char z)
{
    const struct actor* q;
    unsigned t, tx, ty;
    unsigned char r, tk, ti, ok;

    hub_map (0);
    switch (op) {
    case SO_ARMS:
        return arms (k);
    case SO_REACH:
        return shot_reach (k, z);
    }
    ok = 1;                                     /* (Its mark: the character, or an actor on its stratum) */
    tx = bpx;
    ty = bpy;
    ti = 0xFE;
    if (k) {
        q = &HUB->actor[ti = (k - 1) & 7];
        ok = q->state && q->sn == bd.sn;
        tx = q->x;
        ty = q->y;
    }
    k = 0;
    z = BANDS;
    if ((r = arms (1)) != 0 && sm_item) {
        r = r == 2 ? DS_HELD : DS_BOW;
    } else {
        r = r == 2 ? DS_SPENT : 0;
        if (!(t = to_throw (&tk))) {
            hub_map (0);
            return r;
        }
        hub_map (0);
        r |= item_at (t)->flags & I_HELD ? DS_THROW : DS_DRAW;
        sm_item = t;
        sl_kind = k = tk;
        z = 2;
    }
    if (ok && span ((int) (tx - bd.x), (int) (ty - bd.y)) <= (unsigned) (reach_of (k ? k : sl_kind) << (z - 1)) &&
        !lof (bd.sn, bd.x, bd.y, tx, ty, bk, ti)) {
        r |= DS_LINE;
    }
    hub_map (0);
    return r;
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part gather: the missiles gathered again */
#pragma code-name (push, "SW_gather_CODE")
#pragma rodata-name (push, "SW_gather_RODATA")

/* E_TASK told (w1, b), by the world's one sender (dq0w.c's event: this part's copy and part missile_fall's gone, 2026-11-11) */
#define told(w1, b)     (evb = (b), event (E_TASK, 0, (w1)))

/* Lot kind k a missile of family f (0: any) */
static unsigned char __fastcall__ missile (unsigned char k, unsigned char f)
{
    return k == KI_ARROWS ? !f || f == FM_ARROW : k == KI_BOLTS ? !f || f == FM_BOLT : k == KI_STONES && (!f || f ==
        FM_SHOT);
}

/* Lot n of missiles taken up into the carrier of its family on the character (a quiver its arrows, a bolt case its
** bolts: the catalogue's slots, the carrier's family alone), the first with room for it, joined to the lot there (2026-10-30:
** gathered into the quiver, not the pack): 1; or 0, none with room (the pack's, carry's) */
static unsigned char __fastcall__ into_carrier (unsigned n)
{
    unsigned c, i;
    unsigned char k = item_at (n)->kind, f, q;
    struct item* p;

    hub_map (KIND_BANK);
    f = CATALOGUE[k].slots;
    for (c = 0; (c = items (c, IN_ACTOR | IN_ITEM, 0)) != 0; ) {
        k = ip->kind;
        hub_map (KIND_BANK);
        if (CATALOGUE[k].slots == f && (CATALOGUE[k].flags & K_CONTAINER) && on_pc (c) &&
            bulk_in (c) + bulk_of (n) <= (hub_map (KIND_BANK), CATALOGUE[k].cap_bulk)) {
            break;
        }
    }
    if (!c) {
        hub_map (0);
        return 0;
    }
    p = item_at (n);
    p->where = IW_ITEM;
    p->x = c;
    p->flags = (p->flags & ~(I_HELD | I_WORN | I_HIDDEN)) | I_KNOWN;
    k = p->kind;
    q = p->qty;
    for (i = 0; (i = items (i, IN_X | IN_ITEM, c)) != 0; ) {
        if (i != n && ip->kind == k && !(ip->flags & (I_NAMED | I_HIDDEN)) && ip->qty + q <= 250) {
            ip->qty += q;                       /* (Joined to the lot there) */
            item_at (n)->kind = 0;
            break;
        }
    }
    hub_map (0);
    return 1;
}

/* ---- Gathering (I_GATHER: "gather the arrows"): the missiles lying where the character sees them, on its stratum
** within GATHER_D squares, of the family said (FM_*, 0 any), each walked over to and taken up in turn (as a thing
** taken up is, things.c's carry: put back in the quiver by the player, "put the arrows in the quiver"), the
** nearest first, a lot it can't get to passed by (two at most); none left, told how many (TE_GATHERED, the last's kind
** times 256, b the count).  As it's free (the main loop's, act.gath): 2 walking or taking up, 0 done.  A walk to a lot
** cut short at a body walks on only if the way has cleared since the stop; a body still in its way (or one that refuses
** it as it sets out) ends the gathering, told once, what it gathered told, nothing else (the user's, 2026-12-10, every
** walk over to a thing).  Its state the main RAM's (kept through the parts it calls) */
#define GATHER_D        12
static unsigned char gcount, glast;          /* (act.gath: the family, FM_*, plus 0x80) */
static unsigned char gat;                       /* (Where it was as it last set out, a hash) */
static unsigned gtried[1];                      /* (The lot passed by) */
extern unsigned char way_told, walk_on, way_den;    /* (dq0w.c's: a body in its way told; go_to's walk on; go_to's
                                                **   refusal for a body in its way) */

static unsigned char gather_on (void)
{
    unsigned i, n = 0, px, py, x, y;
    unsigned char d, best = 0xFF, sn, k;

    hub_map (0);
    sn = HUB->pc.sn;
    px = HUB->pc.x;
    py = HUB->pc.y;
    for (i = 0; (i = items (i, IN_SQUARE, 0)) != 0; ) {
        x = ip->x;
        y = ip->y;
        if (ip->sn != sn || (ip->flags & (I_KNOWN | I_HIDDEN)) != I_KNOWN || !missile (ip->kind, act.gath & 0x7F) ||
            i == gtried[0] ||
            (unsigned) (x - px + GATHER_D) > 2 * GATHER_D || (unsigned) (y - py + GATHER_D) > 2 * GATHER_D) {
            continue;
        }
        d = (unsigned char) (x > px ? x - px : px - x) + (unsigned char) (y > py ? y - py : py - y);
        if (d < best && (d <= 2 || (*at (sn, x, y) & T_VIS))) {
            best = d;
            n = i;
        }
    }
    hub_map (0);
    if (!n) {
        act.gath = 0;
gathered:
        told (TE_GATHERED | (unsigned) glast << 8, gcount);
        return 0;
    }
    x = item_at (n)->x;
    y = item_at (n)->y;
    k = item_at (n)->qty;
    glast = item_at (n)->kind;
    hub_map (0);
    if (!in_reach (n)) {
        if (gat == (unsigned char) (px + (py << 4)) && !way_told) {
            gtried[0] = n;            /* (No nearer: passed by; cut short at a body, on only if the way's cleared) */
        } else {
            gat = px + (py << 4);
            walk_on = way_told != 0;            /* (Cut short at a body, told: on only if the way's cleared) */
            go_to (x, y);
            if (way_den) {
                walk_on = act.gath = 0;         /* (A body still in its way, told: the gathering's end) */
                if (gcount) {
                    goto gathered;
                }
                return 0;
            }
            walk_on = 0;
        }
        return 2;
    }
    if (!into_carrier (n) && !carry (n, 0)) {
        gtried[0] = n;               /* (No room for it) */
        return 2;
    }
    gcount = gcount + k > 255 ? 255 : gcount + k;
    hub_map (0);
    HUB->pc.ready = HUB->now + 20;             /* (Stooped for and taken up: two seconds) */
    return 2;
}

/* A gathering's next, as the character's free (act_next's: dq0w.c's next_[], its stub; the main RAM's room, one20d's) */
unsigned __fastcall__ s_gath_op (unsigned char op, unsigned char a);
unsigned char s_gath_on (void)
{
    return s_gath_op (GO_ON, 0);
}

/* Part gather's calls: GO_GATHER a gathering begun (a the family); GO_ON its next */
unsigned __fastcall__ s_gath_op (unsigned char op, unsigned char a)
{
    if (op == GO_ON) {
        return gather_on ();
    }
    gcount = glast = 0;
    gat = 0xFF;
    memset (gtried, 0, sizeof gtried);
    act.gath = a | 0x80;
    act_plan (AK_GATH);
    return 0;
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part shots: the character's shot, and where a missile falls */
#pragma code-name (push, "SW_shots_CODE")
#pragma rodata-name (push, "SW_shots_RODATA")

static unsigned char __fastcall__ span67 (int dx, int dy)
{
    dx = dx < 0 ? -dx : dx;
    dy = dy < 0 ? -dy : dy;
    return dx > dy ? (dx > 255 ? 255 : dx) : (dy > 255 ? 255 : dy);
}

void den_equip (void);                          /* (Part den_things's, wlimbs.c's: body bd's things told the referee) */
extern unsigned char den_eq_all;                /* (wlimbs.c's: told though nothing's left) */

/* A shot or a throw (part missiles's mfire, its arguments), and where its missile falls after it (part missile_fall's mfall, called
** from here: a swapped call less deep, 2026-10-30): mfire's value */
static unsigned char __fastcall__ fire (unsigned char att, unsigned char def, unsigned char z, unsigned char sn,
    unsigned sx, unsigned sy, unsigned tx, unsigned ty, unsigned thr, unsigned char tk)
{
    unsigned char r = mfire (att, def, z, sn, sx, sy, tx, ty, thr, tk), o = bev.x[1];

    if (!r && o != O_RISE && o != O_REARM) {
        mfall (sn, sx, sy, tx, ty, o, thr ? tk : sl_kind == KI_SLING ? KI_STONES : sl_kind == KI_CROSSBOW ? KI_BOLTS :
            KI_ARROWS, thr);
        if (att) {                              /* (Out of the shooter's hands and off it, every actor's alike (the
                                                **   user's playtest, 2026-11-20: a dagger thrown and missed, then a
                                                **   block made with it): the referee told what it holds now, as a
                                                **   thing let fall is (wlimbs.c's den_drop's, drop_held's) */
            if (thr) {
                den_eq_all = 1;                 /* (Told even if it was the last thing it had) */
                den_equip ();                   /* (Body bd's: the thrower's; a launcher's missile, its load none) */
            }
        } else {
            hub_map (0);
            if (thr && fstrike == SK_OF (tk)) {
                fstrike = SK_BEST;       /* (What it threw no longer what it strikes with: drop_held's) */
            }
            equip_now ();                       /* (What's to hand, its load the lighter: the referee's) */
            if (thr) {
                light_now ();                   /* (Its light, a torch thrown; what it carries, the UI's first words') */
            } else {
                ix_make ();                     /* (A missile the fewer: the UI's first words', its counts) */
            }
        }
    }
    return r;
}

/* Body bd about to strike in melee (part fight_blows's den_blow): a launcher it holds let fall at its feet, its hands free for
** its weapon (dropped, no time: the book's; told, WB_DROP) */
static void den_unbow (void)
{
    struct item* p;

    if (shot_op (SO_ARMS, 1, 0) != 2) {
        return;
    }
    p = item_at (sl_item);
    p->where = IW_SQUARE;
    p->sn = bd.sn;
    p->x = bd.x;
    p->y = bd.y;
    p->owner = p->hide = 0;
    p->flags = (p->flags & ~(I_HELD | I_WORN)) | I_KNOWN;
    hub_map (0);
    limb_news (WB_DROP | (unsigned) sl_kind << 8, bk + 1);
    den_eq_all = 1;
    den_equip ();                               /* (The referee told it's gone from its hands: den_drop's) */
}

/* A denizen's shot or throw (body bd, entry bk: its intent's, I_ATTACK's AIM_SHOT, part fight_blows's den_blow) at def (0 the
** character, else an actor's entry plus 1: any actor, the character's shot's one path, one17's), thrown hard if its aim
** says so (h AIM_HARD, as the character's: its mind's; its aim the middle): what it has to shoot or throw, and whether
** it has a shot at def, part missiles's (SO_DEN: one
** look, its swap once, the answers' time); its launcher taken in hand first, what it holds put up (its round's, part
** 60's den_draw: the book's grope; a light it holds, no shot: AG_SHOOTS gone till its things change), a missile of its
** own for it; its missiles spent, its launcher let fall and a thing to throw (to_throw's: drawn first, its round's);
** none to be had, out of range, no clear line: AG_NOSHOT, its mind's to close with the character till the character
** moves (part den_bodies's).  A thing thrown within the medium band (the house's) */
static void __fastcall__ den_shot (unsigned char def, unsigned char h)
{
    unsigned char g = AG_SHOOTS, r;             /* (What's lost if there's no shot: its shooting, else this shot) */
    unsigned tx, ty;

    hub_map (0);
    HUB->agear[bk] &= ~AG_NOSHOT;               /* (A shot looked for: none from here, set again) */
    if ((r = shot_op (SO_DEN, def, 0)) & DS_SPENT) {
        den_unbow ();                           /* (Its missiles spent: its launcher let fall; then what it throws,
                                                **   looked at again: den_unbow's arms the main RAM's sl_*) */
        r = shot_op (SO_DEN, def, 0);
    }
    if (!(r & (DS_BOW | DS_HELD | DS_THROW | DS_DRAW))) {
        goto none;                              /* (Nothing to shoot or throw: it closes with the character) */
    }
    g = AG_NOSHOT;
    if (!(r & DS_LINE)) {
        goto none;                              /* (No shot from here: none readied for it) */
    }
    if (r & (DS_BOW | DS_DRAW)) {
        if (den_draw (sl_kind)) {               /* (Taken in hand, what it holds put up: its round's) */
            return;
        }
        g = AG_SHOOTS;
        goto none;
    }
    if ((r & DS_HELD) && sm_item != sl_item && sl_kind == KI_CROSSBOW) {
        hub_map (0);
        bd.ready += HUB->round;                 /* (A crossbow's load a round more) */
    }
    hub_map (0);
    tx = def ? HUB->actor[def - 1].x : bpx;     /* (Its mark's square: SO_DEN's, on its stratum) */
    ty = def ? HUB->actor[def - 1].y : bpy;
    den_xs = def << 4 | 1;                        /* (Its mark, E_DEN's foe: "The bandit takes aim at the giant rat.") */
    den_told (DE_AIMS, 1, bd.x, bd.y);         /* ("The bandit takes aim at you.": the shot begun, the character's "You
                                                **   take aim at ..." the other way round, 2026-11-18) */
    if (fire (bk + 1, def, Z_MID | h, bd.sn, bd.x, bd.y, tx, ty, r & DS_THROW ? sm_item : 0, sl_kind)) {
        hub_map (0);
        HUB->agear[bk] |= AG_NOSHOT;
    }
    return;
none:
    hub_map (0);                                /* (Its round given back: free now, nothing done) */
    HUB->agear[bk] = g == AG_NOSHOT ? HUB->agear[bk] | AG_NOSHOT : HUB->agear[bk] & ~AG_SHOOTS;
    bd.ready = blow_t ? blow_t : HUB->now;      /* (At its blow's moment, its intent's: 2026-11-13) */
}

/* The character's shot at actor k (part fight_blows's pc_blow, pshoot's: the world's fstrike SK_OF what it shoots with,
** a launcher, or the thing it throws; its aim faim): the shot, its missile, its time (a crossbow's load a round
** more, a missile not handy its reach); one carried not in hand taken up first (its round's, TE_READIED); not to be shot, told (E_TASK
** TE_NO_SHOT, b why: SH_*) and the fight given up */
unsigned char __fastcall__ s_pc_shot (unsigned char k)
{
    unsigned char tk, why = 0, sn, ar;
    unsigned tx, ty, thr = 0;
    struct msg m;
    struct item* p;

    if (k >= PS_DEN && k < PS_AUTO) {           /* (Body bd's shot or throw at its mark (k's low bits: 0 the character,
                                                **   else an actor's entry plus 1), hard (PS_HARD); its unbow: part
                                                **   fight_blows's den_blow's) */
        den_shot (k & 0x0F, k & PS_HARD ? AIM_HARD : 0);
        return 0;
    }
    if (k == PS_UNBOW) {
        den_unbow ();
        return 0;
    }
    hub_map (0);
    ar = fstrike;
    if (k == PS_AUTO) {                         /* (Its auto-target range set, the player's, and none beside it to
                                                **   fight: fighting on's, part engage's; its launcher and a missile for it
                                                **   to hand, what it shoots with, the foe found) */
        if (!shot_op (SO_ARMS, 0, 0) || !sm_item) {
            return 0;
        }
        hub_map (0);
        fstrike = SK_OF (sl_kind);
        k = 0xFF;
    }
    if (k == 0xFF) {                            /* (The foe it turns its missiles to: the nearest hostile it can shoot
                                                **   at, not fleeing, fighting on's, part engage's fight_foe; its range the
                                                **   launcher's bands, or the auto-target range the player set, the
                                                **   hub's pc_auto: 2026-10-30) */
        for (why = 0xFF, k = 0; k < NACTORS; ++k) {
            hub_map (0);
            if (HUB->actor[k].state && HUB->actor[k].attitude == AT_HOSTILE && HUB->actor[k].doing < DO_FLEE &&
                shot_op (SO_REACH, k + 1, HUB->pc_auto) == 2) {
                hub_map (0);
                sn = span67 ((int) (HUB->actor[k].x - HUB->pc.x), (int) (HUB->actor[k].y - HUB->pc.y));
                if (sn < why) {
                    why = sn;
                    thr = k + 1;
                }
            }
        }
        hub_map (0);
        if (!thr) {
            fstrike = ar;                /* (None: what it shoots with as it was) */
        }
        return (unsigned char) thr;
    }
    tk = SK_KIND (fstrike);
    sn = HUB->pc.sn;
    BD_GET (k);
    tx = bd.x;
    ty = bd.y;
    if (!bd.state || bd.sn != sn) {
        why = SH_GONE;
    } else if (IS_LAUNCHER (tk)) {
        why = !(ar = shot_op (SO_ARMS, 0, 0)) ? SH_NONE : !sm_item ? SH_SPENT : 0;
        hub_map (0);
        fstrike = SK_OF (sl_kind);       /* (What it shoots with: the referee's, the words') */
        if (!why && ar < 2) {                 /* (Carried, not in hand: taken up, both hands but a sling's, if
                                                **   they're free, its round's grope, the book's; its shot the next) */
            for (thr = 0; (thr = items (thr, IN_FLAGS | IN_ACTOR, I_HELD)) != 0 && ip->x; ) {
            }
            if (thr) {
                why = SH_HANDS;
            } else {
                p = item_at (sl_item);
                p->where = IW_ACTOR;
                p->x = 0;
                p->sn = tk = sl_kind == KI_SLING ? IH_RIGHT : IH_BOTH;
                p->flags = (p->flags & ~I_WORN) | I_HELD;
                hub_map (0);
                fshand = tk;
                equip_now ();
                ix_make ();                     /* (In hand now: the UI's first words') */
                why = 0xFF;                     /* (Told: TE_READIED, its kind) */
            }
        }
        if (!why && sm_item != sl_item) {       /* (Not loaded: its load first, a crossbow's a round more; one not
                                                **   handy, its reach owed) */
            if (handy (sm_item)) {
                reach_from (sm_item);
                thr = reach_done (0);
                pextra = 0;
                hub_map (0);
                HUB->pc.ready += thr;
                thr = 0;
            }
            hub_map (0);
            if (sl_kind == KI_CROSSBOW) {
                HUB->pc.ready += HUB->round;
            }
        }
    } else {
        while ((thr = items (thr, IN_FLAGS | IN_ACTOR, I_HELD)) != 0 && (ip->kind != tk || ip->x)) {
        }
        why = thr ? 0 : SH_NONE;
    }
    if (!why) {
        hub_map (0);
        why = fire (0, k + 1, faim, sn, HUB->pc.x, HUB->pc.y, tx, ty, thr, tk);
        BD_PUT ();
        ++HUB->den_seq;
    }
    hub_map (0);
    if (why) {
        m.w1 = TE_READIED | (unsigned) sl_kind << 8;
        if (why != 0xFF) {
            pshoot = 0;
            HUB->pc_task.foe = 0;               /* (No shot: the fight given up, told why; one fought on after it with
                                                **   what it holds) */
            fstrike = SK_BEST;
            m.w1 = TE_NO_SHOT;
        }
        m.kind = E_TASK;
        m.who = 0;
        m.b = why;
        m.t = HUB->now;
        hub_event (&m);
    }
    return 0;
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part missile_fall: where a missile falls, a miss's stray (part shots's till 2026-10-30, its room: the denizens' shots), and a
** launcher loaded */
#pragma code-name (push, "SW_missile_fall_CODE")
#pragma rodata-name (push, "SW_missile_fall_RODATA")

static unsigned char __fastcall__ span68 (int dx, int dy)
{
    dx = dx < 0 ? -dx : dx;
    dy = dy < 0 ? -dy : dy;
    return dx > dy ? (dx > 255 ? 255 : dx) : (dy > 255 ? 255 : dy);
}

/* Whether a missile goes on through square x, y of sn (a missile's line's, line.inc's: the floor, a door open, bars, a
** slit, a window without glass) */
#define on_through(sn, x, y)    ln_pass ((sn), (x), (y), LN_FIRE)

/* Body k (an actor's entry) copied out (bd, bk: BD_GET's), as a call (the part's room) */
static void __fastcall__ bd_get (unsigned char k)
{
    BD_GET (k);
}

/* A miss's stray (the book's: Combat 15, a missile shot at one engaged in melee, a miss striking a randomly determined
** one beside it half the time; Combat 17, a mark not engaged, a nearby one a fifth of the time; the user's, 2026-11-03:
** "follow the book"; every shooter's and thrower's, at anyone, the character too: 2026-10-30): the one struck chosen among
** those on the squares about the mark (s's tx, ty on sn: the character, the actors; not the shooter, at sx, sy), the mark
** engaged if it or one beside it is in a fight (doing DO_FIGHT), struck (the referee's MS_STRAY, part fight_blows's blow: a strike, no test; mshot's
** kind what it was shot with, s's thr the thing thrown, its band kept; bev's who the shooter, 0 the character, else the
** actor plus 1, wfight.c's den_blow's), told as a blow (FW_STRAY's words).  Who it struck (0xFE the character, else the
** actor's entry), or 0xFF none; body bd and bk as they were (the caller's) */
static unsigned char __fastcall__ struck (unsigned char k, unsigned char sh, unsigned thr)
{
    unsigned char was = bk;

    BD_PUT ();                                  /* (The body in hand, the mark's or the shooter's, kept) */
    mshot.kind = thr ? item_at (thr)->kind : sl_kind;
    hub_map (0);
    mshot.flags = MS_STRAY;
    bev.who = sh;
    bd_get (k == 0xFE ? sh - 1 : k);            /* (The character struck: the shooter's the body in it) */
    den_blow (k == 0xFE ? 0 : k + 1, Z_MID | AIM_FIRE);
    BD_PUT ();
    bd_get (was);
    ++HUB->den_seq;
    return k;
}

static unsigned char __fastcall__ stray (const struct stray* s)
{
    unsigned char c[NACTORS + 1], n = 0, k, sh = 0, eng = 0;
    struct actor* a;

    hub_map (0);
    if (HUB->pc.sn == s->sn && span68 ((int) (HUB->pc.x - s->tx), (int) (HUB->pc.y - s->ty)) == 1) {
        c[n++] = 0xFE;
    }
    for (k = 0, a = HUB->actor; k < NACTORS; ++k, ++a) {
        if (a->state && a->sn == s->sn) {
            if (a->x == s->sx && a->y == s->sy) {
                sh = k + 1;                     /* (The shooter: an actor) */
            } else if (span68 ((int) (a->x - s->tx), (int) (a->y - s->ty)) <= 1) {
                eng |= a->doing == DO_FIGHT;    /* (The mark, or one beside it, in a fight) */
                if (a->x != s->tx || a->y != s->ty) {
                    c[n++] = k;
                }
            }
        }
    }
    if (!sh && n && c[0] == 0xFE) {
        c[0] = c[--n];                          /* (The character the shooter: not struck by its own) */
    }
    if (!n || wroll (100) >= (eng ? 50 : 20)) {
        return 0xFF;
    }
    return struck (c[wroll (n)], sh, s->thr);
}

/* Where a missile falls (part missiles's fire, out the blow's O_*), shot from sx, sy at the target's tx, ty on sn: a hit or a
** block at the target's feet, a miss on past it along the line (a square to four, short of what stops it), a wild one
** near the target; an arrow or a bolt broken by its chance (snaps; a bolt's the house's 15), lost; a launcher's missile
** gone wild lost one time in two besides (the user's "wild misses should possibly be lost"; how often the house's); a
** thing thrown (thr, its item) moved itself, never lost, a launcher's missile (kind mk) put down; known to the
** character (0xFF); or (out MF_LINE) the body a thing thrown at a square passed struck (things.c's s_throw_at, the user's,
** 2026-12-02: "A thing thrown or shot at a square may strike a body on its line: each body it passes is struck as a
** stray, a fifth of the time (Combat 17's stray), and judged as a blow at that body"): tx its entry (0xFE the character),
** by thing thr, thrown by mk (0 the character, else an actor plus 1), as a miss's stray is (struck's) */
unsigned char __fastcall__ s_mfall (unsigned char sn, unsigned sx, unsigned sy, unsigned tx, unsigned ty, unsigned char out,
    unsigned char mk, unsigned thr)
{
    unsigned x, y, lx, ly;
    signed char dx, dy;
    unsigned char k, c;
    struct item* p;
    struct stray st;

    if (out == MF_LINE) {
        return struck ((unsigned char) tx, mk, thr);
    }
    st.sn = sn;                                 /* (A miss's stray at one beside the mark: part gather's) */
    st.sx = sx;
    st.sy = sy;
    st.tx = tx;
    st.ty = ty;
    st.thr = thr;
    wkey (WD_SHOT | ((sx ^ sy << 6) & 0x0FFF), tx ^ ty << 6);    /* (Its dice its own: the shot's, the moment's) */
    x = tx;                                     /* (Where it falls) */
    y = ty;
    if ((out == O_MISS || out == O_DODGED) && (k = stray (&st)) != 0xFF) {
        hub_map (0);
        x = k == 0xFE ? HUB->pc.x : HUB->actor[k].x;   /* (A stray's: at the feet of the one it struck) */
        y = k == 0xFE ? HUB->pc.y : HUB->actor[k].y;
    } else if (out == O_MISS || out == O_DODGED) {     /* (On past it, along the line) */
        dx = (tx > sx) - (tx < sx);
        dy = (ty > sy) - (ty < sy);
        for (k = wroll (4) + 1; k; --k) {
            lx = x + dx;
            ly = y + dy;
            if (!on_through (sn, lx, ly)) {
                break;
            }
            x = lx;
            y = ly;
        }
    } else if (out == O_FUMBLE) {               /* (Wild: somewhere near) */
        lx = tx - 2 + wroll (5);
        ly = ty - 2 + wroll (5);
        if (on_through (sn, lx, ly)) {
            x = lx;
            y = ly;
        }
    }
    if (thr && (p = item_at (thr))->qty > 1) {
        --p->qty;                               /* (One of a lot thrown, a taburi of a handful: one laid where it
                                                **   falls, below, 2026-10-30) */
        thr = 0;
        out = O_MISS;                           /* (Thrown: never lost, wild or not) */
    }
    if (thr) {
        p->where = IW_SQUARE;                   /* (The thing itself, out of its hands: where it falls, anyone's;
                                                **   a denizen's own no longer, 2026-10-30) */
        p->sn = sn;
        p->owner = p->hide = 0;
    } else {
        cat_map ();
        c = mk == KI_BOLTS ? 15 : mk == snaps[0].kind ? snaps[0].chance : 0;   /* (A bolt's, the house's 15) */
        if (out == O_FUMBLE) {
            c = 50 + c / 2;                     /* (Wild: lost one time in two, else broken by its chance) */
        }
        hub_map (0);
        if (wroll (100) < c || !(thr = lay_body (mk, sn, x, y))) {
            return 0xFF;                        /* (Broken: lost) */
        }
        p = item_at (thr);
    }
    p->x = x;
    p->y = y;
    p->flags = (p->flags & ~(I_HELD | I_WORN)) | I_KNOWN;
    hub_map (0);
    return 0xFF;
}


static unsigned char __fastcall__ missile68 (unsigned char k, unsigned char f)
{
    return k == KI_ARROWS ? f == FM_ARROW : k == KI_BOLTS ? f == FM_BOLT : k == KI_STONES && f == FM_SHOT;
}

/* A launcher loaded (I_LOAD: "nock an arrow", "load the crossbow"): the one it holds (else none, SH_NONE), a missile
** of its family carried (none, SH_SPENT) set to it (its shut's IS_NOCKED; the lot the fewer), told (TE_LOADED, its kind
** times 256; b 1 if it was already): its time (a bow's or a sling's half a round, a crossbow's a round), 0 none */
unsigned s_load_go (void)
{
    unsigned i, n = 0, best = 0;
    unsigned char k, lk = 0, h = 0xFF, f;

    for (i = 0; (i = items (i, IN_FLAGS | IN_ACTOR, I_HELD)) != 0; ) {
        if (IS_LAUNCHER (k = ip->kind) && on_pc (i)) {
            lk = k;
            n = i;
        }
    }
    hub_map (0);
    if (!lk) {
        told (TE_NO_SHOT, SH_NONE);
        return 0;
    }
    if (item_at (n)->shut & IS_NOCKED) {
        told (TE_LOADED | (unsigned) lk << 8, 1);
        return 0;
    }
    f = FAM_OF (lk);
    for (i = 0; (i = items (i, IN_ACTOR | IN_ITEM, 0)) != 0; ) {
        if (missile68 (ip->kind, f) && on_pc (i) && (k = handy (i) != 0) < h) {
            h = k;
            best = i;
        }
    }
    if (!best) {
        told (TE_NO_SHOT, SH_SPENT);
        return 0;
    }
    if (h) {
        reach_from (best);
        reach_done (0);
    }
    if (item_at (best)->qty > 1) {
        --item_at (best)->qty;
    } else {
        item_at (best)->kind = 0;
    }
    item_at (n)->shut |= IS_NOCKED;
    told (TE_LOADED | (unsigned) lk << 8, 0);
    equip_now ();
    hub_map (0);
    return lk == KI_CROSSBOW ? HUB->round : HUB->round / 2;
}

#pragma code-name (pop)
#pragma rodata-name (pop)
