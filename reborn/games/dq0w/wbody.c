/*
** wbody.c - (dq0w) the denizens' bodies (DENIZENS.md: in the tasks), the world's as the character's is.  The
** denizens' task (games/dq0d) is their minds: it decides what each actor means to do and says so (the hub's di, a
** ring: hub.h's the denizens' intents), and the world carries it out by the character's rules: a square at a time
** (one it can walk, step_ok: no wall, no shut door; no one on it, nor the character, nor where the character's move
** ends), its time its step's, more uphill, steeply down, on steps, a diagonal seven feet (the character's own:
** dq0w.c's step_cost, one body rule, 2026-11-17); a
** dash past the character; a wait; come along with the character up or down; a blow (wfight.c's); a body come into
** its keeping, gone from it.  What the bodies do is told in the denizens' events (E_DEN: a step, a noise, the
** character noticed or lost), the world's to write.  Which the character sees is the senses' to decide (dq0p's
** dens.c, the world asking: dq0w.c's dens_seen).
**
** All of it swapped part den_bodies's (../dq0/swap.inc: dq0w.cfg's SW_den_bodies), called through its stubs (bank.s's).
*/

#include <stddef.h>
#include <string.h>
#include <hydra.h>
#include "../dq0/hub.h"
#include "hub0.h"
#include "world.h"
#include "wbody.h"
#include "trace.h"
unsigned __fastcall__ wade (unsigned w);        /* (things.h's: part water's, its actor times 256 and its step) */

#pragma local-strings (on)


struct actor bd;                                /* (wbody.h's: the main RAM's) */
unsigned btime;                                 /* (wbody.h's: body bd's step, its time, its pace's step, its flags) */
unsigned char bstep, bfl;
unsigned char bk;
unsigned bpx, bpy;
unsigned char bps;
struct msg bev;
unsigned char bleeds;
unsigned char poisoned, daff[1 + NACTORS], hband, tox_dead;   /* (wbody.h's: one15b's) */
unsigned char bclimb[NACTORS];                  /* (wbody.h's: each body's climb out of its pit so far, feet) */


#pragma code-name ("SW_den_bodies_CODE")
#pragma rodata-name ("SW_den_bodies_RODATA")

static unsigned __fastcall__ apart (int dx, int dy)
{
    if (dx < 0) {
        dx = -dx;
    }
    if (dy < 0) {
        dy = -dy;
    }
    return dx > dy ? dx : dy;
}

/* Anyone but body bk on square x, y: the character, where its move ends, another body (the hub's header in the
** window after) */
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

/* What lies between body bd and the character, for those who hear it (SOUND.md: E_DEN's x[3]), by the senses' sound
** layer (hub.h's SOUND_AT, slice 4.5's: round corners, a shut door or a wall on the way): the squares the sound goes
** past the line between them, a quarter (15 at most), and a shut door or a wall on the way times 16 (its two squares
** out of them); 15 not reached, or past the layer (beyond anyone's hearing of a step); 0 off its stratum.  The layer
** worked out where the character was a step or two before (the senses' to bring up to date as a denizen asks): from
** there, and those squares more */
static unsigned char between (void)
{
    unsigned char c, e, o;                      /* (On the C stack: the main RAM's none; another stratum's */
    int dx, dy;                                 /*   not heard, the layer's not its) */

    hub_map (SIGHT_BANK);
    dx = bd.x - SNDHEAD->x;
    dy = bd.y - SNDHEAD->y;
    c = SNDHEAD->ok && SNDHEAD->sn == bps && dx >= -SND_R && dx <= SND_R && dy >= -SND_R && dy <= SND_R ?
        SND_SQ (dx, dy) : SND_NONE;
    o = apart (bpx - SNDHEAD->x, bpy - SNDHEAD->y);
    hub_map (0);
    if (c >= 0x80) {
        return 15;
    }
    e = SND_COST (c) + o - apart (bd.x - bpx, bd.y - bpy) + 2 - (c & SND_AIR ? DOOR_SND : 0);
    e = (signed char) e < 0 ? 0 : e >> 2;
    return (e > 15 ? 15 : e) | (c & SND_AIR) >> 2;
}

/* Body bd's passing journalled as it leaves its square (the traces': trod.inc's): its kind's (0 none: not kept), the
** way h it went from there (| TS_NOWAY: a coarse move's, none known: its square come to; | TS_STAY, a stay there, no
** passing: its TQs h's high byte, the minds') */
#include "trod.inc"

static void __fastcall__ den_trod (unsigned h)
{
    struct tstep s;

    if (bd.kind) {
        s.kind = bd.kind;
        s.sn = bd.sn;
        s.head = h;
        s.stay = h >> 8;
        s.x = bd.x;
        s.y = bd.y;
        trod (&s);
    }
}

/* Body bd did what (DE_*), how loud (0-9): told (E_DEN), where it is, whether the character sees it now (beat_seen's:
** the senses' own rules of perception, hold round 4's P1), what lies between, if it's heard; the hub's header
** in the window after */
static void __fastcall__ told_den (unsigned char what, unsigned char loud)
{
    E_DEN_BETWEEN (bev) = loud ? between () : 0;
    E_DEN_SEEN (bev) = beat_seen (bk + 1);
    bev.kind = E_DEN;
    bev.who = bk + 1;
    E_DEN_DE (bev) = what;
    E_DEN_LOUD (bev) = loud;
    E_DEN_SX (bev) = bd.x;
    E_DEN_SY (bev) = bd.y;
    E_DEN_SN (bev) = bd.sn;
    E_DEN_DKIND (bev) = bd.kind;
    hub_map (0);
    bev.t = HUB->now;
    hub_devent (&bev);
}

/* ---- Body bd's step, every actor's (the one-path rewrite's step 6, one13's: one-path.md's 1.3 and 4.2; WORLD-MODEL.md's
** P2, Ti1): its way d (of the eight: a diagonal a diagonal way's, slant's), by the character's rules (dq0w.c's walk:
** step_cost's time, the step's hazards), each actor's step through it: its mind's I_STEP, a backing away
** (wstep.c's den_first); stc ST_COARSE no time (a coarse move's, a backing away's), ST_FEELS no darkvision,
** ST_TELL told as it's on (a backing away's: DE_MOVED, 1).
** Refused (its legs, someone there, a wall or a shut door): 0.  Stopped by the step's hazards before it (in a pit, a
** round's climb out; a trap ahead noticed, or known; stumbled in the dark and fallen): 1.  On it, its time spent, its
** hazards there (a trap set off; lamp oil, slipped in, the user's H15; rubble, water: part water's), 2; dead of them, 1 */
unsigned char stc;                              /* (wbody.h's) */
static unsigned char help;
static const unsigned char bit8[8] = { 1, 2, 4, 8, 16, 32, 64, 128 };
unsigned sx, sy;                                /* (zone.s's too) */

/* ---- Engagement by mover (HOUSE.md's engagement zones, the book's Combat 6; one16b's, the one-path rewrite's step 8,
** stage (b): every mover's square, not the character's alone).  An enemy of body bd's (side s: 0 the character, else an
** actor's entry plus 1) has a zone, its square and the eight round it, not round a corner, if it's on its feet, aware and
** not senseless nor asleep: the character, if bd's hostile or unfriendly to it (not hidden from it, not helpless); an
** actor, bd's foe or one whose foe bd is (the minds' foe: its target, or a rival faction's met) */
unsigned char zeng;                             /* (wbody.h's: an enemy come up beside, the engage test's) */

/* Square zx, zy beside square x, y, not round a corner (a diagonal with solid squares on both sides: the character's
** zone's rule, part engage's beside): 1 (zone.s's, the part's room) */
#pragma bss-name (push, "SW_den_bodies_RODATA")
unsigned zx, zy;                                /* (zone.s's too; in the part's image: no part called meanwhile) */
#pragma bss-name (pop)
unsigned char __fastcall__ zby (unsigned x, unsigned y);

/* Body bd's step to sx, sy, by an enemy at zx, zy (side s): out of its zone, s | 0x80 (a disengage's square: at its walk,
** told); come into it, zeng (the engage initiative test's, once its body's put back); else 0 (zone.s's) */
unsigned char __fastcall__ zone_by (unsigned char s);
void rouse (void);                              /* (zone.s's: body bd roused by intent dim, I_ROUSE; one16c's) */

/* Body bd's step to sx, sy: the enemy whose zone it leaves, or 0 (zone_by's): the character, if it's hostile or unfriendly
** to it (not hidden, not helpless, not lying down); its foe (the minds', its target or a rival met), on its feet, aware,
** awake.  The hub's header in the window after */
static unsigned char zones (void)
{
    const struct actor* q = &HUB->actor[(bd.foe - 1) & 7];
    unsigned char o = 0;

    if (noinit) {
        return 0;
    }
    hub_map (0);
    if (bd.attitude <= AT_UNFRIENDLY && bps == bd.sn && !help && HUB->pc.state < 2 && HUB->pc.pos != POS_PRONE) {
        zx = bpx;
        zy = bpy;
        o = zone_by (0);
    }
    if (bd.foe && q->state == 1 && q->sn == bd.sn && q->pos != POS_PRONE && q->doing < DO_DOWN && q->doing != DO_ROAM) {
        zx = q->x;
        zy = q->y;
        o |= zone_by (bd.foe);
    }
    return o;
}

/* On its square: den_hz's (oil), then rubble's and water's time (bfl's BF_WET, its step's bstep: part water's,
** every actor's): 1 dead of them */
static unsigned char den_wet (void)
{
    if (den_hz (DT_ON)) {
        return 1;
    }
    if ((bfl & BF_WET) && bstep) {
        wade (bstep | (unsigned) (bk + 1) << 8);
    }
    return !bd.state;
}

unsigned char __fastcall__ s_den_step (unsigned char d)
{
    static unsigned char s, o, c;
    unsigned char zo;                           /* (On the C stack: parts called as it's kept) */
    static unsigned char* p;
    static int z;

    sx = bd.x + head_x[d];
    sy = bd.y + head_y[d];
    if ((!(stc & ST_TELL) && ((bd.move & 4) | bd.pos) && den_legs ()) || taken (sx, sy) || !step8 (bd.sn, bd.x, bd.y, d)) {
        return 0;                               /* (A backing away's legs not asked, as before) */
    }
    o = (unsigned char) apart (bd.x - bpx, bd.y - bpy);
    btime = bstep = bfl = 0;
    zo = stc & ST_DASH ? 0 : zones ();          /* (Out of an enemy's zone, a disengage's square; into one, the engage
                                                **   test's: every mover's, one16b's) */
    if (stc & ST_DASH) {                        /* (A dash's landing, from the character's square: its two squares at a
                                                **   jog, a moment's; its hazards the step's, rubble's and water's too) */
        bstep = (btime = bd.step) >> 1;
        bfl = BF_WET | BF_HURRY;
    } else if (!(stc & ST_COARSE)) {            /* (Its time: its step, uphill and steeply down more, on steps more, a
                                                **   diagonal seven feet: the character's own, step_cost's, one body rule,
                                                **   2026-11-17) */
        z = elev_at (bd.sn, bd.x, bd.y);
        p = at (bd.sn, sx, sy);
        z = C->elev[cy_][cx_] - z;
        bfl = TILE (*p) == T_RUBBLE || (C->wany && (C->wet[cy_][cx_ >> 3] & bit8[cx_ & 7])) || C->air ||
            (bd.move & (BM_WET | BM_AIR)) ? BF_WET : 0;   /* (BF_WET: rubble, water there, a pocket of bad air in its
                                                **   chunk, or in water or bad air as it last stepped (part water's
                                                **   marks): its time the more and its air, part water's, den_hz's,
                                                **   the character's zone_step's, step 12's) */
        c = (TILE (*p) == T_STEPS) | (d & 1 ? SC_DIAG : 0);
        s = bd.step;                            /* (Its walk, or hurried its jog, and the louder for it (the user's,
                                                **   2026-11-03, "walk unless hurried, and closing in to attack should
                                                **   be hurried unless they are cautious"): fleeing; coming at its foe
                                                **   but a cautious one (a stalker, a shy kind, hurt, its heart against
                                                **   it); an ally fallen behind, the house's) */
        if (!zo && (bd.doing == DO_FLEE || (bd.doing == DO_COMING && bd.attitude == AT_HOSTILE &&
            !(bd.timid & 1) && !(bd.mood & (AM_STALKS | AM_HURT)) && bd.heart >= 0) || (bd.doing == DO_FOLLOW && o > 3))) {
                                                /* (Not a disengage's square: that at its walk, the character's own,
                                                **   HOUSE.md's disengaging, every actor's: one16b's) */
            s >>= 1;
            bfl |= BF_HURRY;
        }
        bfl |= (stc & ST_FEELS) && unlit_at (bd.sn, sx, sy);   /* (Its kind no darkvision, a square unlit to its senses:
                                                **   it feels its way, at half its pace, HOUSE.md's walking in the dark;
                                                **   hurried, it may stumble, part step's) */
        bd.gait = GA_WALK + (bfl >> 1 & 1);    /* (Its pace, a jog hurried: the referee's noticing as it goes, one13's) */
        bstep = s;
        btime = step_cost (s, z, c | SC_MUL ((1 + (bd.move & 3)) << (bfl & BF_DARK)));   /* (Lame, twice its time;
                                                **   crawling, three times: slice 4.1b's) */
    }
    if (den_hz (d) || ((bfl & (BF_DARK | BF_HURRY)) == (BF_DARK | BF_HURRY) && den_trap (DT_TRIP, d))) {
        zeng = 0;                               /* (Not on: no zone come into) */
        return 1;                               /* (Hurried in the dark, a thing in its way stumbled over: part step's) */
    }
    bd.ready += btime;
    den_trod (d);
    bd.x = sx;
    bd.y = sy;
    den_came ();
    if (den_wet ()) {
        return 1;
    }
    if (stc & ST_TELL) {
        told_den (DE_MOVED, 1);
    } else if (zo && !(stc & ST_COARSE)) {
        den_rare (zo);                         /* (Its disengage told, seen: "The bandit backs away from you.", the
                                                **   character's own words the other way round; part zones's) */
    }
    return 2;
}

/* The denizens' intents carried out, in turn, each taken from the ring once it's done (the bleeding seen to first:
** wfight.c's); the denizens rung after (they wait for them), unless all there was was their turn's end.  A body's long
** task (the hub's dtask) broken off by another intent of its mind's: nothing of it got, as the character's stopped
** (act.cut's); its end the world's, at its time (part den_limbs's den_tasks: the one-path plan's step 2, 2026-11-26) */
struct msg dim;                                 /* (wbody.h's: den_intents' intent at hand, den_rare's too) */
#define m dim
void s_den_intents (void)
{
    static unsigned char t, was, d, any;

    for (any = 0, hub_map (0); (t = HUB->di_tail) != HUB->di_head; hub_map (0), HUB->di_tail = (t + 1) % DI_SIZE) {
        if (den_held ()) {
            break;                              /* (The rest after the UI's command's answer; as main's job, after a
                                                **   line's keys too, den_held's) */
        }
        memcpy (&m, &HUB->di[t], sizeof m);
        help = HUB->pcsum.cond & (C_STUNNED | C_UNCONSCIOUS);   /* (The character helpless: no one engages it, the
                                                **   minds' to say what's done to it) */
        if ((bleeds | poisoned) && (unsigned) HUB->now - (unsigned) body_at >= 600) {
            bled ();
        }
        if (m.kind == I_DONE) {
            den_done = I_DONE_TURN (m);         /* (Their turn done: the turns pace goes on) */
            continue;
        }
        any = 1;
        if ((unsigned char) (m.kind - I_TROD) <= I_KIT - I_TROD) {     /* (One out but not an actor: its passing;
                                                **   a chunk kept swept, its keepers' lair placed: the traces'; a
                                                **   denizen's things made: part den_things's) */
            if (m.kind == I_KIT) {
                den_other (&m);
                if (kit_off & KO_GAVE) {
                    kit_off &= ~KO_GAVE;
                    break;                      /* (The rest after the UI's command's answer, this one again) */
                }
            } else {
                bd.kind = m.kind == I_SWEPT ? TK_SWEPT : I_TROD_TKIND (m);   /* (Body bd but a copy: none put back) */
                bd.sn = I_TROD_SN (m);
                bd.x = I_TROD_X (m);
                bd.y = I_TROD_Y (m);
                den_trod (m.kind == I_SWEPT ? 0 : (I_TROD_HOW (m) & (7 | TS_STAY)) | TS_NOWAY | (unsigned) I_TROD_STAY (m) << 8);
            }
            continue;
        }
        BD_GET ((m.who - 1) & 7);
        was = t_cut_k (m.kind);                 /* (Its long task broken off by another intent: nothing of it got; a
                                                **   door's, wport.c's own.  Its doing; DO_DOWN, one posted before a
                                                **   lock's work on its robbery's way began: let be, a wait) */
        if (was == DO_DOWN) {
            den_rare (RA_DOWN);                      /* (Senseless till it comes round: part step's, part den_bodies's room) */
        }
        if (I_DEN_DOING (m) != 0xFF) {
            bd.doing = I_DEN_DOING (m);
        }
        if (I_DEN_FACE (m) != 0xFF) {
            bd.face = I_DEN_FACE (m);
        }
        if (gany) {
            grip_held (&m);                     /* (A hold: its own let go as it moves off; held, its try to break free:
                                                **   part grapple's, any holder's, one16b's) */
        }
        switch (m.kind) {
        case I_ENTER:                           /* (A denizen come near the character: its body's from its record,
                                                **   its things: part den_things's) */
            den_enter (&m);
            was = bd.doing;
            break;
        case I_LEAVE:
            den_rare (RA_LEAVE);                /* (Gone: part zones's, part den_bodies's room) */
            was = bd.doing;
            break;
        case I_GOTO:                            /* (A dash past the character, or a noise where it stands: part step's
                                                **   den_dash, part den_bodies's room, one16b's) */
            if (den_rare (RA_DASH)) {
                told_den (I_GOTO_HEARD (m), I_GOTO_LOUD (m));
            }
            break;
        case I_STEP:                            /* (A square, by the character's rules: refused, it waits a moment) */
            if (I_STEP_WHEN (m) > bd.ready) {
                bd.ready = I_STEP_WHEN (m);     /* (Taken no sooner than it was meant: its intent's time, the minds'
                                                **   stamp; a denizen fallen behind the clock catches up in full, no
                                                **   CATCHUP's few seconds, the user's, 2026-11-19) */
            }
            if (I_STEP_SCENT (m) && tr_scent (I_STEP_NOSE (m))) {
                break;                          /* (No scent its nose can follow: the trail lost, part scent's, part
                                                **   den_bodies's room) */
            }
            stc = (I_STEP_COARSE (m) ? ST_COARSE : 0) | (I_STEP_FEELS (m) ? ST_FEELS : 0);
            if ((d = s_den_step (I_STEP_HEAD (m))) == 0) {
                bd.ready += 10;
                break;
            }
            if (d == 2) {
                if (I_DEN_FACE (m) == 0xFF) {
                    bd.face = I_STEP_HEAD (m);  /* (Its way, unless its mind faces it another: one keeping its distance
                                                **   backing off, its eyes on its foe, gw2's, 2026-11-19) */
                }
                if (!I_STEP_COARSE (m)) {
                    told_den (I_STEP_HEARD (m), I_STEP_LOUD (m) + (bfl >> 1 & 1));   /* (Hurried, the louder) */
                }
            }
            break;
        default:                                /* (The things' deeds, I_FETCH ... I_TEND, and a robbery: its things handled
        case I_ROB:                             **   by the character's own code, wempty.c's and wthings.c's: part den_doors's,
                                                **   2026-11-23; their own kinds, one20's) */
        case I_RISE:                            /* (Its position, its mind's: part den_doors's, part den_bodies's room, 2026-11-03) */
        case I_LIGHT:                           /* (The rarer: a light lit, put out; a flight crossed; a robbery; */
        case I_CLIMB:
        case I_PORTAL:                          /*   a door worked, the character's code, a thing taken, Phase 3C's: part den_doors's) */
        case I_TAKE:
            den_more (&m);
            break;
        case I_WAIT:
            bd.ready += I_WAIT_TENTHS (m);
            break;
        case I_ROUSE:                           /* (Roused: its ready no later than its rouse says.  Here, not part
                                                **   zones's: a rouse is every working actor's, each bout of its work,
                                                **   and part zones copied in for it put part den_bodies out: dq0mine's
                                                **   six hours, 733 part copies more, one16c's) */
            rouse ();                           /* (zone.s's, in this part: some 40 bytes, cc65's 110) */
            break;
        case I_ATTACK:                          /* (A round's blow, struck at its moment, its ready as it's taken (part
                                                **   15's blow_t): not the clock's as the world gets to it, so a fight's
                                                **   the same whatever the passes' timing; the user's, 2026-11-13) */
            blow_due (I_ATTACK_FOE (m), &bd.ready);   /* (But not before its foe came to where it is) */
            bd.ready += HUB->round;
            if (was != DO_FIGHT) {
                den_close (I_ATTACK_FOE (m), I_ATTACK_AIM (m));   /* (Its attack begun: closed with, told first, part
                                                **   106's, 2026-11-17) */
            }
            den_blow (I_ATTACK_FOE (m), I_ATTACK_AIM (m));
            break;
        }
        if (bd.doing != was && (!was || !bd.doing)) {
            told_den (bd.doing ? DE_NOTICED : DE_LOST, 0);
        }
        BD_PUT ();
        if (m.kind != I_WAIT || bd.doing != was) {
            ++HUB->den_seq;                     /* (Changed: the world looks again at what the character sees) */
        }
        if (zeng) {
            d = zeng;                           /* (Part zones's: the engage initiative test, any pair's, the quicker's
                                                **   blow first) */
            zeng = 0;
            engaged (d & 15, d >> 4);
        }
    }
    if (any) {
        hub_ring (T_DENIZENS);
    }
}
#undef m
