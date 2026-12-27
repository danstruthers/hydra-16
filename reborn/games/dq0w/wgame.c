/*
** wgame.c - (dq0w) the game's own rules, the world's (Phase 2: one authority on state): the theme's puzzle judged
** (theme.h: the UI's command of it, items.h's IO_PUZZLE, the things found to hand and the rule for their kinds
** looked for, done as it says: the things made one, put, the way out opened, the hub's way_open; the UI words it), and
** a thing walked over to and taken up (I_TAKE: the walk the world's go_to, again as long as it gets nearer; then the
** thing taken up as the item store's IO_GET takes it, E_TAKEN told).  And the character's state and the game's (move
** 2.7): the game begun (the UI's WQ_START: the ruleset's round, the pace and its real ticks a round, the character's
** pace and watchfulness), the character's pace and watchfulness, its stance, the game paused (WQ_SET), and the world's
** part of the save (world.dat, hub.h's struct wsave: the clock, the character's place, its pace, its watchfulness and
** its body's position, its bearings, the puzzle's, the strata's records), written with the game (WQ_SAVE) and read
** back as it's carried on.
**
** All of it swapped part game_rules's (../dq0/swap.inc: dq0w.cfg's SW_game_rules), called through its stubs (bank.s's).
*/

#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <hydra.h>
#include "../dq0/hub.h"
#include "hub0.h"
#include "world.h"
#include "things.h"
#include "wbody.h"                              /* (The body, bd: s_den_keep's) */

extern unsigned char pmode;                     /* (dq0w.c's: the legs' way said) */
extern unsigned char go_near;                   /* (dq0w.c's: a walk's end as near as it gets, or beside it, 2) */
extern unsigned char nobear;                    /* (dq0w.c's: dq0 -N, the tests', its bearings never tested) */
#include "work.h"
#include "../dq0/life.h"                        /* (The clues' CLUE_*: the plan's steps 9, 10) */
extern unsigned handled;                        /* (things.c's: the thing a request handled last) */

#pragma local-strings (on)

static unsigned take_x, take_y;                 /*   its square, */
static unsigned take_fx, take_fy;               /*   and where the walk to it began */
static unsigned char tk_hand;                   /* (carry's: 2 a hand first, said if it goes in the pack; 0 "take all"'s, the pack first) */
static unsigned char take_only;                 /*   1: walked over to alone (I_TAKE's a: the UI's command again); 2
                                                **   gone to; TK_SQUARE, a square walked to (I_GOTO's: a feature's, a
                                                **   place's), TK_NEAR its a (as near as it gets) */
#define TK_SQUARE       4
#define TK_NEAR         8
static unsigned char done_;                     /* (The rules done, a bit each: the save's, the UI's quest) */
extern unsigned char bold_;                     /* (dq0w.c's: a pace said outright, for the dark) */
static char an[16], bn[16];                     /* (The things named) */

#pragma code-name ("SW_game_rules_CODE")
#pragma rodata-name ("SW_game_rules_RODATA")

/* ---- The theme's puzzle */

/* The thing named that's to hand (the item store's IO_FIND, in the request being answered: the UI's, which waits):
** its kind, the theme's (0 ...), or 0xFE (one of the catalogue's); 0xFF if there's none (the things' words why in
** things_text) */
static unsigned char __fastcall__ found (const char* name)
{
    unsigned char k;

    hub_map (0);
    HUB->ireq.kind = IO_FIND;
    strcpy (HUB->ireq.name, name);
    serve ();
    hub_map (0);
    if (HUB->ireq.result != IR_OK) {
        return 0xFF;
    }
    k = HUB->ireq.x;
    return (unsigned char) (k - KI_THEME) < NTKINDS ? k - KI_THEME : 0xFE;
}

/* The rule (verb, a, b) among the theme's: its number, or 0xFF (the theme's bank in the window) */
static unsigned char __fastcall__ rule (unsigned char verb, unsigned char a, unsigned char b)
{
    unsigned char r;
    const struct trule* p = THEME->rule;

    hub_map (THEME_BANK);
    for (r = 0; r < THEME->nrules && r < NRULES; ++r, ++p) {
        if (p->verb == verb && p->a == a && (b == 0xFF || p->b == b)) {
            return r;
        }
    }
    return 0xFF;
}

/* The way out within reach: the character on the top stratum, a square or two from it (its first link's) */
static unsigned char near_out (void)
{
    hub_map (0);
    return !HUB->pc.sn && STRATUM (0).link[0].x - HUB->pc.x + 2 <= 4 && STRATUM (0).link[0].y - HUB->pc.y + 2 <= 4;
}

/* Rule r done: kept, and its effect: the way out opened, the mission's, whichever it is (E_LEFT as it goes up) */
static void __fastcall__ rule_done (unsigned char r)
{
    unsigned char k;

    done_ |= 1 << r;
    hub_map (THEME_BANK);
    k = THEME->rule[r].effect;
    hub_map (0);
    if (k) {
        HUB->way_open = 1;
        burn_ask |= TS_ASK;                     /* (The sky through it: the time it believes, part time_believed's) */
    }
}

/* Thing of the theme's kind k come into the character's hands (the item store's place: part things's): its take rule, the first
** time, done and told (E_LEFT's EL_RULE on: the UI's words).  The artifact's: it's found what it came for (Q2) */
static void __fastcall__ took (unsigned char k)
{
    struct msg m;
    unsigned char r = rule (TR_TAKE, k, 0xFF);

    hub_map (0);
    if (r != 0xFF && !(done_ & 1 << r)) {
        rule_done (r);
        m.kind = E_LEFT;
        m.who = m.a = m.b = 0;
        E_LEFT_END (m) = EL_RULE + r;
        m.t = HUB->now;
        hub_event (&m);
    }
}

/* What a writing's copied with, anything the character carries (its things, and what's in them: the catalogue's keys, a map's,
** HOUSE.md's reading and clues): a sheet ("sheet": paper, parchment; its number in sheet_n), and a point that draws ("draw":
** charcoal, a pencil, chalk) or a quill and ink: 1, or 0 */
static unsigned sheet_n;
#pragma bss-name (push, "SW_game_rules_RODATA") /* (Its locals its part's own: no part swapped in while it runs;
                                                **   the main RAM's room, 2026-11-21) */
static unsigned char copy_with (void)
{
    static unsigned i;
    static unsigned char has, k;
    static const char* t;

    sheet_n = has = 0;
    for (i = 0; (i = items (i, IN_ACTOR | IN_ITEM, 0)) != 0; ) {
        if (!on_pc (i)) {
            continue;                           /* (Another's: a denizen's, or in a thing that lies about) */
        }
        k = item_at (i)->kind;
        hub_map (KIND_BANK);
        t = CATALOGUE[k].tool;
        if (!strcmp (t, "sheet")) {
            sheet_n = i;
            has |= 1;
        } else {
            has |= !strcmp (t, "draw") ? 2 : !strcmp (t, "quill") ? 4 : !strcmp (t, "ink") ? 8 : 0;
        }
    }
    return sheet_n && ((has & 2) || (has & 12) == 12);
}
#pragma bss-name (pop)

/* The hub's ireq, IO_PUZZLE's, answered (but its state, the caller's): its verb's rule for the things named looked
** for, by their kinds, and done (its result PZ_*, x the rule); 1 if what lies about has changed (a thing put) */
unsigned char s_puzzle (void)
{
    static unsigned char v, a, b, r, res, changed, on, k;
    static unsigned ox;
    struct item* p;

    hub_map (0);
    v = HUB->ireq.to;
    strcpy (an, HUB->ireq.name);
    strcpy (bn, HUB->ireq.into);
    hub_map (UI_BANK);
    UIREC->things_text[0] = 0;                  /* (No words of the things' yet) */
    res = PZ_NO;
    r = 0xFF;
    changed = 0;
    b = 0xFF;
    if (v == TR_OUT && !near_out ()) {
        res = PZ_FAR;
    } else if ((a = found (an)) == 0xFE && v == TR_READ) {
        p = item_at (handled);                  /* (An old writing, a copy: its clue, by its fuel, the UI's to read:
                                                **   life.h's, the plan's step 10) */
        if (p->kind == KI_WRITING || p->kind == KI_COPY) {
            res = PZ_OLD;
            ox = p->fuel;
        } else {
            res = PZ_NONE;
        }
    } else if (a != 0xFF && v == TR_COPY) {     /* (A writing copied onto a sheet handy, with a point that draws, or a quill
                                                **   and ink: the sheet made a copy, its clue CLUE_HERE | CLUE_COPY | the
                                                **   rule; PZ_NO, nothing to copy it onto; the copier's test the UI's) */
        res = PZ_NONE;
        if (a != 0xFE && (r = rule (TR_READ, a, 0xFF)) != 0xFF) {
            ox = r;
            res = PZ_NO;
            if (copy_with ()) {
                p = item_at (sheet_n);
                p->kind = KI_COPY;
                p->fuel = CLUE_HERE | CLUE_COPY | ox;
                chart_now ();                   /* (The map making's things anew: a sheet gone) */
                res = PZ_DONE;
                changed = 1;
            }
        }
        r = 0xFF;
    } else if (a != 0xFF && (v == TR_READ || v == TR_OUT || (b = found (bn)) != 0xFF)) {
        r = rule (v, a, b);
        if (r == 0xFF && v == TR_COMBINE && (r = rule (v, b, a)) != 0xFF) {
            hub_map (0);                        /* (The one that becomes the whole the rule's first) */
            strcpy (bn, an);
            strcpy (an, HUB->ireq.into);
        }
        hub_map (THEME_BANK);
        if (r == 0xFF) {
            res = PZ_NONE;
        } else if (v == TR_READ || v == TR_OUT) {
            res = PZ_DONE;
        } else {                                /* (The things made one, or put: the item store's) */
            on = v == TR_PUT && (THEME->kind[b].keeps & KF_ON);
            k = THEME->rule[r].c;
            hub_map (0);
            HUB->ireq.kind = v == TR_COMBINE ? IO_COMBINE : IO_PUT;
            strcpy (HUB->ireq.name, an);
            strcpy (HUB->ireq.into, bn);
            HUB->ireq.to = v == TR_COMBINE ? KI_THEME + k : on;
            changed = serve ();
            hub_map (0);
            res = HUB->ireq.result == IR_OK ? PZ_DONE : PZ_NO;
        }
    }
    hub_map (0);
    if (res == PZ_DONE && r != 0xFF) {
        rule_done (r);
        if (v != TR_READ) {                     /* (Its time the world's, spent as the reply's gone, after what the put's
                                                **   light rule says: the UI's wait till the one-path plan's step 2,
                                                **   2026-11-26; a reading's, read.c's) */
            if (!ans_op) {
                ans_op = ANS_WAIT;
                ans_w2 = I_WAIT_W2 (0, 0, 1);
            }
            ans_t = PUZZLE_T;
            hub_map (0);
            HUB->ireq.kind |= IO_SPENT;
        }
    }
    hub_map (0);
    HUB->ireq.result = res;
    HUB->ireq.x = r != 0xFF || res == PZ_NONE ? r : ox;    /* (An old writing's, a copy's: its clue, its rule) */
    if (res == PZ_FAR) {                        /* (Where the way out is: the UI walks over to it first) */
        HUB->ireq.x = STRATUM (0).link[0].x;
        HUB->ireq.y = STRATUM (0).link[0].y;
        HUB->ireq.item = 0;
    }
    return changed;
}

/* ---- A thing walked over to and taken up (I_TAKE's, as the walk's done and the character's free): 0 if it wasn't
** (E_TAKEN told: none, out of reach still, a portal's part or a thing fixed where it stands, its hands full; E_READY
** after), 2 if it was (told, its time spent: ans_go's, the light rule's, as for any thing handled) or if it's walking
** on to it (nearer than it was: a denizen moved out of its way, the walk cut short).  A walk cut short at a body in its
** way walks on only if the way has cleared since the stop (a way to it that no body stands on, go_to's); a body still in
** the way ends the take, told once ("A giant rat is in the way."), the take's own words not after it: the user's,
** 2026-12-10, every walk over to a thing (the UI's command kept, let go: E_TAKEN's out of reach).  A square walked to
** (I_GOTO's: a feature's, the UI's command kept walked up to it first; a place's) the same: its one walk, and on after a
** stop at a body only if the way has cleared (the user's rule's "cleared", one rule for every walk: bw's, 2026-12-11) */
extern unsigned char way_told, walk_on, way_den;    /* (dq0w.c's: a body in its way told; go_to's walk on; go_to's
                                                **   refusal for a body in its way) */

/* On again to its square, from where it's got to (take_up's: nearer than it was as it last set out): 2 if it's on its
** way (or refused, told: done as it's free again, no nearer); 1 if its walk was cut short at a body still in its way
** (told once: go_to's way_den); 0 if its walk's done, as near as it gets (a later leg of a walk gone to) */
static unsigned char take_walk (void)
{
    unsigned char r;

    hub_map (0);
    take_fx = HUB->pc.x;
    take_fy = HUB->pc.y;
    walk_on = way_told != 0;                    /* (Cut short at a body, told: on only if the way's cleared) */
    go_to (take_x, take_y);
    r = way_den ? 1 : go_near == 0xFF ? 0 : 2;
    go_near = walk_on = 0;
    return r;
}

unsigned char s_take_up (void)
{
    unsigned n = act.take;
    unsigned char r, was, k, w;
    const struct item* p;

    hub_map (0);
    was = HUB->alight[0];
    if (take_only) {                            /* (Walked over to alone: within reach of its square, or as near as
                                                **   it gets; the UI's command again, as the character's free) */
        if ((unsigned) (take_x - HUB->pc.x + 1) > 2 || (unsigned) (take_y - HUB->pc.y + 1) > 2) {
            if (way_told || ((HUB->pc.x != take_fx || HUB->pc.y != take_fy) && !(take_only & TK_SQUARE))) {
                go_near = take_only & 2 ? 3 : take_only >> 3;   /* (Gone to: beside it, as near as it gets, and on as it
                                                **   gets nearer; a square walked to, one walk; either, cut short at a
                                                **   body, nearer or not, on only if the way's cleared: its own go_near,
                                                **   TK_NEAR's) */
                if (take_walk () == 2) {
                    return 2;
                }
            }
            if (way_told) {
                r = IR_NOT_HERE;                /* (A body still in its way, told (its walk cut short, or refused as it
                                                **   set out): the take's end, nothing more told, the UI's command kept
                                                **   let go, not "You can't get near enough to it.") */
                goto told;
            }
        }
        act.take = 0;
        return 0;
    }
    p = item_at (n);
    k = p->kind;
    w = p->where;
    if (!k) {
        r = IR_NONE;
    } else if (!in_reach (n)) {
        hub_map (0);
        if ((way_told || HUB->pc.x != take_fx || HUB->pc.y != take_fy) && take_walk () == 2) {
            return 2;                           /* (Nearer: on again; cut short at a body, on if the way's cleared) */
        }
        r = IR_NOT_HERE;
    } else {
        hub_map (0);
        rs_ok = !(HUB->pc_lump & (PL_NOSTEPS | PL_TOLD));
        tk_hand = HUB->pc_lump & (PL_MORE | PL_ALL) ? 0 : 2;                  /* (Into the worn pack: by the reach's steps, the UI's to take it again,
                                                **   IR_FIXED's) */
        rs_live = rs_paid = rs_using = rs_free = 0;
        rs_pack = 0;
        if ((r = take_rest ()) == IR_NONE) {    /* (A count, taken up as it gets there: the request as it was, part
                                                **   4's: "take 4 rations", the user's) */
            hub_map (KIND_BANK);
            r = w == IW_PORTAL || (CATALOGUE[k].keeps & KF_FIXED) ? IR_FIXED : !noinit && fumbled (k) ? IR_FUMBLED :
                carry (n, (CATALOGUE[k].form & KF_COUNT) ? 0 : tk_hand) ? IR_OK : IR_FULL; /* (Engaged, a grope failed: the round wasted, its words;
                                                **   in a hand, the pack with both full or "take all"'s: the user's, 2026-11-06) */
        }
        rs_ok = 0;
        if (rs_st) {
            r = rs_st == 2 ? IR_FUMBLED : IR_FIXED;
            rs_st = 0;
            act.work = 0;
        }
        if (r == IR_OK) {
            reach_done (0);                     /* (Its reach owed, things.c's: the UI's wait for it after) */
        }
        light_now ();                           /* (Its light: what it holds lit) */
    }
told:
    act.take = 0;
    hub_map (0);
    wk.m.kind = E_TAKEN;                        /* (Told: the work's event record) */
    wk.m.a = 0;
    E_TAKEN_IR (wk.m) = r;
    E_TAKEN_LIT (wk.m) = was;
    wk.m.t = HUB->now;
    hub_event (&wk.m);
    if (r != IR_OK && r != IR_FUMBLED) {
        return 0;
    }
    ans_op = (r == IR_OK ? IO_GET : ANS_WAIT) | ANS_SEE;    /* (Its time the world's, as a thing taken up's is, things.c's ans_plan: a
                                                **   fumble's round wasted; looked about first, act_next's 1 once) */
    ans_t = r == IR_OK ? TAKE_T : HUB->round;
    ans_w2 = I_WAIT_W2 (0, 0, 1);
    ans_was = was;
    ans_go ();
    return 2;                                   /* (Busy with it: its E_READY as it's free) */
}

/* I_TAKE's walk begun (its intent: the square the thing lies on, its item); I_GOTO's, a square walked to (a feature's,
** a place's: its a, as near as it gets), the same */
void __fastcall__ s_take_go (const struct msg* m)
{
    if ((unsigned) m < NTKINDS) {
        took ((unsigned char) m);               /* (things.h's: its one stub) */
        return;
    }
    if (m->kind == I_GOTO) {
        take_only = I_GOTO_NEAR (*m) ? TK_SQUARE | TK_NEAR : TK_SQUARE;
        act.take = 1;                           /* (Its square's alone) */
    } else {
        take_only = I_TAKE_ALONE (*m);
        act.take = I_TAKE_THING (*m) ? (unsigned) I_TAKE_THING (*m) : 1;   /* (Walked over to alone: its square's, perhaps no thing's) */
    }
    act_plan (AK_TAKE);
    take_x = I_TAKE_X (*m);                     /* (I_GOTO's the same: its w1, w2) */
    take_y = I_TAKE_Y (*m);
    hub_map (0);
    take_fx = HUB->pc.x;
    take_fy = HUB->pc.y;
    go_near = take_only & TK_SQUARE ? take_only >> 3 : take_only & 2;   /* (a 2: gone to, "go to the pot", stopping beside
                                                **   it: the UI's way.c; a square's, its own) */
    go_to (take_x, take_y);
    go_near = 0;
}

/* ---- The character's state, and the game's (move 2.7: the character's state home): the UI's requests of them (the
** hub's wreq: WQ_START, as the game's begun; WQ_SET, as the player says), and the world's part of the save (world.dat:
** hub.h's struct wsave, then the strata's records) */

static const unsigned tprs[4] = { 1000, 600, 400, 0 };  /* Real ticks (200 a second) a round takes, by pace: 5, 3 and 2
                                                **   real seconds, whatever the ruleset's round (the turns pace: 0) */

/* The save folder's world.dat opened (out: to write it), or -1 (no folder) */
static int __fastcall__ world_dat (unsigned char out)
{
    char p[56];

    hub_map (0);
    if (!HUB->savedir[0]) {
        return -1;
    }
    strcpy (p, HUB->savedir);
    strcat (p, "/world.dat");
    return out ? open (p, O_WRONLY | O_CREAT | O_TRUNC, 0644) : open (p, O_RDONLY);
}


unsigned char __fastcall__ look_more (unsigned n, unsigned char mode);    /* (Part look_more's: its LM_KIT, kit.dat) */

/* The world's part of the game kept (WQ_SAVE's, after the change records): struct wsave, the strata's records, then each
** actor's long task (the hub's dtask, by its denizen's number: struct dkeep's; one2's, SAVE_FORMAT 47) and a wound it's
** binding (the UI bank's tplan, its patient by its denizen's number: one21's, SAVE_FORMAT 49) */
#pragma code-name (push, "SW_world_keep_CODE")  /* (Part world_keep's: part game_rules's room, one2's) */
#pragma rodata-name (push, "SW_world_keep_RODATA")
void s_world_keep (void)
{
    struct wsave w;
    struct dkeep d[NACTORS];
    char p[56];
    unsigned char k;
    int fd;

    hub_map (0);
    if (!HUB->savedir[0]) {
        return;
    }
    strcpy (p, HUB->savedir);                   /* (world_dat's, its part's: this one's own) */
    strcat (p, "/world.dat");
    if ((fd = open (p, O_WRONLY | O_CREAT | O_TRUNC, 0644)) < 0) {
        return;
    }
    hub_map (0);
    w.magic = WSAVE_MAGIC;
    w.version = 4;
    w.sn = HUB->pc.sn;
    w.face = HUB->pc.face;
    w.pos = HUB->pc.pos;
    w.hid = ST_HID (HUB->pc.state);
    w.x = HUB->pc.x;
    w.y = HUB->pc.y;
    w.gait = HUB->pc.gait;
    w.watch = HUB->watch;
    w.open = HUB->way_open;
    w.done = done_;
    w.now = HUB->now;
    w.skew = HUB->pc_skew;
    w.lost = HUB->pc_lost;
    w.ropes = HUB->ropes;
    memcpy (&w.tb, &HUB->tb, sizeof w.tb);
    write (fd, &w, sizeof w);
    hub_map (WORLD_BANK);                       /* (The strata's records, the world bank's) */
    write (fd, WREC->strata, sizeof WREC->strata);
    hub_map (0);
    for (k = 0; k < NACTORS; ++k) {
        hub_map (UI_BANK);
        memcpy (&d[k].p, &UIREC->tplan[k + 1], sizeof d[k].p);
        hub_map (0);
        d[k].did = HUB->dtask[k].verb && HUB->actor[k].state ? HUB->actor[k].did : 0;
        memcpy (&d[k].t, &HUB->dtask[k], sizeof d[k].t);
        d[k].pdid = (d[k].p.pat & 0x7F) ? HUB->actor[(d[k].p.pat - 1) & 7].did : 0;
    }
    write (fd, d, sizeof d);
    close (fd);
    look_more (0, LM_KIT);                      /* (Its things, kit.dat: to carry on, part look_more's, slice 4.4's) */
}

/* Body bd come again (wlimbs.c's den_enter), a game carried on: its long task as the game kept it (the UI bank's dkept,
** world_back's), the hub's dtask again, its end at its time (Ti3: the save is the whole state; one2's); a wound it was
** binding, its plan the UI bank's tplan again, its patient by its denizen's number among the actors here (the character
** 0; not come again yet, the plan the referee's gone: its wound none, the referee's own check, one21's) */
void s_den_keep (void)
{
    struct dtask t;
    struct tplan pl;
    unsigned pd;
    unsigned char k, j;

    for (k = 0; k < NACTORS; ++k) {
        hub_map (UI_BANK);
        if (UIREC->dkept[k].did == bd.did && UIREC->dkept[k].t.verb) {
            memcpy (&t, &UIREC->dkept[k].t, sizeof t);
            memcpy (&pl, &UIREC->dkept[k].p, sizeof pl);
            pd = UIREC->dkept[k].pdid;
            UIREC->dkept[k].t.verb = 0;
            if (t.verb == DT_TEND) {
                hub_map (0);
                for (j = 0; pd && j < NACTORS && (j == bk ? bd.did : HUB->actor[j].state ? HUB->actor[j].did : 0) != pd;
                     ++j) {                     /* (Its own, bd's, the body come: its entry's not written back yet) */
                }
                pl.pat = (pl.pat & TP_TOLD) | (pd && j < NACTORS ? j + 1 : 0);
                if (pd && j == NACTORS) {
                    pl.b = 0xFF;                /* (Its patient not here: no such wound, the plan gone) */
                }
                hub_map (UI_BANK);
                memcpy (&UIREC->tplan[bk + 1], &pl, sizeof pl);
            }
            hub_map (0);
            memcpy (&HUB->dtask[bk], &t, sizeof t);
            t_due (t.end);
            break;
        }
    }
    hub_map (0);
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* A game carried on: the world's part of its save read back (the clock, the character's place, state and bearings, the
** puzzle's, the strata's records: the world begins from them, s_begin) */
extern unsigned char pc_down;                   /* (dq0w.c's) */
static void world_back (void)
{
    struct wsave w;
    int fd = world_dat (0);

    if (fd < 0) {
        return;
    }
    if (read (fd, &w, sizeof w) == sizeof w && w.magic == WSAVE_MAGIC) {
        hub_map (0);
        __asm__ ("jsr %w", HY_PREEMPT_OFF);
        ++HUB->tick;                            /* (The clock, as advance () writes it) */
        HUB->now = w.now;
        ++HUB->tick;
        __asm__ ("jsr %w", HY_PREEMPT_ON);
        HUB->pc.sn = w.sn;
        HUB->pc.x = w.x;
        HUB->pc.y = w.y;
        HUB->pc.face = w.face;
        HUB->pc.pos = w.pos;
        HUB->pc.state = 1 | w.hid << 1;
        HUB->pc.gait = w.gait;
        HUB->watch = w.watch;
        HUB->way_open = w.open;
        HUB->pc_skew = w.skew;                  /* (Its bearings as they were: slice 4.2's) */
        HUB->pc_lost = w.lost;
        HUB->ropes = w.ropes;
        if (w.ropes) {
            look_more (0, LM_ROPES);            /* (Its parts read in, to climb it: things.c's) */
            hub_map (0);
        }
        memcpy (&HUB->tb, &w.tb, sizeof w.tb); /* (The time of day it believes: part time_believed's) */
        done_ = w.done;
        if (HUB->pcsum.cond & C_UNCONSCIOUS) {  /* (Kept senseless, the referee's file read: out still, its shock
                                                **   rolls asked as main goes round, its bearings off already (the
                                                **   user's K16, 2026-11-21) */
            pc_down = 1;
            HUB->pc.doing = DO_DOWN;
            HUB->pc.ready = HUB->now;
        }
        hub_map (WORLD_BANK);
        read (fd, WREC->strata, sizeof WREC->strata);
        hub_map (UI_BANK);
        dkeep_n = read (fd, UIREC->dkept, sizeof UIREC->dkept) == sizeof UIREC->dkept;   /* (Each actor's long task, as
                                                **   its actor comes again: wlimbs.c's den_enter, s_den_keep) */
    }
    hub_map (0);
    close (fd);
}

/* The hub's wreq, WQ_START's or WQ_SET's, answered (but its reply, the caller's): the game begun (the ruleset's round,
** the pace and its real ticks a round, the character's pace and watchfulness; a game carried on, its save's); the
** character's pace and watchfulness set, its stance, the game paused or going on */
void s_pc_asked (void)
{
    unsigned x;

    hub_map (0);
    x = HUB->wreq.x;
    if (HUB->wreq.kind == WQ_START) {
        HUB->round = x;
        HUB->pace = HUB->wreq.y;
        HUB->tpr = tprs[HUB->wreq.y & 3];
        HUB->nolurk = noinit = (HUB->wreq.y & WY_NO_INIT) != 0;   /* (dq0 -I: the tests') */
        nobear = (HUB->wreq.y & WY_NO_BEAR) != 0;   /* (dq0 -N: the tests') */
        HUB->pc.gait = HUB->wreq.a;
        HUB->watch = HUB->wreq.b;
        HUB->pc.state = 1;                      /* (Its body in the dungeon: actor 0's, the bodies' first, as a
                                                **   denizen's is as it comes in, not hidden: ST_HID 0) */
        if (HUB->resume) {
            world_back ();
        }
        return;
    }
    switch (HUB->wreq.a) {
    case WS_PACE:
        if (x != 0xFF) {
            HUB->pc.gait = x & 7;
            pmode = x & (GA_CRAWL | GA_HOP);    /* (The legs' way said: dq0w.c's part legs, slice 4.1b's) */
            bold_ = 0;
            if (x & GA_SAID) {                  /* (Said outright in the dark, or blind: gone at there, its dangers,
                                                **   dq0w.c's paced; said in the light, the dark's walk cautious) */
                x = *at (HUB->pc.sn, HUB->pc.x, HUB->pc.y) & T_VIS;
                hub_map (0);
                bold_ = !x || (HUB->pcsum.cond & C_BLINDED) != 0;
            }
            HUB->pc_going = bold_ ? GOING_BOLD : 0;
        }
        HUB->watch = HUB->wreq.y;
        if (HUB->watch & WA_MAP) {
            light_now ();                       /* (Mapping as it goes: a map begun on its first sheet, if it has the
                                                **   things to draw one with and no map: things.c's chart_now) */
        }
        break;
    case WS_STANCE:
        fstance = x;
        break;
    case WS_AUTO:
        HUB->pc_auto = x;                       /* (The auto-target range, the player's: 2026-10-30) */
        break;
    case WS_PAUSE:
        HUB->paused = x;
        break;
    }
}
