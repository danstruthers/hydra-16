/*
** dq0w.c - Dingus Quest Zero's world: a task of its own, started by the UI (dq0w SEG ROLE LIBDIR: the hub's segment,
** its role there, hub.h, and the game's lib folder, for its overlays' file).  It owns the game's clock, takes the
** actors' intents and carries them out, and tells what happened as events.  It keeps the dungeon (world.h: strata grown
** whole in outline as anyone first comes to them, plan.c; made a chunk at a time as anyone comes near, chunk.c and
** built.c), and moves the character through it: a move takes its time (the referee's walking rate, the slopes), and the
** character's there when the time's up.  What it sees is worked out as it gets there, turns, or its light changes, and
** what it perceives recorded in the hub for the UI to word, by the senses (games/dq0p, asked).  It carries out digging,
** a spell of work at a time (the referee's tests), and keeps what it changes: the change records (store.c, world.h's),
** its alone to write, which the maker lays over a chunk it makes again.  It works the portals and the traps (work.h:
** doors, portcullises, windows, a trap set off, disarmed, a search; the referee asked), and answers the UI's
** requests of it (the hub's wreq: the save, a close look at a portal).  It keeps the item store (things.c: the
** things, their places and states, its alone to write), answering the UI's requests of the things (the hub's ireq:
** what's carried, a thing taken up, put down, handled), putting down a chunk's things as the maker listed them
** stocking it.  The denizens near the character are minds (their task, games/dq0d) and bodies, the bodies the world's
** (the hub's actors, wbody.c, wfight.c): the denizens say what each means to do (their intents, the hub's di) and
** the world does it by the character's rules, as it does the character's, and tells what they do (the denizens'
** events); it keeps the character out of their squares, and looks again at those it sees as they change (den_seq).
** Every blow is the world's to strike, the character's at one (I_ATTACK: a round of its time, the world's ffoe) and
** theirs at it (the referee asked, in the world's slot).
**
** The pace (DUNGEON.md: moving): the player's (the hub's gait), held to a slow walk while it searches as it goes or
** in the dark, a walk while it listens; a square's time that pace's step (the referee's), the time moved at it, the
** time at strenuous work (a climb's rounds, a dig's spells, a battering's blows: GA_WORK) and the time stood still
** the referee's to tire the character by and rest it (RS_EXERT).  Searching as it goes, it
** searches about each place it stops (a search's, quietly, in no more time); a trap underfoot noticed, by the
** referee's chance (a search's).  A small move (I_STEP): a square at a time, by the heading, as far
** as it's told or its pace takes it.
**
** The clock (main.c's once): each real tick (200 a second) is round tenths of game time over tpr ticks (the pace:
** a round in tpr ticks); paused (Escape) or held (the UI asking something), it stands.  At the turns pace (tpr 0)
** it moves only as the character acts: on to when the character's free again, a slice at a time as the denizens
** keep up (turns_run).
**
** Its code that's seldom called is in swapped parts (../dq0/swap.inc: run in the main RAM's top, a part at a time,
** copied there from the overlays' file's banks, LIBDIR/dq0w.ovl, as it's called; bank.s's stubs): part dig_spell, digging;
** part dungeon_begin, the dungeon begun and the strata below grown; part ui_requests, the change records' rarer work
** (store.c); the work: part doors doors (wdoor.c), 6 blows (wblow.c), 7 portcullises and windows (wwin.c), 8 traps and
** searches (wtrap.c), a command's work all in one of them; part walks, the walks (go, go_to, step_to: I_GO, I_GOTO,
** I_STEP, each a command's one part); the item store's, parts things, things_listed and item_store (things.c); part door_work, a door's work begun
** (door_work: the door walked up to, its part's work asked); part den_bodies, the denizens' bodies (wbody.c), part fight_blows the
** blows (wfight.c); part game_rules, the game's own rules (wgame.c: the theme's puzzle judged, IO_PUZZLE; a thing walked over
** to and taken up, I_TAKE; the game begun, the character's state set, the UI's WQ_START and WQ_SET; world.dat); part
** 27, the lights burning down (a game minute at a time: slice 4.1's).
*/

#include <fcntl.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dice.h>
#include <hydra.h>
#include "../dq0/hub.h"
#include "hub0.h"
#include "world.h"
#include "../dq0/lnzp.h"
#include "../dq0/rshouse.h"                   /* (The house's: what a thing swung does) */
#include "work.h"
#include "things.h"

/* The missiles (wshoot.c's, parts missiles and gather: slice 4.7's; their calls wbody.h's) */
extern unsigned char pshoot;                    /* (The character's fight a missile's) */
#include "wbody.h"
#include "acts.h"
#include "trace.h"

#pragma local-strings (on)                      /* (A function's strings beside it: a swapped part's in it) */

/* ---- The swapped parts' stubs (bank.s's) */

void __fastcall__ start_dig (unsigned char d);  /* Part engage_test */
void dig_on (void);
void __fastcall__ climb (unsigned char d);      /* The ROM's (dq0wrom: A1's) */
unsigned __fastcall__ fall (unsigned feet, unsigned char how);
void begin (void);                              /* Part dungeon_begin */
void __fastcall__ grow_below (unsigned char n);
void __fastcall__ go (unsigned char h);         /* Part walks */
extern unsigned char out_told;                  /* (s_go's early set-off: intent's 2, 1 told) */
void __fastcall__ out_early (unsigned char h);  /* Part step_to */
void __fastcall__ out_tell (unsigned char h);
void __fastcall__ go_to (unsigned x, unsigned y);
void __fastcall__ step_to (unsigned char h, unsigned char n, unsigned char keep);
void __fastcall__ door_work (unsigned char what);   /* Part door_work */
unsigned char batter_on (void);
unsigned char work_done (void);
extern unsigned char tin, lsq;                  /* (Below: work_done's dive) */
static void __fastcall__ intent (struct msg* m);
void step_on (void);                            /* Part long_task */
unsigned char task_news (void);
void __fastcall__ task_word (const struct msg* m);
void __fastcall__ path_ways (unsigned char tx, unsigned char ty);
void __fastcall__ close_go (const struct msg* m);
unsigned char close_on (void);
unsigned char __fastcall__ near_sq (unsigned x, unsigned y);
unsigned char __fastcall__ quiet_sq (unsigned x, unsigned y);
unsigned char __fastcall__ zone_step (unsigned ox, unsigned oy, unsigned x, unsigned y);
void __fastcall__ fight_go (const struct msg* m);
unsigned char __fastcall__ fight_on (unsigned char idle);
void __fastcall__ disengage_go (const struct msg* m);    /* Part disengage */
unsigned char flee_on (void);                   /* Part disengage */
void __fastcall__ passed (const struct msg* m); /* Part disengage */
unsigned char toward_middle (void);            /* Part dungeon_begin */
void __fastcall__ across (unsigned char h, unsigned char r);   /* Part across */
void __fastcall__ intent_more (struct msg* m);  /* Part intent_more */
void __fastcall__ intent_few (struct msg* m);   /* Part intent_few */
void tired_ask (void);                          /* (Part intent_few's: below) */
unsigned char ireq_due (void);                  /* (jobs.s's: the hub's ireq posted, 1; a things deed of the character's at
                                                **   the UI's ring's tail (its who WHO_DEED) taken and its request posted
                                                **   first, where the request was served: the main loop's pass's end, a
                                                **   turn's wait, the lockstep's: one20d's) */
typedef char ireq_due_fit[REQ_POSTED == 1 && sizeof (struct msg) == 16 && IQ_SIZE == 16 ? 1 : -1];   /* (Its assembly's) */
void __fastcall__ den_kit (const struct msg* m);    /* Part outfit's: 0, the outfits' file opened and read in (outfit.c) */
unsigned char tripped (void);                   /* Part dark_way */
unsigned char __fastcall__ dark_end (unsigned char how);    /* Part dark_end */
unsigned char __fastcall__ bearings (unsigned w);   /* Part bearings */
void __fastcall__ bearings_off (unsigned feet); /* (wbody.h's) */
unsigned char arrive_a (void);                  /* Part arrive */
void __fastcall__ hid_op (unsigned char op);    /* Part hide_self: hiding oneself (wbody.h's HO_*) */
void arrive_b (void);
void tsense (void);                             /* Part time_believed (wtime.c) */
void rest_go (void);
void __fastcall__ travel_go (const struct msg* m);  /* Part travel */
unsigned char travel_on (void);
void way_out (void);                            /* Part way_out */
#define TRV_TOOL        0xFF                    /* (act.trav: no journey, a dig's tool to put away, travel_on's) */
unsigned char __fastcall__ room_on (unsigned char go);   /* Part room_search (wroom.inc): a room searched whole */
unsigned char __fastcall__ room_tests (unsigned char touch);   /* Part room_tests (wroom.c) */
void __fastcall__ make_own (unsigned i);        /* (Part item_store's) */
unsigned char __fastcall__ look_more (unsigned n, unsigned char mode);    /* (Part look_more's) */
unsigned char rs_said;                          /* (A room searched whole's: what came of a thing asked, things.c's) */
unsigned char kowed;                            /* (A stratum's populations owed at a real pace, its number plus 1:
                                                **   wkept.c's, its kept rooms lit as they're done, kept_late: the
                                                **   lights' minute's) */
unsigned char pc_down;                          /* (The character senseless: main's, its bearings off as it is; a game
                                                **   carried on senseless, wgame.c's: off already, K16's) */
unsigned char pc_ko;                            /* (Knocked senseless by a blow, its reply's: wfight.c's latch, main's
                                                **   to see once, 2026-11-13) */
struct work wk;
unsigned char den_done;                         /* (wbody.h's) */
unsigned char den_saw;
unsigned char kit_off;
unsigned char wet0_;
unsigned char noinit;                           /* (dq0 -I: no engage initiative test, nor a grope's; the UI's
                                                **   WQ_START, wgame.c's) */
unsigned char nobear;                           /* (dq0 -N: the character's bearings never tested, as one that knows
                                                **   north's: the tests', wgame.c's) */

static unsigned last;                           /* The tick count at the last look */
static unsigned acc;                            /* Real ticks times round, not yet game time */

#pragma code-name (push, "ROMCODE")    /* (The world's code in the paged ROM, dq0wrom: A1's, 2026-12-08:
                                        **   the main RAM's room, called by jsr as it was) */

/* The clock moved on by d tenths, written so that a reader sees it whole (hub_now); the CPU held meanwhile (PREEMPT_OFF:
** some 60 cycles), so a reader never finds it half written and waits on it: a reader in the kernel's foreground, the
** UI's, waited for the world's next turn, a third of a million cycles, 2026-10-30) */
static void __fastcall__ advance (unsigned long d)
{
    __asm__ ("jsr %w", HY_PREEMPT_OFF);
    ++HUB->tick;
    HUB->now += d;
    ++HUB->tick;
    __asm__ ("jsr %w", HY_PREEMPT_ON);
}

/* The world's events told the UI (its ring, the hub's eq): the one sender of them all, the main code's and the parts'
** alike (ENGINE-CRITIQUE.md's §3: told () was written six times over, wfetch.c's, wshoot.c's twice, workpart.h's in
** five parts; their copies gone, 2026-11-11).  event: kind, who, w1, and evb its b (then 0); work_told: the work's
** (wk.m), a its a and its w2 the character's y (E_NOISE's w1 its x) */
unsigned char evb;                              /* (The next event's b: then 0) */
extern unsigned char pc_hit;
unsigned char cl_hold;                          /* (A climb struck or hurt part way: its next test to keep its grip) */
static const unsigned char te_by[] = { TE_ENGAGED, TE_FAR, TE_AWAY, TE_FIGHT, TE_BREAK, TE_FETCHED, TE_GIFT };
                                                /* (E_TASK's forms that name an actor, b's low four bits its entry plus
                                                **   1: each one's seen mark, x[2], the world's judgment as it's posted,
                                                **   beat_seen's, not the senses' last look; hold round 4's P3) */
void __fastcall__ event (unsigned char kind, unsigned char who, unsigned w1)
{
    static struct msg m;
    static unsigned char k;

    m.x[2] = 0;
    if (kind == E_TASK) {
        for (k = sizeof te_by; k--; ) {
            if (te_by[k] == (unsigned char) w1) {
                m.x[2] = beat_seen (evb & 0x0F);
                break;
            }
        }
    }
    hub_map (0);                                /* (A part's call: the hub's header wherever its window was) */
    m.kind = kind;
    m.who = who;
    m.b = evb;
    evb = 0;
    m.w1 = w1;
    m.t = HUB->now;
    hub_event (&m);
    if (kind == E_HARM && !who) {
        pc_hit = 1;                             /* (A wound: its long task stopped, hard) */
    }
}

void __fastcall__ work_told (unsigned char kind, unsigned w1, unsigned char a)
{
    if (wk.who) {
        trap_beat (kind, w1);                   /* (An actor's work, a trap's: its outcome told as seen, part step's) */
        return;
    }
    hub_map (0);
    wk.m.kind = kind;
    wk.m.a = a;
    wk.m.w1 = kind == E_NOISE ? HUB->pc.x : w1;
    wk.m.w2 = HUB->pc.y;
    wk.m.t = HUB->now;
    hub_event (&wk.m);
}

/* Body bd's step, its hazards (the one path's step, every actor's, 2026-11-23): its way d, before it, a round's climb
** out of the pit it's in, a hidden trap ahead noticed (1: it goes no further); DT_ON, on its square after, a trap there
** set off, lamp oil slipped in (the user's H15; 1: dead of it).  The cheap test the main RAM's: part step (and 99, the
** pools') swapped in only where there's a pit, a trap on the square, a pool */
/* (In assembly since room7, 2026-11-23: hz.s's den_hz, its trap_sq with it, cc65's some 370 bytes of the main RAM's;
** its constants wbody.h's) */
typedef char hz_same[DT_ON == 0xFF && DT_NOTICE == 0 && DT_SPRING == 1 && DT_PIT == 2 && POOL_OP == 0xFFF0 &&
    PC_WOKE == 0x80 ? 1 : -1];

/* What the character sees, changed (E_VIEW's why: V_*), told the UI */
static void __fastcall__ view (unsigned w)
{
    event (E_VIEW, 0, w);
}

/* ---- A move's way, a square at a time (HOUSE.md's long tasks, slice 4.0): each square's heading and its time from
** the start kept as it's worked out (path_add, path_ways: in the ways' bank, after their queue), and walked as the
** clock goes (stepping): the character on each square in its turn, its long task's part done, its words as it goes
** (E_BEAT), what it meets on the way (a denizen in it, a blow, something new seen) */
#define PATH_MAX        250
static unsigned char npath, pnext, pwalk0, pon; /* (Its squares; the next to step onto; where a walk's passage begins;
                                                **   a walk on it under way) */
static unsigned long pt0, pbase, pdue;          /* (When it set out; the time a part of it begins, path_add's; when
                                                **   its next square comes, stepping's) */
static void __fastcall__ path_add (unsigned char h, unsigned long t);
static unsigned pspent;                         /* (A walk's tenths the referee's tired the character by so far) */
static unsigned char paim, pstrike, pfd;        /* (A blow's close-in, I_CLOSE's (its target act.foe): the blow's aim,
                                                **   what it strikes with; how far off it was as the walk last set out) */
static unsigned char pshand;                    /* (The hand that holds what it strikes with, its close-in's) */
unsigned char ffoe, faim, fstrike, fshand, fstance;     /* (wbody.h's: the character's fight's choices, its intent's) */

/* The character busy for t tenths (a long wait's hours too: the clock's and pc_ready's 32 bits): free again at
** pc_ready (the turns pace: the clock moved on to it a slice at a time, turns_run), standing where it is unless a
** move says where it's going (bound_for) */
static unsigned char late;                      /* (The turns pace's: the denizens' task slow to keep up) */

unsigned long free_at;                          /* (When it was last free of work: its rest from then, RS_EXERT's) */
static unsigned went;                           /* (The last thing's time: a move's, as it's done) */

unsigned pextra;                                /* (A move's time more: getting up first, part legs's; a thing's reach,
                                                **   the item store's as a handling's done, things.c's reach_done) */
static void __fastcall__ busy (unsigned long t)
{
    went = t > LONG_T ? LONG_T : (unsigned) t;  /* (The last thing's time, sixteen bits: a long wait's its whole
                                                **   in pc_ready) */
    free_at = HUB->pc.ready = HUB->now + t + pextra;
    pextra = 0;
    HUB->pc_tx = HUB->pc.x;
    HUB->pc_ty = HUB->pc.y;
    late = 0;
}

/* The time actor who spends, t tenths (the one-path plan's envelope, one-path.md's 3.3: one spend for every actor):
** who 0 the character, busy's; else body bd (its entry plus 1), its ready on */
void __fastcall__ spend (unsigned char who, unsigned long t)
{
    if (who) {
        bd.ready += t;
    } else {
        busy (t);
    }
}

static void __fastcall__ bound_for (unsigned x, unsigned y)
{
    HUB->pc_tx = x;
    HUB->pc_ty = y;
}

/* The denizens the character sees now, by the look's marks (as the senses' dens.c decides): a bit an actor */
static unsigned char seen_now (void)
{
    struct actor* a;
    unsigned char k, s = 0, sn;
    unsigned char* p;
    unsigned x, y;

    for (k = 0; k < NACTORS; ++k) {
        hub_map (0);
        a = &HUB->actor[k];
        if (!a->state || (sn = a->sn) != HUB->pc.sn) {
            continue;
        }
        x = a->x;
        y = a->y;
        if ((p = at (sn, x, y)) != 0 && (*p & T_VIS)) {
            s |= 1 << k;
        }
    }
    hub_map (0);
    return s;
}

/* The character's long task begun (HOUSE.md's long tasks: the hub's pc_task, the UI's bar): its kind, its length in
** its own units; what disturbs it from now on (a blow, a wound: pc_hit; a denizen not seen till now: pseen) */
unsigned char pc_hit;                           /* (A blow at the character, or a wound: wfight.c's too) */
unsigned char npools;                           /* (Lamp oil's pools on the floor, how many: the user's H15,
                                                **   2026-11-21; they the world bank's, wrec's pools, wpool.c's) */
struct pc_activity act;                        /* (activity.h's: what the character's doing, what's queued after.  Its
                                                **   fight, fighting on's, part engage's: an enemy may engage the character,
                                                **   looked at as it's free: | 1 a blow at it, wfight.c's, or its walk
                                                **   stopped in a zone, looked at at once; 2 a command taking over a fight) */
unsigned char flast;                            /* (The last to strike at the character, plus 1: wfight.c's) */
static unsigned char fheld;                     /* (The enemies the player stopped fighting, a bit each: part engage's) */
static unsigned char pseen;                     /* (The denizens seen as it began, and since) */
unsigned char pc_tired;                         /* (Strenuous work done tired it a level more: asked, the main loop's,
                                                **   TE_ASK_TIRED; or TE_ASK_SHORT, a battering's) */
unsigned char tbeg;                             /* (Long tasks begun, counted: turn_held's, the turns pace's) */
static void __fastcall__ task (unsigned char kind, unsigned len)
{
    pseen = seen_now ();
    ++tbeg;
    HUB->pc_task.kind = kind;
    HUB->pc_task.asking = 0;
    HUB->pc_task.len = len;
    HUB->pc_task.done = 0;
    HUB->pc_task.foe = 0;
    HUB->pc_task.what = 0;
    HUB->pc_task.mins = 0;
    pc_hit = 0;
    pt0 = HUB->now;
}


/* A walk set out on, its way the path's: the character busy for t tenths, its long task a walk of the path's
** squares, stepped as the clock goes (stepping) */
static unsigned char pquiet, plast, pfull, pprev; /* (pprev: the square before, stepped from, in a passage) */
static unsigned char proom;                     /* (The squares of a room walked, as it goes: beat's, a room crossed) */
static unsigned char bbends, bdark, bout;       /* (A move's, for its bearings, part bearings's: its passage's bends, a room
                                                **   crossed in the dark, a passage's square walked: beat's) */
unsigned char bold_;                            /* (A pace said outright in the dark: wgame.c's WS_PACE; gone as a move
                                                **   begins in the light: paced's) */
static unsigned char feel_, rush_;              /* (The move's, paced's: in the dark; its gait faster than feeling its
                                                **   way there) */
#define IDLE            (bold_ ? GOING_BOLD : 0)    /* (The hub's pc_going, not moving: its pace said outright in the
                                                **   dark, the referees' words of it) */
static unsigned char pfeel, prush;              /* (The walk under way's: in the dark, feel_; its gait faster than
                                                **   feeling its way there, rush_) */
unsigned char pthing, pthk, pcut;               /* (Part dark_way's: a faster walk's thing in the way, its square's place in
                                                **   the path plus 1, and its kind; a cautious one's, stopped short of
                                                **   it, its kind plus 1) */
unsigned pthi;                                  /*   (its item) */
unsigned long dt_;                              /* (The walk's time, dark_way's to cut) */
unsigned char __fastcall__ dark_way (void);     /* (Part dark_way's) */
static void __fastcall__ set_off (unsigned long t)
{
    pfeel = feel_;
    prush = rush_;
    pthing = pcut = 0;
    if (feel_) {
        dt_ = t;
        if (dark_way ()) {
            return;                             /* (Its foot on a thing at once, told: no walk) */
        }
        t = dt_;
    }
    busy (t);
    task (act.trav ? LT_TRAVEL : LT_WALK, npath);   /* (A journey's leg a journey's: part way_out's) */
    pnext = 0;
    pquiet = 0;
    pfull = npath;
    pon = 1;
    pprev = proom = 0;
    pdue = 0;                                   /* (Its first square looked for at once) */
    pspent = 0;
    plast = HUB->pc.face;
}

/* ---- The denizens in the character's way: the actors' squares on its stratum, as a move's worked out (dens_where)
** and made; none is walked onto, nor walked through */

static unsigned char nden, dk[NACTORS], blocked;    /* (blocked: the actor that stopped it, plus 1; or 0) */
unsigned char way_told;                         /* (Its last walk cut short at a body, told (arrive_b's): the actor plus
                                                **   1, 0 none; till its next arrival, or it's free) */
unsigned char walk_on;                          /* (A walk on after such a stop, a thing's, a blow's, a gathering's (the
                                                **   user's, 2026-12-10: on only if the way has cleared since the stop): 1
                                                **   as go_to's asked; 2 back, none but through a body still in the way:
                                                **   not walked, nothing more told) */
unsigned char way_den;                          /* (go_to's: 1 if it refused the walk for a body in its way, its first
                                                **   step's or a walk on's; its caller's act ends there, the user's,
                                                **   2026-12-10) */
static unsigned dsx[NACTORS], dsy[NACTORS];
static unsigned rx0, ry0;                       /* (The room's chunk's first square, in the frame: the ways') */

static void dens_where (void)
{
    struct actor* q;
    unsigned char k;

    hub_map (0);
    for (k = nden = 0, q = HUB->actor; k < NACTORS; ++k, ++q) {
        if (q->state && q->sn == HUB->pc.sn && k + 1 != act.foe) {   /* (Not a close-in's target: walked up to) */
            dk[nden] = k;
            dsx[nden] = q->x;
            dsy[nden++] = q->y;
        }
    }
    blocked = 0;
}

/* The actor on square x, y (dens_where's), plus 1; or 0 */
static unsigned char __fastcall__ den_on (unsigned x, unsigned y)
{
    unsigned char i;

    for (i = 0; i < nden; ++i) {
        if (dsx[i] == x && dsy[i] == y) {
            return dk[i] + 1;
        }
    }
    return 0;
}

/* ---- The character's moves: worked out as they start (where to, how long), and made when they're done */

struct {                                        /* (Not static: jobs.s's lockstep reads on) */
    unsigned char   on;                         /* A move under way */
    unsigned char   how;                        /* A_* */
    unsigned char   dir;                        /* (A_WALKED's: the passage's way out of the room, or on) */
    unsigned char   face;                       /* The heading it'll face */
    unsigned char   sn;                         /* Where its walk begins (A_WALKED's), or where it ends */
    unsigned        x, y;
    signed char     ledge;                      /* (A_CROSSED's: the ledge that stopped it, or 0) */
    unsigned char   den;                        /* (The denizen that stopped it, dens_where's blocked; or 0) */
} move;

static unsigned char sn_, mface;                /* (The character's stratum; a walk's heading as it ends) */
static unsigned char stept = 10;                /* (The referee's step, tenths a square: from the hub as a move
                                                **   starts, for the chunks are in the window as it's walked) */
static unsigned mx, my;                         /* (A walk's square) */
static unsigned kfade, know;                    /* (The character's memory's fade, KEPT_UNIT's of the summary's
                                                **   mapfade, and the clock, KEPT_CLOCK's: kept_left's, as here ()
                                                **   found them, for the chunks are in the window as it's walked) */

/* Where the character is, as a move or a piece of work starts: its stratum, its square, its step */
static void here (void)
{
    sn_ = HUB->pc.sn;
    mx = HUB->pc.x;
    my = HUB->pc.y;
    stept = HUB->pcsum.step ? HUB->pcsum.step : 10;
    kfade = KEPT_UNIT (HUB->pcsum.mapfade);
    know = KEPT_CLOCK;
}

/* What the character keeps of a chunk now (k: its kept, the chunk's in the window), 0-100: its quality then, a tenth
** lost each fade since (its passings' points, TR_MORE's, the fade twice as slow for each): the map's rule (dq0m/map.c's
** memory, the senses' kept: HOUSE.md's the map kept); under KEPT_GONE, forgotten */
static unsigned char __fastcall__ kept_left (const struct ckept* k)
{
    unsigned age = know - k->m, u = kfade;
    unsigned char left = k->q, n = k->n;

    if (n >= 4) {
        u <<= 1;
    }
    if (n >= 12) {
        u <<= 1;
    }
    for (; age >= u && left; age -= u) {
        left = left > 10 ? left - 10 : 0;
    }
    return left;
}

/* The pace a move goes at (from where it stands: here ()'s), the hub's pc_going from now till it's there and has
** looked about: the player's, held to a slow walk while it searches or maps as it goes or feels its way (dark ()), a
** walk while it listens; its step (pst: a slower pace's a walk's, its time mul_ times as much, the referee's: a slow
** walk's twice a walk's, as the dark's always was, a creep's three times).  In the dark (the user's, 2026-10-22:
** HOUSE.md's walking in the dark) it walks by what it knows (feel_: the walk's way, go's doors), cautiously, feeling
** ahead, unless a faster pace was said outright there (bold_: the UI's WS_PACE, GA_SAID; rush_ that pace, a walk or
** faster, its dangers part dark_way's) */
static unsigned char pace_, mul_ = 1, searching;
static unsigned char lim_ = 250;                /* (A walk's squares at most: a small move's, I_STEP's, fewer) */
static unsigned char pst = 10;
extern unsigned char pmode;                     /* (The legs' way said: GA_CRAWL, GA_HOP; part legs's) */
static unsigned char lsaid;                     /* (The legs' way last told: part legs's) */
unsigned char __fastcall__ legs (unsigned char op);  /* (Part legs's, one stub, the main RAM's room: L_PACE how fast its
                                                **   legs go and how loud its steps are; L_GO a move's start; 0x80 |
                                                **   a position said; 0 or 1 getting up, untimed or timed) */
#define L_PACE          0x40
#define L_GO            0x41


static unsigned char runs;                      /* (A flight's: at a run, whatever the player's pace: part engage's; a
                                                **   charge's close-in, its pace, GA_*: I_CLOSE's run, B1's, 2026-11-10) */

static unsigned char dark (void);
static void clank_weigh (void);
static void say_wait (void);

static void paced (void)
{
    unsigned char dk = dark (), g, w;

    hub_map (0);
    g = runs ? runs : HUB->pc.gait;
    w = HUB->watch;
    searching = w & WA_TRAPS;
    if (!dk) {
        bold_ = 0;
    }
    if (((dk && !bold_) || (w & (WA_TRAPS | WA_MAP))) && g > GA_SLOW) {
        g = GA_SLOW;
    } else if ((w & WA_LISTEN) && g > GA_WALK) {
        g = GA_WALK;
    }
    feel_ = dk;
    rush_ = 0;
    pace_ = g;
    mul_ = g < GA_WALK ? GA_WALK + 1 - g : 1;
    w = HUB->pcsum.gstep[g < GA_WALK ? GA_WALK : g];
    pst = w ? w : 10;
    HUB->pc_going = g + 1 | (dk ? GOING_DARK : 0);
    if (g) {
        HUB->pc_qp = 0xFF;                      /* (Not moving quietly: tested again as it begins, D15's) */
    }
    HUB->pc_noise = 0xFF;                       /* (Its steps by its pace, the senses' to reckon; but creeping, or its
                                                **   legs not whole, not standing: part legs's, slices 4.5, 4.6) */
    if (dk || (HUB->pcsum.cond & C_STUNNED) || HUB->pc.pos || HUB->pcsum.limp || (HUB->pcsum.limbs & (LB_LEG_L | LB_LEG_R)) ||
        pmode || lsaid || !g || (HUB->pc_clank == 0xFF && ST_HID (HUB->pc.state))) {
        legs (L_PACE);                          /* (In the dark, in shock, its legs not whole, or not standing: part legs's,
                                                **   slice 4.1b's) */
    } else if (HUB->pc_clank == 0xFF) {         /* (Its armour alone to weigh, after what's worn or held has changed: here,
                                                **   as part legs's s_limbs_pace and s_step_loud would for it, standing, not
                                                **   creeping, not hidden; its copy and part walks's back after it, some 60,000
                                                **   cycles of a walk's first words: speed13, 2026-11-23) */
        clank_weigh ();
        HUB->pc_noise = (g == GA_WORK ? 3 : g < GA_WALK ? 2 : g) + HUB->pc_clank;
    }
}

/* The character's armour weighed, if it's to be (the hub's pc_clank 0xFF: wlimbs.c's equip_now's): metal armour worn,
** six pounds of it or more (mail, plate), 1; else 0.  The hub's header in the window after (paced's, part legs's
** s_step_loud's) */
static void clank_weigh (void)
{
    unsigned char q, k;                         /* (On the C stack: the main RAM's none) */
    unsigned i;

    hub_map (0);
    for (i = 0, q = 0; HUB->pc_clank == 0xFF && (i = items (i, IN_X | IN_ACTOR, 0)) != 0; ) {
        if ((ip->flags & I_WORN) && (unsigned char) (ip->mat - MT_IRON) < 3 && (k = ip->kind) != 0) {
            hub_map (KIND_BANK);
            q |= CATALOGUE[k].weight >= 24;     /* (Metal armour worn, six pounds of it: mail, plate) */
        }
        hub_map (0);
    }
    hub_map (0);
    if (HUB->pc_clank == 0xFF) {
        HUB->pc_clank = q;                      /* (Weighed once as what's worn changes: wlimbs.c's equip_now) */
    }
}

#pragma code-name (pop)

/* A square's time to walk into, tenths of a second, every actor's (one body rule, GAME-CRITIQUE.md's E4, 2026-11-17:
** the character's here, a denizen's wbody.c's): its step s, more uphill (half again a foot of rise), a little more
** steeply downhill (a quarter a foot past the first), more on steps (half again: SC_STEPS); times how's multiplier
** (SC_MUL: a slower pace's, a slow walk's feeling the way in the dark; a denizen's lame leg, its crawl, its feeling its
** way); a diagonal (SC_DIAG) seven feet to a square's five, 7/5 of it */
unsigned __fastcall__ step_cost (unsigned char s, int dz, unsigned char how)
{
    unsigned c = s;

    if (dz > 0) {
        c += (unsigned) s * dz >> 1;
    } else if (dz < -1) {
        c += (unsigned) s * (unsigned) (-dz - 1) >> 2;
    }
    if (how & SC_STEPS) {
        c += s >> 1;
    }
    c *= how >> 2;
    if (how & SC_DIAG) {
        c += (c << 1) / 5;
    }
    return c;
}

/* The character's: its pace's step (the referee's, its summary's gstep), a slower pace's times as many (each caller's
** own, a part's: the main RAM's room) */
#define cost(dz, how)   step_cost (pst, (dz), (how) | SC_MUL (mul_))

/* A square of chunk C (its tile t) known to the character: seen now, or before (T_SEEN, the map remembered), or felt,
** walked in the dark (the senses' felt: T_SEEN too), and its chunk not forgotten (HOUSE.md's travel: what's kept now) */
static unsigned char __fastcall__ kept_tile (unsigned char t)
{
    return (t & T_VIS) || ((t & T_SEEN) && kept_left (&C->kept) >= KEPT_GONE);
}

/* Square x, y known to the character (kept_tile's: known_at); in the dark, a square of chunk C it doesn't know, a door
** or a passage's mouth it neither sees nor has seen, or has forgotten (unknown_: UNKNOWN, feeling the way's, below).
** One source, a static copy in each part that asks (part walks's, part way_out's: KNOWN_IN), the main RAM's till room7
** (2026-11-23: its room, 77 bytes; no part's copy added) */
#define KNOWN_FNS(s)    static unsigned char __fastcall__ known_at##s (unsigned x, unsigned y)                         {                             unsigned char* p = at (sn_, x, y);                             return p && kept_tile (*p);                         }                         static unsigned char __fastcall__ unknown_##s (unsigned char t)                         {                             return feel_ && !kept_tile (t);                         }

static unsigned tgx, tgy;                       /* (The door meant: go's, below) */
static unsigned char walked;
static unsigned long walk_t;                    /* (walk's: the time it takes) */
void __fastcall__ walk (unsigned char d);       /* (Part walks's, its stub: across's, part across's) */


#pragma code-name (push, "ROMCODE")     /* (Part intent_few's till rt3's, 2026-12-10: dq0wrom's, its copies in a turn's
                                                **   window gone, RT1's stage 3; the main RAM's room, 2026-11-03) */
#pragma rodata-name (push, "RODATA")
void __fastcall__ no_way (unsigned why);

/* Actor k seen by the character (the senses' record, SIGHT's dens, as the last look made it: its record there): 1, or
** 0.  The hub's header in the window after */
static unsigned char __fastcall__ den_seen_k (unsigned char k)
{
    unsigned char j, d;

    hub_map (0);
    d = HUB->actor[k].den;
    hub_map (SIGHT_BANK);
    for (j = SIGHT->ndens; j && SIGHT->den[j - 1].den != d; --j) {
    }
    hub_map (0);
    return j != 0;
}

/* The bodies in the character's way it knows are there (dens_where's, those kept): the ones it sees, and the one that
** stopped its last walk (way_told's: met there, felt in the dark); the rest its walk's worked out as if they weren't
** there, and it meets them as it comes to them (WORLD-MODEL.md's S1: only what is perceived is known; bw's, 2026-12-11:
** go_to's, a walk refused as it sets out for a body it knows of, or gone round one; not one in the dark, round a
** corner) */
static void dens_known (void)
{
    unsigned char i, n;

    for (i = n = 0; i < nden; ++i) {
        if (dk[i] + 1 == way_told || den_seen_k (dk[i])) {
            dk[n] = dk[i];
            dsx[n] = dsx[i];
            dsy[n++] = dsy[i];
        }
    }
    nden = n;
}

/* Stopped by a denizen in its way before it's gone a square (told: the actor's, its name if it's seen; else
** "Something", E_NOWAY's unseen: WORLD-MODEL.md's telling, only seen names are used).  Seen where it is now, by the one
** rule (in_sight's), not by the last look's record: no look to wait for before it's told (2026-12-27) */
static unsigned char __fastcall__ in_sight (unsigned char k);
void den_way (void);
void s_den_way (void)
{
    unsigned char b = bk, s;

    bk = 0xFF;                                  /* (No body in hand: the hub's own, the character's turn) */
    s = in_sight (blocked - 1);
    bk = b;
    no_way (N_DEN | (unsigned) (blocked - 1) << 8 | (s ? 0 : 0x8000));
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* ---- Traps on the way (DUNGEON.md: traps; set off by the world's work, wtrap.c): a walk worked out stops at the
** first it would set off (a plate's, a wire's, on a room's floor), and goes round one the character knows of */

static unsigned tx_, ty_, fx_, fy_;             /* (The trap's square, and the one it's walked onto from) */
static unsigned char cut;                       /* (The way worked out last stops at it, cut_t tenths on) */
static unsigned long cut_t;
void on_way (void);                             /* (Part intent_more's) */
void draw_test (void);                          /* (Part grapple's: a stretch of the map drawn, slice 4.2's) */
void stopped (void);                            /* (Part look_more's) */


/* ---- The way across a room, round its ledges: the squares of its chunk (in the window) from the room's floor to
** one of its doors or openings, by steps that can be walked; the time it takes.  The ways from a square of the room
** to all its squares (its floor and its walls, as big as the chunk lets it be: no fixed room's size) worked out at
** once (ways: as the first of them is looked up, part ways's ways_go, a search of the squares a step at a time, the
** first way to each found kept, each square's time from the start and the first trap on its way, in the world's own
** bank), then each way the caller wants to know looked up there (way).  The search walk.h's (2026-11-09: the
** denizens' ways the same, by the same rule), the character's rules its own: a door a way in a room (to walk up to),
** none along a passage; no square a denizen's on, nor one with a trap it knows of; its times by its pace */

#define WAYS_CL         ((unsigned char*) 0x8000)   /* (The ways' bank, the world's own: ovbank[OVBANKS + 1]: the
                                                **   chunk's squares' cells, walk.h's: the way each was come into
                                                **   from the one before, WC_WAY's (WC_SEED the start), WC_NEW not
                                                **   reached; */
#define WAYS_EL         ((signed char*) (WAYS_CL + CW * CW))   /* its floors, the search's; */
#define WAYS_T          ((unsigned*) (WAYS_EL + CW * CW))  /* each one's time from the start (tenths, at most 0xFFFE); */
#define WAYS_TRAP       (WAYS_T + CW * CW)      /* the first square on its way with a trap that's set (that would be
                                                **   set off: its place in the chunk, y times 32 and x; 0xFFFF none); */
#define WAYS_Q          (WAYS_TRAP + CW * CW)   /* the search's queue, WK_RN) */
#define WFROM(i)        (WAYS_CL[i] & WC_NEW ? 0xFF : WAYS_CL[i] & WC_WAY)     /* (The way into square i, or 0xFF) */
#define WC_NEW          0x80                    /* (walk.h's) */
#define WC_WAY          0x0F
typedef char ways_fit[CW * CW * 6 + 2 * 512 <= 0x2000 ? 1 : -1];
static unsigned char wox, woy, wow, woh;        /* (The ways' room: its walls' first square, its size with them) */
extern unsigned char at_bank;                   /* (chunk.c's: at ()'s chunk's bank, C's) */
static unsigned char last_d;                    /* (way's: the way into its square) */
void __fastcall__ ways_go (unsigned char r, unsigned char fx, unsigned char fy);    /* (Part ways's) */
unsigned char __fastcall__ ways_near (unsigned char* tx, unsigned char* ty);
unsigned char __fastcall__ s_ways_near (unsigned char* tx, unsigned char* ty);
unsigned char go_near;                          /* (I_GOTO's a: the nearest square the way reaches, if it can't reach
                                                **   the one said: a place in the room, the UI's; 2 the square before
                                                **   it, beside it: a thing gone to, I_TAKE's a 2, wgame.c's) */
static unsigned char wr, wfx, wfy, wneed;       /* (The ways wanted: worked out as the first is looked up) */
static unsigned char wfresh;                    /* (Worked out just now, before a climb's part: ways_first's, for
                                                **   link_here: this room's, from where it stands) */

/* ---- The path (above: a move's way, a square at a time) kept in the ways' bank, after their queue: three bytes a
** square, its heading and its time from the start (the chunk in the window again after) */
#define PATH_AT         ((unsigned char*) (WAYS_Q + 512))
typedef char path_fits[CW * CW * 6 + 2 * 512 + 3 * PATH_MAX <= 0x2000 ? 1 : -1];

static void __fastcall__ path_add (unsigned char h, unsigned long t)
{
    unsigned char* p;

    if (npath < PATH_MAX) {
        if (t > 0xFFFE) {
            t = 0xFFFE;
        }
        hy_bank (ovbank[OVBANKS + 1]);
        p = PATH_AT + 3 * npath++;
        p[0] = h;
        p[1] = (unsigned char) t;
        p[2] = (unsigned char) (t >> 8);
        (hub_map) (at_bank);
    }
}


static void __fastcall__ ways (unsigned char r, unsigned char fx, unsigned char fy)
{
    wr = r;
    wfx = fx;
    wfy = fy;
    wneed = 1;
}

/* The way worked out (ways) to (tx, ty) of the room's floor and walls (chunk squares): its time, or 0xFFFFFFFF (no
** way); cut 1 if a trap's on it (the first on it: tx_, ty_ its square, fx_, fy_ the one before, cut_t the time to
** it), last_d the way into its square; the chunk back in the window after */
static unsigned long __fastcall__ way (unsigned char tx, unsigned char ty)
{
    unsigned i = (unsigned) ty * CW + tx;
    unsigned long t = 0xFFFFFFFFUL;
    unsigned q;

    if (wneed) {                                /* (Worked out as the first is wanted: none, if none's wanted) */
        wneed = 0;
        ways_go (wr, wfx, wfy);
    }
    cut = 0;
    if ((unsigned char) (tx - wox) < wow && (unsigned char) (ty - woy) < woh) {
        hy_bank (ovbank[OVBANKS + 1]);
        if ((last_d = WFROM (i)) != 0xFF) {
            t = WAYS_T[i];
            if ((q = WAYS_TRAP[i]) != 0xFFFF) {
                cut = 1;
                cut_t = WAYS_T[q];
                tx_ = q & (CW - 1);
                ty_ = q >> CW_BITS;
                q = WAYS_CL[q] & WC_WAY;
                fx_ = tx_ - dir_x[q];
                fy_ = ty_ - dir_y[q];
            }
        }
        (hub_map) (at_bank);
    }
    return t;
}

/* The character in the dark: its square unseen (the room's own light, its own, a lamp lying near would show it), or
** the character blind (the referee's summary, C_BLINDED: the one place a blindness, however it comes, takes it) */
static unsigned char dark (void)
{
    unsigned char d = !(*at (sn_, mx, my) & T_VIS);

    hub_map (0);
    return d || (HUB->pcsum.cond & C_BLINDED) != 0;
}

/* ---- Feeling the way in the dark (HOUSE.md's walking in the dark): what's on heading h from (mx, my) that stops a
** walk there, as the character's hands (or its foot, its staff) find it: FA_* (FA_NONE, the way on open), the chunk in
** the window after (ahead); told (E_BEAT's WB_FELT, the hub's header in the window after: "Your hands meet a wall."),
** and the walk's stopped there, facing it (felt_stop: 0 if there was nothing to tell, or it isn't dark); no way on in a
** passage, said either way (no_exit: go's).  Part dark_ahead's (the main RAM's room), but a square it knows and a thing found
** by touch, the main RAM's */
#define UNKNOWN(t)      unknown_ (t)            /* (In the dark, a square of chunk C it doesn't know: a door or a
                                                **   passage's mouth it neither sees nor has seen, or has forgotten) */

unsigned char __fastcall__ ahead (unsigned char h);     /* (Part dark_ahead's stubs) */
unsigned char __fastcall__ felt_stop (unsigned char h);
void __fastcall__ no_exit (unsigned char h);
unsigned char __fastcall__ braced (unsigned char sn, unsigned x, unsigned y);   /* (Part drag's, wdrag.c: a chest against
                                                **   the door there, the chunk's window on its square after) */

#pragma code-name (push, "SW_dark_ahead_CODE")
#pragma rodata-name (push, "SW_dark_ahead_RODATA")

static void __fastcall__ see (unsigned char first);

unsigned char __fastcall__ s_ahead (unsigned char h)
{
    unsigned char* p = at (sn_, mx, my);
    unsigned char s, t;
    struct portal* q;
    int dz;

    if (!p) {
        return FA_WALL;
    }
    s = TILE (*p) == T_STEPS;
    dz = C->elev[cy_][cx_];
    if (!(p = at (sn_, mx + head_x[h], my + head_y[h]))) {
        return FA_WALL;
    }
    if ((t = TILE (*p)) == T_PIT) {
        return FA_PIT;
    }
    if (t == T_DOOR) {
        return !(q = portal_at (cx_, cy_)) || (q->state & PS_OPEN) ? FA_NONE : q->state & PS_HIDDEN ? FA_WALL :
            q->kind == PK_PORTCULLIS ? FA_BARS : FA_DOOR;
    }
    if (!T_PASS (t)) {
        return FA_WALL;
    }
    dz = C->elev[cy_][cx_] - dz;
    s = s || t == T_STEPS ? STAIR_MAX : STEP_MAX;
    return dz > s ? FA_RISE : -dz > s ? FA_DROP : FA_NONE;
}

unsigned char __fastcall__ s_felt_stop (unsigned char h)
{
    unsigned char k = feel_ ? s_ahead (h) : 0;

    hub_map (0);
    if (k) {
        event (E_BEAT, 0, E_BEAT_MET_W1 (WB_FELT, k));
        HUB->pc.face = h;
        HUB->pc.ready = HUB->now;
        HUB->pc_going = IDLE;
        see (0);                                /* (Its hands' words as it faces now) */
    }
    return k;
}

/* Square x, y of stratum sn dark (wbody.c's: a kind with no darkvision feels its way there; a thing taken, a search's
** touch, a hider's cover): the senses asked, every actor's light the one rule (the hub's look, LK_LIT: the light layer,
** a carried light within its reach with a line clear; ONE-PATH.md's 2.2, 2026-11-19), the look's walk and its reply kept
** as they were.  The look itself posted (its wait's clock moving the bodies: the senses may be waiting on the world),
** or the game ending (the senses may be gone), not asked: what the character saw lit (T_VIS), or a room's own light,
** as before.  With low_pos (beat_seen's: a body of that position there, in the character's sight), its darkvision's
** cut instead, as the senses' list cuts one (LK_LOW: dens.c's low_far, the one rule, hold round 4's P1), 1 cut; the
** senses not to be asked, their rule but the light layer's, a room's own light for it.  The hub's header in the
** window after */
static unsigned char __fastcall__ ask_look (unsigned char kind);
static unsigned char dseq;                      /* (The denizens' bodies' sequence last looked at: dseq_job's, a look's) */
unsigned char low_pos;                          /* (A low body's position, its darkvision's cut asked: beat_seen's) */
#pragma bss-name (push, "SW_dark_ahead_RODATA") /* (Its locals its part's own: no part swapped in while it runs;
                                                **   the main RAM's room, 2026-11-21) */
unsigned char __fastcall__ s_unlit_at (unsigned char sn, unsigned x, unsigned y)
{
    static unsigned wx, wy;
    static unsigned char wd, ch, r;
    static unsigned char* p;

    hub_map (0);
    if (HUB->look.state != REQ_FREE || HUB->quit) {
        r = 0;
        if (low_pos) {                          /* (Past its reach for it, the character's own light short of it) */
            wx = x - HUB->pc.x;
            wy = y - HUB->pc.y;
            wx = (int) wx < 0 ? -wx : wx;
            wy = (int) wy < 0 ? -wy : wy;
            wx = wx > wy ? wx : wy;
            wy = HUB->alight[0] * (HUB->pcsum.nightvision ? HUB->pcsum.nightvision : 1);
            ch = HUB->pcsum.darkvision;
            r = !(wy && wx <= wy) && wx > (low_pos == POS_PRONE ? ch >> 1 : ch - (ch >> 2));
        }
        p = at (sn, x, y);
        r = p && (r || !(*p & T_VIS)) && ((r = room_of (sn, x, y)) == 0xFF || !(C->room[r].flags & R_LIT));
        hub_map (0);
        return r;
    }
    wx = HUB->look.wx;
    wy = HUB->look.wy;
    wd = HUB->look.wd;
    ch = HUB->look.ch;
    HUB->look.wx = x;
    HUB->look.wy = y;
    HUB->look.wd = sn;
    HUB->look.ch = low_pos;
    r = !ask_look (low_pos ? LK_LOW : LK_LIT);
    HUB->look.wx = wx;
    HUB->look.wy = wy;
    HUB->look.wd = wd;
    HUB->look.ch = ch;
    return r;
}
#pragma bss-name (pop)

#pragma code-name (pop)
#pragma rodata-name (pop)

/* The denizens the character sees looked at again (the senses asked: their bodies the world's, which are seen the
** senses' to decide, into what it perceives): 1 if one's come into sight, gone from it, or doing otherwise */
static unsigned char __fastcall__ ask_look (unsigned char kind)
{
    hub_map (0);
    HUB->look.kind = kind;
    hub_call (&HUB->look, T_SENSES);
    HUB->look.state = REQ_FREE;
    HUB->look.kind = LK_LOOK;
    return HUB->look.ch;
}
#define dens_seen()     ask_look (LK_DENS)


/* ---- The things (the item store: things.c): the UI's request of them answered (the chunks stocked first: what it
** asks about there), looked about again if what lies about has changed (as the senses did; the denizens it sees
** with it); while a look's waited for, the senses' request (a chunk's things put down, before they see
** them) and what the UI asks that wants no look (what's carried, the tools, a tool's wear: the hub's header in the
** window after each) */
static void clock_run (void);
static unsigned char __fastcall__ looked (unsigned char first);
static void __fastcall__ see (unsigned char first);
static void things (void)
{
    stocks ();
    if (HUB->ireq.kind == IO_PUZZLE ? puzzle () : things_req ()) {
        if (HUB->tpr) {
            den_saw = 1;                        /* (Looked about as the main loop comes round, the reply first: "Put down."
                                                **   waited 1,400,000 cycles on a torch's new light, the user's D17) */
        } else {
            see (0);                            /* (The puzzle's the world's rules: wgame.c) */
        }
    }
    hub_reply (&HUB->ireq);                     /* (A things deed of the character's too, its intent's: answered as the
                                                **   request was, one20d's) */
    if (ans_op) {
        ans_go ();                              /* (A deed's: its time spent, the reply gone first: part intent_few's) */
    }
}

static void waiting (void)
{
    unsigned char op;

    clock_run ();
    if (hub_posted (&HUB->stock)) {
        stocks ();
        hub_reply (&HUB->stock);
    }
    op = HUB->ireq.kind;
    if (hub_posted (&HUB->ireq) && (op == IO_LIST || op == IO_TOOLS || op == IO_WEAR)) {
        things_req ();
        hub_reply (&HUB->ireq);
    }
}

/* When each actor came to the square it's on (0 the character, else its entry plus 1): the character as it's looked for
** there (looked), a denizen as its step's done */
static unsigned long came[NACTORS + 1];

void den_came (void)
{
    came[bk + 1] = bd.ready;
}

/* A blow at def due at *r (the striker's ready, before the round it adds): no sooner than def came to the square it's struck
** on.  One behind the clock catches up in full (WORLD-MODEL.md's Ti1), but with what it did then, not with blows at one not
** there yet: a rat met as the Hydra had fallen behind bit five times in a second (OPEN.md's W21).  The character's and
** every denizen's (P2); the hub's header in the window */
void __fastcall__ blow_due (unsigned char def, unsigned long* r)
{
    unsigned long t = came[def];

    if (t > HUB->now) {
        t = HUB->now;                           /* (Its step still under way) */
    }
    if (*r < t) {
        *r = t;
    }
}

/* The senses asked to look about (the denizens it sees with it), and waited for, the things it saw made their own;
** the first time there, the reply's (LF_ARRIVE: by the senses' memory of the room) */
static unsigned npx, npy;
static unsigned char nps;
static unsigned char __fastcall__ looked (unsigned char first)
{
    hub_map (0);
    if (HUB->pc.x != npx || HUB->pc.y != npy || HUB->pc.sn != nps) {
        npx = HUB->pc.x;
        npy = HUB->pc.y;
        nps = HUB->pc.sn;
        came[0] = HUB->now;
        it_near ();
    }
    HUB->look.first = first;
    den_saw = 0;
    if ((HUB->look.wn || (first & LF_ARRIVE) || !HUB->pc_drawn) && (HUB->watch & WA_MAP) && (HUB->pc_chart & CH_DRAW) &&
        HUB->pc_map) {
        draw_test ();                           /* (Mapping as it goes on paper: a way walked, a room come into, or
                                                **   the first look, drawn: how true, part portals's) */
    }
    hub_post (&HUB->look, T_SENSES);
    while (!hub_wait_t (&HUB->look, HUB->starting ? 40 : 16) && !HUB->quit) {  /* (Asleep meanwhile, a request rung waking it: the
                                                **   senses' stock, the UI's things; else sixteen ticks, the clock on from
                                                **   the ticks gone (a tick's, a fifth of the CPU a look took from it;
                                                **   four's, a look one way's answer the later, 2026-11-18; at the turns
                                                **   pace too, no clock to keep, lock4's, 2026-11-25); as
                                                **   the game starts, no clock to keep: 2M cycles of the start's.  The
                                                **   game ending, the senses may be gone: no reply to wait for, a look's
                                                **   after the death's quit in the same round, the fight soak's hang) */
        waiting ();
        hub_map (0);
    }
    HUB->look.state = REQ_FREE;
    HUB->look.wn = 0;
    first = HUB->look.first;
    owned ();
    return first;
}

/* What the character sees, made again, and what it perceives recorded: the senses asked (dq0p), and waited for (the
** clock going on meanwhile, at the real paces: asleep on the doorbell a tick at a time), the denizens it sees added
** (the hub's header in the window as it ends); moved, the things round it in the item store first (its paging's, as
** it comes into a chunk: ipage.c) */
static void __fastcall__ see (unsigned char first)
{
    looked (first);
    sn_ = HUB->pc.sn;
}

/* Straight across room r on heading h (every way word's, the user's, 2026-11-02: HOUSE.md's straight walks): as far as
** its floor can be walked, what stops it told as it gets there (a ledge, or LEDGE_MET and what it met, ahead's: a wall,
** a closed door, a pit's edge; a trap it knows of; a denizen); an open door or a passage's mouth straight ahead, on
** through it; a shut door it has handled opened as it goes, as a door meant was (s_go's).  Refused only with what stops
** it directly in front.  A small move's (I_STEP's) no more than lim_ squares, and not on through (part across's: the main
** RAM's room, the traces', slice 4.1; part walks's walks calling it, once a move) */
#pragma code-name (push, "SW_across_CODE")
#pragma rodata-name (push, "SW_across_RODATA")

/* C's trap on its square x, y that's set, and set off as it's walked on; or NULL (part across's own, and part ways's: the main RAM's room, slice 4.2's) */
static struct trap* __fastcall__ trap_at (unsigned char x, unsigned char y)
{
    struct trap* t = C->trap;
    unsigned char n;

    for (n = C->ntraps; n; --n, ++t) {
        if (t->x == x && t->y == y && TS_SET (t->state) && t->trigger != TT_DOOR) {
            return t;
        }
    }
    return 0;
}

/* What's on heading h of (mx, my) to its hands (sides' above, a dark walk's): 0 nothing, 1 a wall, 2 a shut door */
static unsigned char __fastcall__ side_k (unsigned char h)
{
    unsigned char* p = at (sn_, mx + head_x[h], my + head_y[h]);
    struct portal* o;

    if (!p) {
        return 1;
    }
    if (TILE (*p) == T_DOOR && (o = portal_at (cx_, cy_)) != 0 && !(o->state & PS_OPEN)) {
        return o->state & PS_HIDDEN ? 1 : 2;
    }
    return !T_PASS (*p) && TILE (*p) != T_PIT;
}

/* Square nx, ny a shut door it has handled (at ()'s square, and in the chunk's window): opened as it goes, its time */
static unsigned __fastcall__ door_on (unsigned nx, unsigned ny)
{
    struct portal* o;
    struct trap* t;
    unsigned char s, d;

    if (TILE (C->tile[cy_][cx_]) != T_DOOR || !(o = portal_at (cx_, cy_)) || (o->state & PS_OPEN) || o->kind != PK_DOOR ||
        !(o->parts & PP_KNOWN) || (o->state & (PS_LOCKED | PS_BARRED | PS_WARDED | PS_HIDDEN)) || braced (sn_, nx, ny)) {
        return 0;                               /* (Braced: a chest against it, wdrag.c's: not opened as it goes) */
    }
    for (s = C->ntraps, t = C->trap; s; --s, ++t) {
        if (t->x == cx_ && t->y == cy_ && TS_SET (t->state) && t->trigger == TT_DOOR) {
            return 0;                           /* (A trap on it: left shut, as a locked one is, its opening the door
                                                **   work's (wdoor.c's, its trap set off): the act audit's B2,
                                                **   2026-11-21) */
        }
    }
    s = o->state;
    d = o->parts;
    change (sn_, nx, ny, s | PS_OPEN, d, PORTAL_STATE);
    event (E_PORTAL, 0, E_PORTAL_W1 (PK_DOOR, 0, PO_OPENED));
    act_noise (0, AC_OPEN, nx, ny);             /* (Heard, as the door work's opening is: the act table's open, every
                                                **   actor's; silent before, 2026-11-21) */
    return 2 * stept;
}

void __fastcall__ s_no_exit (unsigned char h)
{
    unsigned char k;

    if ((h & 1) || !felt_stop (h)) {
        k = ahead (h);                          /* (A shut door straight on along a passage: says so, 2026-11-02) */
        hub_map (0);
        no_way (k == FA_DOOR ? N_DOOR : k == FA_BARS ? N_CLOSED : N_NO_EXIT);
    }
}

void __fastcall__ s_across (unsigned char h, unsigned char r)
{
    unsigned long t = 0;
    unsigned char n = 0, st, k = 0, e, cav;
    signed char ledge = 0;
    unsigned char* p;
    struct trap* q;
    unsigned nx, ny;
    int z, dz;

    if (r == 0xFE) {                            /* (Part engage's: a step of a dark walk, what its hands find as it changes) */
        mx = HUB->pc.x;
        my = HUB->pc.y;
        h = HUB->pc.face;
        n = side_k ((h + 6) & 7);
        n |= side_k ((h + 2) & 7) << 2;
        hub_map (0);
        st = HUB->pc_sides;
        HUB->pc_sides = n | h << 4;
        if (st >> 4 == h && (st & 15) != n && pnext > 1) {
            event (E_BEAT, 0, WB_SIDES | (unsigned) (n | st << 4) << 8);
        }
        return;
    }
    if (r == 0xFF) {                            /* (Part walks's: along a passage, a shut door straight on) */
        nx = mx + head_x[h];
        ny = my + head_y[h];
        walk_t = at (sn_, nx, ny) ? door_on (nx, ny) : 0;
        return;
    }
    if (tgx && lim_ == 250 && (blocked = den_on (tgx, tgy)) != 0) {
        den_way ();                             /* (s_go's: a door meant, no way to it, and a denizen standing in it: it's
                                                **   in the way, no walk over the room to the wall beside it; a step's
                                                **   lim_ its own, tgx not its) */
        return;
    }
    blocked = 0;
    while (n < lim_) {
        nx = mx + head_x[h];
        ny = my + head_y[h];
        p = at (sn_, mx, my);
        st = TILE (*p) == T_STEPS;
        z = C->elev[cy_][cx_];
        cav = C->room[r].flags & R_CAVERN;
        e = room_of (sn_, nx, ny);
        if (e != r && e != 0xFF && cav && (C->room[e].flags & R_CAVERN)) {
            r = e;                              /* (A great cavern's part in the next chunk: the one room, on
                                                **   across it, slice 4.10's) */
        }
        if (!(p = at (sn_, nx, ny)) || e != r || !T_PASS (*p) || TILE (*p) == T_DOOR) {
            if (lim_ == 250 && p) {
                t += door_on (nx, ny);          /* (Shut, and it has handled it: opened as it goes, the user's) */
            }
            if (lim_ == 250 && p && step8 (sn_, mx, my, h)) {
                hub_map (0);                    /* (An open door, a passage's mouth: on through it, to the next place;
                                                **   a diagonal way's too) */
                move.on = 1;
                move.how = A_WALKED;
                move.dir = h;
                move.sn = sn_;
                move.x = mx;
                move.y = my;
                pbase = t;
                walk (h);
                t += walk_t;
                pbase = 0;
                move.face = mface;
                hub_map (0);
                if (!n && blocked && mx == move.x && my == move.y) {
                    move.on = 0;
                    den_way ();
                    return;
                }
                set_off (t);
                bound_for (mx, my);
                return;
            }
            break;
        }
        dz = C->elev[cy_][cx_] - z;
        st |= TILE (*p) == T_STEPS;
        if ((dz < 0 ? -dz : dz) > (st ? STAIR_MAX : STEP_MAX)) {
            ledge = dz > 120 ? 120 : dz < -120 ? -120 : dz;
            break;
        }
        if ((blocked = den_on (nx, ny)) != 0) {
            break;
        }
        if ((q = trap_at (cx_, cy_)) != 0) {
            if (!(q->state & TS_HIDDEN)) {
                k = FA_TRAP;
                break;                          /* (A trap it knows of: it stops short of it, told) */
            }
            cut_t = t + cost (dz, st | (h & 1 ? SC_DIAG : 0));   /* (A diagonal seven feet, as any step: one body
                                                **   rule, 2026-11-17) */
            tx_ = cx_;
            ty_ = cy_;
            fx_ = cx_ - head_x[h];
            fy_ = cy_ - head_y[h];
            path_add (h, cut_t);
            on_way ();
            return;
        }
        t += cost (dz, st | (h & 1 ? SC_DIAG : 0));
        mx = nx;
        my = ny;
        ++n;
        path_add (h, t);
    }
    if (!ledge && !blocked && !k && n < lim_ && !feel_) {
        k = ahead (h);                          /* (What stopped it, in the light: told) */
    }
    hub_map (0);
    ledge = ledge ? ledge : k ? LEDGE_MET + k : 0;
    if (!n) {
        if (!blocked && feel_ && felt_stop (h)) {
            return;                             /* (In the dark: what its hands meet there, told) */
        }
        if ((e = HUB->pc.face != h && (blocked || k != FA_WALL)) != 0) {
            HUB->pc.face = h;                   /* (It turns to face what's stopped it, the look with it: told first, the
                                                **   look after, as every other news (the look first was half a second and
                                                **   more of nothing, 2026-12-27); not a bare wall: its left and right as
                                                **   they were) */
        }
        if (blocked) {
            den_way ();
        } else if (k && k < FA_DROP) {          /* (A wall, a door: refused, directly in front) */
            no_way (k == FA_DOOR ? N_DOOR : k == FA_BARS ? N_CLOSED : N_NO_EXIT);
        } else if (ledge) {
            event (E_LEDGE, 0, (unsigned char) ledge);
            HUB->pc.ready = HUB->now;
        } else {
            no_way (N_NO_EXIT);
        }
        if (e) {
            see (0);
        }
        return;
    }
    move.on = 1;
    move.how = n < 3 ? A_STEPPED : A_CROSSED;   /* (A step or two: no "You cross the room.") */
    move.sn = sn_;
    move.x = mx;
    move.y = my;
    move.face = h;
    move.ledge = ledge;
    move.den = blocked;
    set_off (t);
    bound_for (mx, my);
}
#pragma code-name (pop)
#pragma rodata-name (pop)

#pragma code-name (push, "SW_go_to_CODE")       /* (Part go_to's since 2026-10-31: part walks's room for the walk) */
#pragma rodata-name (push, "SW_go_to_RODATA")

/* The way to chunk square (tx, ty) as if no body stood on the ways (the ways asked for last, worked out again so): its
** time, or 0xFFFFFFFF */
static unsigned long __fastcall__ way_bare (unsigned char tx, unsigned char ty)
{
    unsigned long t;
    unsigned char d = nden;

    nden = 0;
    wneed = 1;
    t = way (tx, ty);
    nden = d;
    return t;
}

/* Up to square (x, y) of the character's room (a door's or a passage's mouth: the room's square before it), by the
** way it can walk.  None but through a body (not one on its square itself): not walked, way_den 1, its caller's act
** ended (the user's, 2026-12-10: a walk cut short by a denizen still in its way ends it, told once; its first step's
** too, and one that would stop as near as it gets, go_near's); told (den_way) once an answer, or, a walk on after a
** stop at a body (walk_on 1: a thing's, a feature's, a blow's, a gathering's), not again (the stop's words told),
** walk_on 2.  The bodies those the character knows of (dens_known's: seen, or met): one it doesn't know of isn't gone
** round, nor its walk refused for it; it sets out, and is stopped where it meets it */
void __fastcall__ s_go_to (unsigned x, unsigned y)
{
    unsigned char r, tx, ty, d, t, fx, fy, nx, ny;
    unsigned long tt;
    unsigned char* p;

    way_den = 0;
    dens_where ();
    dens_known ();                              /* (Those it knows of: one it doesn't, met as it comes to it) */
    here ();
    paced ();
    npath = 0;
    r = room_of (sn_, mx, my);                  /* (0xFF: a passage, the ways about it, ways_go's) */
    if (x - (mx - cx_) >= CW || y - (my - cy_) >= CW) {
        hub_map (0);
        no_way (N_NO_EXIT);
        return;
    }
    fx = cx_;
    fy = cy_;
    rx0 = mx - fx;
    ry0 = my - fy;
    tx = x - (mx - cx_);
    ty = y - (my - cy_);
    t = TILE (C->tile[ty][tx]);
    if (t == T_DOOR || t == T_WINDOW || (r != 0xFF && t == T_CORR)) {  /* (Up to it: the room's square before it; in a
                                                **   passage the passage's, on the character's side) */
        for (d = 0; d < 4; ++d) {
            nx = tx - dir_x[d];
            ny = ty - dir_y[d];
            if ((nx | ny) >= CW) {
                continue;                       /* (Past the chunk's edge, its target at it: no square of the chunk's,
                                                **   not read: walledge's, 2026-12-22) */
            }
            p = &C->tile[ny][nx];
            if (r != 0xFF ? T_INSIDE (*p) : TILE (*p) == T_CORR &&
                abs ((int) nx - fx) + abs ((int) ny - fy) < abs ((int) tx - fx) + abs ((int) ty - fy)) {
                tx = nx;
                ty = ny;
                break;
            }
        }
    }
    ways (r, fx, fy);
    if ((tt = way (tx, ty)) == 0xFFFFFFFFUL) {
        if (!den_on (x, y)) {
            if ((tt = way_bare (tx, ty)) != 0xFFFFFFFFUL) {
                goto in_way;                    /* (A way, but through a body (not one on its square itself, beside it
                                                **   the nearest place), before the nearest place it can stand: in its
                                                **   way as it sets out; a walk on's, the way not cleared since the
                                                **   stop) */
            }
            wneed = 1;
            way (tx, ty);                       /* (The bodies' squares out of the ways again: ways_near's) */
        }
        if (go_near && s_ways_near (&tx, &ty)) {
            tt = way (tx, ty);                  /* (A place it can't stand on itself: the nearest it can) */
        }
    } else if (go_near >= 2 && last_d < 8) {    /* (A thing gone to: the square before it on the way, beside it) */
        tx -= dir_x[last_d];
        ty -= dir_y[last_d];
        tt = way (tx, ty);
    }
    if (tt == 0xFFFFFFFFUL) {
        tt = way_bare (tx, ty);                 /* (A way, but for the denizens: one's in the way) */
in_way:
        blocked = nden ? dk[0] + 1 : 0;
        hub_map (0);
        if (tt != 0xFFFFFFFFUL && blocked) {
            way_den = 1;                        /* (Its walk's end, the take's, the blow's, the gathering's, the UI's
                                                **   to a feature: the user's, 2026-12-10) */
            if (walk_on) {
                walk_on = 2;                    /* (The stop's words told once, nothing more) */
            } else if (blocked != way_told) {
                den_way ();                     /* (Told once an answer) */
            }
            way_told = blocked;
        } else {
            no_way (N_NO_EXIT);
        }
        return;
    }
    if (cut) {
        path_ways (tx_, ty_);
        on_way ();                              /* (A trap on its way) */
        return;
    }
    if (go_near >= 2 && !tt) {
        hub_map (0);                            /* (Gone to, and it can't get any nearer) */
        if (go_near == 3) {                     /* (A later leg of it, no nearer: that walk's done, take_up's) */
            go_near = 0xFF;
            return;
        }
        no_way (N_NO_EXIT);
        return;
    }
    path_ways (tx, ty);
    hub_map (0);
    move.on = 1;
    move.how = A_WENT_TO;
    move.sn = sn_;
    move.x = mx - fx + tx;
    move.y = my - fy + ty;
    move.face = tx == x - (mx - fx) && ty == y - (my - fy) ? HUB->pc.face : bearing ((int) x - move.x, (int) y - move.y);
    move.ledge = 0;
    set_off (tt);
    bound_for (move.x, move.y);
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ---- Climbing a ledge (the referee's P_CLIMB: feet of progress a test, a test a round, the game's choice, HOUSE.md;
** a hard climb, rough stone: 20 feet on a critical success, 10 on a success, 5 back on a marginal failure,
** and on a critical failure a fall, the referee's harm); or jumping down one */

#define ROUND_T         HUB->round              /* Tenths: a round, the ruleset's (RS_HELLO's: the hub's header in
                                                **   the window) */

#pragma code-name (push, "SW_climb_on_CODE")    /* (The climb's by a rope: part climb's till */
#pragma rodata-name (push, "SW_climb_on_RODATA") /*   speed12, its copy the less for every climb) */

/* A fall of the character's (the referee's harm, rs.h's HC_FALL): feet, onto the floor where it lands (the maker's
** material for it: earth, flags or masonry hard, stone broken rock), how (HF_*); the UI told (E_HARM).  The tenths
** it's out for (knocked senseless), or 0xFFFF: a hold grabbed, no fall (its stub's: part dark_way's too, a fall in the
** dark) */
unsigned __fastcall__ s_fall (unsigned feet, unsigned char how)
{
    struct req* r;
    unsigned char k, m = MAT_STONE;

    hub_map (0);
    if (at (sn_, HUB->pc.x, HUB->pc.y)) {
        hub_map (0);                            /* (Its square read again from the hub's header: at () put its chunk's
                                                **   bank in the window; room_of puts it back) */
        k = room_of (sn_, HUB->pc.x, HUB->pc.y);
        m = C->mat[k == 0xFF ? NROOMS : k][MP_FLOOR];
    }
    hub_map (0);
    r = &HUB->slot[SLOT_WORLD];
    RS_HARM_CAUSE (*r) = HC_FALL;
    RS_HARM_GROUND (*r) = how & HF_DEEP ? GR_DEEP_WATER : how & HF_SHALLOW ? GR_SHALLOW_WATER : m == MAT_EARTH || m == MAT_SOIL ?
        GR_FLOOR : m == MAT_STONE ? GR_ROCKY : GR_HARD;     /* (Into a well's water, its foot's: wwell.c's) */
    RS_HARM_HOW (*r) = how & (HF_CLEAR | HF_HOLDS);
    RS_HARM_FEET (*r) = feet;
    return body_harm (0, 0);                    /* (The world's harm, every actor's: part harm's, step 7's) */
}

static struct {
    unsigned char   up;
    unsigned        need, done;                 /* Feet */
    unsigned        x, y;                       /* The square at its top (up) or its foot (down) */
    unsigned char   sh;                         /* (A shaft's: its link and one, the climb's end another stratum) */
    unsigned char   wet;                        /* (A well's: the water a fall lands in, HF_DEEP, HF_SHALLOW) */
} cl;
unsigned char __fastcall__ climb_on (unsigned w);   /* (Part climb_on's: a round, or what's asked of a climb's rope, CG_*) */
#define CG_AID          0x8000
#define CG_HERE         0x4000
#define CG_DOWN         0x2000
#define CG_FACE         0x1000
#define climb_go(w)     climb_on (w)

#pragma code-name (pop)
#pragma rodata-name (pop)

/* The referee asked about the character (kind, a, b; its w1 ww1, its steps wsteps, 0 after): the reply's grade (wres
** its result) */
unsigned char wres;
signed char wsteps;
static unsigned ww1;
signed char __fastcall__ ask_w (unsigned char kind, unsigned char a, unsigned char b)
{
    struct req* r;
    signed char g;

    hub_map (0);
    r = &HUB->slot[SLOT_WORLD];
    r->kind = kind;
    r->actor = wk.who;                          /* (The character's work, or an actor's: wport.c's) */
    r->a = a;
    r->b = b;
    r->w1 = ww1;
    r->steps = wsteps;
    wsteps = 0;
    r = hub_ask (SLOT_WORLD);
    g = r->grade;
    wres = r->result;
    r->state = REQ_FREE;
    return g;
}

#define test_w(p, b)    ask_w (RS_TEST, (p), (b))

/* A spell of work where the character stands (how: A_CLIMBING, A_DIGGING), t tenths */
static void __fastcall__ in_place (unsigned char how, unsigned t)
{
    move.on = 1;
    move.how = how;
    move.sn = sn_;
    move.x = HUB->pc.x;
    move.y = HUB->pc.y;
    move.face = HUB->pc.face;
    busy (t);
}

static void climb_round (void)
{
    in_place (A_CLIMBING, ROUND_T);
}

/* ==== Climbing (part climb's till A1, 2026-12-08: the world's code in the paged ROM, its module dq0wrom, rom.s's; called
** by jsr, no part copied in: ../dq0/OPEN.md's A1) */
#pragma code-name (push, "ROMCODE")

/* In a pit (its square's T_PIT: fallen in, a slip back to its floor): climbed out of again (its depth its record's),
** to where it came from (a slip's: cl's), else the square it faces; 0 if it isn't in one (or faces no floor) */
static unsigned char __fastcall__ pit_climb (unsigned char face)
{
    struct trap* q;
    unsigned char* p;
    unsigned char n;
    unsigned x, y;

    hub_map (0);
    x = HUB->pc.x;
    y = HUB->pc.y;
    if (!(p = at (sn_, x, y)) || TILE (*p) != T_PIT) {
        return 0;
    }
    for (n = C->ntraps, q = C->trap; n && (q->x != cx_ || q->y != cy_); --n, ++q) {
    }
    cl.need = n && q->power ? q->power : 10;
    if (cl.up != 2) {
        cl.x = x + head_x[face];
        cl.y = y + head_y[face];
        if (!(p = at (sn_, cl.x, cl.y)) || !T_PASS (*p)) {
            return 0;
        }
    }
    cl.up = 3;
    cl.done = 0;
    hub_map (0);
    if (HUB->ropes) {
        climb_go (CG_HERE);
    }
    event (E_CLIMB, 0, E_CLIMB_W1 (K_BEGUN, cl.need));
    task (LT_CLIMB, cl.need);
    climb_round ();
    return 1;
}

/* The ledge ahead of the character, up (or down): its climb begun (jump: jumped down it), or 0 (none) */
static unsigned char __fastcall__ start_ledge (unsigned char up, unsigned char face, unsigned char jump)
{
    unsigned char* p;
    unsigned nx, ny;
    int z, dz;

    nx = mx + head_x[face];
    ny = my + head_y[face];
    z = elev_at (sn_, mx, my);
    if (!(p = at (sn_, nx, ny)) || !T_PASS (*p)) {
        return 0;
    }
    dz = C->elev[cy_][cx_] - z;
    if (up ? dz <= STEP_MAX : dz >= -STEP_MAX) {
        return 0;
    }
    cl.up = up;
    cl.need = dz < 0 ? -dz : dz;
    cl.done = 0;
    cl.x = nx;
    cl.y = ny;
    hub_map (0);
    if (jump && !up) {                          /* (Jumped: a fall to its foot) */
        event (E_CLIMB, 0, E_CLIMB_W1 (K_JUMPED, cl.need > 255 ? 255 : cl.need));
        HUB->pc.x = nx;
        HUB->pc.y = ny;
        busy (stept + fall (cl.need, HF_CLEAR));
        see (0);
        return 1;
    }
    if (HUB->ropes) {
        climb_go (CG_HERE);
    }
    event (E_CLIMB, 0, E_CLIMB_W1 (K_BEGUN, cl.need > 255 ? 255 : cl.need));
    task (LT_CLIMB, cl.need);
    climb_round ();
    return 1;
}

#pragma code-name (pop)

/* ==== Part climb_on (2026-11-04: part climb's till then, its room; overlay 30's, in dq0w.rop, read as it's first wanted: things.c's ropes_in): climbing, a round at a time; a rope's help (the
** user's A16: HOUSE.md's rope and grapples; wrope.c's the rest) */
#pragma code-name (push, "SW_climb_on_CODE")
#pragma rodata-name (push, "SW_climb_on_RODATA")

#define ROPE_AID        3                       /* (Steps better on a rope: the book's good climbing gear, 10 to 20
                                                **   points, Skills 8, its middle) */
#define ROPE_REACH      9                       /* (Feet: its end in reach from the floor, SHAFT_REACH's) */

/* A rope in place on square x, y of the character's stratum: its record's number, ip it; or 0 */
static unsigned __fastcall__ rope_on (unsigned x, unsigned y)
{
    unsigned i = 0;

    while ((i = items (i, IN_SQUARE | IN_X, x)) != 0) {
        if (ip->y == y && ip->sn == sn_ && (ip->kind == KI_TIED || ip->kind == KI_HUNG)) {
            return i;
        }
    }
    return 0;
}

/* The climb's rope, on square x, y, its help set (HUB->rlo, HUB->rhi): 1; its end out of reach of the floor, its grapple giving as
** the weight comes on it (all told, rope and grapple coming down), none: 0 */
static unsigned char __fastcall__ rope_ready (unsigned x, unsigned y)
{
    unsigned i = rope_on (x, y);
    unsigned char s = 0, r = 0, e, h;

    if (i) {
        e = ip->owner;
        h = ip->fuel >> 8;
        if (ip->fuel & RK_SLIP) {
            rope2 (RA_LOOSE | i);
            s = SKP_GAVE;
        } else if (ip->kind == KI_HUNG && e > ROPE_REACH) {
            s = SKP_NO_ROPE;
        } else {
            r = 1;
        }
    }
    hub_map (0);
    HUB->rhi = 0;
    if (r) {
        HUB->rlo = e;
        HUB->rhi = h;
    }
    if (s) {
        event (E_BEARING, 0, E_BEARING_SKY_W1 (s));
    }
    return r;
}

/* (Asked by the stub of a round's, s_climb_on's: CG_AID | a link: the rope at that shaft's square; CG_HERE: at the character's own, its
** words; CG_DOWN: one tied within reach, "climb the rope" at its top, no way up; CG_FACE | a way, DIR_UP, DIR_DOWN: a rope on its own
** square that goes that way, over a ledge or a pit: its heading plus 1, 0 none; into a pit climbed down, begun: 0xFF) */
static unsigned char __fastcall__ climb_go_ (unsigned w)
{
    unsigned i;
    unsigned char k, h, how, tied;

    if (w & CG_AID) {
        return rope_ready (STRATUM (sn_).link[(unsigned char) w].x, STRATUM (sn_).link[(unsigned char) w].y);
    }
    if (w & CG_HERE) {
        if (rope_ready (mx, my)) {
            event (E_BEARING, 0, E_BEARING_SKY_W1 (SKP_ROPE));
        }
        return 0;
    }
    if (w & CG_DOWN) {
        for (k = 0; k < 9; ++k) {
            i = rope_on (k ? mx + head_x[k - 1] : mx, k ? my + head_y[k - 1] : my);
            if (i && ip->kind == KI_TIED) {
                h = 1;
                break;
            }
            h = 0;
        }
        hub_map (0);
        return h;
    }
    if (!(i = rope_on (mx, my))) {
        hub_map (0);
        return 0;
    }
    how = ip->fuel & RK_HOW;
    h = ip->fuel >> 4 & 7;
    tied = ip->kind == KI_TIED;
    k = ip->fuel >> 8;
    hub_map (0);
    if ((how != RK_LEDGE && how != RK_PIT) || tied != ((unsigned char) w == DIR_DOWN)) {
        return 0;
    }
    if (tied && how == RK_PIT) {                /* (Into the pit, down the rope) */
        cl.up = 0;
        cl.need = k;
        cl.done = 0;
        cl.x = mx + head_x[h];
        cl.y = my + head_y[h];
        HUB->pc.face = h;
        rope_ready (mx, my);
        event (E_BEARING, 0, E_BEARING_SKY_W1 (SKP_ROPE));
        event (E_CLIMB, 0, E_CLIMB_W1 (K_BEGUN, k));
        task (LT_CLIMB, k);
        climb_round ();
        return 0xFF;
    }
    return h + 1;
}

/* A spell of digging done (part dig_spell's dig_on), a round of climbing (climb_round's): its test, then its time the
** referee's, strenuous work, HOUSE.md's tiring; a fatigue level more asked of if the next is begun (arrive's: part
** 2's since 2026-11-01, the main RAM's room, the tunnellers') */
static void climb_round_on (void);
void __fastcall__ exert (unsigned char a, unsigned long t);
unsigned char __fastcall__ s_climb_on (unsigned how)
{
    unsigned t = went;

    if (how >= CG_FACE) {
        return climb_go_ (how);
    }
    if (how == A_DIGGING) {
        dig_on ();
    } else {
        climb_round_on ();
    }
    exert (GA_WORK, t);
    if (!pc_tired) {                            /* (A dig's own question first: nothing to show) */
        pc_tired = wres && move.on ? TE_ASK_TIRED : 0;
    }
    return 0;
}

/* A round of climbing done: its test, and on, back, fallen, or there */
static void climb_round_on (void)
{
    signed char g;
    unsigned t;

    sn_ = HUB->pc.sn;
    t = cl.up ? cl.done : cl.need - cl.done;    /* (On the rope's length, as high as it's got: the book's good climbing
                                                **   gear, Skills 8) */
    if (HUB->rhi && t >= HUB->rlo && t <= HUB->rhi) {
        wsteps = ROPE_AID;                      /* (A step's 5 points: Skills 8's 10 to 20, its middle) */
    }
    g = test_w (P_CLIMB, 0);
    hub_map (0);
    if (cl_hold) {                              /* (Struck or hurt part way: a test to keep its grip, HOUSE.md's) */
        cl_hold = 0;
        if (g == G_PASS || g == G_WELL) {
            event (E_CLIMB, 0, E_CLIMB_W1 (K_HELD, cl.need - cl.done > 255 ? 255 : cl.need - cl.done));
            climb_round ();
            return;
        }
        g = G_BADLY;                               /* (Its grip lost: a fall, from as high as it got) */
    }
    if (g == G_BADLY && !(cl.up ? cl.done : cl.need - cl.done)) {
        g = G_FAIL;                               /* (Not off the ground yet: nothing to fall) */
    }
    if (g == G_BADLY) {                            /* (A fall: from as high as it got, up; to the foot, down) */
        t = cl.up ? cl.done : cl.need - cl.done;
        event (E_CLIMB, 0, E_CLIMB_W1 (K_FELL, t));
        if ((t = fall (t, HF_CLEAR | HF_HOLDS | (cl.sh ? cl.wet : 0))) == 0xFFFF) {
            climb_round ();                     /* (Caught on the way down: the climb goes on) */
            return;
        }
        hub_map (0);
        HUB->rhi = 0;
        if (!cl.up) {
            if (cl.sh) {
                sky_ask (SA_END | O_FELL);      /* (Down a shaft: at its foot, the stratum below, part shaft's) */
                busy (t);
                return;
            }
            HUB->pc.x = cl.x;
            HUB->pc.y = cl.y;
        }
        busy (t);
        see (0);
        return;
    }
    if (g == G_FAIL && cl.done && cl.up == 3) {   /* (A slip climbing out of a pit: the climb ends, back on its floor,
                                                **   the player's to say what next: D13's, slice 4.4's) */
        cl.up = 2;                              /* (Its top kept: climbed again, pit_climb's) */
        cl.done = HUB->rhi = 0;
        event (E_CLIMB, 0, E_CLIMB_W1 (K_SLID, cl.need > 255 ? 255 : cl.need));
        see (0);
        return;
    }
    if (g == G_FAIL && !cl.done && cl.up == 1 && (WET0 () & 0x7F) >= 5) {
        event (E_CLIMB, 0, E_CLIMB_W1 (K_NOHOLD, cl.need > 255 ? 255 : cl.need));
        HUB->rhi = 0;                           /* (Up out of deep water, a well's foot: no hold found, the climb ends, a
                                                **   swimmer can't cling on; the player's to try again: 2026-11-06) */
        see (0);
        return;
    }
    t = g != G_FAIL ? K_ON : cl.done ? K_BACK : K_NOHOLD;   /* (A slip: back, if it's off the ground) */
    cl.done = g == G_WELL ? cl.done + 20 : g == G_PASS ? cl.done + 10 : cl.done > 5 ? cl.done - 5 : 0;
    HUB->pc_task.done = cl.done < cl.need ? cl.done : cl.need;
    if (cl.done < cl.need) {
        event (E_CLIMB, 0, E_CLIMB_W1 (t, cl.need - cl.done > 255 ? 255 : cl.need - cl.done));
        climb_round ();
        return;
    }
    HUB->rhi = 0;
    if (cl.sh) {                                /* (A shaft climbed: the stratum at its end, or out of it, the way out's) */
        if (sky_ask (SA_END)) {
            busy (stept);
        }
        return;
    }
    if (cl.up & 2) {                            /* (Out of a pit: its step onto its edge, its time, as every actor's is
                                                **   (wstep.c's, a denizen's I_STEP): the user's, 2026-11-23) */
        g = elev_at (sn_, HUB->pc.x, HUB->pc.y);
        hub_map (0);
        t = HUB->pc.x != cl.x && HUB->pc.y != cl.y ? SC_DIAG : 0;
        g = elev_at (sn_, cl.x, cl.y) - g;
        t |= TILE (*at (sn_, cl.x, cl.y)) == T_STEPS;
        hub_map (0);
    }
    HUB->pc.x = cl.x;
    HUB->pc.y = cl.y;
    if (cl.up & 2) {
        busy (cost (g, t));                     /* (Where it stands now: busy's pc_tx) */
    }
    event (E_CLIMB, 0, E_CLIMB_W1 (cl.up ? K_UP : K_DOWN, 0));
    see (0);
}


#pragma code-name (pop)
#pragma rodata-name (pop)

/* The door or the passage's mouth the UI means (I_GO's and I_PORTAL's w1, w2: its square, the frame's; tgx 0, any:
** the nearest that way, the one faced) */
#define TARGET(x, y)    (tgx ? (x) != tgx || (y) != tgy : 0)   /* (Square x, y not the one meant) */

#pragma code-name (push, "SW_walks_CODE")
#pragma rodata-name (push, "SW_walks_RODATA")

KNOWN_FNS (9)                                   /* (Part walks's known_at, unknown_) */
#define known_at        known_at9
#define unknown_        unknown_9

/* A way off to the side of the passage at (mx, my), heading h, that the character knows of: 1 (a fork it knows) */
static unsigned char __fastcall__ side_known (unsigned char h)
{
    unsigned char e = (h + 2) & 7, k;

    for (k = 0; k < 2; ++k, e ^= 4) {
        if (way_ok (sn_, mx, my, e) && known_at (mx + head_x[e], my + head_y[e])) {
            return 1;
        }
    }
    return 0;
}

/* From (mx, my), heading d (of the eight: a diagonal way's too), to the next place: the time it takes (mx, my where it ends, mface its heading; walked
** its squares: the senses remember them felt, the look's walk).  In the dark (feel_), by what the character knows:
** straight on the way said, stopped by a way off it it knows of; round a bend only one it knows (else it meets the
** wall ahead: told as it gets there, part dark_way's), never toward an opening it hasn't seen or felt (the senses' felt
** goes the same way: the look's wd | 0x80) */
void __fastcall__ s_walk (unsigned char d)
{
    unsigned long t = 0;
    unsigned char n = 0, inside, cross, h0 = d, nd;
    unsigned char* p;
    int z;

    pwalk0 = npath;
    way_room = 0xFF;
    cross = room_of (sn_, mx, my) == 0xFF && ways_from (sn_, mx, my, d) > 1 ? 3 : 0;   /* (Set out from a fork:
                                                **   three squares the way said, a wide one crossed, not each of its
                                                **   squares a fork again) */
    while (n < lim_) {
        if (!STEP8 (sn_, mx, my, d) || (blocked = den_on (mx + head_x[d], my + head_y[d])) != 0) {
            break;
        }
        z = elev_at (sn_, mx, my);
        mx += head_x[d];
        my += head_y[d];
        ++n;
        p = at (sn_, mx, my);
        t += cost (C->elev[cy_][cx_] - z, (TILE (*p) == T_STEPS) | (d & 1 ? SC_DIAG : 0));   /* (A diagonal: seven
                                                **   feet) */
        path_add (d, pbase + t);
        inside = TILE (*p) != T_DOOR && room_of (sn_, mx, my) != 0xFF;
        if (inside) {                           /* (Through a door, into a room) */
            break;
        }
        if (TILE (*at (sn_, mx, my)) == T_DOOR) {
            continue;
        }
        if (feel_) {                            /* (In the dark: on as it goes, by what it knows) */
            if (STEP8 (sn_, mx, my, d)) {
                if (side_known (d)) {
                    break;
                }
                continue;
            }
            if (ways_from (sn_, mx, my, d) == 1 && known_at (mx + head_x[way_on], my + head_y[way_on])) {
                d = way_on;
                continue;
            }
            break;
        }
        if (cross && (--cross, STEP8 (sn_, mx, my, h0))) {
            d = h0;
            continue;
        }
        if ((nd = ways_from (sn_, mx, my, d)) == 1) {
            d = way_on;                         /* (On: its one way, a wide passage's breadth none) */
        } else if (nd || !STEP8 (sn_, mx, my, d)) {
            break;                              /* (A fork, or the passage's end: a wide one's last squares on to
                                                **   it) */
        }
    }
    mface = d;
    walked = n;
    walk_t = t;
}

/* The character sets out on heading h (north, northeast ...): its time, and where it'll be.  From a room: straight
** across it (across's, every way word alike: the user's, 2026-11-02); the UI's door or mouth, if it means one (tgx: "go
** through the door", a journey's leg), by the way it can walk to it, a shut one it hasn't handled walked up to first
** (told), refused only beside it.  A passage goes only by the four */
void __fastcall__ s_go (unsigned char h)
{
    unsigned char r, d = h >> 1, k, best = 0xFF, bx = 0, by = 0, wx, wy;
    unsigned long t, bt = 0xFFFFFFFFUL;
    unsigned ox, oy;
    struct portal* q;

    dens_where ();
    here ();
    paced ();
    if (out_told == 2) {
        out_told = 0;
        if (!tgx) {
            out_early (h | 16);                 /* (A way word alone, intent's: its first words now, part step_to's) */
        }
    }
    npath = 0;
    if ((r = room_of (sn_, mx, my)) != 0xFF) {
        if (!tgx) {
            across (h, r);                      /* (A way word alone: straight on) */
            return;
        }
        rx0 = ox = mx - cx_;                    /* (The chunk's first square, in the frame) */
        ry0 = oy = my - cy_;
        wx = cx_;
        wy = cy_;
        ways (r, wx, wy);
        for (k = 0; k < 4; ++k) {               /* (The door meant) */
            for (d = 0; wall_tile (&C->room[r], k, d); ++d) {
                if (TILE (C->tile[wall_y][wall_x]) != T_DOOR || TARGET (ox + wall_x, oy + wall_y) ||
                    (portal_at (wall_x, wall_y) && (portal_at (wall_x, wall_y)->state & PS_HIDDEN)) ||
                    UNKNOWN (C->tile[wall_y][wall_x])) {
                    continue;                   /* (In the dark, only a door it knows of) */
                }
                if ((t = way (wall_x, wall_y)) < bt) {
                    bt = t;
                    best = k;
                    bx = wall_x;
                    by = wall_y;
                }
            }
        }
        if (best == 0xFF) {                     /* (No door: the passage's mouth meant) */
            for (by = C->room[r].y ? C->room[r].y - 1 : 0; by <= C->room[r].y + C->room[r].h && by < CW; ++by) {
                for (bx = C->room[r].x ? C->room[r].x - 1 : 0; bx <= C->room[r].x + C->room[r].w && bx < CW; ++bx) {
                    if (TILE (C->tile[by][bx]) != T_CORR || TARGET (ox + bx, oy + by) || UNKNOWN (C->tile[by][bx]) ||
                        (t = way (bx, by)) >= bt) {
                        continue;
                    }
                    bt = t;
                    best = last_d;              /* (The way on from it) */
                    k = bx;
                    d = by;
                }
            }
            if (best == 0xFF) {                 /* (None: across the room; a denizen in the door meant told, its part's) */
                across (h, r);
                return;
            }
            if (way (k, d), cut) {
                path_ways (tx_, ty_);
                on_way ();                      /* (A trap on its way to it) */
                return;
            }
            path_ways (k - dir_x[best], d - dir_y[best]);
            mx = ox + k - dir_x[best];          /* (From the room's square before it, walked on) */
            my = oy + d - dir_y[best];
            d = DH (best);
            move.x = mx;
            move.y = my;
            pbase = bt;
            s_walk (d);
            t = bt + walk_t;
            pbase = 0;
            goto set_out;
        }
        if ((q = portal_at (bx, by)) != 0 && !(q->state & PS_OPEN)) {
            k = q->state;                       /* (Shut: a door it has handled opened again, as it goes; another
                                                **   it must open itself, the user's; a portcullis down, raised) */
            d = q->parts;
            if (q->kind != PK_DOOR || !(d & PP_KNOWN) || (k & (PS_LOCKED | PS_BARRED | PS_WARDED))) {
                k = q->kind == PK_PORTCULLIS ? N_CLOSED : N_DOOR;    /* (Read while its chunk's in the window) */
                hub_map (0);
                if ((unsigned char) (bx - wx + 1) > 2 || (unsigned char) (by - wy + 1) > 2) {
                    go_to (ox + bx, oy + by);   /* (Not beside it: walked up to it, told as it gets there) */
                    hub_map (0);
                    if (move.on && move.how == A_WENT_TO) {
                        move.how = A_STEPPED;   /* (A journey's leg: the next leg's refusal says so) */
                        move.ledge = act.trav ? 0 : LEDGE_MET + (k == N_CLOSED ? FA_BARS : FA_DOOR);
                    }
                    return;
                }
                HUB->pc.face = H_OF (best);     /* (Faced, as it's told: the look after) */
                no_way (k);
                see (0);
                return;
            }
            change (sn_, ox + bx, oy + by, k | PS_OPEN, d, PORTAL_STATE);
            event (E_PORTAL, 0, E_PORTAL_W1 (PK_DOOR, 0, PO_OPENED));
            bt += 2 * stept;
        }
        if (way (bx, by), cut) {
            path_ways (tx_, ty_);
            on_way ();
            return;
        }
        path_ways (bx, by);
        mx = ox + bx;
        my = oy + by;
        d = H_OF (best);
        move.x = mx;
        move.y = my;
        pbase = bt;
        s_walk (d);
        t = bt + walk_t;
        pbase = 0;
    } else if (across (h, 0xFF), t = walk_t, !STEP8 (sn_, mx, my, h)) {   /* (A shut door it has handled opened: its time) */
        no_exit (h);                            /* (In the dark: what its hands meet, told) */
        return;
    } else {
        move.x = mx;
        move.y = my;
        pbase = t;
        s_walk (d = h);
        t += walk_t;
        pbase = 0;
        if (blocked && mx == move.x && my == move.y) {
            hub_map (0);
            den_way ();
            return;
        }
    }
set_out:
    hub_map (0);
    move.on = 1;
    move.how = A_WALKED;
    move.dir = d;
    move.sn = sn_;
    move.face = mface;
    set_off (t);
    bound_for (mx, my);
}

#undef known_at
#undef unknown_
#pragma code-name (pop)
#pragma rodata-name (pop)

/* ---- The strata: the one below a link, begun when anyone first takes it */

#pragma code-name (push, "SW_dungeon_begin_CODE")
#pragma rodata-name (push, "SW_dungeon_begin_RODATA")

/* Stratum n's plan grown by the maker (its record set in the world bank's strata first), and its record as grown
** (the maker's wrec.grown) written into the strata's, the world's; then its populations waited for (the hub's header
** in the window after) */
static void __fastcall__ planned (unsigned char n)
{
    ask_maker (M_PLAN, n, 0, 0);
    hub_map (WORLD_BANK);
    memcpy ((char*) &WREC->strata[SLOT (n)] + 1, (char*) &WREC->grown + 1, sizeof WREC->grown - 1);
    WREC->strata[SLOT (n)].made = WREC->grown.made;     /* (Its made last: the denizens, looking as it's copied, see a
                                                **   record whole or not made, never a half: 2026-10-27, dq0kept's
                                                **   seed 535, a lair placed by a stratum's regions not yet there) */
    sync_strata ();
    kept_wait (n);                              /* (Its populations, wkept.c's) */
}

static unsigned char vast;                      /* (dq0 -T -T -T -T's: the strata below vast) */

/* A stand-in for the theme's say: a stratum's bounds round the squares it must hold (the links down to it), its
** size picked from a few classes: a cellar (a few squares), a modest one (a few hundred feet), a great one (a mile
** or two) */
static void __fastcall__ bounds (struct stratum* s, unsigned lx0, unsigned ly0, unsigned lx1, unsigned ly1)
{
    unsigned char k = random (20);
    unsigned w = k < 5 ? 4 + random (5) : k < 12 ? 60 + random (140) : 400 + random (1600), h;

    h = k < 5 ? 4 + random (5) : k < 12 ? 60 + random (140) : 400 + random (1600);
    if (vast) {
        w = h = 27 * RW;                        /* (dq0 -T -T -T -T: the stratum below the top 27 regions each way,
                                                **   its plan more than PLAN_MAX: paged, the maker's) */
    }
    if (w < lx1 - lx0 + 8) {
        w = lx1 - lx0 + 8;
    }
    if (h < ly1 - ly0 + 8) {
        h = ly1 - ly0 + 8;
    }
    s->w = w;
    s->h = h;
    s->x0 = lx0 - 3 - random (w - (lx1 - lx0) - 6);
    s->y0 = ly0 - 3 - random (h - (ly1 - ly0) - 6);
}

/* Stratum m's slot in the hub's strata's records (world.h's MAXSTRATA: m & 7) made way for: the stratum there, if
** it's another's and made, put out (the chunks the maker's stocked marked first; its things' chunks out of the item
** store, it_flush; its record to its file, st_out: stSS.dat), the slot free: 1, or 0 (no save folder: it stays) */
static unsigned char __fastcall__ slot_for (unsigned char m)
{
    struct stratum* s = &STRATUM (m);
    unsigned char o = s->n;

    if (!s->made || o == m) {
        return 1;
    }
    hub_map (0);
    if (!HUB->savedir[0]) {
        return 0;
    }
    stocks ();
    it_flush (o);
    if (!st_out (o)) {
        return 0;
    }
    hub_map (WORLD_BANK);
    WREC->strata[SLOT (m)].made = 0;
    sync_strata ();
    return 1;
}

/* ==== Part shaft (2026-11-03: overlay 27's; HOUSE.md's what shows the sky, climbing and falling, for review): a shaft's
** going (its mouth, its foot, a climb's beginning and end), a thing let fall down one, the daylight's emitters near the
** character */
#pragma code-name (push, "SW_shaft_CODE")
#pragma rodata-name (push, "SW_shaft_RODATA")
#pragma bss-name (push, "SW_shaft_RODATA")
#pragma static-locals (push, on)
#define SHAFT_REACH     9                       /* (Feet: a roof's height a mouth in it's reached at, a jump and a pull) */
#define SKY_SHAFT       20                      /* (Feet: a shaft from the top stratum to the surface) */

/* (Part time_believed's since 2026-11-04, the swap study's: the time of day's reckoning asks these twice each time, and part shaft and
** part time_believed put each other out for it: the world's dearest pair) */
#pragma code-name (push, "SW_time_believed_CODE")
#pragma rodata-name (push, "SW_time_believed_RODATA")
#pragma bss-name (push, "SW_time_believed_RODATA")

/* The sky's opening within a square of the character (a window with shutters open, a skylight, a shaft open to the sky):
** SKS_*, 0 none */
unsigned char s_sky_near (void)
{
    static struct opening* o;
    static struct portal* q;
    static unsigned char k, s, sn;

    hub_map (0);
    sn = HUB->pc.sn;
    s = 0;
    if (sn <= SKY_DEEP && at (sn, HUB->pc.x, HUB->pc.y)) {
        for (k = C->nopen, o = C->open; k; --k, ++o) {
            if ((unsigned char) (o->x - cx_ + 1) <= 2 && (unsigned char) (o->y - cy_ + 1) <= 2) {
                if (o->kind == O_WINDOW) {
                    q = &C->portal[o->sill];
                    if (!(q->parts & PP_SHUTTERS) || (q->state & (PS_OPEN | PS_WRECKED))) {
                        s = SKS_WINDOW;
                    }
                } else if (o->kind == O_SKYLIGHT) {
                    s = SKS_SKYLIGHT;
                } else if (o->kind == O_SKYSHAFT) {
                    s = sn ? SKS_DEEP : SKS_SHAFT;
                }
            }
        }
    }
    hub_map (0);
    return s;
}

/* The emitters of the daylight near the character, the hub's (tb.skx): the shafts open to the sky on its stratum (its
** links'), and on the top stratum the skylights and the windows on the surface, shutters open, in the four chunks
** nearest it the cache has (none made for them: the maker's order the look's) */
void s_sky_list (void)
{
    static struct stratum* s;
    static struct link* l;
    static struct opening* o;
    static const signed char dxs[5] = { 0, -16, 16, -16, 16 }, dys[5] = { 0, -16, -16, 16, 16 };
    static unsigned lx[SKY_LAMPS], ly[SKY_LAMPS], x, y, px, py, ox, oy, ax, ay;
    static unsigned char n, k, sn, t;

    hub_map (0);
    n = 0;
    sn = HUB->pc.sn;
    x = HUB->pc.x;
    y = HUB->pc.y;
    if (sn <= SKY_DEEP) {
        s = &STRATUM (sn);
        for (k = s->nlinks, l = s->link; k; --k, ++l) {
            if (l->kind == O_SHAFT_UP && l->dug == LD_SKY && n < SKY_LAMPS && l->x - x + 32 <= 64 && l->y - y + 32 <= 64) {
                lx[n] = l->x;
                ly[n++] = l->y;
            }
        }
        ax = (x - s->x0) >> CW_BITS;
        ay = (y - s->y0) >> CW_BITS;
        for (t = 0; !sn && t < 5; ++t) {        /* (Its own chunk first) */
            px = x + dxs[t];
            py = y + dys[t];
            ox = (px - s->x0) >> CW_BITS;
            oy = (py - s->y0) >> CW_BITS;
            if (t && ox == ax && oy == ay) {
                continue;
            }
            if (!ck_made (0, ox, oy) || !at (0, px, py)) {     /* (In the cache: the game's library's, ../dq0/lnzp.h) */
                continue;
            }
            for (k = C->nopen, o = C->open; k; --k, ++o) {
                if (n < SKY_LAMPS && (o->kind == O_SKYLIGHT || (o->kind == O_WINDOW &&
                    (!(C->portal[o->sill].parts & PP_SHUTTERS) || (C->portal[o->sill].state & (PS_OPEN | PS_WRECKED)))))) {
                    lx[n] = px - cx_ + o->x;
                    ly[n++] = py - cy_ + o->y;
                }
            }
        }
    }
    hub_map (0);
    HUB->tb.nsky = n;
    while (n--) {
        HUB->tb.skx[n] = lx[n];
        HUB->tb.sky_[n] = ly[n];
    }
}

/* Come by one, its square's mark, as it's looked at (part item_pages's): kept for the reckoning, and that at once if it isn't told */
void s_sky_note (void)
{
    unsigned char w;

    if ((w = s_sky_near ()) != 0) {
        HUB->tb.nigh = w;
        if (!HUB->tb.told) {
            burn_ask |= TS_ASK;
        }
    }
}

#pragma bss-name (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

/* A shaft open to the sky's down its foot: the stratum below in its slot (grown now, if it isn't yet), and a link there
** on its square, the maker's sky_links', or none: choked.  A dug one's always there */
static unsigned char __fastcall__ shaft_foot (const struct link* lk)
{
    static unsigned char k;

    if (!stratum_in (lk->to)) {
        grow_below (HUB->pc.sn);
    }
    if (lk->dug != LD_SKY) {
        return 1;
    }
    for (k = STRATUM (lk->to).nlinks; k--; ) {
        if (STRATUM (lk->to).link[k].x == lk->x && STRATUM (lk->to).link[k].y == lk->y) {
            return 1;
        }
    }
    return 0;
}

/* Thing n, just put down: on a square with a shaft down in it, it falls to the shaft's foot (told; a shaft choked, or
** a thing with no room in the store below: it lies where it is); any shaft's, a dug one's too */
#pragma static-locals (push, off)               /* (A stub called: the part copied back, its statics as they were) */

/* The water at the foot of shaft l of the character's stratum, down it or up it (its foot the stratum below's square, or
** this one's): a fall's landing, the book's deep water (three feet or more) or shallow (HF_DEEP, HF_SHALLOW), or 0: a
** well's, 2026-11-06, any shaft's alike */
static unsigned char __fastcall__ shaft_wet (unsigned char l)
{
    const struct link* k = &STRATUM (sn_).link[l];
    unsigned char b = k->kind == O_SHAFT_DOWN ? k->to : sn_, r;
    signed char d = 0;

    if (b != 0xFF && stratum_in (b) && at (b, k->x, k->y) && WET_BIT (C, cx_, cy_)) {
        r = room_of (b, k->x, k->y);
        r = r == 0xFF ? NROOMS : r;
        d = C->wlev[r];
        if (!(C->wruns & 1 << r)) {
            d -= C->elev[cy_][cx_];
        }
    }
    hub_map (0);
    return d >= 3 ? HF_DEEP : d > 0 ? HF_SHALLOW : 0;
}

static void __fastcall__ let_fall (unsigned n)
{
    struct opening* o;
    struct stratum* b;
    struct link* lk;
    unsigned x, y;
    unsigned char k;

    hub_map (0);
    k = HUB->pc.sn;
    x = HUB->pc.x;
    y = HUB->pc.y;
    lk = 0;
    if (at (k, x, y) && TILE (C->tile[cy_][cx_]) == T_DOWN) {
        b = &STRATUM (k);
        for (k = C->nopen, o = C->open; k; --k, ++o) {
            if (o->kind == O_SHAFT_DOWN && o->x == cx_ && o->y == cy_) {
                lk = &b->link[o->link];
            }
        }
    }
    hub_map (0);
    if (lk && shaft_foot (lk)) {
        b = &STRATUM (lk->to);
        if (it_need (lk->to, (x - b->x0) >> CW_BITS, (y - b->y0) >> CW_BITS)) {
            item_at (n)->sn = lk->to;
            hub_map (0);
            event (E_BEARING, 0, E_BEARING_SKY_W1 (SKP_LET_FALL));
        }
    }
    hub_map (0);
}

/* A climb up or down shaft link l begun (w's its bits: SA_UP, SA_JUMP): a shaft open to the sky its mouth out of reach
** over a high roof, at the top barred till the way out's open, below choked if its foot isn't there; any shaft climbed
** as a ledge is, a round at a time (the rules that exist).  1 if that's all (told, or a climb begun), 0 if it's on as
** it was (a jump down, a way that's no shaft) */
static unsigned char __fastcall__ shaft_go (unsigned w)
{
    struct link* lk = &STRATUM (sn_).link[(unsigned char) w];
    unsigned char r = 0, up = (w & SA_UP) != 0, z, a = 0, high = 0;

    if (!(w & SA_JUMP) && HUB->ropes) {
        a = climb_go (CG_AID | (unsigned char) w);   /* (A rope there, part climb_on's, its end in reach) */
    }
    if (lk->dug == LD_SKY) {
        if (up) {
            if ((z = room_of (sn_, mx, my)) == 0xFF || C->zone[C->room[z].z0].cmid > SHAFT_REACH) {
                hub_map (0);
                if (a) {
                    high = HUB->rhi;            /* (Up the rope to its mouth first: A16's) */
                } else {
                    r = SKP_TOO_HIGH;
                }
            }
        } else if (!shaft_foot (lk)) {
            r = SKP_CHOKED;
        }
    }
    hub_map (0);
    if (r) {
        event (E_BEARING, 0, E_BEARING_SKY_W1 (r));
        HUB->pc.ready = HUB->now;
        HUB->pc_going = IDLE;
        return 1;
    }
    if (w & SA_JUMP || (lk->kind != O_SHAFT_UP && lk->kind != O_SHAFT_DOWN)) {
        return 0;
    }
    if (lk->to != 0xFF && !stratum_in (lk->to)) {
        grow_below (sn_);
    }
    hub_map (0);
    cl.up = up;
    cl.need = lk->to == 0xFF ? SKY_SHAFT : abs (STRATUM (sn_).datum - STRATUM (lk->to).datum);
    if (high && high != cl.need) {
        cl.need += high;                        /* (A grapple in its mouth, over the roof: up to it first) */
    }
    cl.done = 0;
    cl.sh = (unsigned char) w + 1;
    cl.wet = shaft_wet ((unsigned char) w);     /* (A fall into the water at its foot, a well's: 2026-11-06) */
    if (a) {
        event (E_BEARING, 0, E_BEARING_SKY_W1 (SKP_ROPE));
    }
    event (E_CLIMB, 0, E_CLIMB_W1 (K_BEGUN, cl.need > 255 ? 255 : cl.need));
    task (LT_CLIMB, cl.need);
    climb_round ();
    return 1;
}
#pragma static-locals (pop)

/* A shaft climbed to its end (dir, its way down fallen: O_FELL; 0 the link's kind): the move to its other stratum, or out
** of the dungeon, the way out's: 1 if it's a move (the climb's arrive), 0 out */
static unsigned char __fastcall__ shaft_end (unsigned char dir)
{
    static struct link* lk;
    static unsigned char* p;

    lk = &STRATUM (sn_).link[cl.sh - 1];
    cl.sh = 0;
    hub_map (0);
    if (dir == O_FELL) {
        HUB->pc_task.kind = LT_NONE;            /* (Fallen: the climb over, it arrives below whatever struck it) */
        pc_hit = 0;
    }
    if (lk->to == 0xFF) {
        event (E_LEFT, 0, EL_SKY);              /* (Out by a shaft to the sky: solved or not, the UI's) */
        return 0;
    }
    move.on = 1;
    move.how = cl.up ? A_UP : A_DOWN;
    move.sn = lk->to;
    move.x = lk->x;
    move.y = lk->y;
    move.face = HUB->pc.face;
    move.dir = dir ? dir : lk->kind;
    if (lk->dug == LD_WELL) {                   /* (A well's: told as its own, E_ARRIVE's O_WELL; down, its mouth lit or
                                                **   not, its room's light; up, out beside its curb) */
        move.dir = dir ? O_WELL_FELL : O_WELL;
        if (!cl.up) {
            if ((dir = room_of (sn_, mx, my)) != 0xFF && (C->room[dir].flags & R_LIT)) {
                move.dir |= 0x10;
            }
        } else {
            for (dir = 0; dir < 8; dir += 2) {
                if ((p = at (lk->to, lk->x + head_x[dir], lk->y + head_y[dir])) != 0 && T_PASS (*p) &&
                    TILE (*p) != T_UP && TILE (*p) != T_DOWN) {
                    move.x += head_x[dir];
                    move.y += head_y[dir];
                    break;
                }
            }
        }
        hub_map (0);                            /* (The window as it was: the caller's busy, its header) */
    }
    return 1;
}

/* The way between strata on the character's own square, up or down (w's SA_UP), in a passage (a room's record not made for
** it: a shaft's foot beside another way): its link, or 0xFF */
static unsigned char __fastcall__ way_here (unsigned w)
{
    const struct opening* o;
    unsigned char k, m;

    at (sn_, mx, my);
    for (k = C->nopen, o = C->open; k; --k, ++o) {
        m = o->kind;
        if (o->x == cx_ && o->y == cy_ && o->link != 0xFF && !(w & SA_UP) == !(m == O_STAIRS_UP || m == O_LADDER_UP ||
            m == O_WAY_OUT || m == O_SHAFT_UP || m == O_SKYSHAFT || m == O_RAMP_UP)) {
            return o->link;
        }
    }
    return 0xFF;
}

/* (Its stub's, the one: SA_HERE a way on its own square; SA_GO a shaft's going; SA_END a climb's end; SA_WET the water at
** a shaft's foot; else thing w let fall) */
unsigned char __fastcall__ s_sky_ask (unsigned w)
{
    if (w & SA_WET) {
        return shaft_wet ((unsigned char) w);
    }
    if (w & SA_HERE) {
        return way_here (w);
    }
    if (w & SA_GO) {
        return shaft_go (w);
    }
    if (w & SA_END) {
        return shaft_end ((unsigned char) w);
    }
    let_fall (w);
    return 0;
}
#pragma static-locals (pop)
#pragma bss-name (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

/* Stratum m in its slot (the character or a shaft come to it): its record read back from its file if it's been put
** out (the one there put out for it: slot_for; the maker told, its plan grown again, M_SLOT): 1, or 0 (not made yet,
** the slot free for it: the caller grows it; or no room, no folder) */
unsigned char __fastcall__ s_stratum_in (unsigned char m)
{
    if (STRATUM (m).made && STRATUM (m).n == m) {
        return 1;
    }
    if (!slot_for (m) || !st_in (m)) {
        return 0;
    }
    sync_strata ();
    ask_maker (M_SLOT, m, 0, 0);
    return 1;
}

/* Stratum n + 1 begun, under stratum n's links down: its record (in the hub: its bounds round them, a link up at
** each, in its slot: the stratum there put out first), then its plan the maker's */
void __fastcall__ s_grow_below (unsigned char n)
{
    struct stratum* s = &STRATUM (n);
    struct stratum* b;
    struct link* l;
    struct link* k;
    unsigned lx0 = 0xFFFF, ly0 = 0xFFFF, lx1 = 0, ly1 = 0, x, y;
    unsigned char i, st;

    if (!slot_for (n + 1)) {
        return;
    }
    hub_map (WORLD_BANK);                       /* (The strata's records the world bank's: it in the window) */
    b = &WREC->strata[SLOT (n + 1)];
    rseed (s->seed + 977);
    memset (b, 0, sizeof *b);
    b->n = n + 1;
    b->seed = s->seed * 69069UL + 1;
    i = random (2);                             /* (The theme's say: one of the stratum's styles) */
    hub_map (THEME_BANK);
    st = THEME->style[n + 1 < TSTRATA ? n + 1 : TSTRATA - 1][i];   /* (Past the theme's strata, its deepest's) */
    hub_map (WORLD_BANK);
    b->style = st;
    b->age = 1 + random (40);
    random (8);                                 /* (Its name the theme's, by its depth: the dice as they were) */
    b->name = n + 1;
    b->datum = s->datum - 30 - random (40);
    for (i = s->nlinks, l = s->link, k = b->link; i; --i, ++l) {   /* (A link up under each link down to it) */
        if (l->to != n + 1 || (l->dug & LD_SKY)) {
            continue;                           /* (A shaft open to the sky: no bounds go round it, its foot the maker's,
                                                **   sky_links, if the stratum's plan reaches it) */
        }
        x = l->x;
        y = l->y;
        lx0 = x < lx0 ? x : lx0;
        ly0 = y < ly0 ? y : ly0;
        lx1 = x > lx1 ? x : lx1;
        ly1 = y > ly1 ? y : ly1;
        k->kind = l->kind == O_LADDER_DOWN ? O_LADDER_UP : l->kind == O_SHAFT_DOWN ? O_SHAFT_UP : l->kind == O_RAMP_DOWN ?
            O_RAMP_UP : O_STAIRS_UP;
        k->dug = l->dug;
        k->to = n;
        k->x = x;
        k++->y = y;
        ++b->nlinks;
    }
    bounds (b, lx0, ly0, lx1, ly1);
    planned (n + 1);
}

#pragma code-name (pop)
#pragma rodata-name (pop)

#pragma code-name (push, "ROMCODE")

#include "flight.inc"                           /* (FLIGHT_T's, s_climb's copy: room7's, 2026-11-23) */

/* The link in the character's room the way d (up or down): its index in the stratum, the time to walk to it, or
** 0xFF; its way walked out again, so cut says if a trap's on it (the other walks' rule: one it knows of gone round) */
static unsigned char __fastcall__ link_here (unsigned char d, unsigned long* t)
{
    unsigned char r, k, kind, best = 0xFF, bk = 0;
    unsigned long bt = 0xFFFFFFFFUL, u;

    cut = 0;
    if ((r = room_of (sn_, mx, my)) == 0xFF) {
        *t = 0;                                 /* (A passage's: only one where it stands, part shaft's) */
        return sky_ask (SA_HERE | (d == DIR_UP ? SA_UP : 0));
    }
    if (!wfresh) {
        ways (r, cx_, cy_);                     /* (Worked out already, before this part: ways_first's) */
    }
    wfresh = 0;
    for (k = 0; k < C->nopen; ++k) {
        kind = C->open[k].kind;
        if (C->open[k].link == 0xFF || (d == DIR_UP) != (kind == O_STAIRS_UP || kind == O_LADDER_UP || kind == O_WAY_OUT ||
            kind == O_SHAFT_UP || kind == O_SKYSHAFT || kind == O_RAMP_UP)) {
            continue;                           /* (A skylight, a window on the surface: no way anywhere) */
        }
        if ((u = way (C->open[k].x, C->open[k].y)) < bt) {
            bt = u;
            best = C->open[k].link;
            bk = k;
        }
        at (sn_, mx, my);                       /* (Its chunk in the window again) */
    }
    if (best != 0xFF) {
        way (C->open[bk].x, C->open[bk].y);     /* (Its way again: a trap on it?) */
        at (sn_, mx, my);
    }
    *t = bt;
    return best;
}

static void __fastcall__ link_out (unsigned char k);

/* The stairway or ladder in the room, and up or down it (I_JUMP: down a shaft, or a ledge, jumped) */
void __fastcall__ s_climb (unsigned char d)
{
    unsigned long t;
    unsigned char l, face, jump = d & I_JUMP, wl = d & I_WELL, k;
    unsigned feet;
    struct link* lk;

    here ();
    face = HUB->pc.face;
    paced ();
    d &= ~(I_JUMP | I_WELL);
    hub_map (0);
    cl.sh = HUB->rhi = 0;
    if (HUB->ropes) {                           /* (A rope here that goes this way, over a ledge or a pit: that way) */
        if ((l = climb_go (CG_FACE | d)) == 0xFF) {
            return;
        }
        if (l && !jump) {
            face = HUB->pc.face = l - 1;
            if (d == DIR_DOWN) {
                start_ledge (0, face, 0);
                return;
            }
        }
    }
    if (d == DIR_UP && pit_climb (face)) {
        return;                                 /* (In a pit: climbed out of, D13's) */
    }
    if (d == DIR_UP && start_ledge (1, face, 0)) {
        return;                                 /* (A ledge just ahead, faced: climbed before the room's way up, as its
                                                **   words say, u) */
    }
    l = link_here (d, &t);
    if (d == DIR_DOWN && (wl || l == 0xFF || t == 0xFFFFFFFFUL)) {   /* (A well within reach, named or the only way down:
                                                **   its shaft, part well's, read in first: 2026-11-06) */
        look_more (0, LM_ROPES);
        if ((k = well (WL_DOWN)) < 0xFE) {
            l = k;
            t = cut = 0;
        } else if (k == 0xFE || wl) {
            if (k == 0xFF) {
                no_way (N_NO_STAIRS | 2 << 8);  /* (A well named, none within reach: no way down, the UI's words) */
                return;
            }
            hub_map (0);                        /* (Choked: told) */
            HUB->pc.ready = HUB->now;
            HUB->pc_going = IDLE;
            return;
        }
    }
    if (l == 0xFF || t == 0xFFFFFFFFUL) {
        if (!start_ledge (d == DIR_UP, face, jump)) { /* (No way up or down here: a ledge ahead, climbed) */
            hub_map (0);
            if (d == DIR_UP && HUB->ropes && climb_go (CG_DOWN)) {
                s_climb (DIR_DOWN);             /* ("Climb the rope" at its top: no way up here, so down it) */
                return;
            }
            no_way (N_NO_STAIRS | (d == DIR_UP ? 1 << 8 : 2 << 8));   /* (No way that way: told which, not "up or down",
                                                **   a stair down beside it, 2026-11-24) */
        }
        return;
    }
    if (cut) {
        on_way ();                              /* (A trap on its way to it: stopped there, as the other walks are) */
        return;
    }
    hub_map (0);
    lk = &STRATUM (sn_).link[l];
    if (lk->kind == O_WAY_OUT) {                /* (The way out: shut, unless its theme's way in stands open, till the theme's
                                                **   mission opens it; another, below the top, open: theme.h's exit_sn) */
        if (HUB->way_open || sn_) {
            event (E_LEFT, 0, EL_WAY);
        } else {
            no_way (N_SHUT);
        }
        return;
    }
    if (lk->dug == LD_SKY || lk->kind == O_SHAFT_UP || lk->kind == O_SHAFT_DOWN) {   /* (A shaft: part shaft's) */
        if (sky_ask (SA_GO | (d == DIR_UP ? SA_UP : 0) | (jump ? SA_JUMP : 0) | l)) {
            return;
        }
        hub_map (0);
        lk = &STRATUM (sn_).link[l];
    }
    if (lk->kind <= O_LADDER_DOWN || lk->kind == O_RAMP_UP || lk->kind == O_RAMP_DOWN) {
        link_out (lk->kind);                    /* (Its first words at once, the stratum below grown after it, and the
                                                **   walk: the user's, 2026-11-17) */
        hub_map (0);
        lk = &STRATUM (sn_).link[l];
    }
    if (!stratum_in (lk->to)) {                 /* (Its record in its slot: from its file, or grown now) */
        grow_below (sn_);
    }
    move.on = 1;
    move.how = d == DIR_UP ? A_UP : A_DOWN;
    move.sn = lk->to;
    move.x = lk->x;
    move.y = lk->y;
    move.face = HUB->pc.face;
    move.dir = lk->kind;
    /* (The flight: the drop between the floors, a step's time a foot on a stairway, twice on a ladder; a long slope
    ** walked, its climb up strenuous work: every actor's, acts.h's FLIGHT_T, the one-path plan's, 2026-11-23) */
    feet = abs (STRATUM (sn_).datum - STRATUM (lk->to).datum);
    t += FLIGHT_T (lk->kind, stept, feet, d == DIR_UP);
    if (lk->kind >= O_RAMP_UP && d == DIR_UP) {
        exert (GA_WORK, FLIGHT_WORK (stept, feet));
        hub_map (0);
    }
    if (jump && lk->kind == O_SHAFT_DOWN) {     /* (Jumped down the shaft: a fall to its foot, told as fallen) */
        event (E_CLIMB, 0, E_CLIMB_W1 (K_JUMPED, feet > 255 ? 255 : feet));
        t = stept + fall (feet, HF_CLEAR | sky_ask (SA_WET | l));   /* (Into the water at its foot, a well's: part shaft's) */
        move.dir = lk->dug == LD_WELL ? O_WELL_FELL : O_FELL;
    }
    hub_map (0);
    busy (t);
}

#pragma code-name (pop)

#pragma code-name (push, "SW_dungeon_begin_CODE")
#pragma rodata-name (push, "SW_dungeon_begin_RODATA")

/* The heading from (mx, my) to the middle of its room (as the character comes into a stratum: it looks in; part dungeon_begin's,
** the main RAM's room) */
unsigned char s_toward_middle (void)
{
    unsigned char r = room_of (sn_, mx, my);
    int dx, dy;

    if (r == 0xFF) {
        return H_S;
    }
    dx = (int) (C->room[r].x + C->room[r].w / 2) - cx_;
    dy = (int) (C->room[r].y + C->room[r].h / 2) - cy_;
    return dx || dy ? bearing (dx, dy) : H_S;
}

#pragma code-name (pop)
#pragma rodata-name (pop)


/* Time spent (RS_EXERT: the referee's fatigue, by the pace; GA_WORK, at strenuous work; GA_REST, standing still), t
** tenths: wres 1 if it tired the character a level more */
void __fastcall__ exert (unsigned char a, unsigned long t)
{
    do {                                        /* (A long rest's in pieces: RS_EXERT's w1 sixteen bits) */
        ww1 = t > LONG_T ? LONG_T : (unsigned) t;
        t -= ww1;
        ask_w (RS_EXERT, a, 0);
    } while (t);
    ww1 = 0;
}

/* Searching as it went (the hub's watch, WA_TRAPS): about where it's stopped, a search (the hidden doors and traps
** within a few squares it sees, each the referee's P_SEARCH: wtrap.c's), quietly (told only if it finds something)
** and in no more time (the slow walk paid for it) */
static unsigned char barw_;
unsigned char __fastcall__ work (unsigned char what, unsigned x, unsigned y, unsigned char d);   /* (Part work_done's) */
void __fastcall__ worked (unsigned long t);


/* A move done: the character there, what it saw seen, and the UI told; the time it took at its pace the referee's */
static void turn (void);

static unsigned char went_cut;                 /* (A walk over to a thing stopped short: halt's, its arrival
                                                **   not "You go over to it.") */
static unsigned char ar_first, ar_how, ar_bn, ar_dw;   /* (arrive's, through its parts' calls) */
#pragma code-name (push, "SW_arrive_CODE")      /* (Part arrive's since 2026-11-03: the main RAM's room, once a walk) */
#pragma rodata-name (push, "SW_arrive_RODATA")
unsigned char s_arrive_a (void)
{
    unsigned char how = move.how, dw = pon && pfeel;

    move.on = 0;
    if (how == A_DIGGING || how == A_CLIMBING) {
        if (HUB->rope_in != 1) {
            look_more (0, LM_ROPES);            /* (Climbing's part read in, the first time: things.c's; or the
                                                **   rest, a denizen's read given way part way) */
        }
        climb_on (how);                         /* (A spell of digging done, a round of climbing: part climb's) */
        return 1;
    }
    exert (pace_, went > pspent ? went - pspent : 0);    /* (As it begins, or carries on: none; a walk's, what's
                                                **   left of it) */
    pspent = 0;
    sn_ = move.sn;
    mx = move.x;
    my = move.y;
    dens_where ();
    if (pon) {                                  /* (A walk, stepped: where it's got to, stopped short if a denizen's
                                                **   come into its way; a walk's passage squares the senses', felt:
                                                **   the look's walk) */
        pon = 0;
        hub_map (0);
        mx = HUB->pc.x;
        my = HUB->pc.y;
        walked = pnext > pwalk0 ? pnext - pwalk0 : 0;
        if (pnext < pfull) {
            move.face = HUB->pc.face;           /* (Stopped short: facing as it went) */
        }
        if (move.den) {
            blocked = den_on (mx + head_x[move.face], my + head_y[move.face]);
        }
        npath = 0;
    } else if (how <= A_START) {                /* (Down, up, begun: looking into the room) */
        move.face = toward_middle ();
    }
    hub_map (0);
    if (how == A_WALKED) {
        HUB->look.wx = move.x;
        HUB->look.wy = move.y;
        HUB->look.wd = move.dir | (pfeel ? 0x80 : 0);  /* (In the dark: the senses' felt as it went) */
        HUB->look.wn = walked;
    }
    HUB->pc.sn = sn_;
    HUB->pc.x = mx;
    HUB->pc.y = my;
    HUB->pc.face = move.face;
    bound_for (mx, my);
    if (dw) {
        how = dark_end (how);                   /* (In the dark: what it met told, or blundered into, part dark_end's; a room
                                                **   crossed told as a move alone, unseen) */
    }
    ar_how = how;
    ar_dw = dw;
    return 0;
}

void s_arrive_b (void)
{
    unsigned char first = ar_first, how = ar_how, bn = ar_bn, dw = ar_dw;

    if (ST_HID (HUB->pc.state)) {
        hid_op (HO_MOVED);                      /* (Crept on, hidden: cover here, or the dark, or out of hiding) */
    }
    sn_ = HUB->pc.sn;
    if (searching && (unsigned char) (how - A_DOWN) > A_UP - A_DOWN && how != A_STOPPED) {   /* (Not up or down) */
        barw_ = 1;                              /* (Quietly: the search's link; what it finds seen) */
        if (work (PA_SEARCH, NO_SQ, NO_SQ, dw ? SF_NEAR | SF_TOUCH : 0)) {    /* (In the dark: by touch, within
                                                **   reach) */
            see (first);
        }
        barw_ = 0;
    }
    event (E_ARRIVE, 0, how | first << 8 | (how == A_UP || how == A_DOWN ? (unsigned) move.dir << 12 |
        (move.dir & 0x10 ? E_MOUTH_LIT : 0) : 0) | (how == A_WENT_TO && went_cut ? 0x200 : 0));
    went_cut = 0;
    if ((how == A_UP || how == A_DOWN) && at (sn_, mx, my) && WET_BIT (C, cx_, cy_)) {
        wade (0);                               /* (Come into water by a way between strata, a well's foot: its depth told,
                                                **   swimming, part water's) */
    }
    hub_map (0);
    if (bn) {
        event (E_BEARING, 0, bn);
    }
    if ((how == A_CROSSED || how == A_STEPPED) && move.ledge) {
        event (E_LEDGE, 0, (unsigned char) move.ledge);
    }
    if (how == A_STOPPED) {
        stopped ();
    }
    if (blocked && blocked != way_told) {
        den_way ();                             /* (A body in its way, told once: a walk on stopped by it again not) */
    }
    way_told = blocked;
    hub_map (0);
    HUB->pc_going = IDLE;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* (Its look, its turn: here, between part arrive's two, so a part they swap in stays there through them) */
static void arrive (void)
{
    if (arrive_a ()) {
        return;
    }
    ar_first = looked (LF_ARRIVE);              /* (What it sees: the denizens there, at the turns pace, given their
                                                **   turn first, the chunks round it made, so it sees them as it gets
                                                **   there; the first time in a room, the senses' memory's) */
    ar_bn = bearings (move.how | ar_first << 8);    /* (Its bearings, by the way it came: part bearings's, told after it) */
    if (!HUB->tpr && !HUB->paused && !HUB->hold) {
        turn ();
    }
    dens_seen ();
    arrive_b ();
}

/* ==== Part bearings: the character's bearings underground (slice 4.2's: DUNGEON.md's bearings underground, HOUSE.md's; the
** user's, 2026-10-16 and 23).  Its true facing the world's, which every task that works the place goes by; the north it
** believes in the hub's pc_skew (eighths of a turn: the heading it believes it faces the true one and the skew, & 7)
** and pc_lost (it knows it's lost them), the world's to keep, kept with the game (world.dat).  At a move's end
** (arrive's): come into a room it has been in before (the senses' R_VISITED) from elsewhere (a passage walked, another
** room, another stratum), a landmark, its bearings set right (told, E_BEARING); else, after a walk along a passage
** that bent (its bends counted as it went: beat's) or across a room in the dark (felt, not seen: two of its squares or
** more, on out of it or to its far side), the referee's P_BEARING at HOUSE.md's steps: a success changes nothing, a
** marginal failure drifts the belief an eighth (the referee's result its way), unknown to it, a critical failure a
** quarter, and it knows (told).  What disorients it (bearings_off): come round below from a fall as the game begins
** (the theme's start, TM_FELL), knocked senseless (main's: whatever did it), a fall of ten feet or more (harm_fx's, part
** 49's): the test the harder, a failure leaving its north anywhere (a fall's, the drift).  One whose species knows
** north (the referee's summary's northsense) is never tested, never astray.  Its own part (its
** image in overlay 16's bank, travel's, slice 4.2's) */
#define BEAR_OUT        10                      /* (Come round from a fall, or senseless: the steps the harder) */
#define BEAR_FAMILIAR   4                       /* (A way walked often, each of its passings' points: familiar's) */
#define BEAR_KNOWN      127                     /* (So often, no test) */
static unsigned char bsn = 0xFF, broom, bcx, bcy;   /* (The room it was in at the last move's end: 0xFF none) */
static unsigned char bast;                      /* (btest's: astray) */
#define W_SLOT          HUB->slot[SLOT_WORLD]   /* (The world's referee slot: a harm's request and its reply) */
#define KNOWS_NORTH     (HUB->pcsum.northsense | nobear)    /* (Its species', or dq0 -N's, the tests') */

#pragma code-name (push, "SW_bearings_CODE")
#pragma rodata-name (push, "SW_bearings_RODATA")

/* The test, at the steps: a failure's drift an eighth (a critical failure's a quarter), its way the referee's result
** (the bearings' own d8 less one: odd the other way); or astray (bast), the north it believes in anywhere, by the d8
** (the true one too, by chance).  BRG_LOST if it knows now it's lost them (a critical failure), else 0 (part bearings's
** again, its image in overlay 16's bank: travel's, slice 4.2's) */
static unsigned char __fastcall__ btest (signed char steps)
{
    signed char g, k;

    wsteps = steps;
    g = test_w (P_BEARING, 0);
    hub_map (0);
    if (G_OK (g)) {
        return 0;
    }
    k = g == G_BADLY ? 2 : 1;
    if (wres & 1) {
        k = -k;
    }
    HUB->pc_skew = (bast ? wres : HUB->pc_skew + k) & 7;
    if (g != G_BADLY || HUB->pc_lost) {
        return 0;
    }
    HUB->pc_lost = 1;
    return BRG_LOST;
}

/* The ways walked often (the user's, 2026-10-23: "familiar ways should be easier"): the steps a test about square x, y
** of stratum sn is the easier for the times the character's passed through that part of the dungeon, by the map's
** count of its chunk's passings (the senses', as it looks about: world.h's KEPT_KNOWN), its points TR_MORE's, a
** trace's rule (HOUSE.md's: 4 passings or more BEAR_FAMILIAR steps the easier, 12 or more no test at all, BEAR_KNOWN).
** And a map that shows the way (the user's, 2026-10-16: "Orientation checks would be aided if good maps are used"):
** that chunk drawn on the map it carries, and the walk not in the dark (light to read it by), BEAR_MAP steps the easier
** (HOUSE.md's travel: drawn at a marginal failure half that, at a critical failure none) */
#define BEAR_MAP        4
#pragma bss-name (push, "SW_bearings_RODATA")   /* (familiar's, s_bearings' and s_bearings_off's locals their part's own:
                                                **   no part swapped in while they run; the main RAM's room, 2026-11-21) */
static signed char __fastcall__ familiar (unsigned char sn, unsigned x, unsigned y)
{
    static unsigned char n;
    unsigned map;
    signed char g = 0;

    hub_map (0);
    map = HUB->pc_map;
    n = KEPT_KNOWN (sn, x, y);
    if (n && map && C->kept.map == map && !pfeel) {   /* (Seen, so its chunk in the window: KEPT_KNOWN's) */
        g = C->kept.dq == G_BADLY ? 0 : C->kept.dq == G_FAIL ? BEAR_MAP / 2 : BEAR_MAP;
    }
    hub_map (0);
    n = TR_MORE (n);
    return n > 1 ? BEAR_KNOWN : n * BEAR_FAMILIAR + g;
}

/* A move's end (arrive's: w its how, A_*, the first time there times 256): its bearings, by the way it came; the news
** (BRG_*, 0 none) for arrive to tell after the arrival */
unsigned char __fastcall__ s_bearings (unsigned w)
{
    static unsigned char how, r, sn, cx, cy, k, n;
    static signed char e;

    how = (unsigned char) w;
    hub_map (0);
    sn = HUB->pc.sn;
    r = room_of (sn, HUB->pc.x, HUB->pc.y);
    cx = (unsigned char) C->cx;
    cy = (unsigned char) C->cy;
    hub_map (0);
    k = bast = 0;
    if (how == A_CROSSED && pfeel && proom >= 2) {
        bdark = 1;                              /* (A room felt across in the dark, to its far side) */
    }
    n = bbends + bdark;
    if (how == A_START) {
        HUB->pc_skew = HUB->pc_lost = 0;        /* (Walked in by the way in from the surface: north known) */
        hub_map (THEME_BANK);
        bast = THEME->mission & TM_FELL;
        hub_map (0);
        if (bast && !KNOWS_NORTH) {
            k = btest (-BEAR_OUT);              /* (Come round below from a fall: astray, maybe) */
        }
    } else if (!KNOWS_NORTH) {                  /* (One that knows north: never tested, never astray) */
        if (how != A_RESUMED && r != 0xFF && !(w >> 8) &&
            (bout || r != broom || sn != bsn || cx != bcx || cy != bcy)) {
            if (HUB->pc_skew | HUB->pc_lost) {
                HUB->pc_skew = HUB->pc_lost = 0;    /* (Come back into a room it knows: a landmark) */
                k = BRG_KNOWN;
            }
        } else if (n && (e = familiar (sn, HUB->pc.x, HUB->pc.y)) != BEAR_KNOWN) {
            k = btest (6 - 2 * (n > 12 ? 12 : n) - (pfeel ? 4 : 0) + e);
        }                                       /* (One bend four steps the easier, each one more two the harder,
                                                **   a room crossed in the dark as a bend; the dark four the harder) */
    }
    if (sn != bsn) {
        burn_ask |= TS_ASK;                     /* (Another stratum: the time it believes looked at, the sky, part time_believed's) */
    }
    bsn = sn;
    broom = r;
    bcx = cx;
    bcy = cy;
    bbends = bdark = bout = 0;
    return k;
}

/* What disorients it (main's, harm_fx's, part limbs's): BO_OUT knocked senseless (a blow's: the referee's summary, as
** main sees it), its bearings astray as it comes round (BEAR_OUT steps the harder); else (0) a harm's, the world's
** slot's request and its reply: one that knocked it senseless (its w2, the time out: a fall's, a trap's, a dark
** wall's, its time the move's, not the summary's) the same, main's watch told so; a fall of ten feet or more (no hold
** caught), its tumble's drift, a step the harder each five feet (BEAR_OUT at most); told if it knows it's lost them */
void __fastcall__ s_bearings_off (unsigned feet)
{
    static unsigned char k;

    if (wk.who) {
        return;                                 /* (An actor's trap, its gas choked on: the character's bearings none of
                                                **   its, wstep.c's) */
    }
    if (feet == BO_OUT) {                       /* (Main's: knocked senseless, fallen) */
        pc_down = 1;
        hub_map (0);
        HUB->pc.pos = POS_PRONE;
    }
    burn_ask |= TS_ASK;                         /* (The time it believes looked at: a black-out, part time_believed's) */
    hub_map (0);
    if (!feet) {
        if (W_SLOT.w2) {
            feet = BO_OUT;
            pc_down = 1;
            HUB->pc.doing = DO_DOWN;          /* (Not again, as main sees it out, if it does; senseless: nothing
                                                **   it means done till it comes round, main's) */
        } else if (W_SLOT.a == HC_FALL && W_SLOT.result != 1) {
            feet = W_SLOT.w1;
        }
    }
    if (feet == BO_OUT && !HUB->tb.gone) {      /* (Its time gone from the minute it's seen out, as tsense marks it,
                                                **   though it's come round before the time it believes is looked
                                                **   at: 2026-11-13) */
        if (!(HUB->tb.gone = (unsigned) (HUB->now / 600))) {
            HUB->tb.gone = 1;
        }
        HUB->tb.how = TG_OUT;
    }
    if (KNOWS_NORTH || feet < 10) {
        return;
    }
    bast = feet == BO_OUT;
    if ((k = btest (bast || feet >= 5 * BEAR_OUT ? -BEAR_OUT : -(signed char) (feet / 5))) != 0) {
        event (E_BEARING, 0, k);
    }
}

/* A senseless one (who: 0 the character, else an actor's entry plus 1), its shock rolls due by now asked (RS_ROUSE: a
** round each as the game's time passes, the user's, 2026-11-21): the tenths it's senseless still (its next roll's,
** the reply's w2), 0 come round (a referee with none, 0).  Every actor's by this one ask: a denizen's as its time out
** comes (wbody.c's den_intents, its busy time its next roll's); the character's, main's each time round as it lies
** senseless (the referee's summary, or a blow's latch, pc_ko), its bearings off as it falls first (once: pc_down),
** asked as its time comes (the hub's pc_out, pc_ready: its busy time then its next roll's).  Before the denizens'
** turns, so none finds it free between its rolls; main's branch one call (its room) */
unsigned __fastcall__ s_out_still (unsigned char who)
{
    static unsigned t;

    hub_map (0);
    if (!who) {
        if (!pc_down) {
            s_bearings_off (BO_OUT);            /* (Knocked senseless: its bearings astray as it comes round, slice
                                                **   4.2's; and fallen, up again as it comes round, the book's Rise,
                                                **   as every actor's, 2026-10-29) */
            hub_map (0);
        }
        if (!HUB->pc.doing || HUB->now < HUB->pc.ready) {
            return 0;
        }
        if ((unsigned char) HUB->pcsum.cond & C_DEAD) {
            HUB->pc.ready = HUB->now + 0xFFFF;  /* (Dead as it lay (the referee's summary): never come round, rs.h's
                                                **   RS_ROUSE, and not asked, as a dead denizen isn't (its mind gone, no
                                                **   intent, den_down's): its ask raced the UI's end, its sheet
                                                **   (RS_DESCRIBE), at the referee as the tasks' timing fell, the
                                                **   referee's answers in another order at the turns pace (dq0lockwake's,
                                                **   rt3's, 2026-12-10) */
            return 0;
        }
    }
    W_SLOT.kind = RS_ROUSE;
    W_SLOT.actor = who;
    W_SLOT.w2 = 0;
    hub_ask (SLOT_WORLD);
    t = W_SLOT.w2;
    W_SLOT.state = REQ_FREE;
    if (!who) {
        HUB->pc.ready = HUB->now + t;
    }
    return t;
}
#pragma bss-name (pop)

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part way_out: travel to a place it knows (slice 4.2's: HOUSE.md's travel; the user's, 2026-10-16: "name this room
** "The Mausoleum" and then you could say "I want to go back to the mausoleum" and you would be on your way, and the game
** would move you at your current rate of speed back toward that named place, as long as your direction
** sense/orientation checks held up").  The UI's I_TRAVEL: a room named (its square, its floor), the way in (the top
** stratum's way out, where the character began: TRV_IN), the last room of a kind it was in that it remembers
** (TRV_KIND).  Refused if it's on another stratum, if the character knows it's lost its bearings (the hub's pc_lost:
** it can't tell which way the place lies), or if it doesn't remember the place (its chunk's memory under a tenth,
** KEPT_GONE) and carries no map that shows it (its room drawn on the map it carries, and light to read it by).  Then a
** leg at a time, each a walk (go's, I_GO's: at its pace, its bearings tested as any walk's, the traps, the denizens, the
** dark, all as they are), out of each place (a room, a fork, a passage's end) by the way that lies nearest where it
** believes the place to be: as its map shows it (drawn, off as it was drawn), else as its memory keeps it (off as it's
** faded, for one that doesn't know north: the map's rule, dq0m/map.c's), the way taken by the north it believes in, so
** a belief gone wrong takes it astray; a way it hasn't taken on this journey before one it has, and not back the way it
** came if there's another; once it sees the place, straight there.  It ends there (told), as its memory of the place
** goes, as it knows it's lost its bearings, after forty legs (lost), as a leg's walk ends short (a denizen in its way,
** a trap, a fall, a ledge: told as they are), or a way's shut (told: go's); stopped as any long task is (a wound, a
** hostile near, a question answered no, the player's "stop", any command: the UI's).  Its state the main RAM's (tv),
** the ways out it's taken the ways' bank's, after the path (TRAV_TK) */
#define TRAV_LEGS       40                      /* (Its legs at most: lost then) */
static struct {
    unsigned        x, y;                       /* Where to: a room's floor's northwest square (or a square alone, */
    unsigned char   sn, w, h, what;             /*   on stratum sn), its floor's size; I_TRAVEL's b */
    unsigned char   legs, room, drawn;          /* The legs set out on; its room in its chunk (0xFF: none); drawn on the
                                                **   map carried (as last read) */
    unsigned char   kcx, kcy;                   /* Its chunk (the low bytes), and its memory of it as last read (the */
    struct ckept    k;                          /*   cache may let the chunk go meanwhile) */
    unsigned        lx, ly;                     /* The leg's end, as it set out (0xFFFF: none, a trap on its way) */
} tv;
static int tvx, tvy;                            /* (A leg's: where it believes the place is, from where it stands; */
static unsigned tbx, tby, tex, tey, ted;        /*   the way it came, the way out chosen, how far that is from where
                                                **   it believes the place is; */
static unsigned char ter, teh;                  /*   its rank, 1 taken before, 2 back; its heading) */
#define TRAV_TK         ((unsigned (*)[2]) (PATH_AT + 3 * PATH_MAX))   /* (Each way out by its first square) */
typedef char trav_fits[CW * CW * 6 + 2 * 512 + 3 * PATH_MAX + 4 * TRAV_LEGS <= 0x2000 ? 1 : -1];

#pragma code-name (push, "SW_travel_CODE")
#pragma rodata-name (push, "SW_travel_RODATA")

/* The journey's end, or its refusal (te: TE_*, told, b its place, | TRV_ON under way; 0, nothing): the character free */
static void __fastcall__ trav_end (unsigned char te)
{
    act.trav = 0;
    if (te) {
        evb = tv.what | (tv.legs ? TRV_ON : 0);
        event (E_TASK, 0, E_TASK_W1 (te, LT_TRAVEL));
    }
    hub_map (0);
    HUB->pc.ready = HUB->now;
    HUB->pc_going = IDLE;
}

/* The place read, its chunk in the hub's cache (a look about's) or the journey begun (at () may have the maker make
** it): its memory kept as it is (the cache may let it go); 1 if any of it's seen now (its floor, or its square) */
static unsigned char looked_at (void)
{
    struct stratum* s = &STRATUM (tv.sn);
    unsigned cx = (tv.x - s->x0) >> CW_BITS, cy = (tv.y - s->y0) >> CW_BITS;
    unsigned char i, j, t = 0;

    if (tv.legs && !ck_made (tv.sn, cx, cy)) {
        return 0;                               /* (Not in the cache: not seen) */
    }
    at (tv.sn, tv.x, tv.y);
    memcpy (&tv.k, &C->kept, sizeof tv.k);
    tv.kcx = (unsigned char) C->cx;
    tv.kcy = (unsigned char) C->cy;
    for (j = 0; j < tv.h; ++j) {
        for (i = 0; i < tv.w; ++i) {
            t |= C->tile[cy_ + j][cx_ + i];     /* (Its floor's squares' marks together) */
        }
    }
    tv.drawn = t & T_DRAWN;
    hub_map (0);
    return t & T_VIS;
}

/* Where the character believes the place is, from where it stands (tvx, tvy: here ()'s square, mx, my): seen now,
** where it is; else drawn on the map it carries, in light to read it by, where the map has it (put off as it was
** drawn: map.c's); else as it's kept, put off for one that doesn't know north as its memory's faded (map.c's); the way
** by the north it believes in (turned back by its skew: astray as it's wrong; its memory's by the north it believed in
** as it last saw the place, so only as far as its belief's gone since).  How it knows it: 3 seen, 2 by its map,
** 1 by its memory, 0 forgotten */
static const unsigned char doffs54[5] = { 3, 1, 0, 0, 0 };  /* (map.c's doffs: by the grade, G_BADLY on) */
static unsigned char where (void)
{
    unsigned char n, w, g, how, skew, dk;
    int t;

    here ();
    dk = dark ();
    tvx = tv.x + (tv.w >> 1) - mx;
    tvy = tv.y + (tv.h >> 1) - my;
    if (looked_at ()) {
        return 3;
    }
    skew = HUB->pc_skew;                        /* (A map read by the north it believes in now) */
    if (HUB->pc_map && tv.k.map == HUB->pc_map && tv.drawn && !dk) {   /* (On its map: as it was drawn there) */
        how = 2;
        n = (tv.k.dsk + 4) & 7;
        g = (unsigned char) (tv.k.dq + 2);
        n = doffs54[g < 5 ? g : 2] + 2 * (n < 4 ? 4 - n : n - 4);
        w = tv.kcx * 5 + tv.kcy * 3 + tv.k.dq + tv.k.dsk;
    } else if ((g = kept_left (&tv.k)) >= KEPT_GONE) {     /* (In its mind: as it's kept it) */
        how = 1;
        skew -= tv.k.sk;                        /* (Its mind's by the north it believed in then: off as far as its
                                                **   belief's gone since) */
        n = KNOWS_NORTH ? 0 : (unsigned char) (6 * (tv.k.q - g) / tv.k.q);
        w = tv.kcx * 3 + tv.kcy * 5 + (unsigned char) tv.k.m;
    } else {
        return 0;
    }
    w &= 7;
    tvx += head_x[w] * (int) n;
    tvy += head_y[w] * (int) n;
    for (skew = (8 - skew) & 7; skew >= 2; skew -= 2) {   /* (The way it believes in the true one: turned back by its
                                                **   skew, a quarter at a time clockwise, then an eighth) */
        t = tvx;
        tvx = -tvy;
        tvy = t;
    }
    if (skew) {
        t = tvx;                                /* (An eighth: its length no matter, only its way) */
        tvx -= tvy;
        tvy += t;
    }
    return how;
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ---- (Part way_out: the way out, as a leg's worked out: part travel's way_out) */
#pragma code-name (push, "SW_way_out_CODE")
#pragma rodata-name (push, "SW_way_out_RODATA")

KNOWN_FNS (54)                                  /* (Part way_out's known_at, unknown_) */
#define known_at        known_at54
#define unknown_        unknown_54

/* A way out of where the character stands (its first square, ex ey; from mx, my), weighed: a way it hasn't taken on
** this journey before one it has, any before the way it came (tbx, tby), then the nearest where it believes the place
** is (as the crow flies, near enough: the further way and half the other); kept if it's the best so far (tex ...) */
static void __fastcall__ weigh (unsigned ex, unsigned ey)
{
    unsigned char r = 0, i;
    int dx = tvx - (int) (ex - mx), dy = tvy - (int) (ey - my);
    unsigned d;

    hy_bank (ovbank[OVBANKS + 1]);
    for (i = 0; i < tv.legs && (TRAV_TK[i][0] != ex || TRAV_TK[i][1] != ey); ++i) {
    }
    (hub_map) (at_bank);                          /* (The chunk back in the window) */
    r = (i < tv.legs) + (ex == tbx && ey == tby ? 2 : 0);
    if (dx < 0) {
        dx = -dx;
    }
    if (dy < 0) {
        dy = -dy;
    }
    d = dx > dy ? dx + (dy >> 1) : dy + (dx >> 1);
    if (r < ter || (r == ter && d < ted)) {
        ter = r;
        ted = d;
        tex = ex;
        tey = ey;
    }
}

/* The way out chosen (weigh's: none, ter 0xFF), from a room by its doors and passages' mouths (as go sees them: a door
** hidden no way, in the dark only one it knows; the ways across it to them), from a passage by its ways on and its
** doors, shut or not (in the dark only those it knows): the way it came the square behind it (as it faces, come in) */
void s_way_out (void)
{
    unsigned char r, k, d, bx, by, face, t;
    struct room q;
    struct portal* p;
    unsigned char* sq;
    unsigned ox, oy, nx, ny;

    dens_where ();
    here ();
    paced ();                                   /* (In the dark or not: feel_, as the walk will be) */
    hub_map (0);
    face = HUB->pc.face;
    ter = 0xFF;
    tbx = tby = 0;                              /* (Set out from here: no way it came) */
    if (tv.legs) {
        tbx = mx - head_x[face];
        tby = my - head_y[face];
    }
    if ((r = room_of (sn_, mx, my)) != 0xFF) {
        memcpy (&q, &C->room[r], sizeof q);
        rx0 = ox = mx - cx_;
        ry0 = oy = my - cy_;
        ways (r, cx_, cy_);
        for (k = 0; k < 4; ++k) {
            for (d = 0; wall_tile (&q, k, d); ++d) {
                bx = wall_x;
                by = wall_y;
                t = C->tile[by][bx];
                if (TILE (t) == T_DOOR && !((p = portal_at (bx, by)) != 0 && (p->state & PS_HIDDEN)) && !UNKNOWN (t) &&
                    way (bx, by) != 0xFFFFFFFFUL) {
                    weigh (ox + bx, oy + by);
                }
            }
        }
        for (by = q.y ? q.y - 1 : 0; by <= q.y + q.h && by < CW; ++by) {
            for (bx = q.x ? q.x - 1 : 0; bx <= q.x + q.w && bx < CW; ++bx) {
                if (TILE (t = C->tile[by][bx]) == T_CORR && !UNKNOWN (t) && way (bx, by) != 0xFFFFFFFFUL) {
                    weigh (ox + bx, oy + by);
                }
            }
        }
        teh = bearing ((int) (tex - mx), (int) (tey - my));
    } else {
        for (d = 0; d < 8; ++d) {               /* (The four, then the diagonal ways: 4 to 7, dir_x's) */
            nx = mx + dir_x[d];
            ny = my + dir_y[d];
            t = d < 4 && (sq = at (sn_, nx, ny)) != 0 && TILE (*sq) == T_DOOR;   /* (A door that way, shut or not:
                                                **   a passage's, the walk stopped before it) */
            if ((t || way_ok (sn_, mx, my, DH (d))) && (!feel_ || known_at (nx, ny))) {
                weigh (nx, ny);
                if (tex == nx && tey == ny) {
                    teh = DH (d);               /* (Its heading, if it's the one) */
                }
            }
        }
    }
    hub_map (0);
}

#undef known_at
#undef unknown_
#pragma code-name (pop)
#pragma rodata-name (pop)

#pragma code-name (push, "SW_travel_CODE")
#pragma rodata-name (push, "SW_travel_RODATA")

/* The next leg set out on, or the journey's end told: 1 if it's under way */
static unsigned char leg (void)
{
    unsigned char how;

    how = where ();
    hub_map (0);
    how = !how ? TE_FORGOT : how < 3 && HUB->pc_lost ? TE_UNSURE : tv.legs >= TRAV_LEGS ? TE_ASTRAY : 0;
    if (!how) {                                 /* (Forgotten, or no longer; its bearings lost, known: which way?;
                                                **   forty legs: lost) */
        way_out ();
        if (ter == 0xFF) {
            how = TE_ASTRAY;                    /* (No way on it knows of) */
        }
    }
    if (how) {
        trav_end (how);
        return 0;
    }
    if (!tv.legs) {
        evb = tv.what;
        event (E_TASK, 0, E_TASK_W1 (TE_BEGUN, LT_TRAVEL));  /* ("You head back toward the Mausoleum.") */
    }
    if ((tgx = room_of (sn_, mx, my) != 0xFF ? tex : 0) == 0 && !step8 (sn_, mx, my, teh)) {
        at (sn_, tex, tey);                     /* (A passage's door that way, shut: open it first, as a room's that
                                                **   it hasn't handled, the walk's) */
        how = portal_at (cx_, cy_) && portal_at (cx_, cy_)->kind == PK_PORTCULLIS ? N_CLOSED : N_DOOR;
        no_way (how);
        trav_end (0);
        return 0;
    }
    tgy = tey;                                  /* (A room's door or mouth meant; a passage's way its heading) */
    act_plan (AK_TRAV);
    act.trav = 1;                                   /* (On a journey as its leg's walk sets out: its long task a journey's
                                                **   from its first moment, set_off's, so a line typed as a leg
                                                **   begins stops it, the UI's free_cmd) */
    go (teh);
    hub_map (0);
    if (!move.on) {
        trav_end (0);                           /* (Its way shut, or a denizen in it: go's, told) */
        return 0;
    }
    HUB->pc_task.kind = LT_TRAVEL;
    tv.lx = move.how == A_STOPPED ? 0xFFFF : HUB->pc_tx;
    tv.ly = HUB->pc_ty;
    hy_bank (ovbank[OVBANKS + 1]);
    TRAV_TK[tv.legs][0] = tex;
    TRAV_TK[tv.legs++][1] = tey;
    hub_map (0);
    return 1;
}

/* The character in the place (its room in its chunk; or on its square, one that isn't a room's) */
static unsigned char there (void)
{
    unsigned char r;

    hub_map (0);
    if (HUB->pc.sn != tv.sn) {
        return 0;
    }
    r = room_of (tv.sn, HUB->pc.x, HUB->pc.y);
    r = tv.room == 0xFF ? 0 : r == tv.room && (unsigned char) C->cx == tv.kcx && (unsigned char) C->cy == tv.kcy;
    hub_map (0);
    return r || (HUB->pc.x == tv.x && HUB->pc.y == tv.y);
}

/* The room of kind n it was in last that it remembers (TRV_KIND's: the senses' R_VISITED, in the chunks of its stratum
** in the cache, the one it saw last; not the one it's in): its floor's northwest square in tv; 0 none (but the one it's
** in, if that's of the kind: there already, tv's that) */
static unsigned char __fastcall__ of_kind (unsigned char n)
{
    struct cslot c;
    struct stratum* s = &STRATUM (sn_);
    unsigned best = 0xFFFF, age, ox, oy;
    unsigned char k, r, pr;

    tv.x = mx;
    tv.y = my;
    if ((pr = room_of (sn_, mx, my)) != 0xFF && C->room[pr].kind == n) {
        best = 0xFFFE;                          /* (The room it's in, if there's no other) */
    }
    ox = C->cx;
    oy = C->cy;
    for (k = 0; k < NCSLOTS; ++k) {
        hub_map (WORLD_BANK);
        memcpy (&c, &WREC->cslot[k], sizeof c);
        if (!c.used || c.sn != sn_ || !at (sn_, s->x0 + (c.cx << CW_BITS), s->y0 + (c.cy << CW_BITS)) ||
            (age = know - C->kept.m) >= best || kept_left (&C->kept) < KEPT_GONE) {
            continue;
        }
        for (r = 0; r < C->nrooms; ++r) {
            if (C->room[r].kind == n && (C->room[r].flags & R_VISITED) && (r != pr || c.cx != ox || c.cy != oy)) {
                best = age;
                tv.x = s->x0 + (c.cx << CW_BITS) + C->room[r].x;
                tv.y = s->y0 + (c.cy << CW_BITS) + C->room[r].y;
                break;
            }
        }
    }
    hub_map (0);
    return best != 0xFFFF;
}

/* A journey begun (the UI's I_TRAVEL): where to, and whether it can go there; its first leg */
void __fastcall__ s_travel_go (const struct msg* m)
{
    struct room* q;
    unsigned char b = I_TRAVEL_PLACE (*m);

    memset (&tv, 0, sizeof tv);
    tv.what = b;
    here ();
    hub_map (0);
    tv.sn = sn_;
    tv.x = I_TRAVEL_X (*m);
    tv.y = I_TRAVEL_Y (*m);
    if (b == TRV_IN) {
        tv.sn = 0;                              /* (The way in: the top stratum's way out, where it began) */
        tv.x = STRATUM (0).link[0].x;
        tv.y = STRATUM (0).link[0].y;
    } else if (!(b & TRV_KIND)) {
        tv.sn = I_TRAVEL_SN (*m);
    } else if (!of_kind (b & ~TRV_KIND)) {
        trav_end (TE_FORGOT);                   /* (None it remembers) */
        return;
    }
    if (tv.sn != sn_) {
        trav_end (TE_ELSEWHERE);
        return;
    }
    tv.w = tv.h = 1;
    tv.room = room_of (tv.sn, tv.x, tv.y);
    tv.kcx = (unsigned char) C->cx;             /* (Its chunk: there's, before it's looked at) */
    tv.kcy = (unsigned char) C->cy;
    if (tv.room != 0xFF) {
        q = &C->room[tv.room];                  /* (Its room's floor: the way in's too) */
        tv.x += q->x - cx_;
        tv.y += q->y - cy_;
        tv.w = q->w;
        tv.h = q->h;
    }
    hub_map (0);
    if (there ()) {
        trav_end (TE_THERE);                    /* (There already) */
        return;
    }
    leg ();
}

/* A journey's leg done (the main loop's, as the character's free): there (told), or the next leg; or its end, a leg
** that ended short (a denizen, a trap, a fall: told), stopped (the player, a hard stop: told).  2 if a leg's set out */
unsigned char s_travel_on (void)
{
    hub_map (0);
    if (act.trav == TRV_TOOL) {
        act.trav = 0;
        return reach_do (RO_END);
    }
    if (HUB->pc_task.kind != LT_TRAVEL || HUB->pc.x != tv.lx || HUB->pc.y != tv.ly || HUB->pc.sn != tv.sn) {
        trav_end (0);                           /* (Stopped, or short of the leg's end) */
        return 0;
    }
    if (there ()) {
        trav_end (TE_THERE);                    /* ("You're back in the Mausoleum.") */
        return 0;
    }
    return leg () ? 2 : 0;
}

#pragma code-name (pop)
#pragma rodata-name (pop)

#pragma code-name (push, "SW_dungeon_begin_CODE")
#pragma rodata-name (push, "SW_dungeon_begin_RODATA")

/* The dungeon begun: the top stratum's record (a stand-in for the theme's say: a few hundred feet each way), its way
** in; its plan the maker's */
extern unsigned long body_at;                   /* (wtend.c's: the bodies' time from the game's start, slice 4.9's) */
void s_begin (void)
{
    struct stratum* s;
    unsigned long seed;
    unsigned char k;
    unsigned o;
    struct tplace* p;

    hub_map (0);
    body_at = HUB->now | 1;
    if (HUB->resume) {                          /* (Carried on: the save's strata, the change records' generation,
                                                **   the maker's seen maps back) */
        rseed (HUB->seed ^ HUB->now ^ 0x52534D45UL);    /* (Its dice from the game's seed and its clock: unseeded, a
                                                **   carried-on game's first roll (a thing let fall, where it lies) was
                                                **   the library's, from the real clock and the ticks, and the turns
                                                **   pace no longer the seed's and the commands' alone: the life soak's
                                                **   -same, seed 11, 2026-11-06) */
        move.how = A_RESUMED;
        move.sn = HUB->pc.sn;
        move.x = HUB->pc.x;
        move.y = HUB->pc.y;
        move.face = HUB->pc.face;
        sync_strata ();
        store_begin (1);
        ask_maker (M_RESTORE, 0, 0, 0);
        kept_wait (move.sn);                    /* (The places kept read back, the denizens') */
        return;
    }
    store_begin (0);                            /* (A new game's generation: the folder's files of another not read) */
    seed = HUB->seed;
    hub_map (WORLD_BANK);                       /* (The strata's records the world bank's: it in the window) */
    s = &WREC->strata[SLOT (0)];
    rseed (seed ^ 0x57524C44UL);
    memset (s, 0, sizeof *s);
    s->seed = seed * 2654435761UL + 12345;
    hub_map (THEME_BANK);                       /* (The theme's say: its top stratum's first style) */
    k = THEME->style[0][0];
    hub_map (WORLD_BANK);
    s->style = k;
    s->age = 1 + random (20);
    random (8);                                 /* (Its name the theme's first: the dice as they were) */
    s->w = 120 + random (180);
    s->h = 80 + random (120);
    s->x0 = 32768U - s->w / 2;
    s->y0 = 32768U - s->h / 2;
    s->nlinks = 1;
    s->link[0].kind = O_WAY_OUT;
    o = 4 + random (s->w - 8);                  /* (Off its chunk's edges: world.h's INSET) */
    s->link[0].x = s->x0 + INSET (o);
    o = 4 + random (s->h - 8);
    s->link[0].y = s->y0 + INSET (o);
    planned (0);
    move.how = A_START;                         /* (The character at the foot of the way in) */
    move.sn = 0;
    move.x = STRATUM (0).link[0].x;
    move.y = STRATUM (0).link[0].y;
    hub_map (THEME_BANK);
    k = THEME->mission & TM_OPEN;
    hub_map (0);
    HUB->way_open = k;                          /* (The way in open behind it, if its theme says: Q1's) */
    if (HUB->test_start && STRATUM (0).nlinks > 1) {  /* (dq0 -T: at the first way down, for the tests) */
        move.x = STRATUM (0).link[1].x;
        move.y = STRATUM (0).link[1].y;
    }
    if (HUB->test_start == 2) {                 /* (dq0 -T -T: on the theme's first piece on the top stratum, put down
                                                **   as its chunk is made) */
        hub_map (THEME_BANK);
        for (k = NPIECES, p = THEME_PLACE; k && p->sn; --k, ++p) {
        }
        if (k) {
            at (0, (p->cx << CW_BITS) + STRATUM (0).x0, (p->cy << CW_BITS) + STRATUM (0).y0);
            hub_map (THEME_BANK);
            if (p->x) {
                move.x = p->x;
                move.y = p->y;
            }
        }
        hub_map (0);
    }
    vast = HUB->test_start == 4;
    if (HUB->test_start == 3) {                 /* (dq0 -T -T -T: four strata grown below the top, one under
                                                **   another, then the character at the foot of the second's way up:
                                                **   with dq0 -C's two slots, the deepest two in them, the second's
                                                **   record read back into its slot, the fourth's put out) */
        for (k = 0; k < 3 && STRATUM (k).made && STRATUM (k).n == k; ++k) {
            s_grow_below (k);
        }
        s_stratum_in (1);
        move.sn = 1;
        move.x = STRATUM (1).link[0].x;
        move.y = STRATUM (1).link[0].y;
        hub_map (0);
    }
}

/* A number, an argument's (atoi's, without the C library's ctype): the game's library's NUM (modules/dq0lib,
** ../dq0/dq0lib.inc: 2026-11-09) */
unsigned char __fastcall__ num (const char* s);

/* The world begun (main's, its arguments: the hub's segment, its role, its lib folder): attached to the hub, its long
** task none yet, started (s_start); 1 if it can't be attached.  Part dungeon_begin's, as the world's start-up is (the main
** RAM's room, 2026-10-29) */
void __fastcall__ s_start (const char* dir);
extern unsigned char was_busy;                  /* (main's: its E_READY to come) */
unsigned char __fastcall__ s_wstart (char** argv)
{
    if (hub_attach (num (argv[1]), num (argv[2]))) {
        return 1;
    }
    memset (&HUB->pc_task, 0, sizeof HUB->pc_task);     /* (No long task yet) */
    HUB->ldir = argv[3];                        /* (Its lib folder: rope and climbing's file, read late, things.c's) */
    s_start (argv[3]);                          /* (The things asked as the game starts, the dungeon begun) */
    return 0;
}

/* The world's start (main's, dir its lib folder: the item store's catalogue there), once it's attached: the things
** asked as the game starts (the theme's kinds, the kit ...) till the UI's begun it, then the dungeon begun, the
** character arrived, and the UI told (part dungeon_begin's: the main RAM's room) */
static void things (void);
static void chart_job (void);
static unsigned char burn_due_ (void);
static void burn_run (void);                    /* (The lights' row's job: the time believed's pass its own, rt3's) */
static unsigned char burn_held;                 /* (Its time believed's pass held, or its copy broken off: burn_run's,
                                                **   the start's look, rt3's) */
#define START_WORK      (2 * HY_TICK_HZ)        /* (The start's own work's longest: s_start's) */
static unsigned char start_burn (void);
#define START_BURN()    start_burn ()           /* (The lights' first minute, the start's: the real paces') */
void __fastcall__ s_start (const char* dir)
{
    unsigned t0;
    unsigned char k;

    chunks_init (ASK_WORLD);
    items_begin (dir);                          /* (The item store: the catalogue, a game carried on its things) */
    hy_bank (ovbank[OVBANKS]);
    strcpy (TR_DIR, dir);                       /* (The traces' kinds' words, the lib folder's: wtrace.c's) */
    for (k = 0; hub_map (0), !HUB->quit && k != IO_BEGIN; ) {
        hy_sem_wait (HUB->sem[T_WORLD], 25);    /* (Woken by what's asked; the quit looked for an eighth of a second on,
                                                **   not a fiftieth: the start's time, 2026-11-03) */
        hub_map (0);
        if (hub_posted (&HUB->ireq)) {
            k = HUB->ireq.kind;
            things ();
        }
        if (hub_posted (&HUB->wreq)) {
            answer ();                          /* (The game begun: WQ_START, its pace, a game carried on) */
        }
    }
    hub_map (0);
    stept = HUB->pcsum.step ? HUB->pcsum.step : 10;
    s_begin ();
    den_kit (0);                                /* (The outfits' file into its banks, if the start's own outfit didn't
                                                **   open it: part outfit's, fix2, 2026-11-24) */
    look_more (2, LM_ROPES);                    /* (dq0w.rop opened, none of it read: its open, 650,000 cycles of the
                                                **   card's, not in a line's window as a tunneller's kit reads it in,
                                                **   a piece at a time, cmd2's, 2026-11-26) */
    tr_flush (0);                               /* (The traces' store begun as the game starts, not at its first flush:
                                                **   its two banks cleared, its kinds read, some 1.2M cycles, a command's
                                                **   answer kept waiting behind it, 2026-10-27: dq0answer's normal pace,
                                                **   the null referee's) */
    arrive ();                                  /* (Its look the first: the things round it in the item store first, its
                                                **   paging's) */
    t0 = hy_ticks ();
    do {                                        /* (The start's own work done before the first prompt, the user's,
                                                **   2026-11-20: "so the first command is answered on time; the start
                                                **   takes a little longer".  Left to the main loop, the first command
                                                **   waited on it: the chunks the maker stocked as the start ended, their
                                                **   things put down (part item_store's, never held: 2.8M cycles, dq0fightcmd's
                                                **   "d" at the turns pace, its intent taken 1.58M after its Enter); the
                                                **   map making's things (the real paces' chart_late); at the real paces
                                                **   the lights' first minute, due as the game begins, and the time it
                                                **   believes with it (part time_believed's, the referee's test: "d" as played, its
                                                **   intent taken 375,000 cycles after its Enter; at the turns pace it's
                                                **   the first command's pass's, before the clock moves, and its test's
                                                **   dice are taken where they always were: taken here, the turns pace's
                                                **   games went otherwise, dq0looks's and dq0line's).  Till none's due
                                                **   again (a minute's passes after its first, burn_ask's); two seconds
                                                **   at most, or keys typed meanwhile.  The denizens' kits not: at the
                                                **   turns pace they're drawn in the arrival's turn already; at the real
                                                **   paces they give way to a command as they're drawn (wlimbs.c's
                                                **   s_den_other), and drawn here they moved the denizens' timing, a line
                                                **   held behind a fight's round as dq0letdens's "attack A" was typed as
                                                **   played, 1.2M: built/2026-11-20-start1.md) */
        if (chart_late) {
            chart_job ();
        }
        if (START_BURN ()) {
            burn_run ();                        /* (Its time believed's pass its own, rt3's: held, left
                                                **   to the main loop's next pass that's free, start_burn's) */
        }
        stocks ();                              /* (Last: what the rest had made stocked too) */
    } while ((chart_late || START_BURN ()) && !HUB->ui_keys && (unsigned) (hy_ticks () - t0) < START_WORK);
    if ((HUB->pace & 3) == 3 && !HUB->pc.doing && HUB->now >= HUB->pc.ready) {
        was_busy = 1;                           /* (At the turns pace, free, its E_READY the main loop's, after the denizens'
                                                **   first turn at what the start told and the jobs that made due: the
                                                **   first line not behind them, the lockstep's quiet near; lock2's.  Not
                                                **   a game carried on as it lies senseless: told now, as ever,
                                                **   dq0saveout's) */
    } else {
        event (E_READY, 0, 0);                  /* (The UI waits for it: its commands, the world started) */
    }
    HUB->starting = 0;
    last = hy_ticks ();
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* (Part intent_more's, intent_more's, the intent's own: none copied in for it, nor back after, a look one way's first words and
** its far part's the sooner, 2026-11-18; part strata_out's, sfile.c's, before) */
#pragma code-name (push, "SW_intent_more_CODE")
#pragma rodata-name (push, "SW_intent_more_RODATA")

/* A look asks the bodies' look itself (the user's T2, 2026-11-22): the denizens' bodies changed since they were last
** looked at (the hub's den_seq), the senses asked to look at them again (LK_DENS, dseq_job's) before a look that tells
** them from the senses' last look (a look one way's near part, LK_NEAR; a look one way's rest, LK_REST: neither looks at
** the bodies itself, as a whole look does), so dseq_job can be held out of a line's window (uf_held's), the look not
** telling them as they were.  Its news none (V_STIR): the look tells them */
static void bodies_first (void)
{
    hub_map (0);
    if (HUB->den_seq != dseq) {
        dseq = HUB->den_seq;
        ask_look (LK_DENS);
    }
}

/* A look one way (I_LOOK's: HOUSE.md's looking one way): the senses' look about, and twice as far in the quarter
** ahead, their own record of it too (LK_WAY; LK_PEEK, t | 0x8000: through the closed door ahead's little window or
** spy-hole, the user's, 2026-11-14), t tenths; told the UI, E_VIEW V_LOOKED.  What's near told first (the user's,
** 2026-11-17: "a look tells what's near first and goes on as the rest is worked out"): its near part, the senses' from
** their last look as it stands (LK_NEAR: none if it doesn't), told the UI as its far part's look is worked out */
void __fastcall__ s_look_way (unsigned t)
{
    busy (t & 0x7FFF);
    bodies_first ();
    HUB->look.kind = t & 0x8000 ? LK_PEEK : LK_NEAR;
    see (0);                                    /* (As a look's: the things round it first, as it's moved) */
    hub_map (0);
    if (!(t & 0x8000) && !(HUB->look.ch & LC_WHOLE)) {    /* (Its last look as it stands: its near part, the far
                                                **   part's look asked after it; else the whole of it done, LC_WHOLE) */
        if (HUB->look.ch & LC_FAR) {
            view (V_LOOKED);                    /* (Its near part, WAY_NEAR's, told meanwhile) */
        }
        HUB->look.kind = LK_WAY;
        see (0);
        hub_map (0);
    }
    HUB->look.kind = LK_LOOK;
    view (V_LOOKED);
}
void __fastcall__ look_way (unsigned t);        /* (Its stub, bank.s's: intent_more's own call, none) */

/* A look one way's rest (the user's, 2026-11-18: "a look into ground not made yet tells what the made ground shows first,
** then the rest once the maker has made it"): the chunk its eyes reached made ahead since (the hub's way_want, WW_MADE:
** the maker's), the senses' look again (LK_REST: none if it doesn't stand as it was made), told the UI if there's more,
** E_VIEW V_LOOKED; as nothing's in hand (look_due's, ui_long's) */
void s_look_rest (void)
{
    if (HUB->way_want.st == WW_WANTED) {       /* (The turns pace's, look_due's: the chunk its eyes reached asked of the
                                                **   maker now, the world waiting on it, not made ahead in the background:
                                                **   the rest told before the prompt, the user's Ti4, 2026-11-25) */
        ask_maker (M_CHUNK, HUB->way_want.sn, HUB->way_want.cx, HUB->way_want.cy);
    }
    bodies_first ();
    HUB->way_want.st = WW_NONE;
    HUB->look.kind = LK_REST;
    see (0);
    hub_map (0);
    HUB->look.kind = LK_LOOK;
    if (HUB->look.ch & LC_FAR) {
        view (V_LOOKED);
    }
}
void look_rest (void);                          /* (Its stub, bank.s's) */

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ---- Digging (DUNGEON.md: changing the dungeon): a wall or the rock beside the character, or a shaft down through
** its floor; a spell of work at a time (ten minutes), the referee's test of it (P_DIG: the house's tools) the feet
** it makes (a critical success three, a success two, a marginal failure one, a critical failure none), loud (a noise
** each spell, for the denizens); through, the square's a passage, or the shaft a way down to the stratum below (a
** link, both its ends: the stratum below grown if no one has been there; or solid rock beneath, if the stratum
** below doesn't reach under it).  The feet dug kept as it goes (a change record, DUG: HOUSE.md's what stopping
** costs, a hole half dug stays half dug), so a dig stopped and begun again on its square, the same way, goes on */

#define SPELL           6000                    /* (Tenths: ten minutes' work, the act table's dig row's: acts.txt) */

struct dig dig;                                 /* (work.h's: wdig.c's too, a tunneller's spell, part dig_spell's) */
unsigned wear_did;                              /* (work.h's: things.c's wear, an actor's thing worn) */
/* The half-feet of what it's into (mat) before the rock: a shaft's floor (earth or soil two feet, flags or masonry
** one, stone none: the rock's at once); a wall, all of it (2026-10-31: worked out, its byte the rock's) */
#define DIG_TOP         (dig.d != DIR_DOWN ? 0xFF : dig.mat == MAT_EARTH || dig.mat == MAT_SOIL ? 4 : \
                         dig.mat == MAT_STONE ? 0 : 2)
unsigned char __fastcall__ dig_kept (unsigned char begin);   /* (Part game_files's: the hole's record, DUG) */
#define DIG_DIR(d)      ((d) >= 6 ? (d) - 2 : (d))  /* (A dig's way, dig.d, dir_x's: 6 to 9 the diagonals, the UI's) */
#define WK_NAMED        0x80                    /* (A wall looked at, dig.rock's for its words: its rock named; too */
#define WK_DARK         0xF0                    /*   dark to see; no wall near enough; masonry: wall_look's) */
#define WK_NONE         0xF1
#define WK_MASONRY      0xF2
#define WK_DOOR         0xF3                    /*   (a shut door before any wall) */
#define WK_DOOR         0xF3                    /*   (a shut door before any wall) */

#pragma code-name (push, "SW_dig_spell_CODE")
#pragma rodata-name (push, "SW_dig_spell_RODATA")

/* ---- The rock a dig's into (../dq0/rock.h, slice 4.10's: its kinds where they lie, from the game's seed): its
** hardness the dig's rate on it (the referee's rate in stone, in quarters by it: HOUSE.md's), told as it's come to (E_DIG's b), and poor rock
** coming down on a dig that goes badly in it (part dig_spell's; its statics in the part, used only within a call) */
#pragma data-name (push, "SW_dig_spell_RODATA")
#define ROCK_CODE
#include "../dq0/rock.h"
static const unsigned char rk_hard[NRK] = RK_HARDNESS;
static const unsigned char rk_quarters[4] = RK_QUARTERS;

/* The rock at the dig's point h half-feet in (RK_*; RK_NONE where it's not the rock: a floor's flags or earth, a
** wall's masonry): a shaft's, its depth that far below the floor, under the floor's own; a wall's or the rock's, at
** the height of the digger's middle (its stand's) */
static unsigned char __fastcall__ dig_rock (unsigned h)
{
    int d;

    if (dig.d == DIR_DOWN) {
        if (h < DIG_TOP) {
            return RK_NONE;
        }
        d = (int) ((h - DIG_TOP) >> 1) - elev_at (dig.sn, dig.x, dig.y);
    } else {
        if (dig.mat != MAT_STONE) {
            return RK_NONE;
        }
        d = -3 - elev_at (dig.sn, dig.sx, dig.sy);
    }
    hub_map (0);
    return rock_kind (HUB->seed, d - STRATUM (dig.sn).datum, dig.x, dig.y);
}
#pragma data-name (pop)

/* ---- One spell of digging, every actor's (the one-path plan's stage 2, digging, 2026-11-23: ONE-PATH.md's 2.1 and
** 2.7, the act audit's E1 and G-13): the character's (s_dig_on, below) and a tunneller's (wdig.c's, part den_dig's, through
** its stub), by one code: the rock it's into (dig_rock), the referee's test of it by who (RS_TEST's P_DIG: the tool to
** hand that suits it best, its rate and its wear, rshouse.h's house_dig, every ruleset's; the character's test_dig and
** wdig.c's own copy of the rates before), the rock's hardness the rate's, poor rock come down on a spell gone badly
** (two feet of the hole in the rock filled again), the feet made, and a hidden door dug into, as the wall it seems
** (its facing off: found for every one, as a search's find; the character's own handled, PP_KNOWN).  dig: what's dug
** (d, mat, x, y, need, done, rock), the digger's stratum and stand (sn, sx, sy).  Who 0 the character (the tool
** named, the hub's dig_name; its tool and wear for E_DIG: the hub's dig_tool, dig_wear, evb's), an actor's entry plus 1
** (body bd: its tools listed in the slot's text by its caller, wdig.c's; the tool and its wear in dig.key, dig.wear,
** for its caller to wear its own thing), DIG_RECORD a record's (away from the character: untested, the referee's rate
** at a marginal success, RS_DIG_QUERY's); | DIG_ASK, only whether anything it has bites (RS_DIG_QUERY's: no dice, no
** wear, nothing changed; the character's pc_dig (0), as its dig's begun).  Its grade (dig.grade too), DS_ROOF poor rock
** come down, DS_CANT nothing it has bites into it; dig.done on, dig.found 0x10 | the door's stuff found, 0x20 hidden by
** magic (no mark made), else 0.  Its locals the part's (static, in its image: no other part's called till the last) */
#pragma static-locals (push, on)
#pragma bss-name (push, "SW_dig_spell_RODATA")
static void wall_look (void);
signed char __fastcall__ s_dig_spell (unsigned char who)
{
    struct req* r;
    struct portal* q;
    unsigned char rk, n, made, l, st, ask;
    unsigned before;
    unsigned char* p;

    if (who == DIG_LOOK) {
        here ();
        wall_look ();                           /* (A wall looked at: I_TRACE's TRC_WALL) */
        return 0;
    }
    ask = who & DIG_ASK;
    who &= ~DIG_ASK;
    before = dig.done;
    rk = dig_rock (dig.done);
    n = rk && rk != dig.rock ? 8 : 0;           /* (A rock new to it: told) */
    dig.rock = rk;
    dig.found = dig.wear = 0;
    hub_map (0);
    r = &HUB->slot[SLOT_WORLD];
    r->kind = RS_TEST;
    r->actor = who;
    r->other = 0;
    RS_TEST_PURPOSE (*r) = P_DIG;
    RS_TEST_MAT (*r) = dig.done < DIG_TOP ? dig.mat : MAT_STONE;     /* (Through the floor: the stratum's rock) */
    RS_TEST_STEPS (*r) = ask || who == DIG_RECORD ? RS_DIG_QUERY : 0;
    if (!who) {
        strcpy (r->text, HUB->dig_name);        /* (The tool named, or "" the best to hand; an actor's tools listed
                                                **   there already, its caller's) */
    }
    r = hub_ask (SLOT_WORLD);
    dig.grade = who == DIG_RECORD || ask ? G_PASS : RS_TEST_GRADE (*r);
    made = RS_TEST_CANT (*r) ? 0xFF : RS_TEST_RATE (*r);
    if (!who) {
        evb = dig.done & 3;                     /* (Its tool and its wear, for the next event: E_DIG's, the UI's to
                                                **   wear it) */
        strncpy (HUB->dig_tool[evb], r->text, sizeof HUB->dig_tool[0] - 1);
        HUB->dig_wear[evb] = RS_TEST_WEAR (*r);
        evb |= rk << 4 | n;
    }
    if (who != DIG_RECORD && made != 0xFF) {
        strncpy (dig.key, r->text, sizeof dig.key - 1);   /* (Its tool: asked, the one to get out first, wdig.c's) */
        dig.wear = ask ? 0 : RS_TEST_WEAR (*r); /* (Its own thing to wear: its caller's, things.c's wear; the
                                                **   character's too, s_dig_on's, one20d's) */
    }
    r->state = REQ_FREE;
    if (made == 0xFF) {
        return dig.grade = DS_CANT;             /* (Nothing it has will bite into it) */
    }
    if (ask) {
        return G_PASS;
    }
    if (rk) {                                   /* (The rock's hardness: the rate in it, every ruleset's, HOUSE.md's
                                                **   rock's kinds and hardness) */
        made = (unsigned char) ((unsigned char) (made * rk_quarters[rk_hard[rk]] + 3) >> 2);
    }
    l = dig.d == DIR_DOWN ? DIG_TOP : 0;        /* (Where the rock begins) */
    if (dig.grade == G_BADLY && RK_POOR (rk) && dig.done > l) {
        dig.done -= dig.done - l > 4 ? 4 : dig.done - l;    /* (Poor rock: the roof come down on a spell gone badly,
                                                **   two feet of the hole in the rock filled again, HOUSE.md's) */
        dig.grade = DS_ROOF;
    }
    dig.done += made;
    p = at (dig.sn, dig.x, dig.y);              /* (A hidden door, dug at as the wall it seems: HOUSE.md's) */
    if (dig.d != DIR_DOWN && p && TILE (*p) == T_DOOR && (q = portal_at (cx_, cy_)) != 0) {
        st = q->state;
        if (st & PS_MAGIC) {
            dig.done = before;                  /* (Hidden by magic: it turns the tool, no mark made) */
            dig.found = 0x20;
        } else if (st & PS_HIDDEN && dig.done >= (q->mat == PM_WOOD ? 1 : q->mat == PM_IRONBOUND ? 2 : 4)) {
            dig.found = 0x10 | q->mat;
            change (dig.sn, dig.x, dig.y, st & ~PS_HIDDEN, q->parts | (who ? 0 : PP_KNOWN), PORTAL_STATE);   /* (Found
                                                **   for every one; the character's own handled, as a search's find:
                                                **   another part's, the last thing done) */
        }
    }
    hub_map (0);
    return dig.grade;
}
#pragma bss-name (pop)
#pragma static-locals (pop)

#pragma code-name (pop)
#pragma rodata-name (pop)

#pragma code-name (push, "SW_engage_test_CODE") /* (Part dig_spell's room, the rock's, 2026-10-31) */
#pragma rodata-name (push, "SW_engage_test_RODATA")

/* A link added to stratum sn's record (the world bank's: it in the window after), its index */
static unsigned char __fastcall__ add_link (unsigned char sn, unsigned char kind, unsigned char to, unsigned x,
    unsigned y)
{
    struct stratum* s;
    struct link* l;

    hub_map (WORLD_BANK);
    s = &WREC->strata[SLOT (sn)];
    if (s->nlinks >= NLINKS) {
        return 0xFF;
    }
    l = &s->link[s->nlinks];
    l->kind = kind;
    l->to = to;
    l->x = x;
    l->y = y;
    l->dug = 1;
    return s->nlinks++;
}

/* The shaft through (s_dig_on's, part dig_spell's, by start_dig (0xFE): its room, 2026-10-31): a way down, if the
** stratum below reaches under it */
static void shaft_through (void)
{
    struct stratum* b;
    struct link* q;
    unsigned char l, u, k;
    unsigned char* p;
    int z;

    stratum_in (sn_ + 1);
    b = &STRATUM (sn_ + 1);
    if (b->made && (dig.x - b->x0 >= b->w || dig.y - b->y0 >= b->h)) {
        hub_map (0);
        event (E_DIG, 0, E_DIG_W1 (D_SOLID, 0));
        return;
    }
    l = add_link (sn_, O_SHAFT_DOWN, sn_ + 1, dig.x, dig.y);
    if (l == 0xFF) {
        hub_map (0);
        event (E_DIG, 0, E_DIG_W1 (D_SOLID, 0));
        return;
    }
    sync_strata ();
    z = elev_at (sn_, dig.x, dig.y);
    change (sn_, dig.x, dig.y, T_DOWN, z, l);   /* (Its head) */
    if (!b->made) {
        grow_below (sn_);                       /* (Grown round it: a link up under each link down, this one's) */
        for (u = 0xFF, k = 0, q = b->link; k < b->nlinks; ++k, ++q) {
            if (q->x == dig.x && q->y == dig.y) {
                u = k;
            }
        }
    } else {
        u = add_link (sn_ + 1, O_SHAFT_UP, sn_, dig.x, dig.y);
        sync_strata ();
    }
    if (u != 0xFF) {                            /* (Its foot: a hole in the ceiling below, into what's there) */
        z = (p = at (sn_ + 1, dig.x, dig.y)) != 0 && T_PASS (*p) ? C->elev[cy_][cx_] : 0;
        change (sn_ + 1, dig.x, dig.y, T_UP, z, u);
    }
    hub_map (0);
    event (E_DIG, 0, E_DIG_W1 (D_THROUGH, 1));
    see (0);
}

/* A wall looked at, worded (wall_look's, part dig_spell's: its dig.rock, WK_* or the rock's RK_* | WK_NAMED): into the UI
** bank's trtext, told (E_VIEW's V_TRACED), as the floor's are (wtrword.c's) */
#pragma data-name (push, "SW_engage_test_RODATA")
static char wall_w[64] = "";
#pragma data-name (pop)
static void wall_words (void)
{
    static const char rocks[] = "shale\0flaky\0sandstone\0buff\0limestone\0pale grey\0slate\0blue-grey\0marble\0"
        "white\0granite\0speckled grey\0basalt\0black\0quartz\0white-veined\0ironstone\0rusty red\0copper ore\0"
        "green-stained";
    const char* r;
    unsigned char k = dig.rock, n = k & WK_NAMED;

    dig.rock = RK_NONE;
    strcpy (wall_w, k == WK_DARK ? "It's too dark to make out the wall." : k == WK_NONE ?
        "There's no wall near enough ahead to make out." : k == WK_DOOR ? "That's a door: shut, and no wall." :
        "The wall's masonry: dressed stone, set in mortar.");
    if (k < WK_DARK) {
        for (r = rocks, k &= ~WK_NAMED; --k; r += strlen (r) + 1) {   /* (Its name, then its looks) */
            r += strlen (r) + 1;
        }
        strcpy (wall_w, "The wall's the bare rock, ");
        strcat (wall_w, r + strlen (r) + 1);
        if (n) {
            strcat (wall_w, ": ");
            strcat (wall_w, r);
        }
        strcat (wall_w, ".");
    }
    hub_map (UI_BANK);
    strcpy (UIREC->trtext, wall_w);
    hub_map (0);
    event (E_VIEW, 0, V_TRACED);
}

void __fastcall__ s_start_dig (unsigned char d)
{
    unsigned char* p;
    unsigned char t, k;

    if (d >= 0xFC) {                            /* (Part dig_spell's, the room's: the shaft through, a wall's words; its square
                                                **   s_dig_on's here ()'s, the hub's header read: wall_look leaves its
                                                **   chunk's bank in the window) */
        if (d == 0xFE) {
            shaft_through ();
        } else {
            wall_words ();
        }
        return;
    }
    here ();
    if (d >= 8) {                               /* (A heading, the UI's: N, E, S, W 0 to 3, a diagonal 6 to 9) */
        d = (d & 1 ? 6 : 0) + (d - 8 >> 1);
    }
    dig.d = d;
    dig.done = 0;
    if (d == DIR_DOWN) {
        if (sn_ == 0xFE || sn_ + 1 >= MAXSTRATA && (hub_map (0), !HUB->savedir[0]) ||
            room_of (sn_, mx, my) == 0xFF) {    /* (Past the hub's strata's slots, none to put out without a folder) */
            hub_map (0);
            no_way (N_NO_DIG);                  /* (A shaft from a room's floor, and not from the deepest) */
            return;
        }
        dig.x = mx;
        dig.y = my;
        if (TILE (*at (sn_, mx, my)) != T_FLOOR) {  /* (On a stairway, a doorway: a plain floor beside it) */
            for (t = 0; t < 8; ++t) {
                if ((p = at (sn_, mx + head_x[t], my + head_y[t])) != 0 && TILE (*p) == T_FLOOR &&
                    room_of (sn_, mx + head_x[t], my + head_y[t]) != 0xFF) {
                    dig.x = mx + head_x[t];
                    dig.y = my + head_y[t];
                    break;
                }
            }
            if (t == 8) {
                hub_map (0);
                no_way (N_NO_DIG);
                return;
            }
            hub_map (0);
            HUB->pc.x = dig.x;                  /* (It steps aside to dig) */
            HUB->pc.y = dig.y;
        }
        dig.mat = C->mat[room_of (sn_, dig.x, dig.y)][MP_FLOOR];    /* (The room's floor: the maker's) */
        if (pc_dig (0)) {
            return;
        }
        if (!stratum_in (sn_ + 1)) {
            grow_below (sn_);                   /* (Grown now: the shaft goes down to its floors, if it reaches under) */
            mx = dig.x;
            my = dig.y;
        }
        dig.need = 2 * abs (STRATUM (sn_).datum - STRATUM (sn_ + 1).datum);
    } else {
        d = DIG_DIR (d);                        /* (A diagonal, 6 to 9: dir_x's 4 to 7) */
        dig.x = mx + dir_x[d];
        dig.y = my + dir_y[d];
        if ((k = room_of (sn_, mx, my)) == 0xFF) {  /* (A wall's room: its side's, or the far side's; in its chunk) */
            k = room_of (sn_, dig.x + dir_x[d], dig.y + dir_y[d]);
        }
        p = at (sn_, dig.x, dig.y);
        t = p ? TILE (*p) : T_PIT;
        if (t == T_DOOR || t == T_WINDOW) {     /* (A hidden door's as the wall it seems, HOUSE.md's: s_dig_on finds
                                                **   it; a portal in sight's no thing to dig: told what it is) */
            if (pc_dig (3)) {
                return;
            }
            t = T_WALL;
            at (sn_, dig.x, dig.y);
        }
        if (t != T_WALL && t != T_ROCK && t != T_RUBBLE && t != T_CUT) {
            hub_map (0);
            no_way (N_NO_DIG);
            return;
        }
        dig.need = t == T_WALL ? 4 : t == T_RUBBLE ? 4 : d >= 4 ? 14 : 10;  /* (A wall, two feet; a square of rock,
                                                **   five, corner to corner seven; rubble cleared, two) */
        dig.mat = t == T_RUBBLE ? MAT_SOIL : C->mat[t == T_WALL && k != 0xFF ? k : NROOMS][MP_WALL];   /* (Its
                                                **   room's walls, or the rock; rubble shifted as loose soil is,
                                                **   slice 4.10's) */
        if (pc_dig (0)) {
            return;
        }
    }
    if (rs_for (RF_DIGGERS)) {
        return;                                 /* (A digger's tool got out first, the world's steps, HOUSE.md's handy
                                                **   tools: its intent asked again, lw_m) */
    }
    if (rs_after_on) {
        act.trav = TRV_TOOL;                        /* (Put away, the pack on, as the dig's over: travel_on's) */
        act_plan (AK_TRAV);
    }
    dig.rock = RK_NONE;
    dig_kept (1);                               /* (Told, begun: on from where it was left, a hole begun before) */
    in_place (A_DIGGING, act_noise (0, AC_DIGBEGIN, HUB->pc.x, HUB->pc.y));   /* (Its first spell: the act table's
                                                **   digbegin, heard as it's begun, every actor's (the dig deed, one10's:
                                                **   unheard before, an actor's heard) */
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* The character's dig's own (part pc_dig's, overlay 22's, through its stub, HOUSE.md's digging, 2026-11-02).  0, a dig begun:
** nothing it has bites into dig.mat (the referee's RS_DIG_QUERY: no dice, no wear), or its best a chisel and no hammer,
** or an arm useless (the UI to word it, by what it carries): 1.  2, a spell's feet added (dig.done, the hub's
** pc_task.done as it was): into a hidden door (dig_spell's dig.found): found, 0x10 | its stuff; hidden by magic, 0x20;
** two spells running with nothing to show (the hub's foe a dig's count): asked, soft, 1.  3, a dig begun at a portal's
** square (dig.x, dig.y): 0 one hidden, as the wall it seems; else what it is, its kind plus 1 */
#pragma code-name (push, "SW_pc_dig_CODE")
#pragma rodata-name (push, "SW_pc_dig_RODATA")
unsigned char __fastcall__ on_pc (unsigned i);  /* (Part things's stub) */

/* A dig that won't begin, told why (E_DIG's w1): no time spent */
static void __fastcall__ dig_no (unsigned w)
{
    event (E_DIG, 0, w);
    HUB->pc.ready = HUB->now;
    HUB->pc_going = IDLE;
}


char dig_key[9];                                /* (The tool the referee chose, its key, the reach's to get out: the
                                                **   tool it'll use, not the first of them: part reach_more's; "" none) */
unsigned char __fastcall__ s_pc_dig (unsigned char w)
{
    struct req* r;
    struct portal* q;
    unsigned char n, st, pt, hm, sn;
    unsigned char* p;
    unsigned i = 0;

    hub_map (0);
    if (!w) {
        n = HUB->dig_kind;                      /* (The tool named, its key: a thing that's no tool the kind's name, a
                                                **   digger of none; none named, "": the best to hand) */
        HUB->dig_name[0] = 0;
        if (n) {
            hub_map (KIND_BANK);
            strcpy (dig_key, CATALOGUE[n].tool);
            hub_map (0);
            strcpy (HUB->dig_name, dig_key[0] ? dig_key : "-");
        }
        r = &HUB->slot[SLOT_WORLD];
        r->kind = RS_TEST;
        r->actor = 0;
        RS_TEST_PURPOSE (*r) = P_DIG;
        RS_TEST_MAT (*r) = dig.mat;
        RS_TEST_STEPS (*r) = RS_DIG_QUERY;
        strcpy (r->text, HUB->dig_name);
        r = hub_ask (SLOT_WORLD);
        n = RS_TEST_CANT (*r);
        r->state = REQ_FREE;
        st = 0;
        strcpy (HUB->dig_better, r->text + DIG_BETTER);    /* (A better one to hand than the one named: told once, as
                                                **   the dig's begun; the named one used, the user's, 2026-11-03) */
        strcpy (dig_key, r->text[0] == 'p' || r->text[0] == 's' || r->text[0] == 'c' || r->text[0] == 'm' ? r->text : "");
        if (r->text[0] == 'c' && !n) {          /* (A chisel: a hammer in the other hand, the user's, 2026-11-03: "hammer
                                                **   and chisel in each hand"; carried isn't enough) */
            n = HUB->pcsum.limbs & (LB_ARM_L | LB_ARM_R);
            pt = 0;
            while (!n && (i = items (i, IN_ACTOR | IN_ITEM, 0)) != 0) {
                if (on_pc (i)) {
                    hm = item_at (i)->flags & I_HELD;
                    sn = item_at (i)->kind;
                    if (sn == KI_HAMMER) {
                        pt |= hm ? 3 : 1;
                    } else if (sn == KI_CHISEL) {
                        pt |= hm ? 4 : 0;
                    } else if (hm && (item_at (i)->flags & I_LIT)) {
                        pt |= 8;
                    }
                }
            }
            if (!n && !(pt & 1)) {
                n = 1;                          /* (No hammer: got out with it, its hands made free: the user's, 2026-11-03) */
            }
        }
        hub_map (0);
        if (n) {
            evb = (dig.mat + 1) | st;
            dig_no (D_NO_TOOL << 8 | evb);
        } else if (HUB->dig_better[0] && !rs_live) {
            event (E_DIG, 0, E_DIG_W1 (D_BETTER, 0));    /* (Once: not each time it's asked again, a tool's steps done) */
        }
        return n;
    }
    if (w == 3) {
        p = at (HUB->pc.sn, dig.x, dig.y);
        q = p && TILE (*p) == T_DOOR ? portal_at (cx_, cy_) : 0;
        n = q ? (q->state & PS_HIDDEN ? 0 : q->kind + 1) : PK_WINDOW + 1;
        hub_map (0);
        if (n) {
            dig_no (D_PORTAL << 8 | n - 1);
        }
        return n;
    }
    if ((n = dig.found) & 0x10) {
        return n;                               /* (A hidden door dug into: found, dig_spell's, every actor's) */
    }
    st = HUB->pc_task.foe;                     /* (Spells running with nothing to show; 3, asked: once a dig) */
    if (dig.done != HUB->pc_task.done) {
        st = st == 3 ? 3 : 0;
    } else if (st < 3) {
        if (++st == 2) {
            st = 3;
            n |= 1;
        }
    }
    HUB->pc_task.foe = st;
    return n;
}
#pragma code-name (pop)
#pragma rodata-name (pop)


#pragma code-name (push, "SW_dig_spell_CODE")
#pragma rodata-name (push, "SW_dig_spell_RODATA")

/* A wall looked at (I_TRACE's TRC_WALL: part intent_more's, dig.rock 0xFF for it, the dig's part the rock's): the first wall
** or rock ahead, within six squares: masonry, or the bare rock, its kind and whether a miner's eye knows it (the
** referee's P_APPRAISE, AP_ROCK: Mining), dig.rock's (WK_*, or its RK_* | WK_NAMED) for part engage_test's words (start_dig
** 0xFC: wall_words) */
static void wall_look (void)
{
    unsigned char i, t = T_FLOOR, h = HUB->pc.face, k;
    unsigned x = mx, y = my, seed = (unsigned) HUB->seed;   /* (The hub's header in the window as it begins, as
                                                **   pc_face is read: at () puts a chunk's bank there after) */
    unsigned char* p = 0;
    const struct portal* q;

    hub_map (SIGHT_BANK);
    dig.rock = SIGHT->dark ? WK_DARK : WK_NONE;
    for (i = 0; dig.rock == WK_NONE && i < 6; ++i) {
        x += head_x[h];
        y += head_y[h];
        if (!(p = at (sn_, x, y)) || (t = TILE (*p)) == T_WALL || t == T_ROCK) {
            break;
        }
        if (t == T_DOOR && (q = portal_at (cx_, cy_)) != 0) {
            if (q->state & PS_HIDDEN) {
                t = T_WALL;
                break;
            }
            if (q->kind == PK_DOOR && !(q->state & PS_OPEN)) {
                dig.rock = WK_DOOR;             /* (A shut door: it says so, nothing told through it) */
            }
        }
    }
    if (dig.rock == WK_NONE && p && i < 6) {
        if ((k = room_of (sn_, mx, my)) == 0xFF) {
            k = room_of (sn_, x + head_x[h], y + head_y[h]);
        }
        at (sn_, x, y);
        dig.rock = WK_MASONRY;
        if (C->mat[t == T_WALL && k != 0xFF ? k : NROOMS][MP_WALL] != MAT_MASONRY) {
            ww1 = x ^ y;                        /* (The first answer kept for this wall, till the skill improves, as a
                                                **   thing appraised: the user's, 2026-11-03) */
            dig.rock = rock_kind (seed, -3 - elev_at (sn_, mx, my) - STRATUM (sn_).datum, x, y) |
                (G_OK (test_w (P_APPRAISE, AP_ROCK)) ? WK_NAMED : 0);
            ww1 = 0;
        }
    }
    start_dig (0xFC);
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* (Part dig_on's: a spell of digging done, the character's: part dig_spell's room, the one-path plan's digging, 2026-11-23) */
#pragma code-name (push, "SW_dig_on_CODE")
#pragma rodata-name (push, "SW_dig_on_RODATA")

/* A spell of digging begun, the character's: its time the act table's dig row, every actor's (the one-path plan's
** digging, 2026-11-23: SPELL before, wdig.c's own besides) */
static void spell (void)
{
    struct actq q;

    act_get (q, AC_DIG);
    in_place (A_DIGGING, q.r.time);
}

/* A spell of work done: its test, its noise, and on, or through (or a wall looked at: wall_look) */
/* A diagonal dig's corner, square x, y, cut (T_CUT) if it's rock or a wall: the way through walked corner to corner
** (chunk.c's slant) */
static void __fastcall__ cut_corner (unsigned x, unsigned y)
{
    unsigned char* p = at (sn_, x, y);

    if (p && (TILE (*p) == T_ROCK || TILE (*p) == T_WALL)) {
        change (sn_, x, y, T_CUT, C->elev[cy_][cx_], 0xFF);
    }
}

void s_dig_on (void)
{
    char name[sizeof HUB->ireq.name];
    signed char g;
    unsigned char l;
    int z;

    here ();
    dig.sn = sn_;                               /* (The digger's stratum and stand: the character's) */
    dig.sx = mx;
    dig.sy = my;
    g = dig_spell (0);                          /* (The spell, every actor's: the one-path plan's digging) */
    if (g == DS_CANT) {                         /* (Nothing it has will bite into it) */
        hub_map (0);
        evb = (dig.done < DIG_TOP ? dig.mat : MAT_STONE) + 1;
        event (E_DIG, 0, D_NO_TOOL << 8 | evb);   /* (What it's into) */
        return;
    }
    if (dig.wear) {                             /* (Its tool worn by the spell, the world's, as an actor's is (wdig.c's),
                                                **   not the UI's request after it (IO_WEAR's): one20d's, the one-path
                                                **   plan's step 11.  The UI's request's name kept round it: things.c's
                                                **   wear names the character's tool there) */
        hub_map (0);
        memcpy (name, HUB->ireq.name, sizeof name);
        wear (dig.key, dig.wear);
        hub_map (0);
        memcpy (HUB->ireq.name, name, sizeof name);
    }
    l = pc_dig (2);      /* (A hidden door come to, two spells with nothing to show: part pc_dig's) */
    hub_map (0);
    HUB->pc_task.done = dig.done;
    act_noise (0, DIG_ROW (g, l, dig.done >= dig.need), HUB->pc.x, HUB->pc.y);   /* (A spell's noise by its end, every
                                                **   actor's (work.h's DIG_ROW, one10's: a find, the way through, a roof
                                                **   come down, a spell; the dig row's for a find and the way through
                                                **   before, an actor's their own rows) */
    if (l & 0x10) {
        event (E_DIG, 0, E_DIG_W1 (D_FOUND, l & 3)); /* (Its facing dug off: the door behind it, a find) */
        see (0);
        return;
    }
    if (l & 0x20) {
        g = G_BADLY;                               /* (Hidden by magic: it turned the tool) */
    }
    if (dig.done < dig.need) {
        dig_kept (0);                           /* (The feet dug kept: stopped, it goes on from here) */
        event (E_DIG, 0, E_DIG_W1 (DIG_HOW (g),
            dig.need - dig.done > 510 ? 255 : (dig.need - dig.done + 1) / 2));
        if (l & 1) {
            event (E_DIG, 0, E_DIG_W1 (D_PORTAL, 0xFE));   /* (Asked after it, soft) */
        }
        if (g == DS_ROOF && dig.d != DIR_DOWN) {
            if ((z = roof_fall (0)) != 0) {     /* (A tunnel's roof come down on the digger too, every actor's (part
                                                **   harm's, step 7's: dodged, or a strike at its head); a shaft's
                                                **   sides fall into the hole below it) */
                busy (z);                       /* (Knocked senseless: its time out) */
            } else {
                hub_map (0);
                pc_hit = 0;                     /* (A knock the dig goes on through, unless it's knocked senseless:
                                                **   the roof's own spell, the house's; an actor's mind digs on) */
            }
        }
        spell ();
        if (l & 1) {
            pc_tired = TE_ASK_SHORT;
        }
        return;
    }
    if (dig.d != DIR_DOWN) {                    /* (Through: the square a passage, at the character's floor) */
        z = elev_at (sn_, mx, my);
        change (sn_, dig.x, dig.y, T_CORR, z, 0xFF);
        if (dig.d >= 6) {
            cut_corner (dig.x, my);             /* (A diagonal: its corners cut, the way walked corner to corner) */
            cut_corner (mx, dig.y);
        }
        hub_map (0);
        event (E_DIG, 0, E_DIG_W1 (D_THROUGH, 0));
        see (0);
        return;
    }
    start_dig (0xFE);                           /* (The shaft through: part engage_test's shaft_through, the room's) */
}

#pragma code-name (pop)
#pragma rodata-name (pop)

#pragma code-name (push, "SW_game_files_CODE")  /* (The room of its bank and its area) */
#pragma rodata-name (push, "SW_game_files_RODATA")

extern struct change rec;                       /* (store.c's: the record written, or found) */
unsigned char store_get (void);                 /* (Part game_files's, wfile.c's) */

/* The hole's record (DUG, a change record: its half-feet dug, the way it's dug), kept as a spell's done (begin 0); or
** (begin 1) looked up as the dig begins, on from where it was left if it's a hole begun before and dug the same way;
** and told (E_DIG: D_AGAIN and the feet to go, or D_BEGUN and its feet), its long task begun, its bar the part done
** (the hub's header in the window after); or (begin 2, a tunneller's: wdig.c's) the record rec's looked up, 1 found */
unsigned char __fastcall__ s_dig_kept (unsigned char begin)
{
    if (begin == 2) {
        return store_get ();
    }
    rec.sn = sn_;
    rec.x = dig.x;
    rec.y = dig.y;
    rec.tile = dig.done < 255 ? dig.done : 255;
    rec.elev = dig.d;
    rec.link = DUG;
    if (!begin) {
        store_put ();
        return 0;
    }
    if (store_get () && rec.elev == dig.d && rec.tile < dig.need) {
        dig.done = rec.tile;
    }
    hub_map (0);
    event (E_DIG, 0, dig.done ? E_DIG_W1 (D_AGAIN, dig.need - dig.done > 510 ? 255 : (dig.need - dig.done + 1) / 2) :
        E_DIG_W1 (D_BEGUN, dig.need > 510 ? 255 : dig.need / 2));     /* (Told in feet: to go, or of it) */
    task (LT_DIG, dig.need);
    HUB->pc_task.done = dig.done;
    return 0;
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ---- Doors (DUNGEON.md: portals), and the other portals (portcullises, windows, arrow slits) and the traps: the one
** the character faces walked up to, and worked (work.h's parts: opened, closed, a lock picked, forced; raised,
** lowered; broken, climbed through; a trap disarmed, a search), its changes kept (store.c's) */

static unsigned px_, py_;                       /* (The door's square, in the frame) */
static unsigned char pd_;                       /* (The way from where the character stands to it) */
static unsigned char want_;                     /* (What's to be worked, I_PORTAL's b: PW_*) */
                                                /* (barw_: a bar to set in a door's brackets, I_PORTAL's x[0]: its width;
                                                **   a door broken, 1 its striker a soft thing, door_work's;
                                                **   1, a search's quietly) */
#define WANTED(t)       ((TILE (t) == T_DOOR && want_ != PW_WINDOW) || (TILE (t) == T_WINDOW && want_ != PW_DOOR))

#pragma code-name (push, "SW_door_work_CODE")   /* (The main RAM's room) */
#pragma rodata-name (push, "SW_door_work_RODATA")

/* The door the character faces, walked up to (its time), its square in px_, py_: the door's record (in the window),
** or NULL */
static struct portal* __fastcall__ door_ahead (unsigned long* tt)
{
    unsigned char r, k, d, face = HUB->pc.face, bx = 0, by = 0, wx, wy, bd = 0;
    unsigned long t, bt = 0xFFFFFFFFUL;
    unsigned ox, oy;
    unsigned char* p;

    here ();
    paced ();
    *tt = 0;
    dens_where ();                              /* (Walked up to round the denizens) */
    cut = 0;
    if ((r = room_of (sn_, mx, my)) == 0xFF) {  /* (A passage: a door beside it, the way it faces first) */
        for (k = 0; k < 4; ++k) {
            d = (k + (face >> 1)) & 3;
            if ((p = at (sn_, mx + dir_x[d], my + dir_y[d])) != 0 && WANTED (*p) &&
                !TARGET (mx + dir_x[d], my + dir_y[d]) &&
                !(portal_at (cx_, cy_) && (portal_at (cx_, cy_)->state & PS_HIDDEN))) {
                px_ = mx + dir_x[d];
                py_ = my + dir_y[d];
                pd_ = d;
                at (sn_, px_, py_);
                return portal_at (cx_, cy_);
            }
        }
        return 0;
    }
    rx0 = ox = mx - cx_;
    ry0 = oy = my - cy_;
    wx = cx_;
    wy = cy_;
    ways (r, wx, wy);
    for (k = 0; k < 4; ++k) {                   /* (Its room's doors that way: the quickest to walk up to) */
        for (d = 0; wall_tile (&C->room[r], k, d); ++d) {
            if (!WANTED (C->tile[wall_y][wall_x]) || (tgx ? TARGET (ox + wall_x, oy + wall_y) :
                bearing ((int) wall_x - wx, (int) wall_y - wy) != face && k != (face >> 1)) ||
                (portal_at (wall_x, wall_y) && (portal_at (wall_x, wall_y)->state & PS_HIDDEN))) {
                continue;
            }
            if ((t = way (wall_x - dir_x[k], wall_y - dir_y[k])) < bt) {
                bt = t;
                bx = wall_x;
                by = wall_y;
                bd = k;
            }
        }
    }
    if (bt == 0xFFFFFFFFUL) {
        return 0;
    }
    way (bx - dir_x[bd], by - dir_y[bd]);   /* (Its way again: a trap on it?) */
    *tt = bt;
    px_ = ox + bx;
    py_ = oy + by;
    pd_ = bd;
    mx = px_ - dir_x[bd];                       /* (Up to it: the room's square before it) */
    my = py_ - dir_y[bd];
    at (sn_, px_, py_);
    return portal_at (cx_, cy_);
}

#pragma code-name (pop)
#pragma rodata-name (pop)

unsigned char srch_p = P_SEARCH;                /* (A search's test, work's: a knock's by ear, P_NOTICE_SOUND; wtrap.c's) */

/* ==== Part work_done: the work done and what came of it (work, worked: a command's, its own part, the main RAM's room for
** the hands and limbs, slice 4.1b) */
#pragma code-name (push, "SW_work_done_CODE")
#pragma rodata-name (push, "SW_work_done_RODATA")

/* What (PA_*, or W_STEP) worked at x, y (or about the character, NO_SQ) from where the character stands (mx, my), d
** the way from there to it, by the part whose work it is (a command's all one part's: a door's, its shutters', a
** bar's the doors'; any portal's blows the blows'; a portcullis's, a window's the portals'; a trap's, a search's the
** traps'): 1 if there was nothing there to work.  The one door deed's, every actor's (the one-path plan's step 3,
** 2026-11-27): d | WK_DEN body bd's (from its square, wk.link its caller's), else the character's; wk.plan its caller's
** (begun, or done); a battering's next blow (PA_BREAK, wk.plan 0) its slot's carry in wk (n, was, hb, hw: its
** caller's, taken back after), the door as it is now, given way told at once; no door there (or hidden), 1 */
unsigned char __fastcall__ s_work (unsigned char what, unsigned x, unsigned y, unsigned char d)
{
    struct portal* p;
    unsigned char k, shut;

    if ((d & WK_DEN) && what != PA_SEARCH) {   /* (A search's d its form, SF_KNOCK its high bit: the character's) */
        d &= ~WK_DEN;
        wk.who = bk + 1;                        /* (Body bd's: wport.c's den_portal, its bar its own, den_bar's) */
        wk.sn = bd.sn;
        wk.fx = bd.x;
        wk.fy = bd.y;
    } else {
        wk.who = 0;
        wk.sn = sn_;
        wk.fx = mx;
        wk.fy = my;
        wk.link = barw_;                        /* (PA_BAR's: the bar to hand, its width; 0 none) */
    }
    wk.pd = d;
    srch_p = d & SF_KNOCK ? P_NOTICE_SOUND : P_SEARCH;  /* (A search's test: a wall knocked along by ear, 2026-11-10) */
    wk.px = x;
    wk.py = y;
    wk.tt = 0;
    wk.climb = 0;
    wk.res = 0;
    wk.task = 0;
    wk.ask = 0;
    wk.out = 0;                                 /* (No outcome yet: an opening sets none, wk.open its) */
    wk.open = 0;                                /* (No opening held: a timed work's begun shows nothing) */
    if (x == NO_SQ || what == W_STEP || what == PA_SEARCH || what == PA_DISARM || what == PA_CHECK) {
        wk.what = what;
        what == PA_SEARCH ? tsearch () : traps ();  /* (A search: part tsearch's, 2026-11-23) */
    } else {
        if (!at (wk.sn, x, y) || (p = portal_at (cx_, cy_)) == 0 || (p->state & PS_HIDDEN)) {
            hub_map (0);
            return 1;                           /* (No door there that it knows to work: nothing done, no time, every
                                                **   actor's, Ti1) */
        }
        k = p->kind;
        shut = (p->parts & PP_SHUTTERS) && !(p->state & PS_OPEN);
        if (what == PA_BEND && k != PK_PORTCULLIS) {
            what = PA_FORCE;                    /* (A window's bars bent, a door: forced) */
        }
        wk.what = what;
        if (what == PA_BREAK || (k != PK_DOOR && k != PK_PORTCULLIS && what == PA_FORCE && !shut &&
            !(p->parts & PP_BARS))) {
            if (wk.plan) {
                wk.hb = 0;                      /* (Begun: unhurt; a next blow, its striker's hurt its carry's) */
                wk.hw = 0;
            }
            blows ();                           /* (Broken; a window forced, nothing shut or barred: its glass) */
            hub_map (0);
            return wk.res;
        }
        wk.hb = 0;
        wk.hw = 0;
        if (k == PK_DOOR || what == PA_BAR || (k != PK_PORTCULLIS && (what <= PA_UNLOCK || what >= PA_PICK || (what == PA_FORCE &&
            shut)))) {
            doors ();                           /* (A door's; a window's shutters, as a door's) */
        } else {
            portals ();
        }
    }
    hub_map (0);
    return wk.res;
}

/* What came of it (the work's): the character where it says, busy t more and the time it took; or in a pit,
** climbing out to there */
void __fastcall__ s_worked (unsigned long t)
{
    hub_map (0);
    t += wk.tt > 60000UL ? 60000U : (unsigned) wk.tt;
    HUB->pc.x = wk.fx;
    HUB->pc.y = wk.fy;
    if (wk.climb) {
        cl.up = 3;                              /* (A pit's: a slip ends it, D13's) */
        cl.need = wk.climb;
        cl.done = 0;
        cl.x = wk.fx;
        cl.y = wk.fy;
        HUB->pc.x = tx_;                        /* (At the pit's foot) */
        HUB->pc.y = ty_;
        event (E_CLIMB, 0, E_CLIMB_W1 (K_BEGUN, cl.need));
        climb_round ();
        t += t ? ROUND_T : 0;
    }
    if (t) {
        busy (t);
    }
    t = wk.res;
    see (0);
    if (wk.open) {
        revealed ();                            /* (An opening told, with what the look found beyond it: part door_work's) */
    }
    if (t) {
        event (E_ARRIVE, 0, A_CLIMBED);         /* (Through a window: somewhere new) */
    }
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* A search's end (the long task's: its time done, or stopped): the walls about it searched, the nearest first as far
** as its time went (HOUSE.md: a search cut short covers the part done, wtrap.c's), told (E_PORTAL: the UI's things'
** search after it, as far); 0, done */
unsigned char srch_form;                        /* (Its form, SF_*, | SF_TOUCH, | the wall's heading times 16: the
                                                **   things' search's too, things.c's) */
#pragma code-name (push, "SW_intent_more_CODE") /* (Overlay 15's room, 2026-11-02; part work_done's till then) */
#pragma rodata-name (push, "SW_intent_more_RODATA")
unsigned char s_searched (void)
{
    if (act.srch == 2) {
        return room_on (0);                     /* (A room searched whole: part room_search's, stop by stop) */
    }
    act.srch = 0;
    here ();
    work (PA_SEARCH, NO_SQ, NO_SQ, srch_form);
    wk.tt = 0;                                  /* (Its minute spent already, the long task's) */
    worked (0);
    hid_op (HO_SEARCH);                         /* (One hidden, found by it: part hide_self's) */
    return act.work ? work_done () : 0;            /* (A pack off to search it: back on, the reach's) */
}
#pragma code-name (pop)
#pragma rodata-name (pop)
unsigned char searched (void);

/* ---- The timed work (HOUSE.md's long tasks, the user's, 2026-10-22: "it would be better if the first half ... comes
** out first, followed by, as the task timer expires, the second part"): work that spends time and whose outcome is a
** test, or comes of the work (a trap's mechanism made out, a trap disarmed, a lock picked, a door forced, a
** portcullis heaved up or wound up, bars bent, a pane worked free, a window climbed through; the traces read, a track
** or a smell), begun by its part with no test made (wk.plan) and a long task of its kind (LT_*: its first words at
** once, TE_BEGUN, its bar its time), done as its time's up (work_done: the test made then, the world changed then,
** its outcome told then), or stopped first (act.cut: no outcome, the stop told).  The things' own (a chest's lock, a
** light filled) the UI's (I_WAIT's kind) */
#define LW_TRACE        0xFF                    /* (act.work's, what's to be done at its end: PA_*, LW_TRACE, LW_HIDE,
                                                **   LW_REACH; 0 none) */
#define LW_HIDE         0xFD                    /* (Hiding oneself: part hide_self's) */
#define LW_LID          0xFB                    /* (A lock's timed work on the character's robbery's way: lid_begun's) */
#define LW_TEND         0xFA                    /* (A wound bound, the character's (lid_begun's LT_TEND): its end part
                                                **   feed's, every tender's, one18b's) */
#define LW_DIVE         0xF9                    /* (A dive's minute under, a prayer's hour (I_WAIT's WA_DIVE, WA_PRAY, the
                                                **   UI's "dive", "pray"): their ends the world's, one20's (step 11; the UI's
                                                **   command kept and carried out again before, main.c's reach 3 and 4) */
#define LW_PRAY         0xF8
static unsigned char bat_hb, bat_f;             /* (A battering's carry, the character's slot's, as an actor's is its dtask's:
                                                **   the striker's worst hurt; its E_OUT, E_STOPPED (their high byte's),
                                                **   BAT_MARKED a mark made: s_batter_on's, the one door deed's) */
#define BAT_MARKED      0x01
static unsigned char lw_d;                      /* (Its portal's way from the character, its square: NO_SQ, about it; */
unsigned lw_x, lw_y;                            /*   a trace's I_TRACE w1 and w2; things.c's rs_old, rs_down) */
struct msg lw_m;                                /* (A trace's; an intent kept through the reach's steps, things.c's) */
unsigned char kst;                              /* (The UI's request kept, its end's state: things.h's KS_*) */
unsigned char dkeep_n;                          /* (A game carried on's actors' long tasks kept, the UI bank's dkept: wgame.c's
                                                **   world_back, wlimbs.c's den_enter) */

/* A door (or a portcullis, a window, a slit) the character faces worked, walked up to first; or about it: a search,
** a trap in reach disarmed (else the door ahead's) (part door_work's); broken with a soft thing (the world's fstrike, the
** house's: rshouse.h's), one attempt, no harm, a blow's time, told (barw_ 1, wblow.c's: the user's, 2026-10-22) */
#pragma code-name (push, "SW_door_work_CODE")
#pragma rodata-name (push, "SW_door_work_RODATA")

/* The timed work (or a battering) begun: its long task of kind k (the time the character's busy for, its length), its
** thing's words (what: the long task's), its first words told; its end what x, y, d say (act.work's).  Part door_work's (the main
** RAM's room, 2026-11-02: a trace's its own, part intent_more's) */
static void __fastcall__ begun (unsigned char k, unsigned char what)
{
    task (k, k == LT_BATTER ? BLOWS : went);
    HUB->pc_task.what = what;
    if (k == LT_BATTER) {
        HUB->pc_task.foe = SK_KIND (fstrike);   /* (A battering's thing named, its kind: the UI's words, step 12's) */
    }
    act.cut = 0;
    evb = what;
    event (E_TASK, 0, E_TASK_W1 (TE_BEGUN, k));
}

/* A lock's timed work on the character's robbery's way (wfight.c's pry_begun: the lid deed's wk.task, lt, its time t,
** its noise made) begun as its long task, its slot's (Ti2, one system for every actor: a robber's its dtask, DT_LID):
** done as its time's up (work_done's LW_LID: its robbery of body bd again, its first lock's test made then), broken
** off by a blow (act.cut, B3).  how its robbery's (PR_QUIET a filch); body bd the one it robs (one7's, 2026-11-28) */
void __fastcall__ s_lid_begun (unsigned char lt, unsigned t, unsigned char how)
{
    busy (t);
    act.work = lt == LT_TEND ? LW_TEND : LW_LID;    /* (Or a wound bound, the character's: wfeed.c's, every tender's, its
                                                **   first words told already, the referee's: one18b's) */
    act_plan (AK_WORK);
    lw_x = bk;
    lw_y = how;                                 /* (Its PR_*: picked or forced, quiet) */
    if (lt == LT_TEND) {
        if (ST_HID (HUB->pc.state)) {
            hid_op (HO_END | HW_OUT);           /* (A timed work: out of hiding, as the UI's I_WAIT's was) */
        }
        task (LT_TEND, t);
        HUB->pc_task.what = 0x80;
        act.cut = 0;
        return;
    }
    begun (lt, 0);
}

/* What a thing swung does (rshouse.h's HOUSE_SWING, the house's: part door_work's own) */
static unsigned char __fastcall__ door_swing (const struct kind* k)
{
    return HOUSE_SWING (k);
}

void __fastcall__ s_door_work (unsigned char what)
{
    struct actq aq;
    unsigned long t;
    unsigned char p;

    hub_map (0);
    if (what == PA_BREAK && SK_IS_KIND (p = fstrike)) {
        hub_map (KIND_BANK);
        barw_ = door_swing (CATALOGUE + SK_KIND (p)) == IM_SOFT;
        hub_map (0);
    }
    here ();
    if (what == PA_SEARCH) {                    /* (A long task: a minute's, what it finds told as it ends; a search for
                                                **   a thing, till it's found, I_PORTAL's w1: its form the UI's, by touch
                                                **   in the dark) */
        if (want_ == SF_ROOM) {
            room_on (1);                        /* (The whole room: part room_search's) */
            return;
        }
        srch_form = want_ | (dark () ? SF_TOUCH : 0);
        if ((srch_form & (7 | SF_TOUCH)) == (SF_WALL | SF_TOUCH) && (unsigned char) (ahead (srch_form >> 4 & 7) - FA_WALL) >
            FA_BARS - FA_WALL) {
            hub_map (0);
            event (E_BEAT, 0, WB_FELT);         /* (By touch, no wall within reach that way: told, no search) */
            HUB->pc.ready = HUB->now;
            return;
        }
        act_get (aq, AC_SEARCH);                /* (Its minute the act table's, every actor's: wsearch.c's) */
        t = tgx ? tgx : aq.r.time;
        task (LT_SEARCH, t);
        busy (t);
        act.srch = 1;
        act_plan (AK_SRCH);
        return;
    }
    wk.plan = what == PA_DISARM;                /* (Its test, if it's timed work, at its end: work_done's) */
    if (wk.plan && (p = work (what, NO_SQ, NO_SQ, 0), wk.plan = 0, !p)) {
        worked (0);
        if (wk.task) {                          /* (A trap in reach: its mechanism made out, or disarmed) */
            act.work = what;
            act_plan (AK_WORK);
            lw_x = NO_SQ;
            begun (wk.task, 0);
        }
        return;
    }
    if (!door_ahead (&t)) {
        hub_map (0);
        event (what == PA_DISARM ? E_TRAP : E_PORTAL, 0, what == PA_DISARM ? TO_NONE << 8 : want_ == PW_WINDOW ?
            E_PORTAL_W1 (PK_WINDOW, 0, PO_NONE) : E_PORTAL_W1 (PK_DOOR, 0, PO_NONE));
        HUB->pc.ready = HUB->now;
        return;
    }
    if (cut) {
        on_way ();                              /* (A trap on its way up to it) */
        return;
    }
    wk.plan = 1;
    work (what, px_, py_, pd_);
    wk.plan = 0;
    HUB->pc.face = H_OF (pd_);
    worked (t);
    p = wk.pq.kind + 1;                         /* (Its words: a door's, a portcullis's, a window's) */
    if (wk.what == W_BLOW) {
        lw_x = px_;                             /* (Its door, as a timed work's: each blow's, s_batter_on's) */
        lw_y = py_;
        lw_d = pd_;
        bat_hb = bat_f = 0;                     /* (Its slot's carry: no blow yet, no mark, unhurt) */
        begun (LT_BATTER,p | (SK_IS_KIND (fstrike) ? SK_WITH : fstrike << 4));    /* (Battering: a long
                                                **   task, a blow at a time as it's free, its first words at once, the
                                                **   user's: the striker's, a part of it or the thing named) */
    } else if (wk.task) {
        if ((wk.task == LT_PICK || wk.task == LT_KEY) && rs_for (wk.task == LT_KEY ? RF_DOORKEY : RF_PICKS)) {
            return;                             /* (The lockpicks, the door's key, got out first, the world's steps: lw_m
                                                **   again) */
        }
        hub_map (0);
        busy (HUB->pc.ready - HUB->now);        /* (Got out in a lump, their reach (pextra) spent with the work that
                                                **   uses them, every actor's (B5, Ti1: owed the next command before,
                                                **   dq0pardoor's forcing; wport.c's an actor's, one8's) */
        act.work = what ? what : PA_RAISE;         /* (The timed work: done as its time's up, work_done; a portcullis
                                                **   opened, PA_OPEN, 0, act.work's none: raised, its only timed
                                                **   opening, wwin.c's, 2026-11-14) */
        act_plan (AK_WORK);
        lw_x = px_;
        lw_y = py_;
        lw_d = pd_;
        begun (wk.task, what == PA_DISARM ? 0 : p);
    }
}

/* An opening the character's made told (wk's open, its PO_*: a door opened, unbarred, forced, broken down; a window's
** shutters opened, burst, smashed; a portcullis raised), with what the look after it shows beyond it (the user's,
** 2026-10-22: "You open the door, revealing a dark corridor ..."; the look one way's words, dq0p's way_seen, the
** model): from the portal's square on, the way from the character through it, along the squares the eye sees past
** (no rock, no wall, no shut door), straight on through the dark, round a bend only where it sees the square, as far
** as a look one way reaches; how far it sees (the last square it sees now, T_VIS); the first square of a room but the
** character's own ends it, the room's kind and its light noted.  E_PORTAL, the opening's | PO_SHOWS: a what (WB_*) |
** 4 lit, b the room's kind, w2 the squares seen (part revealed's, its own: the main RAM's room) */
#pragma code-name (push, "SW_revealed_CODE")
#pragma rodata-name (push, "SW_revealed_RODATA")
#pragma static-locals (push, on)
#pragma bss-name (push, "SW_revealed_RODATA")   /* (Its locals its part's own: no part swapped in while it runs;
                                                **   the main RAM's room, 2026-11-18) */
void s_revealed (void)
{
    struct portal* o;
    struct room* q;
    unsigned char* p;
    unsigned x = px_, y = py_, rx, ry;
    unsigned char d = pd_, n = 0, k, w, r, what = WB_DARK, dist = 0, kind = 0, lit = 0;

    hub_map (0);
    rx = HUB->pc.x;                             /* (The character's room: its floor's first square) */
    ry = HUB->pc.y;
    if ((r = room_of (sn_, rx, ry)) != 0xFF) {
        q = &C->room[r];
        rx = rx - cx_ + q->x;
        ry = ry - cy_ + q->y;
    } else {
        rx = ry = 0xFFFF;
    }
    while (n < 31) {
        for (k = 0, w = 0xFF; k < 4; ++k) {     /* (Straight on, else the first way seen that isn't back) */
            if (k != ((d + 2) & 3) && (w == 0xFF || k == d) && (p = at (sn_, x + dir_x[k], y + dir_y[k])) != 0 &&
                T_CLEAR (*p) && !((TILE (*p) == T_DOOR || TILE (*p) == T_WINDOW) && (o = portal_at (cx_, cy_)) != 0 &&
                !(o->state & PS_OPEN) && o->kind != PK_PORTCULLIS) && (k == d || (*p & T_VIS))) {
                w = k;
            }
        }
        if (w == 0xFF) {
            break;
        }
        x += dir_x[d = w];
        y += dir_y[d];
        ++n;
        if (!(*at (sn_, x, y) & T_VIS)) {
            continue;                           /* (Dark: on, as the eye goes) */
        }
        dist = n;
        what = WB_PASSAGE;
        if ((r = room_of (sn_, x, y)) != 0xFF) {
            q = &C->room[r];
            if (x - cx_ + q->x != rx || y - cy_ + q->y != ry) {    /* (Not the character's own) */
                what = WB_ROOM;
                kind = q->kind;
                lit = (q->flags & R_LIT) != 0;
                break;
            }
        }
    }
    hub_map (0);
    wk.m.kind = E_PORTAL;
    wk.m.who = 0;
    wk.m.a = what | lit << 2;
    wk.m.b = kind;
    wk.m.w1 = (unsigned) wk.open << 8 | wk.pq.kind | (wk.pq.parts & PP_SKY ? 0 : PO_SHOWS);   /* (A window on the surface: its sky
                                                **   told by part time_believed's, as it's reckoned) */
    wk.m.w2 = dist;
    wk.m.t = HUB->now;
    hub_event (&wk.m);
    wk.open = 0;
}
#pragma bss-name (pop)
#pragma static-locals (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

/* The timed work's end, its time up (the main loop's, as the character's free, act.work's): its test made and its
** outcome told now, what it changes changed now (the work's part again, wk.plan 0: no time more but what came of it,
** a trap's gas); the traces read now; stopped first (act.cut), nothing.  The long task over: 2 while it's busy still,
** 0 once it's free */
unsigned char s_work_done (void)
{
    struct msg m;                               /* (A trace's: on the C stack, the main RAM's room) */
    struct req* r;
    char d[20];                                 /* (A prayer's deity's name: on the C stack too) */
    signed char g;
    unsigned char w = act.work;

    act.work = 0;
    if (w == LW_REACH) {
        if ((w = reach_do (RO_END)) == 4) {     /* (A step of the reach, things.c's part room_tests; the UI's handling
                                                **   owed: asked again by the world, as it's free, LW_ASK; the steps
                                                **   stopped, IO_CUT's, none) */
            if (kst & KS_CUT) {
                kst = 0;
                return 0;
            }
            kst = KS_ARMED;
            if (!den_saw) {
                return ask_kept ();             /* (Told the UI with the step's own words, as it was told it was free) */
            }
            act.work = LW_ASK;                  /* (The senses' look of what's changed first, the main loop's) */
            act_plan (AK_WORK);
            return 2;
        }
        if (w != 3) {
            return w;
        }
        intent_more (&lw_m);                    /* (Its tool got out: the dig, the lock, asked again) */
        return 2;
    }
    if (w == LW_ASK) {
        return ask_kept ();                     /* (The UI's request kept, its end come: part reach_do's) */
    }
    if (act.cut) {
        goto last;                              /* (Stopped first: no outcome, the stop told) */
    }
    here ();
    HUB->pc_task.kind = LT_NONE;
    if (w == LW_HIDE) {
        hid_op (HO_DONE);                       /* (Hidden: part hide_self's) */
        return 0;
    }
    if (w == LW_LID) {
        rob_on ((unsigned char) lw_x, (unsigned char) lw_y);   /* (A lock's work on its robbery's way done: its
                                                **   robbery again, wthings.c's) */
        return 0;
    }
    if (w == LW_DIVE) {                         /* (A dive's minute up, its timed work the world's (one20's, step 11;
                                                **   hmove.c's reach 4 before): it strikes out for the surface (under
                                                **   still; else it treads water), told, and treads a few moments, the
                                                **   swim's test a tread's (WA_TREAD), as an intent the UI sent) */
        hub_map (WORLD_BANK);
        w = WREC->dwater[0].under;              /* (Under still: its water the world's, by who) */
        hub_map (0);
        event (E_BEAT, 0, WB_SURFACE | (w ? 0x100 : 0));
        m.kind = I_WAIT;
        m.who = 0;
        m.a = WA_TREAD;
        m.w1 = 50;
        m.w2 = I_WAIT_W2 (0, 0, 1);
        was_busy = tin = 1;
        lsq = HUB->cq.seq;
        intent (&m);
        return 2;
    }
    if (w == LW_PRAY) {                         /* (A prayer's hour up, its timed work the world's (one20's, step 11;
                                                **   hself.c's reach 4 before): the deity it worships (the referee's
                                                **   RS_DESCRIBE RD_DEITY, its name the UI bank's things_text: "" none),
                                                **   and to one, its Ritual test (P_RITUAL, the character's slot, as the
                                                **   UI asked it); told (E_TASK TE_PRAYED, b 0 no deity, else 1-4 by the
                                                **   grade, CF ... CS: said.txt's words), no other effect (the user's) */
        r = &HUB->slot[SLOT_UI];
        r->kind = RS_DESCRIBE;
        r->actor = 0;
        r->a = 0;
        r->b = RD_DEITY;
        r->steps = 0;
        r = hub_ask (SLOT_UI);
        memcpy (d, r->text, sizeof d - 1);
        d[sizeof d - 1] = 0;
        r->state = REQ_FREE;
        evb = 0;
        if (*d) {
            g = act_test (0, P_RITUAL, 0);
            evb = g == G_BADLY ? 1 : g == G_FAIL ? 2 : g == G_PASS ? 3 : 4;
        }
        hub_map (UI_BANK);
        memcpy (UIREC->things_text, d, sizeof d);
        hub_map (0);
        event (E_TASK, 0, E_TASK_W1 (TE_PRAYED, LT_WAIT));
        return 0;
    }
    if (w == LW_TEND) {
        m.kind = I_TEND;                        /* (A wound bound: its end, the referee's roll, part feed's, every
                                                **   tender's; a bleeder's tourniquet tried again, busy still: one18b's) */
        m.who = 0;
        I_TEND_TN (m) = TG_END;
        feed_act (&m);
        return act.work ? 2 : 0;
    }
    if (w == LW_TRACE) {
        I_TRACE_FORM (m) = lw_x;
        I_TRACE_TENTHS (m) = lw_y;
        tr_flush (0);
        traced (&m);                            /* (Its time spent already: the reading now) */
        return 0;
    }
    work (w, lw_x, lw_y, lw_d);
    w = wk.tt != 0;
    worked (0);
    if (!rs_after_on) {
        return w << 1;
    }
last:
    if (rs_after_on) {
        act.work = LW_REACH;                       /* (A tool's use over: put away, the pack back on: things.c's) */
        act_plan (AK_WORK);
        return 2;
    }
    return 0;
}

/* A battering's next blow as the character's free (the main loop's, while its long task's LT_BATTER: part blows's
** blows), the character busy its time; or, done, what came of the blows told and seen, the long task over, and the
** character busy for the time a trap it set off took: 2 while it's busy, 0 once it's free */
unsigned char s_batter_on (void)
{
    unsigned char k;

    hub_map (0);
    wk.n = (unsigned char) HUB->pc_task.done;   /* (Its slot's carry put in, the door as it is now: the one door deed's
                                                **   next blow, an actor's as the character's, s_work's; the work kept
                                                **   round another's before, wport.c's, the one-path plan's step 3) */
    wk.was = bat_f & BAT_MARKED ? 0xFF : 0;
    wk.hb = bat_hb;
    wk.hw = (unsigned) (bat_f & ~BAT_MARKED) << 8;
    wk.plan = 0;
    barw_ = 0;
    here ();
    work (PA_BREAK, lw_x, lw_y, lw_d);
    hub_map (0);
    k = wk.n != (unsigned char) HUB->pc_task.done;  /* (A blow struck) */
    HUB->pc_task.done = wk.n;
    bat_hb = wk.hb;
    bat_f = (unsigned char) (wk.hw >> 8) | ((wk.pq.harm >> wk.hs & wk.hm) != wk.was ? BAT_MARKED : 0);
    if (k) {                                    /* (A blow struck: strenuous work, HOUSE.md's tiring; a fatigue level
                                                **   more asked of if more are to come; a bare part's blow stopped
                                                **   short of hurting it asked of first, once a door) */
        exert (GA_WORK, BLOW_T);
        pc_tired = wk.what != W_BLOW ? 0 : wk.ask ? TE_ASK_SHORT : wres ? TE_ASK_TIRED : 0;
        wk.ask = 0;
    }
    if (wk.what != W_BLOW) {                    /* (Done: given way at its blow, told at once, every actor's; or given up) */
        HUB->pc_task.kind = LT_NONE;
        see (0);
        if (wk.open) {
            revealed ();                        /* (Broken down: told with what it shows beyond, part revealed's) */
        }
    }
    if (!wk.tt) {
        return 0;
    }
    busy (wk.tt);
    return 2;
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* On the trap on its way (A_STOPPED): set off (wtrap.c's).  Part look_more's (the main RAM's room, 2026-10-31) */
#pragma code-name (push, "SW_look_more_CODE")
#pragma rodata-name (push, "SW_look_more_RODATA")
void s_stopped (void)
{
    mx = fx_;
    my = fy_;
    work (W_STEP, tx_, ty_, 0);
    worked (0);
}
#pragma code-name (pop)
#pragma rodata-name (pop)


/* The character's long task as the clock goes: its part done, if it's a wait; its work, if there's any (part long_task's:
** a walk's next square come, a blow or a wound to see to).  Its next step gives way to a line entered since it began
** till the line's command is given (the hub's ui_keys, Enter to the line taken, and ui_giving), at the real paces,
** ui_first's quarter second at most: its step done, the line answered, then on (dq0hold's, 2026-11-06); not a blow */
unsigned char tin, lsq;                         /* (The line in hand's intent taken by the world: its own task, never
                                                **   held for it; the parser's seq it was taken at: main's, each pass) */
/* The character's long task held for a line typed since it began (the one give-way, ui_first's: its command in hand
** at the real paces, GW_CMD ticks at most), till the world takes the line's intent (tin: then its own, never held;
** from its Enter, its seq posted some 50,000 cycles after, so not told by the seq alone):
** a walk's next square, and a fight's, a battering's or a queued task's next as the character's free (fight_on's
** blow beside a command typed mid-fight: 837,757 cycles to its first letter at the menacing pace, gw1's dq0letdens;
** gw2, 2026-11-19).  At the turns pace (Ti4's), a long task under way, while a line's command is being given (ui_giving)
** or an intent of the UI's is in the ring not taken yet: the line first, its intents at the next pass's top.  turns_run
** let them by (0: the intent taken first, at once), and the pass went on to its next blow, fight_on's, before the stop
** of a line typed in the quiet after the venom's words was taken, the world's pass come to its turn after the intent was
** posted as the denizens' intents were carried out: dq0lockquiet's -R 4 at 37 and 91 bytes of filler, hold's,
** 2026-12-14.  So too its own work planned (act.work: a reach's next step, as the UI gives what came of the last, its
** command carried out again, task.c's go_ok: the search begun, the pack on after it, stephold's, 2026-12-15).
** And its command's own end (was_busy: its E_READY to come), the UI round to every event (ui_eq): what it gives then
** is the command's, "take all"'s next thing walked to as go_ok asks the reach's next (the world's quiet as it asked:
** the UI not behind, so not waited on as task_words's ask was), its E_READY told before that intent was taken, the
** walk's arrival told "You go over to it." (dq0packsteps' "take all" at 0 and 37 bytes of filler, stephold's).  Not
** with the UI behind: an intent it sent then (the game's end told, its record of the life read) waited for, the
** free path's turn came after it and waited out TURN_WAIT for the minds (dq0harmact's and dq0dig's deaths, 30
** seconds, stephold's): the base's order there, the turn first.
** None under way, the character free, its ready moment as ever: a hostile engaging it turned to as a line
** held for it is given (dq0reachflee's fight's round between the reach's steps, its ghoul engaging it as the reach
** began: held, the reach's first step came first).  In the paged ROM (the main RAM's room).  1, held */
#pragma code-name (push, "ROMCODE")
#pragma rodata-name (push, "RODATA")
static unsigned char pc_held (void)
{
    return !tin && HUB->ui_cmd && ui_first () ||
        (HUB->pace & 3) == 3 && (HUB->pc_task.kind || act.work || (was_busy && HUB->ui_eq == (unsigned char)
        HUB->eq_head)) && (HUB->iq_head != HUB->iq_tail || HUB->ui_giving);
}
#pragma code-name (pop)
#pragma rodata-name (pop)

static void stepping (void)
{
    unsigned char k;

    hub_map (0);
    if (!(k = HUB->pc_task.kind)) {
        return;
    }
    if (HUB->pc_task.asking || (!pc_hit && pc_held ())) {
        return;
    }
    if ((k == LT_WAIT || k == LT_SLEEP || k == LT_SEARCH || k >= LT_STUDY || act.work) && !HUB->pc_task.mins) {
        HUB->pc_task.done = (unsigned) (HUB->now - pt0);    /* (A timed work's its time, a window's climb's; a
                                                **   long one's minutes the burning's, part burning's, as they go by) */
    }
    if (pc_hit || (pon && pnext < npath && HUB->now >= pdue)) {
        step_on ();
    }
}

#pragma code-name (push, "SW_long_task_CODE")
#pragma rodata-name (push, "SW_long_task_RODATA")

/* ---- The long task as it goes (HOUSE.md's long tasks): a walk stepped a square at a time as the clock goes, what
** it meets told; any task stopped, hard (a blow or a wound: all wounds, the user's; a hostile in sight within 30
** feet), or put to the player, soft (something else new seen: "Keep walking?"), or stopped as the player asks */
static unsigned long pask;                      /* (When the question was put) */
static unsigned long prem;                      /* (When it was to be free then) */

/* Free now, its long task stopped (halt's, stop's): not as it lies senseless (its body's DO_DOWN), busy till it comes
** round (wfight.c's, 2026-11-13) */
static void free_now (void)
{
    if (!HUB->pc.doing) {
        HUB->pc.ready = HUB->now;
    }
}

static void __fastcall__ halt (unsigned char why)
{
    hub_map (0);
    npath = pnext;                              /* (A walk: its way's end where it's got to) */
    move.den = blocked;
    went = (unsigned) (HUB->now - pt0);
    free_now ();
    HUB->pc_task.asking = 0;
    if (why != 0xFF) {
        act.take = 0;                             /* (Stopped, hard or by the player: what it walked for dropped, a
                                                **   thing to take up, a blow's close-in, a gathering) */
        act.foe = 0;
        act.gath = 0;
        went_cut = move.how == A_WENT_TO;       /* (Not got there: its arrival not told as over to it) */
        event (E_TASK, 0, E_TASK_W1 (why, HUB->pc_task.kind));
        HUB->pc_task.kind = LT_NONE;            /* (Its task over, told: a blow after it no second stop) */
    }
}

static void __fastcall__ stop (unsigned char why)
{
    act.cut = 1;
    if (pon) {
        halt (why);
        return;
    }
    hub_map (0);
    if (move.on) {                              /* (Work in place given up, a spell of digging: the part of it done
                                                **   strenuous work all the same, the referee's; free_at its end) */
        exert (GA_WORK, went - ((unsigned) free_at - (unsigned) HUB->now));
    }
    move.on = 0;                                /* (A spell of digging given up, or a wait cut short) */
    if (HUB->pc_task.kind != LT_FIGHT) {
        free_now ();                            /* (A fight's blow struck: its round out first) */
    }
    HUB->pc_task.asking = 0;
    pc_hit = 0;                                 /* (A blow taken as it was asked: no second stop after the answer's) */
    if (why != TE_OUT) {
        evb = HUB->pc_task.what;                /* (Its words: what it was done to; a light's its kind) */
    }
    event (E_TASK, 0, E_TASK_W1 (why, HUB->pc_task.kind));
}

static void __fastcall__ ask (unsigned char why)
{
    hub_map (0);
    HUB->pc_task.asking = 1;
    pask = HUB->now;
    prem = HUB->pc.ready;
    HUB->pc.ready = HUB->now;                   /* (The clock still at the turns pace till it's answered) */
    if (!evb) {
        evb = HUB->pc_task.what;                /* (Its words: what it's done to; a fight's its health) */
    }
    event (E_TASK, 0, E_TASK_W1 (why, HUB->pc_task.kind));
}

/* Something new seen as it goes: a hostile within 30 feet stops it (6 squares), anything else asks; 1 if so */
static unsigned char news (void)
{
    unsigned char n = seen_now (), k, nigh = 0;
    struct actor* a;
    unsigned dx, dy;

    n &= ~pseen;
    pseen |= n;
    if (!n || !HUB->pc_task.kind || HUB->pc_task.kind == LT_FIGHT) {
        return 0;                               /* (A fight's not stopped by one come into sight, nor asked) */
    }
    for (k = 0, a = HUB->actor; k < NACTORS; ++k, ++a) {
        if (n & 1 << k) {
            dx = a->x > HUB->pc.x ? a->x - HUB->pc.x : HUB->pc.x - a->x;
            dy = a->y > HUB->pc.y ? a->y - HUB->pc.y : HUB->pc.y - a->y;
            nigh |= a->attitude == AT_HOSTILE && dx <= 6 && dy <= 6;
        }
    }
    view (V_STIR);                              /* (What it sees now, worded first) */
    if (nigh) {
        stop (TE_NEAR);
    } else {
        ask (TE_ASK_SEEN);
    }
    return 1;
}

/* The character's passing journalled as it leaves its square heading h (the traces': trod.inc's; the way it went from
** there, a tracker's; a flame it carries, its smoke) */
#include "trod.inc"

static void __fastcall__ pc_trod (unsigned char h)
{
    struct tstep s;

    hub_map (0);
    s.kind = 0;
    s.sn = HUB->pc.sn;
    s.head = h | (HUB->alight[0] ? TS_LIT : 0);
    s.x = HUB->pc.x;
    s.y = HUB->pc.y;
    trod (&s);
}

/* The run the walk's step i is in (../dq0/run.h's: a passage's real heading, the user's, 2026-10-31): its bearing in
** sixteenths, the walk's passage (from its first step, pwalk0) cut into runs from its start, each its steps on the
** path as far as the walk goes; a last one or two steps of the walk, of the run before's two headings, its own (too
** few to show a shape of their own: a staircase's last step not a turn) */
#include "../dq0/run.h"
#pragma bss-name (push, "SW_long_task_RODATA")  /* (Its state the part's own: none kept from one call to the next) */
static unsigned char __fastcall__ run_at (unsigned char i)
{
    static unsigned char j, n, r, a, b, k;
    static unsigned char* p;

    hy_bank (ovbank[OVBANKS + 1]);
    for (j = pwalk0 <= i ? pwalk0 : i, a = 0xFF; ; j += run_n) {
        for (n = 0, p = PATH_AT + 3 * j; n < RUN_MAX && j + n < npath; ++n, p += 3) {
            run_s[n] = *p;
        }
        if (n < 3 && j + n == npath && a != 0xFF) {
            for (k = 0; k < n && (run_s[k] == a || run_s[k] == b); ++k) {
            }
            if (k == n) {
                return r;                       /* (A tail of the run before) */
            }
        }
        r = run_of (n);
        if (j + run_n > i) {
            return r;
        }
        for (a = b = run_s[0], k = 1; k < run_n; ++k) {
            if (run_s[k] != a) {
                b = run_s[k];                   /* (Its two headings, for a tail after it) */
            }
        }
    }
}
#pragma bss-name (pop)

/* A walk's beat as it comes onto square x, y heading h (in a passage: E_BEAT): it turns or bends (its runs', the
** user's: a staircase of steps one slant), goes through a doorway, rises or falls, or a quiet stretch (6 squares, 30
** feet); 1 if one's told */
static signed char pz;                          /* (The floor where the last beat was told, or the room's: a rise or a
                                                **   fall counted from it, an incline's, slice 4.10's) */
static unsigned char __fastcall__ beat (unsigned x, unsigned y, unsigned char h)
{
    unsigned char b = 0xFF, s = WS_AHEAD, t;
    unsigned char* p;
    signed char z, dz;

    p = at (sn_, x, y);
    t = p ? TILE (*p) : T_CORR;
    z = elev_at (sn_, x, y);
    dz = z - pz;
    if (room_of (sn_, x, y) == 0xFF) {
        if (proom >= 2) {                       /* (A room crossed, as the walk leaves it, to a door or a passage:
                                                **   told as it goes, the user's) */
            hub_map (0);
            event (E_BEAT, 0, WB_CROSS);
            bdark |= pfeel;                     /* (Felt across in the dark: its bearings', part bearings's) */
        }
        proom = 0;
        bout = 1;
        h = run_at (pnext - 1);                 /* (The passage's run the step's in: its bearing, sixteenths) */
        if ((z = (h - plast) & 15) != 0 && pprev) {    /* (A turn or a bend between two runs of the passage walked:
                                                **   a staircase of steps one slant, HOUSE.md's a passage's heading) */
            b = WB_TURN;
            s = z < 8 ? WS_RIGHT : WS_LEFT;
            if ((z = z < 8 ? z : 16 - z) >= 2) {
                ++bbends;                       /* (A bend of an eighth or more: its bearings') */
            }
            if (z < 3) {
                s = 0x10 | h;                   /* (A bend, not a turn: its new bearing told, believed by the UI, "The
                                                **   passage bends away north-northeast") */
            }
        } else if (t == T_DOOR) {
            b = WB_DOOR;
        } else if ((unsigned char) (dz + 3) > 6 || t == T_STEPS) {     /* (Steps; or 4 feet or more risen or
                                                **   fallen since the last beat: an incline, slice 4.10's) */
            b = dz > 0 ? WB_UP : WB_DOWN;
            if (dz > 0) {
                exert (GA_WORK, pst << 1);      /* (Its climb, 4 feet told at a time: half a step a foot strenuous
                                                **   work, HOUSE.md's moving and tiring) */
            }
        } else if (++pquiet >= 6) {
            b = WB_QUIET;
        }
        pprev = 1;
        plast = h;
    } else {
        pprev = 0;
        ++proom;
        pz = z;
    }
    hub_map (0);
    if (b == 0xFF) {
        return 0;
    }
    pz = z;
    pquiet = 0;
    event (E_BEAT, 0, E_BEAT_W1 (b, s));
    return 1;
}

/* The character's long task as the clock goes (stepping's, as there's work for it): a walk's squares stepped as
** their times come, a look every third square or at a beat (what's new seen); a task in place (a dig, a climb, a
** wait) disturbed hard at once */
void s_step_on (void)
{
    static unsigned char h, b, e;
    static unsigned t, x, y, ox, oy;
    unsigned char* p;

    hub_map (0);
    if (!HUB->pc_task.kind || HUB->pc_task.asking) {
        return;
    }
    if (!pon) {                                 /* (In place) */
        if (pc_hit) {
            pc_hit = 0;
            if (move.on && move.how == A_CLIMBING) {
                cl_hold = 1;                    /* (Its grip tested at once: the round's end now) */
                HUB->pc.ready = HUB->now;
            } else if (HUB->pc_task.kind != LT_FIGHT && ((HUB->pc_task.kind != LT_WALK && HUB->pc_task.kind !=
                LT_TRAVEL) || npath > pnext)) {
                stop (TE_HIT);                  /* (A fight's blows at it no stop; nor a walk's stopped already,
                                                **   come into a zone: told once; a journey's leg's the same) */
            }
        }
        return;
    }
    if (pc_hit) {
        pc_hit = 0;                             /* (Struck as it closes with its target, beside it: no stop, the
                                                **   blow back as it arrives) */
        hub_map (0);
        halt (act.foe && zone_step (HUB->pc.x, HUB->pc.y, HUB->pc.x, HUB->pc.y) == 0xFF ? 0xFF : TE_HIT);
        return;
    }
    dens_where ();
    while (pnext < npath) {
        hy_bank (ovbank[OVBANKS + 1]);
        p = PATH_AT + 3 * pnext;
        h = p[0];
        t = p[1] | p[2] << 8;
        hub_map (0);
        if (HUB->now < pt0 + t) {
            pdue = pt0 + t;                     /* (When the next comes: stepping looks for it) */
            break;
        }
        x = HUB->pc.x + head_x[h];
        y = HUB->pc.y + head_y[h];
        if ((blocked = den_on (x, y)) != 0 || (pthing == pnext + 1 && tripped ())) {
            HUB->pc.face = h;                   /* (A denizen come into its way: stopped short, told as it arrives; or
                                                **   over a thing in its way in the dark, fallen, prone: up again a
                                                **   round, the next move's or "get up", part dark_way's, slice 4.1b's) */
            halt (0xFF);
            return;
        }
        if (!pnext) {
            pz = elev_at (sn_, HUB->pc.x, HUB->pc.y);
        }
        pc_trod (h);                            /* (The square it leaves journalled: the traces', the way it went
                                                **   from it) */
        ox = HUB->pc.x;
        oy = HUB->pc.y;
        HUB->pc.x = x;
        HUB->pc.y = y;
        HUB->pc.face = h;
        ++pnext;
        if (npools & ~PC_WOKE) {
            time_kept (POOL_OP);
            if (HUB->pc.pos == POS_PRONE) {
                halt (0xFF);                    /* (Slipped in lamp oil and fallen: its walk over there, the user's H15) */
                return;
            }
        }
        if (!act.srch) {                            /* (A room searched whole's leg: its bar its whole time, stepping's) */
            HUB->pc_task.done = pnext;
        }
        if ((e = quiet_sq (x, y) ? 0 : zone_step (ox, oy, x, y)) != 0) {    /* (HOUSE.md's engagement, part engage's; no one
                                                **   near, nothing underfoot, its swaps spared, a square's) */
            if (e != 0xFF) {
                evb = e;                        /* (Come into an enemy's zone, or a square on in one: stopped; a
                                                **   hostile one fought, part engage's fighting on) */
                act.fight |= 1;
            }
            halt (e == 0xFF ? 0xFF : TE_ENGAGED);   /* (0xFF: a close-in beside its target, the blow as it arrives) */
            engaged (0, e);                     /* (Newly engaged by its walk: the engage initiative test, part engage_test's) */
            return;
        }
        b = beat (x, y, h);
        if (pnext < npath && (b || pnext % 3 == 0)) {
            see (0);                            /* (Looking about as it goes: what's come into sight) */
            if (news ()) {
                return;
            }
            hub_map (0);
            t = (unsigned) (HUB->now - pt0);    /* (Its exertion so far the referee's: a fatigue level more, asked) */
            exert (pace_, t - pspent);
            pspent = t;
            if (wres) {
                ask (TE_ASK_TIRED);
                return;
            }
        }
    }
}

/* Something new seen as a task in place goes (a dig, a wait: the denizens' bodies changed, stirred's) */
unsigned char s_task_news (void)
{
    return news ();
}

/* A soft question answered: the task on as it was, its end as much later as the question took */
static void go_on (void)
{
    unsigned long d = HUB->now - pask;

    HUB->pc_task.asking = 0;
    pt0 += d;
    HUB->pc.ready = prem + d;
}

/* The player's stop (I_STOP: a its kind named, or none) and a soft question's answer (I_GO_ON) */
void __fastcall__ s_task_word (const struct msg* m)
{
    unsigned char k;

    hub_map (0);
    k = HUB->pc_task.kind;
    if (m->kind == I_ASK) {                     /* (A sound the UI heard: asked, if there's a task going; a fight only
                                                **   its own, badly hurt or tiring, part engage's) */
        if (k && !HUB->pc_task.asking && (k != LT_FIGHT || I_ASK_WHY (*m) != TE_ASK_HEARD)) {
            ask ((unsigned char) I_ASK_WHY (*m));
        }
        return;
    }
    if (m->kind == I_GO_ON) {
        if (HUB->pc_task.asking) {
            go_on ();
            event (E_TASK, 0, E_TASK_W1 (TE_ON, k));
        }
        return;
    }
    if (!k) {
        if (!I_STOP_OVER (*m)) {
            hid_op (I_STOP_NAMED (*m) | HO_STOP);   /* (The player's stop, nothing to stop; a command's, nothing said:
                                                **   "stop hiding", out of it: part hide_self's) */
        }
    } else if (I_STOP_NAMED (*m) && I_STOP_NAMED (*m) != k && (I_STOP_NAMED (*m) != LT_WALK || k != LT_TRAVEL)) {
        evb = I_STOP_NAMED (*m);                /* (The one named: its b; "stop walking", a journey's leg too) */
        event (E_TASK, 0, E_TASK_W1 (TE_NOT, k));
    } else if (k == LT_CLIMB) {
        event (E_TASK, 0, E_TASK_W1 (TE_CANT, k));   /* (Part way up: no stopping; asked, "no", it goes on all the same) */
        if (HUB->pc_task.asking) {
            go_on ();
        }
    } else {
        if (k == LT_FIGHT) {                    /* (A command taking over: fought on after it, if an enemy engages
                                                **   it still; the player's stop: those engaging it now left be.  The
                                                **   round's blow posted, the turns pace's, struck first: told first) */
            if (ffoe) {
                pc_blow ();
            }
            if (I_STOP_OVER (*m)) {
                act.fight = 2;
            } else {
                fheld = 0xFF;
            }
        }
        stop (TE_STOPPED);
    }
}

/* The character's light gone out (part burning's: its fuel burnt, b its kind, the UI's to word), and it's in the dark:
** its long task stopped hard with it (HOUSE.md's long tasks: the light going out), told as one (TE_OUT, its kind);
** but a climb, part way up, and a fight go on, the light's going told alone */
void __fastcall__ s_task_out (unsigned char b)
{
    hub_map (0);
    evb = b;
    if (HUB->pc_task.kind == LT_SLEEP) {        /* (Its eyes shut: unseen, it sleeps on, HOUSE.md's) */
        return;
    }
    if (!HUB->pc_task.kind || HUB->pc_task.kind == LT_CLIMB || HUB->pc_task.kind == LT_FIGHT) {
        event (E_TASK, 0, TE_OUT);
    } else {
        stop (TE_OUT);
    }
}

#pragma code-name (push, "SW_go_to_CODE")       /* (go_to's with it: part long_task's room for the walk's runs,
                                                **   2026-11-01) */
#pragma rodata-name (push, "SW_go_to_RODATA")
/* The way across the room to its chunk's square tx, ty (the ways as worked out last), its squares added to the path
** from where it began, in order */
void __fastcall__ s_path_ways (unsigned char tx, unsigned char ty)
{
    static unsigned i;
    static unsigned char n, k, d;
    unsigned char* p;

    hy_bank (ovbank[OVBANKS + 1]);
    for (n = 0, i = (unsigned) ty * CW + tx; (d = WFROM (i)) < 8 && n < PATH_MAX; ++n) {
        i -= dir_x[d] + (int) dir_y[d] * CW;
    }
    if (npath + n > PATH_MAX) {
        n = PATH_MAX - npath;
    }
    npath = k = npath + n;
    for (i = (unsigned) ty * CW + tx; n && (d = WFROM (i)) < 8; --n) {
        p = PATH_AT + 3 * --k;
        p[0] = DH (d);
        p[1] = (unsigned char) WAYS_T[i];
        p[2] = (unsigned char) (WAYS_T[i] >> 8);
        i -= dir_x[d] + (int) dir_y[d] * CW;
    }
    (hub_map) (at_bank);
}
#pragma code-name (pop)
#pragma rodata-name (pop)

#pragma code-name (pop)
#pragma rodata-name (pop)

#include "wroom.inc"

/* ==== Parts dark_way and dark_end: the walk in the dark (the user's, 2026-10-22: HOUSE.md's walking in the dark), their own: its
** way gone over as it sets out, a thing stumbled over as it goes (43's), what it meets where it ends, felt, or at a
** faster pace blundered into (44's) */
#pragma code-name (push, "SW_dark_way_CODE")
#pragma rodata-name (push, "SW_dark_way_RODATA")
#pragma static-locals (push, on)

#define NBIG            6                       /* (The things in the way looked for, at most) */
#define BIG_BULK        20                      /* (A thing in the way, felt or stumbled over: its bulk, pints, at
                                                **   least, a chair's, a backpack's; */
#define HEAVY_BULK      60                      /*   a heavy one, the book's heavy obstruction, a table's, a chest's) */

/* Thing i known to the character: found by touch (as found things are) */
static void __fastcall__ known (unsigned i)
{
    item_at (i)->flags |= I_KNOWN;
    hub_map (0);
}
#pragma bss-name (push, "SW_dark_way_RODATA")   /* (What's in the way, wanted only as a walk's worked out: dark_way's alone; the
                                                **   main RAM's room, 2026-11-02) */
static unsigned bigx[NBIG], bigy[NBIG], bigi[NBIG];
static unsigned char bigk[NBIG], bigb[NBIG], nbig;
#pragma bss-name (pop)
static unsigned char pheavy;


/* The walk worked out, in the dark (set_off's: feel_), its way gone over from where it sets out: the first thing on it
** big enough to be in the way (BIG_BULK) that the character doesn't know of (lying on a square: the item store's); a
** cautious walk stopped short of it, its foot finding it there (told as it gets there: pcut), a faster one to stumble
** over it as it comes to it (pthing: tripped's).  Told as it sets out ("You feel your way north.", "You run north into
** the dark.": a walk's, not a small move's).  1 if the thing's right before it, told (no walk) */
#pragma bss-name (push, "SW_dark_way_RODATA")   /* (Its locals its part's own: no part swapped in while it runs;
                                                **   the main RAM's room, 2026-11-18) */
unsigned char s_dark_way (void)
{
    struct item* p;
    unsigned x, y, i;
    unsigned char n, j, h = 0, h0 = move.face, b, sn = sn_;   /* (h0: the way it goes, as it'll face at its end: not
                                                **   its first step's, a door's way round the room) */

    hub_map (0);
    x = HUB->pc.x;
    y = HUB->pc.y;
    for (i = nbig = 0; nbig < NBIG && (i = items (i, IN_SQUARE, 0)) != 0; ) {
        p = ip;
        if (p->sn != sn || (p->flags & I_KNOWN) || p->x - x + npath > 2 * npath || p->y - y + npath > 2 * npath) {
            continue;                           /* (Not on its way's ground, or known: gone round, as in the light) */
        }
        bigx[nbig] = p->x;
        bigy[nbig] = p->y;
        j = p->kind;
        hub_map (KIND_BANK);
        if ((b = CATALOGUE[j].bulk) >= BIG_BULK) {
            bigk[nbig] = j;
            bigb[nbig] = b;
            bigi[nbig++] = i;
        }
    }
    for (n = 0; nbig && n < npath; ++n) {
        hy_bank (ovbank[OVBANKS + 1]);          /* (The path, after the ways' queue: its headings) */
        h = PATH_AT[3 * n];
        x += head_x[h];
        y += head_y[h];
        for (j = 0; j < nbig && (bigx[j] != x || bigy[j] != y); ++j) {
        }
        if (j < nbig) {
            break;
        }
    }
    if (nbig && n < npath) {                    /* (Square n of its way: the thing's, j) */
        if (!rush_) {                           /* (Cautious: stopped short of it, its foot on it) */
            pcut = bigk[j] + 1;
            pthi = bigi[j];
            if (!n) {
                known (pthi);
                event (E_BEAT, 0, E_BEAT_THING_W1 (WB_THING, bigk[j]));
                move.on = pcut = 0;
                HUB->pc.face = h;
                HUB->pc.ready = HUB->now;
                HUB->pc_going = IDLE;
                return 1;
            }
            npath = n;
            hy_bank (ovbank[OVBANKS + 1]);
            dt_ = PATH_AT[3 * n - 2] | (unsigned) PATH_AT[3 * n - 1] << 8;   /* (To the square before it) */
            mx = x - head_x[h];                 /* (Where it ends, for its bound_for: a walk's move.x, y its passage's
                                                **   start, the senses' felt) */
            my = y - head_y[h];
            move.face = h;
            move.ledge = 0;
            move.den = 0;
            if (move.how == A_STOPPED) {
                move.how = A_STEPPED;           /* (A trap past it not come to) */
            }
        } else {
            pthing = n + 1;                     /* (Faster: stumbled over, as it comes to it) */
            pthk = bigk[j];
            pthi = bigi[j];
            pheavy = bigb[j] >= HEAVY_BULK;
        }
    }
    hub_map (0);
    if (lim_ == 250 && npath && out_told != 3) {   /* (Not a walk of no steps: a close-in's later leg already where
                                                **   it can get, "You run northeast into the dark." told again for
                                                **   nothing, the fight soak's seed 31, 2026-11-06; nor told already,
                                                **   s_go's 3, fw5) */
        event (E_BEAT, 0, WB_FEEL | (unsigned) (h0 | rush_ << 4) << 8);
    }
    return 0;
}
#pragma bss-name (pop)

/* Over a thing in its way at a faster pace in the dark (step_on's, as it comes to it: pthing): the book's stumble roll
** (the referee's P_STUMBLE: steps the darkness's 4 worse, the thing's 2, a heavy one's 4, a run's 2, a sprint's 4);
** failed, fallen over it (the walk stopped short of it, a round to rise: step_on's), else stumbled and on.  Told, and
** the thing known (its foot found it).  1 if it fell */
unsigned char s_tripped (void)
{
    signed char g;

    known (pthi);
    wsteps = -(4 + (pheavy ? 4 : 2) + (prush >= GA_SPRINT ? 4 : prush >= GA_RUN ? 2 : 0));
    g = test_w (P_STUMBLE, 0);
    hub_map (0);
    event (E_BEAT, 0, E_BEAT_THING_W1 (G_OK (g) ? WB_STUMBLE : WB_TRIP, pthk));
    if (!G_OK (g)) {
        hub_map (0);
        HUB->pc.pos = POS_PRONE;                /* (Fallen over it: prone, slice 4.1b's) */
    }
    pthing = 0;
    return !G_OK (g);
}

#pragma code-name (pop)
#pragma rodata-name (pop)
#pragma code-name (push, "SW_dark_end_CODE")
#pragma rodata-name (push, "SW_dark_end_RODATA")

/* (Its own copy: the main RAM's room) */
static void __fastcall__ known44 (unsigned i)
{
    item_at (i)->flags |= I_KNOWN;
    hub_map (0);
}

/* A blunt blow from no one at the character (b its aspect, | its place (Z_*) times 32; c its dice, w1 more): part
** harm's, every actor's (step 7's): the tenths it's out for */
#define struck(b, c, w1)        harm_by (0, HC_STRIKE, (b), (c), (w1))

/* The walk in the dark ended (arrive's, how its A_*, the character where it got to: mx, my): if it went its whole way
** and met something there (a walk on, across or a small move; a walk to a place or a thing went where it meant to),
** what: cautious, felt and told ("Your hands meet a wall.", "Your foot finds something on the floor: a chest.", "The
** floor falls away before you."); faster, blundered into: a wall, a door, bars or a rise run into (a blunt blow to the
** head, a jog's a die, a run's two, a sprint's three; a walk's none; a door's or bars' a thump the denizens hear), an
** edge (a drop, a pit's) stopped short at by a test of the character's dodging (a walk's 4 steps the easier, a jog's
** none, a run's 4 the harder, a sprint's 8), or gone over: a fall (a drop's height, a pit's depth, and a spiked pit's
** spikes), and a pit climbed out of */
static const signed char edge_[4] = { 4, 0, -4, -8 };
unsigned char __fastcall__ s_dark_end (unsigned char how)
{
    struct trap* q;
    unsigned char k, d = move.face, n, feet;
    unsigned x, y, out = 0;
    int z;

    hub_map (WORLD_BANK);
    if (WREC->dwater[0].swim || (WREC->dwater[0].wet & 0x7F) >= 3) {
        prush = 0;                              /* (Come into deep water on the way: no running into anything, its hands
                                                **   first: told as they meet it; its water the world's, by who) */
    }
    hub_map (0);
    if (how == A_CROSSED) {
        how = A_STEPPED;                        /* (Across a room it doesn't see: no "You cross the room.") */
    }
    if (pnext < pfull) {
        pcut = 0;
        return how;                             /* (Stopped short: a denizen, a blow, the player, a stumble: told) */
    }
    if (pcut) {
        known44 (pthi);
        event (E_BEAT, 0, E_BEAT_THING_W1 (WB_THING, pcut - 1));
        pcut = 0;
        return how;
    }
    if ((how != A_WALKED && how != A_STEPPED) || !(k = ahead (d))) {
        hub_map (0);
        return how;
    }
    move.ledge = 0;                             /* (Its ledge felt: no E_LEDGE, its height unseen) */
    hub_map (0);
    if (!prush) {
        event (E_BEAT, 0, E_BEAT_MET_W1 (WB_FELT, k));
        return how;
    }
    if (k != FA_DROP && k != FA_PIT) {          /* (Run into it) */
        event (E_BEAT, 0, WB_HIT | k << 8 | prush << 12);
        if (k == FA_DOOR || k == FA_BARS) {
            wk.m.kind = E_NOISE;                /* (A thump: the denizens hear it; the work's event, its room) */
            wk.m.who = 0;
            E_NOISE_LOUD (wk.m) = 2 + prush;
            E_NOISE_WHAT (wk.m) = NZ_BLOW;
            E_NOISE_SX (wk.m) = HUB->pc.x;
            E_NOISE_SY (wk.m) = HUB->pc.y;
            wk.m.t = HUB->now;
            hub_event (&wk.m);
            wk.m.b = 0;
        }
        if (prush > GA_WALK) {
            busy (stept + struck (AS_BLUNT | Z_HIGH << 5, prush - GA_WALK, 0));
        }
        return how;
    }
    wsteps = edge_[(prush - GA_WALK) & 3];      /* (At the edge: stopped short, or over it) */
    if (G_OK (test_w (P_DODGE_HAZARD, 0))) {
        hub_map (0);
        event (E_BEAT, 0, E_BEAT_MET_W1 (WB_SHORT, k));
        return how;
    }
    hub_map (0);
    event (E_BEAT, 0, E_BEAT_MET_W1 (WB_OFF, k));
    x = mx + head_x[d];
    y = my + head_y[d];
    z = elev_at (sn_, mx, my) - elev_at (sn_, x, y);
    feet = z > 120 ? 120 : z;
    q = 0;
    if (k == FA_PIT) {                          /* (A pit's depth: its record's) */
        at (sn_, x, y);
        for (n = C->ntraps, q = C->trap; n && (q->x != cx_ || q->y != cy_); --n, ++q) {
        }
        feet = n && q->power ? q->power : 10;
        k = n ? q->kind : TK_PIT;
    }
    hub_map (0);
    HUB->pc.x = x;
    HUB->pc.y = y;
    bound_for (x, y);
    out = fall (feet, 0);
    if (q) {                                    /* (In a pit: its spikes, and climbed out of to where it came from) */
        if (k == TK_SPIKED) {
            out += struck (AS_POINT | Z_LOW << 5, 1 + feet / 10, feet / 5);
        }
        hub_map (0);
        cl.up = 3;                              /* (A pit's: a slip ends it, D13's) */
        cl.need = feet;
        cl.done = 0;
        cl.x = mx;
        cl.y = my;
        event (E_CLIMB, 0, E_CLIMB_W1 (K_BEGUN, feet));
        climb_round ();
        if (out) {
            busy (out + ROUND_T);
        }
        return how;
    }
    busy (stept + out);
    mx = x;
    my = y;
    return how;
}

#pragma static-locals (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part engage: engagement, and a blow's close-in */
#pragma code-name (push, "SW_engage_CODE")
#pragma rodata-name (push, "SW_engage_RODATA")

/* ---- Engagement (HOUSE.md's, the book's engagement zones): an enemy on its feet and conscious (a hostile or
** unfriendly denizen: one that strikes at a character beside it) has a zone, its square and the eight round it, but
** not round a corner (a diagonal with solid squares on both sides); one lying down only its own square, one senseless
** none.  The denizens move a square at a time and a hostile one stops beside the character to strike, so the rule
** holds for them as they are; the character's walks are stopped by it (step_on) */

/* Square ax, ay beside square x, y, not round a corner (the chunk in the window after) */
static unsigned char __fastcall__ beside (unsigned x, unsigned y, unsigned ax, unsigned ay)
{
    static unsigned char* p;
    int dx = ax - x, dy = ay - y;

    if (dx < -1 || dx > 1 || dy < -1 || dy > 1 || (!dx && !dy)) {
        return 0;
    }
    if (dx && dy && (!(p = at (sn_, x + dx, y)) || !T_CLEAR (*p)) && (!(p = at (sn_, x, y + dy)) || !T_CLEAR (*p))) {
        return 0;
    }
    return 1;
}

/* The enemy whose zone square x, y is in: it plus 1, or 0 (the hub in the window after) */
static unsigned char __fastcall__ engager (unsigned x, unsigned y)
{
    static unsigned char k;
    struct actor* a;
    unsigned ax, ay;

    for (k = 0; k < NACTORS; ++k) {
        hub_map (0);
        a = &HUB->actor[k];
        if (!a->state || a->sn != HUB->pc.sn || a->pos == POS_PRONE || a->doing == DO_DOWN || a->state > 1 || ST_HID (HUB->pc.state) ||
            DO_UNAWARE (a->doing) || a->attitude > AT_UNFRIENDLY) {
            continue;                           /* (Not one that hasn't noticed the character: roaming, its mind's
                                                **   doing as it doesn't sense it, DENIZENS.md's; every actor's) */
        }
        ax = a->x;
        ay = a->y;
        if (beside (x, y, ax, ay)) {
            hub_map (0);
            return k + 1;
        }
    }
    hub_map (0);
    return 0;
}

/* The close-in's target beside square x, y (on its feet or not: it's walked up to) */
static unsigned char __fastcall__ near_foe (unsigned x, unsigned y)
{
    struct actor* a;
    unsigned ax, ay;

    hub_map (0);
    a = &HUB->actor[(act.foe - 1) & 7];
    if (!a->state || a->sn != HUB->pc.sn) {
        return 0;
    }
    ax = a->x;
    ay = a->y;
    return beside (x, y, ax, ay);
}

/* A walk's square stepped onto (x, y, from ox, oy: step_on's): 0xFF beside a close-in's target; the enemy whose zone
** it's come into plus 1, | TE_STILL if it was in it already; 0 neither */
unsigned char __fastcall__ s_zone_step (unsigned ox, unsigned oy, unsigned x, unsigned y)
{
    unsigned char e, *p;

    if (pfeel) {
        across (0, 0xFE);                       /* (In the dark: as what its hands find changes, told) */
    }

    if (ox != x || oy != y) {
        hub_map (0);                            /* (Its wet and its air the hub's: at () leaves its chunk's bank in
                                                **   the window, wade the hub's header) */
        if ((HUB->pc.move & (BM_WET | BM_AIR)) || ((p = at (sn_, x, y)) != 0 && (TILE (*p) == T_RUBBLE || C->wany || C->air))) {
            wade (pst);                         /* (Rubble clambered over, a step into water or in it, swimming: its
                                                **   time the more, every actor's rule, part water's: slices 4.9's,
                                                **   4.10's, one13's) */
        }
    }
    hub_map (0);
    if (act.foe && near_foe (x, y)) {
        return 0xFF;
    }
    if ((e = engager (x, y)) != 0 && e == engager (ox, oy)) {
        e |= TE_STILL;
    }
    return e;
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part water (slice 4.9's: DUNGEON.md's water, HOUSE.md's water): the character come onto its square as it walks
** (part engage's zone_step, as its chunk has water or it was in water): the water's told as it comes into it, deeper,
** shallower, out of it (WB_WATER, its band times 256, | 0x8000 running); the time more its step takes (tenths: the walk's
** step its pace's, step): wading a foot or two, half again; waist-deep, twice; out of its depth, swimming, a minute's
** swim's squares (the referee's P_SWIM, tested as it begins and each minute after: its grade's distance, a minute's
** strenuous work, its flames put out as it begins); sinking, under for the minute, its breath held (the referee's: its
** seconds), past it drowned (the bodies' time, part tend's: dead of it) */
#pragma code-name (push, "SW_water_CODE")
#pragma rodata-name (push, "SW_water_RODATA")

#define SWIM_FT         5                       /* (Over the head: swimming, the book's "deeper than their height",
                                                **   the house's five feet: waist-deep, wading hard, three) */
static struct dwater wv = { 0, 0, 0, 0, 0, SWIM_FT, 0 };   /* (The body at hand's water, a copy: wade_t's; its out the
                                                **   depths band's by, the character's its own) */
static unsigned char wlo;                       /* (Its waist-deep: WADE_LO of its out) */
static unsigned char __fastcall__ band (unsigned char d)
{
    d &= 0x7F;
    return !d ? 0 : d < wlo ? 1 : d < wv.out ? 2 : 3;   /* (The character's: under three feet, under SWIM_FT, deeper) */
}

static unsigned char ww;                        /* (The body: 0 the character, else actor ww - 1, body bd; */
static unsigned wstp;                           /*   its step) */

/* Body ww's water copied in (wv), and back */
static void wget (void)
{
    hub_map (WORLD_BANK);
    memcpy (&wv, &WREC->dwater[ww], sizeof wv);
    hub_map (0);
    if (!ww) {
        wv.out = SWIM_FT;                       /* (The character's own depths) */
    }
    wlo = WADE_LO (wv.out);
}

static void wput (void)
{
    hub_map (WORLD_BANK);
    memcpy (&WREC->dwater[ww], &wv, sizeof wv);
    hub_map (0);
}

/* ---- The air (2026-10-31: DUNGEON.md's bad air, HOUSE.md's): the air where body ww stands (its chunk's pocket, the
** maker's, caves.c's air_pocket: within its reach of its middle; an explosion's afterdamp gone four of the clock's high
** words on), thinned a step by a draught of 2 or more (the senses' air_s, its stratum's: the character's); every body's
** (step 12's, one21c's: P2, the user's "a body in bad air ... is exposed while it's there", Ac4), its air its water's
** record's (wv.air, the world bank's dwater by who).  As it changes, the referee told (the bodies' time, part tend's:
** the character's at once, its flame's way in it, the breath's, its words; an actor's with the bodies' minute), its
** flames put out in thick blackdamp; firedamp at a naked flame (a lantern's only when it's thick) bursts into flame: a
** burn (stones falling where the rock's poor not yet), its lights out, a noise as loud as any, the pocket burnt off,
** its afterdamp (whitedamp) left (AIR_STATE), every body in its reach breathing it */
static unsigned char air_q (void)
{
    unsigned char q, r, t;
    signed char dx, dy;
    struct actor* b = ww ? &bd : &HUB->pc;

    hub_map (0);
    t = ((unsigned char*) &HUB->now)[2];
    r = b->sn == HUB->pc.sn ? HUB->air_s >> 1 : 0;
    if (!at (b->sn, b->x, b->y) || !(q = C->air)) {
        return 0;
    }
    dx = cx_ - C->ax;
    dy = cy_ - C->ay;
    if (dx * dx + dy * dy > C->ar * C->ar || (AQ_KIND (q) == AQ_WHITE && C->aat && (unsigned char) (t - C->aat) >= 4)) {
        return 0;
    }
    return AQ_STR (q) > r ? q - r : 0;
}

/* Whether body who (0 the character, else an actor's entry plus 1) breathes: all but the dead, neither folk nor a beast
** (the minds' did and folk, by its kind's nature: hub.h's DID_BEAST).  The user's Ac4, 2026-12-08: "The dead don't
** breathe: bad air and deep water don't harm them" (step 12's).  The hub's header in the window */
static unsigned char __fastcall__ breathes (unsigned char who)
{
    return !who-- || HUB->folk[who] || (HUB->actor[who].did & DID_BEAST);
}

/* Every body within ar of the pocket's middle x, y on stratum sn (a burst's: the pocket burnt off) given its afterdamp to
** breathe, as the one whose flame burst it (its water's record's air, its body's BM_AIR: the dead's none, breathes) */
static void __fastcall__ air_burnt (unsigned x, unsigned y, unsigned char sn, unsigned char ar)
{
    unsigned char k;
    int dx, dy;
    struct actor* b;

    for (k = 0; k <= NACTORS; ++k) {
        hub_map (0);
        b = k ? &HUB->actor[k - 1] : &HUB->pc;
        dx = b->x - x;
        dy = b->y - y;
        if (b->state && b->sn == sn && (unsigned) (dx + ar) <= 2 * ar && (unsigned) (dy + ar) <= 2 * ar &&
            dx * dx + dy * dy <= ar * ar) {
            if (breathes (k)) {
                b->move |= BM_AIR;
            }
            hub_map (WORLD_BANK);
            WREC->dwater[k].air = AQ_WHITE << 4 | 2;
        }
    }
    hub_map (0);
}

static void air_here (void)
{
    struct msg am;                              /* (On the C stack: the main RAM's room) */
    unsigned char q = air_q (), f = 0, k, s;
    unsigned i, x, y;

    if (q == wv.air) {
        return;
    }
    for (i = 0; (i = items (i, IN_ACTOR | IN_DEN | IN_ITEM | IN_FLAGS, I_LIT)) != 0; ) {
        if (t_holder (i) == TO_KEY (ww)) {
            k = item_at (i)->kind;
            hub_map (KIND_BANK);
            f |= CATALOGUE[k].flags & K_HANG ? FLM_LAMP : FLM_LIT;     /* (A lantern's flame; else a naked one) */
        }
    }
    k = AQ_KIND (q);
    s = AQ_STR (q);
    if (k == AQ_FIRE && (f & FLM_LIT ? s >= 2 : f && s == 3)) {
        if (AQ_KIND (wv.air) == AQ_FIRE) {
            f |= FLM_BURST;
        } else {
            q = AQ_FIRE << 4 | 1;               /* (Its first step into it, from air that's not: the flame's warning, the
                                                **   thin firedamp's, a step before the burst: the user's, 2026-11-03,
                                                **   "warn before bursting"; the next step in, unless it's back out) */
        }
    } else if (f && k == AQ_BLACK && s == 3) {
        f |= FLM_OUT;
    }
    if (f & (FLM_BURST | FLM_OUT)) {            /* (Its lights out: the swim's way) */
        for (i = 0; (i = items (i, IN_ACTOR | IN_DEN | IN_ITEM | IN_FLAGS, I_LIT)) != 0; ) {
            if (t_holder (i) == TO_KEY (ww)) {
                item_at (i)->flags &= ~I_LIT;
            }
        }
        if (ww) {
            den_lights (DL_OUT);                /* (Its lights' sum, the light layer: wlink.c's) */
        } else {
            light_now ();
        }
    }
    wv.air = q;
    wput ();
    if (!ww) {
        hub_map (0);
        HUB->pc_flm = f | FLM_NEW;
        bled ();                                /* (Its words: the referee's, rf/air.c's; any body dead of its
                                                **   bleeding meanwhile told as a death, part fight_blows's: not the
                                                **   bodies' time's reply let go, a bleeder's death never told, one15c's) */
    }
    if (f & FLM_BURST) {
        hub_map (0);
        am.kind = E_NOISE;                      /* (As loud as anything: the denizens hear it) */
        am.who = 0;
        E_NOISE_LOUD (am) = 9;
        E_NOISE_WHAT (am) = NZ_WORK;            /* (Not a voice's: the sound task's, 2026-11-10) */
        x = ww ? bd.x : HUB->pc.x;
        y = ww ? bd.y : HUB->pc.y;
        E_NOISE_SX (am) = x;
        E_NOISE_SY (am) = y;
        am.t = HUB->now;
        hub_event (&am);
        k = ((unsigned char*) &HUB->now)[2] & 0x7F;
        q = ww ? bd.sn : HUB->pc.sn;            /* (Read in the hub's header: at () puts its chunk's bank there) */
        if (at (q, x, y)) {                     /* (Burnt off: its afterdamp left, kept; every body in its reach
                                                **   breathing it) */
            i = C->ar;
            x = x - cx_ + C->ax;
            y = y - cy_ + C->ay;
            change (q, x, y, AQ_WHITE << 4 | 2, k ? k : 1, AIR_STATE);
            air_burnt (x, y, q, i);
        }
        harm_by (ww, HC_FIRE, 0, s + 1, 0);     /* (A burn, 3d6 or 4d6: the house's; part harm's, every actor's) */
        wv.air = AQ_WHITE << 4 | 2;
        wput ();
    }
}

/* The water where actor who stands (0 the character; else body bd), its step's time the more (step its pace's step),
** one rule for every actor (the one-path rewrite's step 6, one13's: the minds' wait for it before, an actor's; WORLD-MODEL.md's
** P2): its water's depth by the depth it's out of (wout: the character's SWIM_FT, an actor's its kind's, the world's dwater):
** wading under three fifths of it, half again; to it, twice; out of its depth, swimming: the referee's P_SWIM by its sheet,
** as it begins and each minute after (a stream's current four steps harder), a minute's swim's squares; its flames put out
** as it begins; sinking, under for the minute, its breath held, past it drowned (the character: the bodies' time, part
** tend's; an actor dead of it told as a death, seen (step 7's, one15's), its remains where it sank).  The air it
** breathes too, every body's (air_here), but the dead's: they don't breathe (the user's Ac4, 2026-12-08: breathes), not
** marked in bad air, no breath held as they sink, never drowned.  The character's alone: its water told (WB_*), its
** swim's strenuous work (an actor's the one body clock's, B7, to come).  Its water the world's dwater by who (step 12's,
** one21e's), its body's move BM_WET and BM_AIR as it last stepped */
static unsigned wade_t (void)
{
    struct req* r;
    unsigned i;
    unsigned char d, b, sq, nb;
    signed char g;
    struct actor* q = &bd;

    wget ();
    nb = !breathes (ww);                        /* (The dead don't breathe) */
    air_here ();                                /* (The air, every body's: 2026-10-31, step 12's) */
    if (ww) {
        d = water_at (WA_BODY);
    } else {
        d = water_at (0);
        q = &HUB->pc;
    }
    b = band (wv.wet);
    wv.wet = d;
    hub_map (0);                                /* (water_at () leaves its chunk's bank in the window: the character's
                                                **   body the hub's) */
    q->move = (q->move & ~(BM_WET | BM_AIR)) | (d ? BM_WET : 0) | (wv.air && !nb ? BM_AIR : 0);   /* (In water, in bad
                                                **   air as it last stepped, every body's: its next step's mark, wbody.c's,
                                                **   the walk's zone_step; the minds' to leave it.  The dead breathe none) */
    if (!ww && band (d) != b) {
        event (E_BEAT, 0, WB_WATER | band (d) << 8 | (d & WET_RUNS ? 0x8000 : 0));
    }
    i = 0;
    if ((b = band (d)) < 3) {
        wv.swim = wv.under = 0;
        if (b) {
            i = b == 2 ? wstp : wstp >> 1;
        }
        goto out;
    }
    hub_map (0);
    if (!wv.swim || (int) ((unsigned) HUB->now - wv.swat) >= 0) {
        if (!wv.swim) {                         /* (Its flames out as it swims: HOUSE.md's) */
            for (b = 0; (i = items (i, IN_ACTOR | IN_DEN | IN_ITEM | IN_FLAGS, I_LIT)) != 0; ) {
                if (t_holder (i) == TO_KEY (ww)) {
                    item_at (i)->flags &= ~I_LIT;
                    b = 1;
                }
            }
            if (b) {
                if (ww) {
                    den_lights (DL_OUT);        /* (Its lights' sum, the light layer: wlink.c's) */
                } else {
                    light_now ();
                    hub_map (0);
                    event (E_BEAT, 0, WB_DOUSED);
                }
            }
        }
        b = wk.who;                             /* (Its test by its sheet: ask_w's, the actor's work's) */
        wk.who = ww;
        wsteps = d & WET_RUNS ? -4 : 0;         /* (A stream's current: four steps harder) */
        g = ask_w (RS_TEST, P_SWIM, 0);
        wk.who = b;
        r = &HUB->slot[SLOT_WORLD];             /* (Its reply's w1 its squares, w2 its breath: the slot's still) */
        sq = RS_TEST_SQUARES (*r) > 60 ? 60 : (unsigned char) RS_TEST_SQUARES (*r);
        wv.breath = RS_TEST_BREATH (*r) > 255 ? 255 : (unsigned char) RS_TEST_BREATH (*r);
        if (!ww) {
            exert (GA_WORK, sq ? 600 : 1800);   /* (A minute's strenuous work; under, three times the book's) */
            hub_map (0);
        }
        wv.swat = (unsigned) HUB->now + 600;
        if (!sq) {                              /* (It sinks: under for the minute, the book's) */
            wv.swim = 1;
            if (!nb && ((wv.under += 60) > wv.breath || wv.under < 60)) {   /* (The dead hold no breath) */
                wv.under = 0xFF;                /* (Drowned) */
                if (ww) {
                    den_drowned ();             /* (Dead of it, told as a death (seen, its cry heard), its remains
                                                **   where it sank, its things on them: part harm's, step 7's) */
                }
                goto out;                       /* (The character's: the bodies' time tells the referee, part tend's,
                                                **   below) */
            }
            if (!ww) {
                event (E_BEAT, 0, WB_UNDER);
            }
        } else {
            if (!ww && (wv.under || !wv.swim)) {
                event (E_BEAT, 0, WB_SWIM | (G_OK (g) ? 0x100 : 0) | (wv.under ? 0x200 : 0));
            }
            wv.under = 0;
            wv.swim = sq;
        }
    }
    i = 600 / wv.swim;
    i = i > wstp ? i - wstp : 0;
out:
    wput ();
    if (wv.under == 0xFF && !ww) {
        bled ();                                /* (Drowned: the bodies' time tells the referee, part tend's; any body
                                                **   dead of its bleeding meanwhile told, part fight_blows's) */
        return 0;
    }
    return i;
}

/* Swimming where it is (I_WAIT's WA_TREAD, WA_DIVE: the UI's "swim" alone, "dive", 2026-11-10; HOUSE.md's water, its
** "not yet" of a swim's test treading water): out of its depth, the minute's swim tested now (wade_t's, its time made
** due: its grade's breath, a minute's strenuous work; a critical failure under, "You go under!"; under, up again,
** "You come up, gasping."); a dive, under on purpose after it (unless it sank), or deeper if it's under already: its
** breath held a minute more (past it drowned, the bodies' time), the minute's work three times a swim's, as a sinking's
** (WB_UNDER, its b 1: the UI's words its own).  dive's SS_DEN: body bd's tread (I_TREAD, its mind's: the user's Ac4,
** "Short of air", step 12's), the same test, every body's */
void __fastcall__ s_swim_still (unsigned char dive)
{
    ww = dive & SS_DEN ? bk + 1 : 0;
    dive &= ~SS_DEN;
    wget ();
    if (band (wv.wet) < 3) {
        return;
    }
    if (!dive || !wv.under) {
        wv.swat = (unsigned) HUB->now;
        wput ();
        wstp = 0;
        wade_t ();
        if (!dive || wv.under) {
            return;                             /* (A tread; or the dive's test sank it, under already) */
        }
    }
    if ((wv.under += 60) > wv.breath || wv.under < 60) {
        wv.under = 0xFF;                        /* (Drowned: the bodies' time tells the referee, as a sinking's) */
        wput ();
        bled ();
        return;
    }
    wput ();
    exert (GA_WORK, 1200);
    hub_map (0);
    event (E_BEAT, 0, WB_UNDER | 0x100);
}

/* A step's time the more, every actor's (the one step's, one13's: WORLD-MODEL.md's P2; wade's w: its actor times 256, its
** step): rubble clambered over, a step more (its time twice, slice 4.10's); the water's (wade_t's); a winged body none,
** the floor passing under it (B2).  Spent: the character's walk's next square the later and its end too, so a walk gets
** all the way, and a step's own time is spent (2026-11-03: dq0streamswim); an actor's on its ready */
unsigned __fastcall__ s_wade (unsigned w)
{
    static unsigned char* p;
    static unsigned t;

    ww = w >> 8;
    wstp = (unsigned char) w;
    t = 0;
    hub_map (0);
    if (!ww || bd.body != BD_WINGS) {
        p = ww ? at (bd.sn, bd.x, bd.y) : at (HUB->pc.sn, HUB->pc.x, HUB->pc.y);
        if (p && TILE (*p) == T_RUBBLE) {
            t = wstp;
        }
        t += wade_t ();
    }
    hub_map (0);
    if (ww) {
        bd.ready += t;
        return t;
    }
    pt0 += t;
    HUB->pc.ready += t;
    free_at += t;
    return t;
}

#pragma code-name (pop)
#pragma rodata-name (pop)
#pragma code-name (push, "SW_engage_CODE")
#pragma rodata-name (push, "SW_engage_RODATA")

unsigned char s_close_on (void);
static void __fastcall__ fight_begin (unsigned char k);
static void __fastcall__ fight_blow (unsigned char k);

/* What a thing swung does (rshouse.h's HOUSE_SWING, the house's: this part's own) */
static unsigned char __fastcall__ fight_swing (const struct kind* k)
{
    return HOUSE_SWING (k);
}

/* The thing named that strikes (the world's fstrike) a soft one (the house's: the user's, 2026-10-22, "if it is
** something soft ... it should reply with something like 'You attempt to batter the door with the noodle, but it seems
** ineffectual'"): its blow at k (the actor plus 1) one attempt, no harm, a round's time, told (E_BEAT's WB_SWAT), no
** fight begun of it; 1 if it was (the hub in the window after) */
static unsigned char __fastcall__ swatted (unsigned char k)
{
    unsigned char s;

    hub_map (0);
    if (!SK_IS_KIND (s = fstrike)) {
        return 0;
    }
    hub_map (KIND_BANK);
    s = fight_swing (CATALOGUE + SK_KIND (s));
    hub_map (0);
    if (s != IM_SOFT) {
        return 0;
    }
    busy (HUB->round);
    evb = SK_KIND (fstrike);                    /* (The thing swung: its words', step 12's) */
    event (E_BEAT, 0, E_BEAT_SWAT_W1 (k));
    return 1;
}

/* What it fights back with unbidden (the user's, 2026-10-22: what's in its hands): the thing it holds the referee
** would strike with (RS_WIELD: its main hand's first, slice 4.1b's), as a thing named is (SK_OF), but a soft one;
** else the best it holds (SK_BEST: its fists, its hands empty); its hand the world's fshand */
unsigned char in_hand (void);                   /* (Part work_done's: s_in_hand, below: the kind it would strike with, 0 its
                                                **   fists, or the best it holds) */
#pragma code-name (push, "SW_work_done_CODE")
#pragma rodata-name (push, "SW_work_done_RODATA")
static unsigned char wkh[3];                    /* (The kinds held as the referee was last asked, and its answer plus 1:
                                                **   the same hands, the same answer, not asked again (its RS_WIELD a
                                                **   fight-back's 100,000 cycles, the first letter of a line held behind
                                                **   one); part work_done's, with held_kinds, engage's room: fix3) */
unsigned char s_in_hand (void)
{
    struct req* r;
    unsigned char s;

    held_kinds ();
    if (wkh[2] && wkh[0] == held_k[0] && wkh[1] == held_k[1]) {
        s = wkh[2] - 1;
    } else {
        r = &HUB->slot[SLOT_WORLD];
        r->kind = RS_WIELD;
        r->actor = 0;
        RS_WIELD_THING (*r) = 0;
        RS_WIELD_HELD (*r)[0] = wkh[0] = held_k[0];
        RS_WIELD_HELD (*r)[1] = wkh[1] = held_k[1];
        r = hub_ask (SLOT_WORLD);
        s = RS_WIELD_WHICH (*r);
        r->state = REQ_FREE;
        wkh[2] = s + 1;
    }
    fshand = 0;
    if (!s) {
        return 0;
    }
    fshand = held_h[s - 1];
    return held_k[s - 1];                       /* (Its kind: engage's strike_of, a soft one none) */
}

/* What it fights back with, as the thing it'd strike with's kind says: a soft one's its fists (the house's swing, as
** engage's fight_swing).  Part work_done's, with in_hand (one16d's): a fight begun by a hostile's blow asks it of main's
** pc_blow as its blow is struck (fstrike), part engage not copied back after it (dq0fightcmd's "wait") */
unsigned char s_strike_of (void)
{
    unsigned char s = s_in_hand (), n;

    if (!s) {
        return SK_BEST;
    }
    hub_map (KIND_BANK);
    n = HOUSE_SWING (CATALOGUE + s);
    hub_map (0);
    return n == IM_SOFT ? SK_BEST : SK_OF (s);
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* What it fights back with (part work_done's s_strike_of, above: the kind's own, a soft one's its fists) */
unsigned char strike_of (void);

#define AIM_NONE        0xFF                    /* (A close-in's aim: no blow, walked up to) */
/* A blow's close-in begun (I_CLOSE: walked up to its target, then struck; engaged already, refused, the user's) */
void __fastcall__ s_close_go (const struct msg* m)
{
    unsigned char e;

    hub_map (0);
    if ((e = engager (HUB->pc.x, HUB->pc.y)) != 0 && e != I_CLOSE_FOE (*m)) {
        evb = E_TASK_ENGAGED_B (e, 0, 1);
        event (E_TASK, 0, E_TASK_ENGAGED_W1 (TE_ENGAGED, LT_NONE));
        return;
    }
    act.foe = I_CLOSE_FOE (*m);                /* (Planned: part intent_more's intent, act_plan, part engage's room) */
    paim = I_CLOSE_WALK (*m) ? AIM_NONE : I_CLOSE_AIM (*m);   /* (w1: walked up to, no blow: "go to the rat", the UI's) */
    pstrike = I_CLOSE_STRIKE (*m);
    pshand = I_CLOSE_HAND (*m) ? I_CLOSE_HAND (*m) : shand_of (pstrike);
    pfd = 0xFF;
    s_close_on ();
}

/* The close-in as the character's free (its walk done, or begun): beside its target, the blow struck (I_ATTACK's: a
** round); nearer than it was as it last set out, on again (it's moved); else out of reach still (told, TE_FAR).  A leg
** cut short at a third body walks on only if the way has cleared since the stop; a body still in its way ends it, told
** once, nothing more (the user's, 2026-12-10), its first leg's too, refused as it sets out.  2 if it's walking or
** striking, 0 if it's done */
unsigned char s_close_on (void)
{
    static unsigned x, y, px, py, dx, dy;
    static unsigned char k, leg;
    struct actor* a;

    hub_map (0);
    k = (act.foe - 1) & 7;
    a = &HUB->actor[k];
    px = HUB->pc.x;
    py = HUB->pc.y;
    if (a->state && a->sn == HUB->pc.sn) {
        x = a->x;
        y = a->y;
        if (beside (px, py, x, y)) {
            hub_map (0);
            act.foe = 0;
            if (paim == AIM_NONE) {
                return 0;                       /* (Gone up to it, no blow) */
            }
            fstrike = pstrike;
            fshand = pshand;
            faim = paim;
            fheld = 0;
            if (swatted (++k)) {
                return 2;                       /* (A soft thing's: one attempt, no fight) */
            }
            fight_begin (k | TE_QUIET);         /* (The walk over: the blow's round, and fighting on after it) */
            fight_blow (k);
            return 2;
        }
        dx = x > px ? x - px : px - x;
        dy = y > py ? y - py : py - y;
        if (dy > dx) {
            dx = dy;
        }
        if (dx < pfd || way_told) {             /* (Nearer; or cut short at a body, no nearer: on only if the way's
                                                **   cleared, else its end, below) */
            leg = pfd != 0xFF;                  /* (A later leg: its target moved on) */
            pfd = dx > 0xFE ? 0xFE : (unsigned char) dx;
            go_near = 1;                        /* (The nearest square it can reach, if the way can't reach its
                                                **   target's: out of reach still, TE_FAR, as it gets there) */
            walk_on = leg && way_told;          /* (A later leg after a stop at a third body a walk on: none but
                                                **   through a body still in its way, its end) */
            go_to (x, y);                       /* (No way at all: told, the walk's words) */
            go_near = 0;
            if (way_den) {
                walk_on = 0;                    /* (Cut short at a body still in its way, or refused as it set out,
                                                **   told once: its end, nothing more told (not TE_FAR); the UI's
                                                **   command kept, a follow's, let go: the user's, 2026-12-10) */
                act.foe = 0;
                event (E_TAKEN, 0, IR_NOT_HERE);
                return 0;
            }
            walk_on = 0;
            if (!move.on) {
                act.foe = 0;
            } else if (leg) {
                move.how = A_WALKED;            /* (Walked on: "You go over to it." told of its first leg alone) */
            }
            return move.on ? 2 : 0;
        }
    }
    act.foe = 0;
    evb = E_TASK_ENGAGED_B (k + 1, 0, 0);
    event (E_TASK, 0, E_TASK_ENGAGED_W1 (TE_FAR, LT_NONE));
    return 0;
}

/* ---- Fighting on (HOUSE.md's, the user's, 2026-10-20: "once engaged in combat, you should continue to attack your
** target as you can, without actively having to say "attack" each time"): a long task of its own (LT_FIGHT, the
** hub's pc_task: its foe the target plus 1, its done the blows struck), begun as the character attacks (I_ATTACK, a
** close-in come beside its target) and as a hostile enemy engages it (one striking at it, or one whose zone stops
** its walk: act.fight, looked at as it's free; not one that isn't hostile, a wary rat keeping its distance; not while
** it's senseless, but as it comes round, if it's engaged still).  As it's free, a blow at its target with what it
** holds, while the target's within reach and able; its target beaten (dead, senseless, out of reach), the next
** enemy engaging it, turned to (fight_foe: the one that struck at it last, else the first); none, the task over,
** told ("No foe is left beside you.": a senseless one left lying, "attack the rat" finishes it).  A command that
** takes time takes over (the UI's I_STOP, w1 1: its round out, then the command; fought on after it if an enemy
** engages it still), the player's stop ends it (the enemies engaging it then left be, fheld, till they've left it or
** it attacks); the free commands are the UI's, and an attack as it fights its target changed (fight_go).  Badly hurt
** as it fights (its health's band worse: rs.h's H_BADLY, H_CRITICAL), asked ("You're badly hurt.  Keep fighting?"),
** the blows going on at the real paces (a pause in a real-time fight would only cost it), the clock still at the
** turns pace till it's answered.  Tiring as it fights isn't decided: none yet.
**
** The forms to come (the user's, 2026-10-20) the same task: a missile weapon's, its target within range, seen, a
** clear line (fight_reach's), its next missile taken before each shot, none left the task over (fight_on's, by the
** blow), the next foe one in range (fight_foe's), an enemy engaging the character ending it, the melee's taking over
** (fight_on's, as it begins one); a setting of the player's widening where it begins ("autoengage with sword at close
** range": the zone and a square more, closed with; a missile weapon's bands), fight_foe's; an ally's, by its actor */
static unsigned char fhurt;                     /* (Its health's band as it began, or as it was last asked of) */
static unsigned char fsplit;                    /* (A split attack's other foe plus 1, I_ATTACK's split: struck at turn
                                                **   and turn about with its target while both stand, the verbs plan's
                                                **   B1, 2026-11-10; 0 none) */
static unsigned char fsaid;                     /* (The next blow the player's: at its target whatever its state, if
                                                **   it's within reach, "attack the rat": one senseless finished) */

/* Its target k (the actor plus 1) within reach (beside the character, round no corner; a missile weapon's, to
** come: within range, seen, a clear line): 2, and able (on its stratum, conscious); 1, senseless; 0 neither (the hub
** in the window after) */
static unsigned char __fastcall__ fight_reach (unsigned char k)
{
    struct actor* a;
    unsigned ax, ay;
    unsigned char d;

    if (pshoot) {
        return shot_op (SO_REACH, k, 0);        /* (A missile's: within range, seen, a clear line, part missiles's) */
    }
    hub_map (0);
    a = &HUB->actor[(k - 1) & 7];
    if (!k || !a->state || a->sn != HUB->pc.sn) {
        return 0;
    }
    d = a->doing == DO_DOWN ? 1 : 2;
    ax = a->x;
    ay = a->y;
    if (!beside (HUB->pc.x, HUB->pc.y, ax, ay)) {
        d = 0;
    }
    hub_map (0);
    return d;
}

/* The foe it turns to, or begins on: a hostile enemy engaging the character (in its zone: on its feet, conscious,
** beside it round no corner; sensing it, not fleeing), not one the player's stopped fighting (fheld's, its bit let go
** once it isn't one); the one that struck at it last, else the first.  It plus 1, or 0 (the hub in the window after).
** (A setting of the player's, to come, widens it: a hostile within its range) */
static unsigned char fight_foe (void)
{
    static unsigned char k, f, b;
    struct actor* a;
    unsigned ax, ay;

    if (pshoot) {
        return pc_shot (0xFF);                  /* (A missile's: the nearest hostile it can shoot at, part shots's) */
    }
    for (k = f = 0; k < NACTORS; ++k) {
        hub_map (0);
        a = &HUB->actor[k];
        b = 1 << k;
        if (a->state == 1 && a->sn == HUB->pc.sn && a->attitude == AT_HOSTILE && a->pos != POS_PRONE &&
            a->doing != DO_ROAM && a->doing < DO_FLEE) {
            ax = a->x;
            ay = a->y;
            if (beside (HUB->pc.x, HUB->pc.y, ax, ay)) {
                if (!(fheld & b) && (!f || k + 1 == flast)) {
                    f = k + 1;
                }
                continue;
            }
        }
        fheld &= ~b;
    }
    hub_map (0);
    return f;
}

/* Fighting on begun at k (the actor plus 1, | TE_QUIET: begun by the player's blow, not worded): the long task, its
** target, told (the UI busy till it's done, a line it holds taking it over: TE_FIGHT); the hub in the window */
static void __fastcall__ fight_begin (unsigned char k)
{
    task (LT_FIGHT, 0);
    HUB->pc_task.foe = k & 0x0F;
    fhurt = HUB->pcsum.health;
    fsaid = 0;
    act.cut = 0;
    evb = k;
    event (E_TASK, 0, E_TASK_ENGAGED_W1 (TE_FIGHT, LT_FIGHT));
}

/* Its blow at k: the character busy its round, the blow posted (the world's ffoe) and struck, at the real paces at
** once, at the turns pace as the clock moves on (turns_run's); its record's (the hub in the window) */
static unsigned char ftired;                    /* (A level more tired by its fighting: asked, fight_on's) */
static unsigned char fdef;                      /* (Its blow left to main, struck as part engage's caller returns: 1 asked,
                                                **   | 2 left, | 4 what it strikes with reckoned there first (a fight
                                                **   begun, one19c's); part engage not copied back over part fight_blows for a return alone,
                                                **   40,000 cycles on a mid-round line's path, speed10's, 2026-11-22) */

static void __fastcall__ fight_blow (unsigned char k)
{
    unsigned long r;

    if (!pshoot && swatted (k)) {               /* (Its target changed as it fought, struck with a soft thing: one
                                                **   attempt, the fight over) */
        act.cut = 1;
        return;
    }
    r = HUB->pc.ready;
    busy (HUB->round);
    if (HUB->tpr && HUB->pc_task.done) {        /* (Fighting on at the real paces: its next round from the last one's end,
                                                **   as a denizen's, not from when the world came to it) */
        blow_due (k, &r);
        free_at = HUB->pc.ready -= HUB->now - r;
    }
    exert (GA_WORK, HUB->round);                /* (A round of fighting strenuous work: the user's, 2026-10-21, the
                                                **   book's second variant, a level each five minutes of it) */
    ftired |= wres;
    hub_map (0);
    HUB->pc_task.foe = k;
    ++HUB->pc_task.done;
    ffoe = k;
    if (HUB->tpr) {
        if (fdef) {
            fdef |= 2;                          /* (Struck by main at once, its caller's return: fdef's) */
        } else {
            pc_blow ();
        }
    }
}

/* The player's blow (I_ATTACK: a the one struck at, b the aim, x[1] what it strikes with): while it fights, its target
** changed, struck at as the character's next free; else struck now, a round of its time, and fought on after it */
void __fastcall__ s_fight_go (const struct msg* m)
{
    pshand = I_ATTACK_HAND (*m) ? I_ATTACK_HAND (*m) : shand_of (I_ATTACK_STRIKE (*m));   /* (The hand that holds it: said, else the main hand's
                                                **   first, slice 4.1b's) */
    hub_map (0);
    fstrike = I_ATTACK_STRIKE (*m);
    fshand = pshand;
    faim = I_ATTACK_AIM (*m) & ~AIM_SHOT;
    pshoot = (I_ATTACK_AIM (*m) & AIM_SHOT) != 0;   /* (A shot or a throw: part missiles's, fought on as a blow is) */
    fheld = 0;
    if (HUB->pc_task.kind == LT_FIGHT && !act.cut) {
        HUB->pc_task.foe = I_ATTACK_FOE (*m);
        fsaid = 1;
        return;
    }
    if (!pshoot && swatted (I_ATTACK_FOE (*m))) {
        return;                                 /* (A soft thing's: one attempt, no fight) */
    }
    fight_begin (I_ATTACK_FOE (*m) | TE_QUIET);
    fdef = 1;
    fight_blow (I_ATTACK_FOE (*m));
}

#define FW_RUN          0x80                    /* (act.fight's: a flight's run on, as it's free: disengage_go's) */
static unsigned char fleeh;                     /* (Its way) */

/* Fighting on as the character's free (the main loop's, while its long task's LT_FIGHT, or as an enemy may engage it,
** act.fight; idle 1, it wasn't busy: the UI at its prompt): fighting, a blow at its target if it's within reach and able
** (or the player's own, at one within reach), else at the next foe, turned to; none, the fight over, told.  Not
** fighting, a hostile engaging it begins it, told (after a command that took a fight over, act.fight 2, turned to).
** 2 if it's striking (or asking), 0 if it's done (E_READY), 3 if it was idle and still is */
unsigned char __fastcall__ s_fight_on (unsigned char idle)
{
    struct msg q;                               /* (Not static: a part's statics the main RAM's) */
    static unsigned char k, h, f;

    if (rs_live) {
        return idle ? 3 : 0;                    /* (The reach's steps under way, its command asked again first) */
    }
    fdef = 1;                                   /* (Its blow main's, as it returns: blow_left's) */
    hub_map (0);
    if (HUB->pc_task.kind == LT_FIGHT) {
        if (act.cut) {
            goto over;                          /* (Stopped, the player's or a command's: its round out, told as it
                                                **   stopped) */
        }
        if (HUB->pcsum.cond & C_STUNNED) {      /* (In shock, come round: in no state to fight, the referee's; the
                                                **   fight over, told) */
            evb = 1;
nofoe:
            event (E_TASK, 0, E_TASK_NOFOE_W1 (LT_FIGHT));
over:
            HUB->pc_task.foe = 0;
            if (HUB->tpr || ((h = act.fight) & 3) != 1) {
                return 0;
            }
            goto engaged;                       /* (The turns pace, its fight over by the hold's (broken free, a
                                                **   throw, a pin), a hostile engaging it still, no command taking it
                                                **   over (act.fight 2, its line held for its E_READY): fought on now,
                                                **   its E_READY after, not before (fighting on begun idle on the next
                                                **   pass, under the prompt, a line typed at it taken before its round
                                                **   or after as the keys fell: dq0zones' lindworm, Ti4, lock3's) */
        }
        if (pshoot) {                           /* (Shooting, an enemy engaging it: the melee's, with what it holds,
                                                **   a bow the book's stick; else on with its missiles) */
            pshoot = 0;
            if (!(pshoot = !fight_foe ())) {
                fstrike = strike_of ();
            }
        }
        h = fight_reach (k = HUB->pc_task.foe);
        if (fsplit && fight_reach (f = fsplit) == 2) {   /* (A split attack: the other foe struck at by turns while
                                                **   both stand; its target down, on to the other; the other down,
                                                **   its target's alone) */
            fsplit = k;                         /* (Its target down: struck at no more, the other's alone) */
            k = f;
            h = 2;
        } else {
            fsplit = 0;
        }
        if (h != 2 && (!h || !fsaid)) {
            if (!(k = fight_foe ())) {          /* (Its target beaten: the next, or none: told, but after a blow alone,
                                                **   its words enough, "You finish the giant rat where it lies.") */
                act.fight = 0;
                if (HUB->pc_task.done > 1) {
                    evb = pshoot << 1;          /* (A missile's: "No foe is left in your sights.") */
                    goto nofoe;                 /* (Told, the fight over: its code once, part engage's room) */
                }
                goto over;
            }
            evb = E_TASK_ENGAGED_B (k, 0, 1);
            event (E_TASK, 0, E_TASK_ENGAGED_W1 (TE_FIGHT, LT_FIGHT));
        }
        fsaid = 0;
        if ((h = HUB->pcsum.health) > fhurt && h >= H_BADLY && h <= H_CRITICAL) {
            fhurt = h;                          /* (Badly hurt as it fights: asked) */
            evb = h;
            if (!HUB->tpr) {
                q.kind = I_ASK;                 /* (The clock still at the turns pace till it's answered: then the
                                                **   blow) */
                I_ASK_WHY (q) = TE_ASK_HURT;
                task_word (&q);
                return 2;
            }
            event (E_TASK, 0, E_TASK_HURT_W1 (LT_FIGHT));     /* (The blows on as it asks) */
        }
        if (ftired) {                           /* (A level more tired: asked as a hurt's is, the blows on as it
                                                **   asks; the clock still at the turns pace) */
            ftired = 0;
            if (!HUB->tpr) {
                q.kind = I_ASK;
                I_ASK_WHY (q) = TE_ASK_TIRED;
                task_word (&q);
                return 2;
            }
            event (E_TASK, 0, E_TASK_W1 (TE_ASK_TIRED, LT_FIGHT));
        }
        fight_blow (k);                         /* (A missile weapon's, to come: its next missile taken first) */
        return 2;
    }
    if (act.fight & FW_RUN) {                       /* (A flight disengaged, free of them: a run on that way, part disengage's) */
        act.fight &= ~FW_RUN;
        if (!engager (HUB->pc.x, HUB->pc.y) && flee_on ()) {
            return 2;
        }
    }
    if (!((h = act.fight) & 1) && idle) {
        return 3;
    }
engaged:
    act.fight = 0;
    pshoot = 0;
    if (!(k = fight_foe ()) && HUB->pc_auto && (k = pc_shot (PS_AUTO)) != 0) {
        pshoot = 1;                             /* (None beside it, its auto-target range set: a hostile within it
                                                **   shot at, what it shoots with taken, part shots's; 2026-10-30) */
    }
    if (!k || grip || (HUB->pcsum.cond & C_STUNNED)) {
        return idle ? 3 : 0;                    /* (None; or it's in shock, in no state to fight; or it holds one, its
                                                **   next move the player's: HOUSE.md's grappling) */
    }
    fight_begin (h & 2 ? k | TE_STILL : k);    /* (A hostile engaging it: fought back, at the middle, with what it
                                                **   holds; after a command that took a fight over, turned to) */
    faim = Z_MID;
    if (!pshoot) {
        if (HUB->tpr && fdef) {                 /* (Its blow main's: what it strikes with reckoned there too, before
                                                **   the blow (blow_left's), not here, part work_done copied in over
                                                **   this part and this part copied back for its few lines' rest:
                                                **   38,000 cycles of dq0fightcmd's "wait" at a hostile's blow,
                                                **   one19c's.  Its fists meanwhile: no soft thing swatted with) */
            fstrike = SK_BEST;
            fdef = 4;
        } else {
            fstrike = strike_of ();
        }
    }
    fight_blow (k);
    return 2;
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part engage_test: a grope's (the engage initiative test part zones's, one16b's: any pair's) */
#pragma code-name (push, "SW_zones_CODE")
#pragma rodata-name (push, "SW_zones_RODATA")

/* ---- The engage initiative test (HOUSE.md's, the user's, 2026-10-20; the book's optional rule): as one engages
** another (eng the one whose move did it, def the other: 0 the character, else an actor's entry plus 1; any pair, one16b's:
** the two beside each other, each on its feet, awake and not senseless), both test their quickness (the referee's RS_CONTEST, P_INITIATIVE each), and a
** defender that does better gains a tactical advantage, an action more at once: it strikes first (a blow before the
** engager's, told so: FW_FIRST), or an actor that would rather, one not hostile, disengages (a square back out of
** reach, wbody.c's: told, TE_AWAY; cornered, it strikes).  The character's blow first stops its long task, as a blow
** at it does.  Its callers': a walk come into an enemy's zone, a close-in come beside its target (step_on's), an enemy
** come up beside another, an actor or the character (wbody.c's zones: def 0 the character); none under dq0 -I (the
** tests'), nor while the character climbs, nor with it hidden.  The walk's (eng 0) def is zone_step's: an enemy plus 1
** (| TE_STILL, engaged with it already: none), 0xFF the close-in's target.  1 if the defender struck first, 2 if it backed
** away, 0 neither */
unsigned char __fastcall__ s_engaged (unsigned char eng, unsigned char def)
{
    struct req* r;
    struct actor* a;
    unsigned char f, z, i, s;
    unsigned x[2], y[2];
    unsigned char sn[2];

    if (def == 0xFF) {
        def = act.foe;
    }
    if ((def & TE_STILL) || noinit) {
        return 0;
    }
    for (i = 0; i < 2; ++i) {                   /* (Each side where it is, able to: the character not hidden nor
                                                **   climbing; an actor on its feet, awake, not senseless) */
        s = i ? def : eng;
        hub_map (0);
        if (!s) {
            if (ST_HID (HUB->pc.state) || (move.on && move.how == A_CLIMBING)) {
                return 0;
            }
            x[i] = HUB->pc.x;
            y[i] = HUB->pc.y;
            sn[i] = HUB->pc.sn;
        } else {
            a = &HUB->actor[(s - 1) & 7];
            if (!a->state || a->pos == POS_PRONE || (unsigned char) (a->doing - DO_DOWN) < 2) {
                return 0;
            }
            x[i] = a->x;
            y[i] = a->y;
            sn[i] = a->sn;
        }
    }
    if (sn[0] != sn[1] || (unsigned) (x[0] - x[1] + 1) > 2 || (unsigned) (y[0] - y[1] + 1) > 2) {
        return 0;
    }
    r = &HUB->slot[SLOT_WORLD];
    r->kind = RS_CONTEST;
    r->actor = eng;
    r->other = def;
    RS_CONTEST_PURPOSE (*r) = RS_CONTEST_AGAINST (*r) = P_INITIATIVE;
    RS_CONTEST_STEPS (*r) = 0;
    RS_CONTEST_OSTEPS (*r) = 0;
    r = hub_ask (SLOT_WORLD);
    f = RS_CONTEST_BETTER (*r);
    r->state = REQ_FREE;
    if (f != 2) {
        return 0;                               /* (The engager as quick, or quicker: as it was) */
    }
    if (def) {
        f = den_first ((def - 1) & 7, eng);     /* (Its blow first at the engager, or it backs away: part zones's) */
        if (!eng) {
            if (f == 2) {
                act.foe = 0;                    /* (Backed away: a close-in on it given up, the player's to say
                                                **   what next) */
                evb = def;
                event (E_TASK, 0, E_TASK_ENGAGED_W1 (TE_AWAY, LT_NONE));
            }
            pc_hit = 0;                         /* (Its walk stopped already: a blow at it first no stop more) */
        }
        return f;
    }
    f = ffoe;                            /* (The character's blow first, at the middle: one it had posted
                                                **   kept) */
    z = faim;
    ffoe = eng;
    faim = Z_MID | FW_FIRST;
    pc_blow ();
    hub_map (0);
    ffoe = f;
    faim = z;
    pc_hit = 1;
    act.fight |= 1;                                 /* (And fought on, a hostile one: part engage's) */
    return 1;
}

#pragma code-name (pop)
#pragma rodata-name (pop)
#pragma code-name (push, "SW_engage_test_CODE")
#pragma rodata-name (push, "SW_engage_test_RODATA")

/* ---- A grope (HOUSE.md's, the user's, 2026-10-20; the book's: a thing handled in a fight): a thing of kind k taken
** up, drawn or put away while the character's engaged (part engage's zone) is a test of its hands (the referee's
** P_GROPE); 1 if it failed, its words in the hub's text ("You fumble for the sword.": the round wasted, the caller's),
** 0 if it went, or the character isn't engaged (dq0 -I: never tested); the hub in the window after */
unsigned char __fastcall__ s_fumble_try (unsigned char k)
{
    char w[16];
    struct req* r;
    signed char g;

    hub_map (0);
    if (noinit || rs_live || !zone_step (HUB->pc.x, HUB->pc.y, HUB->pc.x, HUB->pc.y)) {
        return 0;                               /* (rs_live: the reach's steps' last, tested as each began) */
    }
    hub_map (0);
    r = &HUB->slot[SLOT_WORLD];
    r->kind = RS_TEST;
    r->actor = 0;
    RS_TEST_PURPOSE (*r) = P_GROPE;
    RS_TEST_HOW (*r) = 0;
    RS_TEST_STEPS (*r) = 0;
    r = hub_ask (SLOT_WORLD);
    g = RS_TEST_GRADE (*r);
    r->state = REQ_FREE;
    if (G_OK (g)) {
        return 0;
    }
    hub_map (KIND_BANK);
    strcpy (w, CATALOGUE[k].name);
    hub_map (UI_BANK);
    strcpy (UIREC->things_text, "You fumble for the ");
    strcat (UIREC->things_text, w);
    strcat (UIREC->things_text, ".");
    hub_map (0);
    return 1;
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part disengage: disengaging */
#pragma code-name (push, "SW_disengage_CODE")
#pragma rodata-name (push, "SW_disengage_RODATA")

/* ---- Disengaging (HOUSE.md's, the user's, 2026-10-21: the book's, Combat 7): an engaged character moves a square,
** then, if it's no longer engaged, a half-move more (its walk's squares a round), straight on (step_to's: a wall, a
** ledge, a denizen stops it; another enemy's zone, step_on's), with no blow that round; the only way an engaged one
** moves.  The way the player's, else away from the foe engaging it (the nearest way open to that: straight away, half
** left or right, then aside; a passage's four alone).  A flight the same, then, free of them, a run on that way
** (fight_on's, FW_RUN); not engaged, a run from the nearest foe near.  Engaged still after it, fought on (act.fight's) */

/* The nearest foe within a dozen squares of the character (hostile or unfriendly, on its feet), plus 1; or 0 */
static unsigned char near_foe12 (void)
{
    unsigned char k, f, d, best;                /* (Not static: a part's statics the main RAM's) */
    struct actor* a;
    unsigned dx, dy;

    for (k = f = 0, best = 13; k < NACTORS; ++k) {
        hub_map (0);
        a = &HUB->actor[k];
        if (!a->state || a->sn != HUB->pc.sn || a->pos == POS_PRONE || (unsigned char) (a->doing - DO_DOWN) < 2 ||
            a->attitude > AT_UNFRIENDLY || !(*at (a->sn, a->x, a->y) & T_VIS)) {
            continue;                           /* (One it can't see isn't fled from: nothing given away, 2026-11-03) */
        }
        hub_map (0);
        dx = a->x > HUB->pc.x ? a->x - HUB->pc.x : HUB->pc.x - a->x;
        dy = a->y > HUB->pc.y ? a->y - HUB->pc.y : HUB->pc.y - a->y;
        d = dx > dy ? (dx > 12 ? 13 : (unsigned char) dx) : (dy > 12 ? 13 : (unsigned char) dy);
        if (d < best) {
            best = d;
            f = k + 1;
        }
    }
    hub_map (0);
    return f;
}

/* The square beside the character on heading h open to step onto (its floor passable, no denizen on it; in a
** passage, the four ways alone): 1 (dens_where's first) */
static unsigned char __fastcall__ open_to (unsigned char h)
{
    unsigned x, y;
    unsigned char* p;
    unsigned char sn;

    hub_map (0);
    sn = HUB->pc.sn;
    x = HUB->pc.x + head_x[h];
    y = HUB->pc.y + head_y[h];
    return ((h & 1) == 0 || room_of (sn, HUB->pc.x, HUB->pc.y) != 0xFF) && (p = at (sn, x, y)) != 0 && T_PASS (*p) &&
        !den_on (x, y);
}

/* A flight's run on, free of the foes after its disengage (fight_on's): the way on open, a run that way, 1 */
unsigned char s_flee_on (void)
{
    dens_where ();
    if (!open_to (fleeh)) {
        return 0;                               /* (Cornered: the disengage enough) */
    }
    act.fight = 0;
    runs = GA_RUN;
    step_to (fleeh, 250, 0);
    runs = 0;
    hub_map (0);
    return move.on;
}

/* I_DISENGAGE (w1 the way, H_*, 0xFF away; w2 1 a flight): begun, told (E_TASK TE_BREAK), or none (TE_FREE) */
void __fastcall__ s_disengage_go (const struct msg* m)
{
    static const unsigned char off[5] = { 0, 1, 7, 2, 6 };
    unsigned char e, h, k, n, f;
    unsigned x, y;

    dens_where ();
    hub_map (0);
    x = HUB->pc.x;
    y = HUB->pc.y;
    f = I_DISENGAGE_FLIGHT (*m) != 0;
    e = zone_step (x, y, x, y);                 /* (The enemy engaging it, part engage's: a close-in's target beside it,
                                                **   that one) */
    if (!(e = e == 0xFF ? act.foe : e & 0x3F)) {
        if (!f || !(e = near_foe12 ())) {
            evb = f;                            /* (Not engaged; or a flight with none near to flee) */
            event (E_TASK, 0, E_TASK_FREE_W1 (LT_NONE));
            return;
        }
        f = 2;                                  /* (A run from one not engaging it) */
    }
    h = I_DISENGAGE_WAY (*m);
    if (h > H_NW) {                             /* (Away from it: the nearest way open) */
        hub_map (0);
        h = bearing ((int) x - HUB->actor[(e - 1) & 7].x, (int) y - HUB->actor[(e - 1) & 7].y);
        for (k = 0; k < sizeof off && !open_to (n = (h + off[k]) & 7); ++k) {
        }
        if (k == sizeof off) {
            evb = 2;                            /* (No way back open) */
            event (E_TASK, 0, E_TASK_FREE_W1 (LT_NONE));
            return;
        }
        h = n;
    }
    hub_map (0);
    n = HUB->pcsum.gstep[GA_WALK];
    n = f == 2 ? 250 : 1 + HUB->round / (n ? n : 10);    /* (A square, a half-move more: the walk's squares a round) */
    evb = E_TASK_BREAK_B (e);
    event (E_TASK, 0, E_TASK_BREAK_W1 (f));
    fleeh = h;
    act.fight |= f == 1 ? FW_RUN | 1 : 1;           /* (Free of them, a flight's run on: fight_on's; engaged still,
                                                **   fought on) */
    runs = f == 2 ? GA_RUN : 0;
    step_to (h, n, !f);                         /* (Backing away facing the foe; a flight turned to run) */
    runs = 0;
}

/* A wait begun (I_WAIT's, part intent_few's, its time busy): engaged (not a sleep, nor a timed work), a pass (the book's,
** Combat 7), its round active combat, strenuous work as a round fought is (the book's second variant of combat
** fatigue: every round of it, whatever's done in it; HOUSE.md's fighting on, 2026-10-31), a longer wait's rest after
** its first round */
void __fastcall__ s_passed (const struct msg* m)
{
    unsigned t;

    hub_map (0);
    if (I_WAIT_BUSY (*m) || (I_WAIT_HOW (*m) & WA_SLEEP) || !zone_step (HUB->pc.x, HUB->pc.y, HUB->pc.x, HUB->pc.y)) {
        return;
    }
    hub_map (0);
    t = HUB->round;
    if (!(I_WAIT_HOW (*m) & WA_MIN) && I_WAIT_TENTHS (*m) && I_WAIT_TENTHS (*m) < t) {
        t = I_WAIT_TENTHS (*m);                 /* (A wait of less than a round said) */
    }
    free_at += t;
    exert (GA_WORK, t);
    hub_map (0);
}

#pragma code-name (pop)
#pragma rodata-name (pop)

unsigned char pc_waited;                        /* (A wait's end, its eyes and the time it believes looked to: the
                                                **   knockout's too, wfight.c's) */

void __fastcall__ ways_first (unsigned char d);  /* (Part ways's: a climb's ways worked out first) */
void scene (void);                              /* (Part scene's: a test's scene, the world's part: wscene.c) */

/* An intent carried out, the UI's: a step, a walk, a climb (each answered at once: the main RAM's); a turn, a wait
** and the quit part intent_few's (intent_few: slice 4.2's, the main RAM's room); the rest part intent_more's (intent_more) */
#pragma code-name (push, "ROMCODE")
#pragma rodata-name (push, "RODATA")
/* A way word's walk or step (h: its heading, | 16 a walk, | 8 a step; intent's: out_told 2), its pace known and the
** character's square (here, paced): its first words before its way's worked out, if its first square's walkable and no
** denizen's on it, where the UI can't say them at once (the dark, a light at its feet; in the light the UI's said them, the
** world's not again).  Its way worked out first (go's), the walk across a room and what's felt ahead were three parts
** swapped in and out, the words some 775,000 cycles from Enter (a felt walk's 1.1M to 1.5M); about 260,000 now (fw5).  A
** walk not felt for, or a step: its set-off words (out_told 1); a walk felt for, the felt walk's own, "You feel your way
** north." (dark_way's not again: 3), the way it sets out, as the UI's at once in the light, not the way it'll face at its
** end, a passage's bend.  Part step_to's: part walks's room, 2026-11-19 */
void __fastcall__ s_out_early (unsigned char h)
{
    unsigned char d = h & 7;

    out_told = 0;
    if (!step8 (sn_, mx, my, d) || den_on (mx + head_x[d], my + head_y[d])) {
        return;
    }
    if ((h & 8) || !feel_) {
        out_tell (h);
        out_told = 1;
    } else if (lim_ == 250) {
        event (E_BEAT, 0, WB_FEEL | (unsigned) (d | rush_ << 4) << 8);
        out_told = 3;
    }
}

/* A small move (I_STEP: DUNGEON.md's; part on_it's since 2026-11-03, a small part's copies for part walks's; its own,
** part step_to, since 2026-11-17: the things' search in 47 copied in twice a step, across's call between, 18,000 cycles
** each, a step's first words behind them): n squares on heading h (the UI's: by the words, else by the pace), its facing
** kept if keep (backing up, a step aside); in a room straight
** across its floor (across's rules: its edge, a ledge, a denizen or a trap stops it), in a passage along it (go's,
** walk's: a fork, a door or a denizen stops it) */
void __fastcall__ s_step_to (unsigned char h, unsigned char n, unsigned char keep)
{
    unsigned char r;

    dens_where ();
    here ();
    paced ();
    if (out_told == 2) {
        out_early (h | 8);                      /* (Its first words now, intent's) */
    }
    npath = 0;
    lim_ = n;
    move.on = 0;
    if ((r = room_of (sn_, mx, my)) != 0xFF) {
        across (h, r);
    } else {
        go (h);
    }
    lim_ = 250;
    hub_map (0);
    if (move.on && (move.how == A_CROSSED || move.how == A_WALKED || move.how == A_STEPPED)) {
        move.how = A_STEPPED;
        if (keep) {
            move.face = HUB->pc.face;
        }
    }
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* A way set out on, a plain step's or a walk's (the heading, | 8 a step, | 16 a walk: E_VIEW V_SETOFF's b), told as it begins: its first
** words at once, its look as it gets there (the user's D17: a step's first letter was its look's, a second on; only one
** that's under way, what stops it at once its own words) */
static unsigned go_eq;                          /* (turn's, turns_run's: the events the denizens have had their turn at) */
unsigned char out_told;                         /* (A walk's first words told before its way was worked out, 1 its set-off,
                                                **   3 its felt words: s_go's; 2, it may be, intent's) */
void __fastcall__ out_tell (unsigned char h)
{
    hub_map (0);
    evb = h;                                    /* (Its way, | 8 a step, | 16 a walk) */
    h = HUB->eq_head == go_eq;
    view (V_SETOFF);
    if (h) {
        hub_map (0);
        go_eq = HUB->eq_head;                   /* (Its words alone: no turn of the denizens' for them, turns_run's) */
    }
    say_wait ();                                /* (The UI given the machine to say them: speed13, 2026-11-23) */
}

/* A move's first words just told (out_tell's, link_out's): the UI given the machine to say them, the world asleep till it
** has (ui_eq's), SAY_WAIT at most: their first letter's window the UI's and the console's, not the move's part copies'
** after it (speed12's for a climb, the user's D17; a walk's and a step's too, speed13).  At the turns pace too (one19c's,
** 2026-12-04: a climb's "You start down the ladder." told after part dungeon_begin's copy and the stratum below's
** asking, 638,247 cycles of dq0fightcmd's "d"; the words the same, the world on as the UI's told them) */
#define SAY_WAIT        6                       /* (Ticks: some 107,000 cycles) */
static void say_wait (void)
{
    unsigned t;

    for (t = hy_ticks (); (unsigned) (hy_ticks () - t) < SAY_WAIT; ) {
        hub_map (0);
        if (HUB->ui_eq == (unsigned char) HUB->eq_head) {
            break;
        }
        hub_ring (T_UI);
        hub_sleep (1);
    }
}

static void __fastcall__ set_out (unsigned char h)
{
    if (move.on && !out_told) {
        out_tell (h);
    }
    out_told = 0;
}

/* A way between strata set out on (s_climb's: stairs, a ladder, a long slope, its kind k), told at once (E_VIEW V_SETOFF,
** its b 64 | k: the UI's turned_says), before the stratum below's grown and the walk to it (the user's, 2026-11-17: every
** command's first words at once); its words alone, no turn of the denizens' for them (set_out's).  A light the hands'
** rule left burning, no hand free for it: told left behind first ("You leave the torch behind.", part hands_free's, as a walk's
** is), not again as the climb's begun.  The ROM's, s_climb's */
#pragma code-name (push, "ROMCODE")
static void __fastcall__ link_out (unsigned char k)
{
    unsigned char alone;

    if (left_lit) {
        lit_back (I_CLIMB | LB_GO);
    }
    hub_map (0);
    alone = HUB->eq_head == go_eq;
    evb = 64 | k;
    view (V_SETOFF);
    if (alone) {
        hub_map (0);
        go_eq = HUB->eq_head;
    }
    say_wait ();
}
#pragma code-name (pop)

static void __fastcall__ intent (struct msg* m)
{
    if ((unsigned char) (m->kind - I_STOP) < 3) {   /* (I_STOP, I_GO_ON, I_ASK) */
        task_word (m);                          /* (The long task's: no rest begun) */
        return;
    }
    if ((HUB->pcsum.cond & C_FATIGUED || (HUB->pcsum.load & 2)) && HUB->now > free_at) {
        rest_go ();                             /* (Stood still since it was last free: rest, or a load's tiring, the
                                                **   referee's: part time_believed's) */
    }
    free_at = HUB->now;
    if (gany) {
        grip_moved (m);                         /* (Moving off: the hold let go, told; held, its try to break free:
                                                **   HOUSE.md's grappling, part grapple's) */
    }
    if (IS_MOVE (m->kind) && (HUB->pc.pos || (HUB->pcsum.cond & C_MOVE) || pmode) && legs (L_GO)) {
        return;                                 /* (Prone, its legs not whole: up first, or crawling; or no move:
                                                **   part legs's, slice 4.1b's) */
    }
    if (left_lit) {
        lit_back (m->kind);                     /* (A light the hands' rule set down burning: taken up again as a walk
                                                **   starts, a hand free, the user's, 2026-11-17: part hands_free's) */
    }
    switch (m->kind) {
    case I_GO:
        tgx = I_GO_X (*m);
        tgy = I_GO_Y (*m);
        out_told = 2;                           /* (Its set-off words perhaps told before its way's worked out: s_go's) */
        go (I_GO_HEAD (*m));
        set_out (I_GO_HEAD (*m) | 16);
        break;
    case I_CLIMB:
        if (I_CLIMB_WAY (*m) == DIR_DOWN) {
            ways_first (DIR_DOWN);              /* (Part ways not swapped in for a climb up: its ways not wanted first) */
        }
        climb (I_CLIMB_WAY (*m));
        wfresh = 0;                             /* (Its ways not taken as fresh after: another walk's own) */
        break;
    case I_STEP:
        out_told = 2;
        step_to (I_STEP_HEAD (*m), I_STEP_SQUARES (*m), I_STEP_KEEP (*m) != 0);
        set_out (I_STEP_HEAD (*m) | 8);
        break;
    case I_WAIT:
    case I_TURN:
        intent_few (m);                         /* (Part intent_few's) */
        break;
    case I_RISE:
        if (!(I_RISE_POS (*m) & POS_HIDE)) {    /* (Up, or down: part legs's straight, as part intent_more's I_RISE,
                                                **   its intent kept as it keeps it; not that part copied in and back
                                                **   round it, 45,000 cycles of "sit"'s, cmd1's) */
            memcpy (&lw_m, m, sizeof lw_m);
            legs (0x80 | I_RISE_POS (*m));
            break;
        }
    default:
        intent_more (m);                        /* (The rest: part intent_more's) */
        break;
    }
    if (left_lit && move.on) {
        lit_back (m->kind | LB_GO);             /* (None free, the walk begun: left behind, told) */
    }
}

/* Body b's news told the UI (E_BEAT's whose: 0 the character, else the actor's entry plus 1, | 0x80 a fall) as the
** character takes it, judged where it happens, as the world has it now (the body in hand its own copy, bd: a trap told
** on its square as it's set off, wstep.c's; another the hub's), not by the hub's copy as the UI reads it, the body
** stepped on since (hold round 3's, the coordinator's of 2026-12-15, P1: one body, one square, one moment; P3, every
** beat of another's alike): 1 seen, its square in the character's sight (the senses' marks, T_VIS: told_den's witness
** rule, E_DEN's seen; wthings.c's things seen), the body not hidden, on the character's stratum; 2 heard, a fall unseen
** within FALL_HEARD squares there ("You hear something fall.": said.txt's BEAT.unseen); else 0; the character's own 0.
** E_BEAT's sensed, the UI's to read (main.c's heard, its one judgment of the news).  Seen by the senses' own rules of
** perception (hold round 4, P1: the darkvision's edge one judgment; dens.c's dens_seen): its square in sight, a low
** body not past the character's darkvision's reach unlit (low_far's, the senses asked: unlit_at's LK_LOW).  Not by the
** sight record's room (SEE_DENS, the look's list's four: OPEN.md's W10, a defect of the record, not a rule of sight;
** hold round 5's, the coordinator's of 2026-12-15, section 7 and P1): a body in plain view is seen, however many others
** are.  The hub's header in the window after */
#define FALL_HEARD      8
#pragma code-name (push, "ROMCODE")
static unsigned bx, by;                         /* (in_sight's: the body's square; bsn its stratum) */
static unsigned char bsn;

/* Entry k's body (the body in hand its own copy, bd) in the character's sight by the senses' rules: not hidden, on
** the character's stratum, its square seen, and (a low one, the character with darkvision) not cut by its reach
** unlit */
static unsigned char __fastcall__ in_sight (unsigned char k)
{
    static const struct actor* a;
    static unsigned char st, pos;
    unsigned char* p;

    hub_map (0);
    a = k == bk ? &bd : &HUB->actor[k & 7];
    bx = a->x;
    by = a->y;
    bsn = a->sn;
    st = a->state;
    pos = a->pos;
    if (st != 1 || bsn != HUB->pc.sn || !(p = at (bsn, bx, by)) || !(*p & T_VIS)) {
        hub_map (0);
        return 0;
    }
    hub_map (0);
    if (pos && HUB->pcsum.darkvision) {
        low_pos = pos;
        st = unlit_at (bsn, bx, by);
        low_pos = 0;
        return !st;
    }
    return 1;
}

unsigned char __fastcall__ beat_seen (unsigned char b)
{
    static unsigned char k, n, s;

    if (!(k = b & 0x7F)) {
        return 0;
    }
    s = in_sight (--k);
    n = 0;                                      /* (A fall unseen, heard near) */
    if ((b & 0x80) && bsn == HUB->pc.sn && (unsigned) (bx - HUB->pc.x + FALL_HEARD) <= 2 * FALL_HEARD &&
        (unsigned) (by - HUB->pc.y + FALL_HEARD) <= 2 * FALL_HEARD) {
        n = 2;
    }
    return s ? 1 : n;
}

/* A blow's seen marks (E_FIGHT's words: EF_A_SEEN, EF_D_SEEN), its attacker's and its defender's (w's low byte and high:
** 0 the character, else the actor's entry plus 1), each by beat_seen, where it is now: the blow judged as the trap's
** strike, the fall and the cry of the same body at the same moment are (P1, P3: hold round 3's).  The hub's header in
** the window after */
unsigned char __fastcall__ ef_seen (unsigned w)
{
    return (beat_seen ((unsigned char) w) == 1 ? EF_A_SEEN : 0) | (beat_seen (w >> 8) == 1 ? EF_D_SEEN : 0);
}

/* A blow asked (RS_ATTACK, in the world's slot), w its attacker and its defender (ef_seen's): each side's seen marks as
** it begins first, where it's struck (the hub's w_bseen: the UI's fight_begin names them by it, its first words before
** the referee's answer; hold round 4's P3); the reply */
struct req* __fastcall__ blow_ask (unsigned w)
{
    HUB->w_bseen = ef_seen (w);
    hub_map (0);
    return hub_ask (SLOT_WORLD);
}
#pragma code-name (pop)

/* ==== Part intent_few: a turn, a wait, the quit (intent's; its own part, the main RAM's room: slice 4.2's) */
#pragma code-name (push, "ROMCODE")     /* (dq0wrom's since rt3's, 2026-12-10) */

/* Tired a level more by strenuous work (pc_tired): asked, soft, as it goes on (the main loop's: here, the main RAM's
** room, one20d's) */
void s_tired_ask (void)
{
    struct msg m;

    m.kind = I_ASK;
    m.who = 0;
    I_ASK_WHY (m) = pc_tired;
    pc_tired = 0;
    task_word (&m);
}
#pragma rodata-name (push, "RODATA")

/* A timed long task begun, t tenths long (a wait, a sleep; the timed work, a spell's casting to come, as they're
** longer): its length in tenths, or in minutes past what sixteen bits of them hold (LONG_T, 100 minutes: the long
** task's mins, its part done counted in minutes too, the lights' burning's, part burning's).  Part intent_few's (the main RAM's
** room) */
static void __fastcall__ task_for (unsigned char kind, unsigned long t)
{
    task (kind, t > LONG_T ? (unsigned) (t / 600) : (unsigned) t);
    HUB->pc_task.mins = t > LONG_T;
}

/* Stood still since it was last free (free_at: an intent's, and as the time it believes is seen to, part time_believed's): rest, or a
** load's tiring on its feet, the referee's (HOUSE.md's a load borne: standing or crouched, GA_STOOD; lying, sitting,
** kneeling, asleep or senseless, GA_REST).  Part rest_go's, small, its own (even2's, 2026-11-25: part intent_few's, 3,000 bytes
** copied in before a climb or any intent not its, 17,000 cycles of dq0pcfelled's "d"'s first letter, F1) */
#pragma code-name (push, "ROMCODE")
#pragma rodata-name (push, "RODATA")
void s_rest_go (void)
{
    if (HUB->pc_task.kind == LT_SLEEP && HUB->now >= HUB->pc.ready && !HUB->pc_task.asking) {
        HUB->pc_task.kind = LT_NONE;            /* (Woken, its eyes open: what it sees now, what's come told) */
        exert (GA_REST, 0);
        looked (0);
        if (HUB->look.ch) {
            view (V_STIR);
        }
        hub_map (0);
    }
    if (HUB->now > free_at) {
        exert (HUB->pc.pos & ~POS_CROUCHED ? GA_REST : GA_STOOD, HUB->now - free_at);
        hub_map (0);
        free_at = HUB->now;
    }
}
#pragma code-name (pop)
#pragma rodata-name (pop)

void __fastcall__ swim_still (unsigned char dive);   /* (Part water's) */

/* A rest begun, a sleep's or a rest's (I_WAIT's WA_SLEEP): each light burning within its reach put out first, told as it
** is (E_BEAT's limbs' row, its kind: one it carries WB_DOUSE, "You put out your torch."; one lying on its square or
** beside it, on a thing there or in one, a sconce's, WB_DOUSE_NEAR, "You put out the torch."; but one down in a pit
** from its edge, out of reach, H10's), the light it carries made again, a sconce's room's light after (the user's,
** 2026-11-17, "A rest puts a burning light out first", and 2026-11-18, L6: "every burning light within reach") */
static void rest_dark (void)
{
    const struct item* p;
    unsigned i, j, x, y, px, py;
    unsigned char k, w, d = 0, sn, ps, pw, last = 0, any = 0;

    hub_map (0);
    sn = HUB->pc.sn;
    x = HUB->pc.x;
    y = HUB->pc.y;
    if (!HUB->alight[0] && !(*at (sn, x, y) & T_VIS)) {
        hub_map (0);
        return;                                 /* (None carried, its square unlit: no light burns within its reach,
                                                **   the store not gone through, the rest begun as soon as ever) */
    }
    for (i = 0; (i = items (i, IN_ACTOR | IN_ITEM | IN_SQUARE | IN_FLAGS, I_LIT)) != 0; ) {
        for (j = i; (p = item_at (j))->where == IW_ITEM; j = p->x) {
        }                                       /* (Up to whoever has it, or where it lies: on_pc's walk, once) */
        pw = p->where;
        ps = p->sn;
        px = p->x;
        py = p->y;
        if (j == rs_pack || (pw == IW_ACTOR && !px)) {
            w = WB_DOUSE;
            d = 1;
        } else {
            if (pw != IW_SQUARE || ps != sn || px - x + 1 > 2 || py - y + 1 > 2 ||
                ((px != x || py != y) && TILE (*at (sn, px, py)) == T_PIT)) {
                continue;
            }
            w = item_at (i)->kind == last ? WB_DOUSE_MORE : WB_DOUSE_NEAR;   /* (Another of its kind: "You put out
                                                **   another torch.", not the same words twice) */
            if (j != i) {
                chart_late |= 2;                /* (In a sconce: its room's light, the main loop's) */
            }
        }
        k = item_at (i)->kind;
        item_at (i)->flags &= ~I_LIT;
        event (E_BEAT, 0, w | (unsigned) k << 8);
        last = w == WB_DOUSE ? 0 : k;
        any = 1;
    }
    if (d) {
        light_now ();
    }
    if (any) {
        see (0);                                /* (Looked about as the light's gone: "It is dark.", as a light put out
                                                **   is, I_LIGHT's) */
        view (V_DARK);
    }
    hub_map (0);
}

unsigned char ans_op, ans_was;                  /* (things.h's: a deed answered, its time the world's to spend) */
unsigned ans_t, ans_w2;

/* A deed answered (the things', a thing walked over to and taken up: things.c's ans_plan, wgame.c's take_up), its time
** spent as the reply's gone, the character busy with it, its E_READY to come (the one-path plan's step 1, 2026-11-26:
** the UI's I_WAIT and I_LIGHT after it once, hthings.c's s_after, the same intents now the world's own, taken as the
** UI's were).  The light rule (s_after's): lit, put out, or its light changed (it carried was), I_LIGHT, its look in
** the new light, its time the handling's (a light lit, its own: the kindle row's, every actor's); else a quiet wait.  ANS_SEE: looked about
** first (a thing taken up as the walk's done, act_next's 1 once) */
void s_ans_go (void)
{
    struct msg m;
    unsigned char op = ans_op & ~ANS_SEE;

    if (ans_op & ANS_SEE) {
        see (0);
    }
    ans_op = 0;
    hub_map (0);
    m.who = m.a = 0;
    m.w2 = I_WAIT_W2 (0, 0, 1);
    m.w1 = ans_t;
    m.kind = I_WAIT;
    if (op == ANS_WAIT) {
        m.w2 = ans_w2;
    } else if (op == IO_LIGHT || op == IO_DOUSE || HUB->alight[0] != ans_was) {
        m.kind = I_LIGHT;
        m.a = op == IO_LIGHT || HUB->alight[0] > ans_was;
        m.w1 = ans_t || op == IO_LIGHT ? ans_t : 1;   /* (A light lit, its handling's: the kindle row's from a flame, its
                                                **   tries spent as they went; 3 steps more before, one11's) */
        m.w2 = 0;
    }
    was_busy = tin = 1;                         /* (As an intent the UI sent: its E_READY as it's free, its own task) */
    lsq = HUB->cq.seq;
    if (!HUB->pc.doing) {
        intent (&m);                            /* (Senseless, none: as the main loop's) */
    }
    if (kst & KS_TIMED) {
        kst = KS_ARMED | KS_DONE;               /* (A timed work begun, the UI's request's: its end the world's as its time's
                                                **   up, the request again with IO_DONE, LW_ASK; the UI's command kept and
                                                **   carried out again before, main.c's reach 3 and 4) */
        act.cut = 0;
        act.work = LW_ASK;
        act_plan (AK_WORK);
    }
}

void __fastcall__ s_intent_few (struct msg* m)
{
    unsigned long t;

    hub_map (0);                                /* (Asked again by the things, the reach's own: a chunk's bank in the window
                                                **   then, and its time written there, 2026-11-04, the life soak's seed 71) */
    switch (m->kind) {
    case I_WAIT:                                /* (w1 tenths, or minutes, WA_MIN's: a long wait's, a sleep's) */
        t = I_WAIT_HOW (*m) & WA_MIN ? (unsigned long) I_WAIT_TENTHS (*m) * 600 : I_WAIT_TENTHS (*m) ? I_WAIT_TENTHS (*m) : HUB->round;
        if (act.work != LW_LID || HUB->pc.ready <= HUB->now + t) {
            spend (0, t);                       /* (Not one within a lock's work the world's begun meanwhile on the
                                                **   character's robbery's way, the longer: lid_begun's, as the sway's
                                                **   round's wait comes after it, one7's) */
        }
        if (I_WAIT_HOW (*m) & (WA_TREAD | WA_DIVE)) {
            swim_still (I_WAIT_HOW (*m) & WA_DIVE);   /* (Treading water, a dive: part water's, 2026-11-10) */
            hub_map (0);
        }
        if (I_WAIT_TASK (*m)) {                 /* (A timed work of the UI's, the things': its long task, its end
                                                **   the UI's as the character's free, not stopped) */
            if (ST_HID (HUB->pc.state)) {
                hid_op (HO_END | HW_OUT);
            }
            task (I_WAIT_TASK (*m), I_WAIT_TENTHS (*m));
            HUB->pc_task.what = 0x80 | I_WAIT_WHAT (*m);
            if (I_WAIT_HOW (*m) & (WA_DIVE | WA_PRAY)) {
                act.work = I_WAIT_HOW (*m) & WA_DIVE ? LW_DIVE : LW_PRAY;   /* (A dive's minute, a prayer's hour: its end
                                                **   the world's, work_done's, one20's) */
                act_plan (AK_WORK);
                act.cut = 0;
            }
            break;
        }
        pc_waited = 1;                          /* (Its eyes looked to as it ends: the senses') */
        burn_ask |= TS_ASK;                     /* (And the time it believes, as it begins and ends: part time_believed's) */
        if (I_WAIT_HOW (*m) & WA_SLEEP) {
            rest_dark ();                       /* (Its lights out first) */
        }
        if ((I_WAIT_HOW (*m) & WA_SLEEP) && (HUB->pc.pos == POS_STANDING || HUB->pc.pos == POS_CROUCHED)) {
            HUB->pc.pos = POS_PRONE;            /* (A sleeper lies down, every actor's: its load borne no more, up by
                                                **   the Rise as it goes on, the user's, 2026-11-03) */
        }
        if (!I_WAIT_BUSY (*m) && t > HUB->round) {
            task_for ((I_WAIT_HOW (*m) & (WA_SLEEP | WA_REST)) == WA_SLEEP ? LT_SLEEP : LT_WAIT, t);   /* (A wait longer than a round,
                                                **   or a sleep: a long task, in minutes past 100 of them; a rest awake) */
            if (HUB->pc_task.kind == LT_SLEEP) {
                npools &= ~PC_WOKE;             /* (A sleeper till it's struck: K11's, wfight.c's) */
                looked (0);                     /* (Its eyes shut: the senses' look sees nothing as it sleeps, HOUSE.md's) */
                exert (GA_REST, 0);             /* (And its hearing at half: the referee's summary) */
                hub_map (0);
            }
        }
        free_at = HUB->now;                     /* (Waiting: rest; engaged, a pass: part disengage's) */
        passed (m);
        if (!I_WAIT_BUSY (*m)) {
            evb = I_WAIT_HOW (*m);              /* (Its unit and its sleep, for the words: E_TIME's b) */
            event (E_TIME, 0, I_WAIT_TENTHS (*m) ? I_WAIT_TENTHS (*m) : HUB->round);
        }
        break;
    case I_TURN:
        HUB->pc.face = I_TURN_HEAD (*m);
        busy (stept);
        evb = 32 | ((HUB->pc.face + HUB->pc_skew) & 7);  /* (The heading it believes it faces now, | 32: the turn's
                                                **   words by it, the command queue not read as they're told, the
                                                **   user's, 2026-11-16) */
        view (V_FACING);                        /* (Its first words told at once, the look after: V_TURNED's) */
        see (0);
        view (V_TURNED);
        break;
    }
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part grapple (part portals's, wwin.c's, its room; 106 the placer's since, kept there 2026-11-21: moved to part step_to, the
** small move's, it cost a fight's first letters 100,000 cycles): a stretch of the map drawn as the character goes (slice 4.2's) */
#pragma code-name (push, "SW_grapple_CODE")
#pragma rodata-name (push, "SW_grapple_RODATA")

/* How true what it draws now is (the hub's pc_drawn: the referee's P_DRAW test, HOUSE.md's the map kept; a skill
** opened by it told, E_TASK's TE_LEARNT); its map's make the better or the worse for it (its quality, the mean of
** the last and this test's: a critical success 9, a marginal 6, a marginal failure 3, a critical 0); what it draws
** with used up by it (drawn_down's) */
static void drawn_down (void);
void s_draw_test (void)
{
    struct req* r = &HUB->slot[SLOT_WORLD];
    signed char g;
    unsigned char opened, q;
    unsigned i = 0, id = HUB->pc_map;

    here ();
    if (!HUB->alight[0] && dark ()) {
        return;                                 /* (No light to draw by, none of its own and its square unseen as it
                                                **   last looked: nothing drawn, nothing used up, HOUSE.md's the map
                                                **   kept, 2026-10-26) */
    }
    r->kind = RS_TEST;
    r->actor = 0;
    RS_TEST_PURPOSE (*r) = P_DRAW;
    RS_TEST_HOW (*r) = 0;
    RS_TEST_STEPS (*r) = 0;
    RS_TEST_OPENED (*r) = 0;
    r = hub_ask (SLOT_WORLD);
    g = RS_TEST_GRADE (*r);
    opened = RS_TEST_OPENED (*r);
    r->state = REQ_FREE;
    HUB->pc_drawn = g;
    if (opened) {
        event (E_TASK, 0, TE_LEARNT);           /* ("You start to learn drawing.": the UI's) */
    }
    q = g == G_WELL ? 9 : g == G_PASS ? 6 : g == G_FAIL ? 3 : 0;
    while ((i = items (i, IN_ACTOR | IN_ITEM, 0)) != 0) {
        if (ip->id == id) {
            ip->quality = (ip->quality + q + 1) >> 1;
            break;
        }
    }
    drawn_down ();
    hub_map (0);
}
#pragma code-name (pop)
#pragma rodata-name (pop)
#pragma code-name (push, "SW_portals_CODE")     /* (Things used up: part portals's still) */
#pragma rodata-name (push, "SW_portals_RODATA")

/* ---- Things used up (HOUSE.md's, the user's, 2026-10-23: "Ink, pencils, charcoal, etc., should be used up
** eventually"), one way for every kind, by its data (as a light's fuel is: the item's fuel, its minutes left, its whole
** life the catalogue's burns, FU_DRAW's): thing n used up by minutes (by), or, by none, one of a lot (qty: a missile's,
** slice 4.7's to call, its stub to come); used up, gone, told ("Your charcoal is worn to nothing.": E_BEAT's WB_SPENT, its
** kind): 1, else 0 */
static struct item* up;
static unsigned char upk;
unsigned char __fastcall__ s_use_up (unsigned n, unsigned char by)
{
    up = item_at (n);
    if (!(upk = up->kind)) {
        return 0;                               /* (Gone already) */
    }
    if (by && up->fuel > by) {
        up->fuel -= by;
        return 0;
    }
    if (!by && --up->qty) {
        return 0;
    }
    up->kind = 0;
    hub_map (0);
    event (E_BEAT, 0, E_BEAT_THING_W1 (WB_SPENT, upk));
    return 1;
}

/* A thing used up by its key (IO_USE, the UI's first aid: a bandage a dressing takes, slice 4.3's), the first the
** character carries: one of its lot used up (s_use_up's); IR_OK, or IR_NONE (none) */
unsigned char __fastcall__ on_pc (unsigned i);  /* (Part things's stub) */
unsigned char __fastcall__ s_use_key (const char* key)
{
    struct item q;
    unsigned i = 0, j;
    unsigned char kd, n, g = 0xFF, w, m;
    char k[8];

    for (n = 0; n < sizeof k - 1 && key[n] >= 'a'; ++n) {
        k[n] = key[n];                          /* (Its key; a digit after it the grade wanted, a bandage's, the
                                                **   referee's; a + after that, the old dressing kept, bloody: HOUSE.md's
                                                **   bandages, 2026-11-10) */
    }
    k[n] = 0;
    if ((unsigned char) (key[n] - '0') <= 9) {
        g = key[n] - '0';
    }
    while ((i = items (i, IN_ACTOR | IN_ITEM, 0)) != 0) {
        kd = item_at (i)->kind;
        w = ip->wear;
        m = ip->mat;
        hub_map (KIND_BANK);
        if (!m) {
            m = CATALOGUE[kd].mat;
        }
        if (!strcmp (CATALOGUE[kd].tool, k) && (g == 0xFF || CL_GRADE (m, w) == g) && on_pc (i)) {
            if (g != 0xFF && key[n + 1] == '+') {
                for (j = 1; j < ilim && item_at (j)->kind; ++j) {
                }
                if (j < ilim) {                 /* (The old dressing taken off: a bandage of its own, bloody, where the
                                                **   fresh one came from; none, the store full) */
                    if (j >= ihigh) {
                        ihigh = j + 1;
                    }
                    memcpy (&q, item_at (i), sizeof q);
                    q.qty = 1;
                    q.wear = CL_BLOODY;
                    q.flags &= ~I_NAMED;
                    if (q.where == IW_ACTOR) {  /* (Its lot in hand: the old one at its feet) */
                        hub_map (0);
                        q.where = IW_SQUARE;
                        q.sn = HUB->pc.sn;
                        q.x = HUB->pc.x;
                        q.y = HUB->pc.y;
                        q.flags &= ~(I_HELD | I_WORN);
                    }
                    q.id = ++item_at (0)->x;
                    memcpy (item_at (j), &q, sizeof q);
                }
            }
            kd = item_at (i)->wear;             /* (Water's wear: from still water, the flux's, feed.c's) */
            s_use_up (i, 0);
            hub_map (0);
            HUB->ireq.x = kd;
            return IR_OK;
        }
    }
    return IR_NONE;
}

/* A drawing's minutes (DRAW_USE: a room come into, a way walked, mapping on paper) off what it draws with (the map
** making's, chart_w: things.c's chart_now, as the light's made, the handy ones by their keys): a point (charcoal,
** chalk, a pencil), else its quill and its ink; one spent, the map making made again (light_now's) */
#pragma code-name (pop)
#pragma rodata-name (pop)
#pragma code-name (push, "SW_grapple_CODE")     /* (With the map's drawing, part grapple's) */
#pragma rodata-name (push, "SW_grapple_RODATA")
#define DRAW_USE        2
unsigned char __fastcall__ use_up (unsigned n, unsigned char by);  /* (Part portals's stub) */
static void drawn_down (void)
{
    if (chart_w[2] ? use_up (chart_w[2], DRAW_USE) : use_up (chart_w[3], DRAW_USE) | use_up (chart_w[4],
        DRAW_USE)) {
        light_now ();
    }
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part intent_more: the rest of the UI's intents carried out (intent's; its own part, the main RAM's room: slice 4.1's) */
#pragma code-name (push, "SW_intent_more_CODE")
#pragma rodata-name (push, "SW_intent_more_RODATA")

/* The walk worked out last stops at the trap on its way (tx_, ty_, from fx_, fy_: its chunk's, C's, made the
** frame's), to be set off as it gets there (or noticed in time: wtrap.c's): part intent_more's (the main RAM's room, slice
** 4.2's: only as a walk's worked out with a trap on its way) */
void s_on_way (void)
{
    unsigned ox = STRATUM (sn_).x0 + C->cx * CW, oy = STRATUM (sn_).y0 + C->cy * CW;

    tx_ += ox;
    ty_ += oy;
    fx_ += ox;
    fy_ += oy;
    hub_map (0);
    move.on = 1;
    move.how = A_STOPPED;
    move.sn = sn_;
    move.x = tx_;
    move.y = ty_;
    move.face = bearing ((int) (tx_ - fx_), (int) (ty_ - fy_));
    set_off (cut_t);
}

void __fastcall__ s_intent_more (struct msg* m)
{
    struct actq aq;
    unsigned char k, d;

    memcpy (&lw_m, m, sizeof lw_m);             /* (Kept: a tool's reach first, things.c's part room_tests) */
    if (ST_HID (HUB->pc.state) && m->kind != I_ATTACK && m->kind != I_CLOSE && m->kind != I_LOOK && m->kind != I_TRACE &&
        m->kind != I_RISE && !(m->kind == I_PORTAL && (I_PORTAL_ACT (*m) == PA_CHECK || I_PORTAL_ACT (*m) == PA_SEARCH))) {
        hid_op (HO_END | HW_OUT);               /* (Doing a thing: out of hiding, HOUSE.md's; a look, a blow, a position,
                                                **   a walk its own) */
    }
    switch (m->kind) {
    case I_QUIT:
        hub_map (0);
        HUB->quit = 1;
        break;
    case I_DIG:
        look_more (0, LM_ROPES);                /* (The dig's own part read in, the first time: things.c's) */
        start_dig (I_DIG_WAY (*m));
        break;
    case I_GOTO:                                /* (A square walked to, a feature's or a place's: as a thing's square
                                                **   walked over to alone, its walk on after a stop at a body the same,
                                                **   take_go's: the user's, 2026-12-10, every walk; bw's, 2026-12-11) */
    case I_TAKE:
        take_go (m);                            /* (Walked over to it, then taken up: wgame.c) */
        break;
    case I_CLOSE:
        runs = I_CLOSE_RUN (*m);                /* (A charge's: its walk at a run, a sprint, B1's) */
        close_go (m);                           /* (Walked up to it, then struck: part long_task's) */
        act_plan (AK_FOE);                      /* (Its close-in planned, act.foe, part engage's room) */
        runs = 0;
        break;
    case I_PORTAL:
        k = I_PORTAL_HAND (*m) ? I_PORTAL_HAND (*m) : shand_of (I_PORTAL_STRIKE (*m));
        hub_map (0);
        fstrike = I_PORTAL_STRIKE (*m);  /* (What it strikes with: the parser's; its hand, said or found) */
        fshand = k;
        want_ = I_PORTAL_WHICH (*m);
        tgx = I_PORTAL_X (*m);
        tgy = I_PORTAL_Y (*m);
        barw_ = I_PORTAL_BAR (*m);
        door_work (I_PORTAL_ACT (*m));
        break;
    case I_LIGHT:
        burn_ask = 1;                           /* (Its light's minutes left, the hub's, at once: part burning's) */
        spend (0, I_LIGHT_TENTHS (*m));        /* (Its handling's time, the rows', every actor's: one11's) */
        see (0);
        view (I_LIGHT_LIT (*m) ? V_LIT : V_DARK);
        break;
    case I_LOOK:
        look_way (I_LOOK_TENTHS (*m) | (I_LOOK_PEEK (*m) ? 0x8000 : 0));   /* (A look one way: part intent_more's; through a
                                                **   door's little window, LK_PEEK) */
        break;
    case I_ATTACK:                              /* (A round's blow, struck: at once; at the turns pace, as the clock
                                                **   moves on, the denizens' slice's first: turns_run; then fought on,
                                                **   part engage's) */
        if (I_ATTACK_AIM (*m) == (AIM_GRAPPLE | GM_LETGO)) {
            grip_off (1);                       /* (The hold let go: HOUSE.md's grappling, 2026-11-09) */
            break;
        }
        fsplit = I_ATTACK_SPLIT (*m);           /* (A split attack's other foe: fight_on's, B1's) */
        fight_go (m);
        break;
    case I_DISENGAGE:
        disengage_go (m);                       /* (The book's disengage: part disengage's) */
        break;
    case I_GIVE:                                /* (A gift, a meal, a drink, a wound bound: as a robbery, below) */
    case I_EAT:
    case I_DRINK:
    case I_TEND:
    case I_ROB:                                 /* (A robbery, a filch: the character's, judged as any robber's, its victim
                                                **   the intent's (wfight.c's s_den_rob, part den_store's: one17b's) */
        den_rob (m);
        break;
    case I_LOAD:                                /* (A launcher loaded, the missiles gathered: part gather's, slice 4.7's) */
        busy (load_go ());
        break;
    case I_GATHER:
        gath_op (GO_GATHER, I_GATHER_FAMILY (*m));
        break;
    case I_NOISE:                               /* (A noise made: words said, a yell, a knock, 2026-11-10: the denizens'
                                                **   E_NOISE, by its loudness, at its square or the character's; two
                                                **   seconds' work) */
        lw_m.kind = E_NOISE;
        if (!I_NOISE_X (lw_m)) {
            I_NOISE_X (lw_m) = HUB->pc.x;
            I_NOISE_Y (lw_m) = HUB->pc.y;
        }
        lw_m.t = HUB->now;
        hub_event (&lw_m);
        busy (20);
        break;
    case I_RISE:                                /* (Getting up, or down: part legs's; hiding oneself: part hide_self's) */
        if (I_RISE_POS (*m) & POS_HIDE) {
            hid_op (HO_GO);                     /* (Hiding oneself: part hide_self's) */
            break;
        }
        legs (0x80 | I_RISE_POS (*m));
        break;
    case I_TRAVEL:                              /* (A journey to a place named: part way_out's) */
        look_more (0, LM_ROPES);                /* (Its part read in, the first time: things.c's) */
        travel_go (m);
        break;
    case I_TRACE:
        tr_flush (0);                           /* (The traces read, the journal taken in first, then the time it
                                                **   takes: parts trace_store's, traces_read's) */
        k = I_TRACE_HOW (*m);
        hub_map (SIGHT_BANK);
        d = SIGHT->dark;
        hub_map (0);
        if (k == TRC_WALL) {                    /* (A wall looked at, its rock: the dig's part's wall_look, slice
                                                **   4.10's; three seconds) */
            dig_spell (DIG_LOOK);              /* (Part dig_spell's, the rock's code's) */
            busy (30);
            break;
        }
        if (k != TRC_FLOOR && (k == TRC_SMELL ? HUB->pcsum.smell != 0 : !d)) {
            act_get (aq, k == TRC_SMELL ? AC_SNIFF : AC_TRACK);
            busy (I_TRACE_TENTHS (*m) ? I_TRACE_TENTHS (*m) : aq.r.time);   /* (A track's minute, a sniff's three seconds, the
                                                **   act table's rows (every actor's: a hunter's sniff, wtrscent.c's): a
                                                **   timed work, its test, the reading, at its end: work_done's;
                                                **   too dark to see the floor, no nose, told at once) */
            act.work = LW_TRACE;
            act_plan (AK_WORK);
            lw_x = I_TRACE_FORM (*m);
            lw_y = I_TRACE_TENTHS (*m);
            k = k == TRC_SMELL ? LT_SNIFF : LT_TRACK;   /* (Begun, as part door_work's begun: its first words told) */
            task (k, went);
            HUB->pc_task.what = 0;
            act.cut = 0;
            evb = 0;
            event (E_TASK, 0, E_TASK_W1 (TE_BEGUN, k));
            break;
        }
        busy (traced (m));
        break;
    }
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* At the turns pace, the character busy: the clock moved on to when it's free, TURN_SLICE tenths at a time, the
** denizens given their turn at each (the hub's den_go, rung: they act, and say when they've done, I_DONE), and at the
** same clock after work of its own (an event told since their last: the character arrived, its work done, free
** again), so they act through all the time what it does takes, and the game's the same whatever the tasks' timing;
** waited for each time (their intents carried out as they come, the world asleep on its doorbell between), for as long
** as they take: thirty seconds at most without an intent from them, by the clock, not by its wakes (each intent
** rings it: a turn of many denizens woke it a thousand times, and a turn cut short at a count made the game turn
** on the tasks' timing); one
** that stuck is left to catch up as it can, late, till the character's next command.  The character's blow struck as the clock
** moves on, before it (its round's: the slice's first, seen by the denizens as they see the slice).  1 if it moved it
** on or gave them a turn */
#define TURN_WAIT       (30 * HY_TICK_HZ)       /* (The longest a turn's waited for: a stuck task's, not a slow one's) */


#define BEHIND          (den_done != HUB->den_go)
/* A test's scene posted, the world's part to do now (no intent's body in hand): at the turns pace one no line waits for
** (dq0SceneNow's, posted at words the UI tells) only between the denizens' turns, never in one, the minds not held for
** it in theirs (dq0d.c's held): its moment the turn's end it came in, not where the words fell among the minds'
** decisions (dq0highkinds' mattock let fall: a turn of the bandits broken off undecided at one lag, decided at
** another, the murmur heard or not; lock3's) */
void sc_put (void);                             /* (SC_PUT: jobs.s's, in assembly, the main RAM's room) */
static void den_run (void);                    /* (The denizens' intents carried out: below) */
static unsigned char __fastcall__ tasks_due (void);   /* (An actor's long task come to its end: below) */

static void turn (void)
{
    unsigned t0;

    go_eq = HUB->eq_head;
    ++HUB->den_go;
    hub_ring (T_DENIZENS);
    for (t0 = hy_ticks (); !late && BEHIND && (unsigned) (hy_ticks () - t0) < TURN_WAIT; ) {
        hub_sleep (1);                          /* (Waited for here, a tick at a time at most) */
        sc_put ();                              /* (A test's scene posted meanwhile, its part done here as at the main
                                                **   loop's top (no intent's body in hand), so the minds, held for it
                                                **   till it's in place, can put theirs and take their turn: thirty
                                                **   seconds waited, the minds late through a whole rest after, till
                                                **   fix2, 2026-11-24: dq0sleepsenses's bandit come too late to ask.
                                                **   At the turns pace a line's alone: SC_PUT's) */
        if (DEN_INTENTS ()) {
            den_run ();                         /* (Their intents carried out as they come: on its way, the wait
                                                **   begun again, so a long turn that's going isn't left late, only a
                                                **   stuck one, thirty seconds with none) */
            t0 = hy_ticks ();
        }
        if (ireq_due ()) {
            things ();                          /* (The UI's things meanwhile: what's carried ...; a deed too, jobs.s's) */
        }
    }
    late = BEHIND;
}

/* A turn's slice of the clock: TURN_SLICE; a long wait's or a sleep's, on to the next actor's moment (the soonest of
** their ready: none acts before it, the slices between theirs with nothing to do; resting, the actors' idle ways the
** coarser, the denizens' decide's), WAIT_SLICE at most (nothing near: the denizens away from it moved coarsely as
** ever, a move each when due; the lights burning down the slice's minutes at once), and no further than the lights'
** next look (burn_due: ten minutes on as it rests, a minute while the light it carries is near burning low, so it's
** told as it happens, the wait stopped as it goes out, at its minute); and no further than the soonest of the actors'
** long tasks' ends (the hub's dtask, t_end: each done at its time, as the character's is at its pc_ready, one2's) */
#define WAIT_SLICE      6000                    /* (Ten minutes: the book's rest a fatigue level, Skills' fatigue
                                                **   recovery) */
static unsigned char __fastcall__ wait_on (void);

#pragma code-name (push, "ROMCODE")     /* (Part lockstep's, turns_run's alone: the main RAM's room, one1's) */
#pragma rodata-name (push, "RODATA")
static unsigned slice (void)
{
    struct actor* a = HUB->actor;
    unsigned long r;
    unsigned char k;
    unsigned s, d;

    if (!wait_on ()) {
        return TURN_SLICE;
    }
    if ((r = HUB->now + WAIT_SLICE) > burn_due && HUB->round) {
        r = burn_due;                           /* (On to the lights' next look, a minute's or a rest's ten: a light
                                                **   burning low or out at its moment) */
    }
    for (k = NACTORS; k; --k, ++a) {
        if (a->state && a->ready < r) {
            r = a->ready;                       /* (A denizen about it: on to its moment) */
        }
    }
    s = r < HUB->now + TURN_SLICE ? TURN_SLICE : (unsigned) (r - HUB->now);
    if (t_live && (int) (d = t_end - (unsigned) HUB->now) > 0 && d < s) {
        s = d;                                  /* (An actor's long task done at its time) */
    }
    return s;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* The lockstep turns pace (hub.h's ui_want, w_idle: GAME-CRITIQUE.md's 6.4, lock1's): turns_run come to the
** character free (or asking) with nothing to do (no command being given, no intent of the UI's waiting, every event
** seen to by the UI, the denizens' turn done for what's told, the clock not to move on), and nothing else under way
** (its E_READY told, no move going on, no question owed, no job of its own due, the denizens' intents all
** carried out), found so twice, nothing told, done or intended between (the events', the denizens' and their intents'
** places, the bodies' changes the same), the minds round their loop again between (rung to it), so what they set going
** after their turn's end is in by then: the UI's count given back, the UI's next line taken.  And before any of it the
** world's own jobs due done, the character's E_READY after them (1: the pass ended there; lock2's, 2026-11-25).
** jobs.s's, part lockstep (the main RAM's room); the hub's header in the window */
unsigned char lockstep (void);                  /* (1: its own jobs first, the pass ended) */

/* The character's time up (its 32 bits compared once, here: the main RAM's room, lock2's) */
static unsigned char ready_now (void)
{
    return HUB->now >= HUB->pc.ready;
}

/* At the turns pace, the events told the UI hasn't seen to yet (what it does about them, a question of a sound, a
** senseless wait, its answer's intents: at this moment of the game whatever the tasks' timing, 2026-11-04): 1.  2, no
** turn either: the real paces, paused, held, a command being given (it waits on the world) or dead.  0: quitting, or
** none.  The world does nothing of its own while it's 1 (even1's, 2026-11-25): it waits at the top of the main loop's
** pass and before its turn (ui_behind's), takes no intent after one that told the UI something, nor goes on with the
** pass after it.  Its jobs run, its clock stepped, the intents taken one after another, as the UI was behind or not,
** made a game turn on the tasks' timing: a sleep's question and its answer (dq0 -a's "go on") taken in one pass or in
** two, the time believed reckoned before the answer or after it, the lights' minute's look at another moment, the
** rolls after them another way (dq0wakeblow's and dq0digact's turns-pace games parted between two layouts) */
unsigned char ui_state (void);                  /* (jobs.s's: in assembly, in the main RAM, its room; the hub's header in
                                                **   the window) */

unsigned char ui_behind (void);                 /* (Part lockstep's, below: s_ui_behind) */
unsigned char ui_stuck;                         /* (ui_behind's: the UI stuck, let by: TURN_WAIT waited, till it's seen to the
                                                **   events) */
unsigned char turns_run (void);                 /* (Part lockstep's, below: s_turns_run) */
#pragma code-name (push, "ROMCODE")     /* (Part lockstep, with jobs.s's quiet: the main RAM's room, even1's) */
#pragma rodata-name (push, "RODATA")
unsigned char s_lockstep (void);

/* ui_state's 1 waited out a tick at a time, the UI's things served meanwhile and nothing else: 1 as it waits.  A stuck
** UI let go by after TURN_WAIT, as a turn's (its start's tick | 1, never 0: the first look "+ 1", or an even tick's
** let it by at once, as the tasks' timing fell: even1's).  Else ui_state's */
unsigned char s_ui_behind (void)
{
    static unsigned ui_t;
    unsigned char k;

    if ((k = ui_state ()) != 1) {
        if (!k) {
            ui_t = ui_stuck = 0;
        }
        return k;
    }
    if (!ui_t) {
        ui_t = hy_ticks () | 1;
    }
    if ((unsigned) (hy_ticks () + 1 - ui_t) < TURN_WAIT) {
        if (ireq_due ()) {                      /* (A things deed of the character's at the ring's tail too (WHO_DEED's):
                                                **   kept and served here, as the request was while the UI was behind; the
                                                **   UI marks no news seen at the turns pace as it waits, one20d's) */
            things ();                          /* (The UI's things meanwhile, as turn's: what it does about an event
                                                **   may ask them, a dig's tools (E_DIG's D_NO_TOOL, its to_hand), and
                                                **   each waited on the other thirty seconds, the main loop's things
                                                **   not come to: dq0answer's dig down, 2026-11-17) */
        }
        if (hub_posted (&HUB->wreq)) {
            answer ();                          /* (Its save, a close look: what it waits on) */
        }
        hub_ring (T_UI);
        hub_sleep (1);
        return 1;
    }
    ui_stuck = 1;                               /* (Let by: the main loop's intents and its pass as ever, till it's seen to
                                                **   them) */
    return 0;
}

/* At the turns pace, a long task's turn held for a line's keys (turn_held's): the news before the line all posted, its
** keys and its echo to be drawn after it (Ti4, hold round 3, the coordinator's of 2026-12-15: the line's echo placed, no
** news moved; the turn's news, then the echo, then the answer, whatever the typing): the denizens' turn done and its
** intents carried out (den_done, their ring), every event read by the UI (ui_eq, ui_dq: the stir a den_seq bids comes
** at the turns pace only after that, dseq_due's), and no job due (jobs_due's rows, as the lockstep asks them: a body
** fallen looked at, the denizens' bodies looked at again, the lights' minute).  The clock held, nothing more comes
** before the line's taken.  1 so; the hub's header in the window */

extern unsigned char (* const jobs_due[]) (void);
static unsigned char line_quiet (void)
{
    unsigned char r;

    if (BEHIND || DEN_INTENTS () || HUB->ui_eq != (unsigned char) HUB->eq_head ||
        HUB->ui_dq != (unsigned char) HUB->dq_head) {
        return 0;
    }
    for (r = 1; r < 7; ++r) {                   /* (jobs_due's rows but the first, the lockstep's: LS_READS) */
        if (jobs_due[r] ()) {
            r = 0;
            break;
        }
    }
    hub_map (0);
    return r;
}


/* A turn of the long task (the character busy at one: a fight, a wait, a timed work; ONE-PATH's Ti4, the user's
** 2026-11-25: at the turns pace nothing the player sees depends on how fast they type): the clock not moved on past
** it while the UI may yet be given a line that breaks it off, typed at what it's told (a stop, a drink of the antidote
** as the venom's told): something told since the last (the world's events, the denizens', a long task begun, the
** keys' state changed: news, w_hush counted), or keys on a line (the hub's ui_keys, odd), or its line entered and not
** taken up yet (ui_keys 2: its echo, its parse, then its command given or held for the character, 4, its stop asked);
** then held till the UI has seen the quiet after it (ui_hush the news's w_hush: TURN_QUIET from its words' being out
** on the console to a look at its keys, none on the line, every event read: hush.s's t_hush); then on.
** So a line whose first key comes in the quiet after the last words the player was told is taken at the turn after
** those words, whatever the CPU's timing, the layout, the dice or the ticks' phase (the round the world was in as its
** keys came before: even4's 11.2, OPEN.md's Ti4; the one-path plan's step 2).  The quiet was the world's own,
** TURN_QUIET from the news it saw, while the UI might still be saying it (its words out at the line's rate after it
** wrote them) and marked a line's keys only as it next looked: a line typed 50,000 or 110,000 cycles after the words was
** taken a turn later than one typed at 20,000 (dq0locktask's antidote at -R 7: hold's, 2026-12-14).  A UI that never
** sees it let by TURN_WAIT after the news (stuck, not slow).  At a real pace's long wait (tpr 0 there too) the world's
** own quiet as ever, TURN_QUIET from the news it saw: the real paces aren't Ti4's.  1 as it holds (a tick's sleep, the
** UI rung: its look) */
static unsigned char turn_held (void)
{
    static unsigned char ge, gd, gk, gb;
    static unsigned gt;
    unsigned t = hy_ticks ();                   /* (The time first, then the news: a key come as the task was put by
                                                **   between the two looks seen, not missed, the time after it the
                                                **   quiet's own.  The news looked at first, the time read after it, a
                                                **   stop's first key come while the world waited on the CPU between them
                                                **   (126,000 cycles) went unseen and the time read after it ran the quiet
                                                **   out: dq0stopwords' sharpening a slice on at no filler, one19d's) */

    hub_map (0);
    if (ge != (unsigned char) HUB->eq_head || gd != (unsigned char) HUB->dq_head || gk != HUB->ui_keys || gb != tbeg) {
        ++HUB->w_hush;                          /* (News: its quiet the UI's to see.  A long task begun is news too,
                                                **   its first words the UI's from the things' reply (a timed work's:
                                                **   no event told), said in the pass the reply ends, before its next
                                                **   look: its first slice not moved on before the UI has said them and
                                                **   a stop typed at them has come, dq0stopwords's sharpening stopped
                                                **   turns later at one lag than at another, fix5's, Ti4) */
        ge = HUB->eq_head;
        gb = tbeg;
        gd = HUB->dq_head;
        gk = HUB->ui_keys;
        gt = t;                                 /* (Its own tick, 0 its unset: not | 1, an even tick's a tick ahead,
                                                **   hy_ticks () - gt 65,535 in the same tick, the quiet let by at once,
                                                **   the slice moved on before a stop typed at its words was seen, by
                                                **   the tick's phase: dq0stopwords' sharpening at one lag, fix5's) */
        gt += !gt;
    } else if ((gk & 1) || gk == 2) {
        gt = t;                                 /* (Keys on the line, or its line not taken up: held, its quiet from
                                                **   now, a real pace's) */
        gt += !gt;
        if ((gk & 1) && HUB->w_line != gk && (HUB->pace & 3) == 3 && line_quiet ()) {
            HUB->w_line = gk;                   /* (The news before the line all posted: its keys drawn now, and its
                                                **   echo, after that news (the UI rung below), Ti4: hold round 3) */
        }
    } else if (!gt || (HUB->pace & 3) == 3 && HUB->ui_hush == HUB->w_hush ||
        (unsigned) (t - gt) >= ((HUB->pace & 3) != 3 ? TURN_QUIET : TURN_WAIT)) {
        gt = 0;                                 /* (The UI's quiet seen at the turns pace; a real pace's long wait,
                                                **   its own quiet from the news it saw; or a stuck UI let by) */
        return 0;
    }
    if ((HUB->pace & 3) == 3) {                 /* (At the turns pace the UI's things served meanwhile, as turn's wait and
                                                **   ui_behind's are: it may be waiting on one in the midst of what it
                                                **   tells or of the line it's taking up (a thing's name), its words and
                                                **   its quiet not come till it's answered: held for its line (ui_keys 2)
                                                **   the world waited on it for ever, dq0reachflee's "flee" as the pack
                                                **   came off, "You stop taking off the" and no more, hold's.  Its save or
                                                **   close look too.  Not at a real pace's wait: its hold the world's own
                                                **   quiet, as ever) */
        if (ireq_due ()) {
            things ();
        }
        if (hub_posted (&HUB->wreq)) {
            answer ();
        }
    }
    hub_ring (T_UI);
    hub_sleep (1);
    return 1;
}

unsigned char s_turns_run (void)
{
    unsigned long d;
    unsigned s;

    HUB->w_fight = act.fight;                   /* (Its fight, the UI's key gate's: a turn of it held for a line's keys) */
    if (HUB->iq_head != HUB->iq_tail && ui_state () != 1) {
        return 0;                               /* (An intent of the UI's not taken yet, the UI round to the events: taken
                                                **   first, at once; the look at once's answer waited on the UI's pass
                                                **   else, 150,000 cycles, dq0lookrest's pause 97% of D17's) */
    }
    if ((s = s_ui_behind ()) == 1) {
        return 1;
    }
    if (s || HUB->iq_head != HUB->iq_tail) {
        return 0;                               /* (A command being given, or an intent of it not taken yet: no turn,
                                                **   the clock where it is, ui_giving's, 2026-10-31; dead, no more of
                                                **   them either, the game's end its words') */
    }
    s = act.work == LW_REACH || (act.work == LW_ASK && !(kst & KS_DONE)) ||
        (HUB->eq_head != go_eq && !HUB->pc.doing && !ready_now ());   /* (A step of the reach under way, or done:
                                                **   the senses' look and the denizens' turn at its words to come
                                                **   (KS_ARMED), or its next asked of the UI (KS_OWED): held as a long
                                                **   task's turn is, at its news, Ti4's, stephold's.  Not a timed work's
                                                **   end: its words its outcome's, after the UI's asked.  So too a short
                                                **   step's own words told as its time runs (a wait's "Time passes."):
                                                **   the denizens' turn in its time, a long task's turn; not held, a
                                                **   line typed after the wait's Enter was read as the UI happened to
                                                **   look, before it gave the wait (its echo after "Time passes.") or
                                                **   after (its first key unread at the gate through that turn's news,
                                                **   its echo after "You fight back against the ghoul."): dq0reachflee's
                                                **   "take the rations from the backpack" at 37 and 91 bytes of filler,
                                                **   stephold's.  Not senseless: its keys at once, kshut's) */
    if ((HUB->pace & 3) == 3 && (HUB->pc_task.kind || act.fight || s) && (!ready_now () || ((HUB->pc_task.kind || s) &&
        !HUB->pc_task.asking)) && turn_held ()) {
        return 1;                               /* (At the turns pace, a turn of its long task, a line typed at what it's
                                                **   told taken first: held before the denizens' turn at what's told, and
                                                **   as its time's up before its next (a fight's next blow, fight_on's, a
                                                **   queued task's, a walk's arrival, its end's E_READY).  The denizens'
                                                **   turn went on as soon as the UI had read the events (ui_behind's),
                                                **   long before their words were out, a line typed at the venom's words
                                                **   taken before it or after it as the parser's intent and the UI's
                                                **   read fell; and the fight's next blow at once, as its time was up,
                                                **   the line typed 130,000 cycles after the words taken after it, the
                                                **   one at once before it: dq0lockquiet's -R 4, hold's.  Not asking with
                                                **   its time up: its answer the lockstep's, the UI's line taken at the
                                                **   world's quiet) */
    }
    if (HUB->eq_head != go_eq) {
        turn ();                                /* (Its own work told: the denizens' turn at it, at this clock) */
        return 1;
    }
    if (ready_now ()) {
        return s_lockstep ();                   /* (Free, or asking: its own jobs first at the turns pace, the rest of
                                                **   the pass after them; then all the UI set going done, its next line) */
    }
    if ((HUB->pc_task.kind || act.fight) && turn_held ()) {
        return 1;                               /* (A real pace's long wait's turn: its own quiet after the news it saw,
                                                **   as ever, after the denizens' turn.  The turns pace's let go above) */
    }
    d = HUB->pc.ready - HUB->now;
    if (ffoe) {
        pc_blow ();
    }
    hub_map (0);
    s = slice ();
    advance (d < s ? d : s);
    stepping ();                                /* (Its walk on, square by square, before the denizens' turn) */
    if (tasks_due ()) {
        den_tasks ();                           /* (The actors' long tasks come to their end at this clock first, their
                                                **   minds' turn after them: the one-path plan's step 2, 2026-11-26) */
    }
    turn ();
    return 1;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

#pragma code-name (push, "ROMCODE")    /* (The world's code in the paged ROM, dq0wrom: A1's, 2026-12-08:
                                        **   the main RAM's room, called by jsr as it was) */

/* A long wait or a sleep under way, not asking (a wait longer than a round: its long task) */
typedef char WAIT_ON[LT_SLEEP == LT_WAIT + 1 ? 1 : -1];
static unsigned char __fastcall__ wait_on (void)
{
    return (unsigned char) (HUB->pc_task.kind - LT_WAIT) < 2 && !HUB->pc_task.asking;   /* (LT_WAIT, LT_SLEEP: no local,
                                                **   the main RAM's room, lock2's) */
}

/* A long wait or a sleep at the real paces (longer than a round, and not asking): run as the turns pace runs it, as
** fast as the tasks go, the denizens given their turns (the house's, HOUSE.md's long waits: an hour's wait no hour of
** the player's, nor a night's sleep a night), the pace's real ticks a round kept meanwhile (tpr 0: every task's turns
** pace), put back as it ends, is stopped or asks */
static unsigned tpr_kept;

static void wait_pace (void)
{
    static unsigned char was;

    if (wait_on () != was) {
        was ^= 1;
        burn_ask = 1;                           /* (The lights' burning looked to at once: its cadence a rest's, or
                                                **   no longer, part burning's) */
    }
    if (was) {
        if (HUB->tpr) {
            tpr_kept = HUB->tpr;
            HUB->tpr = 0;
        }
    } else if (tpr_kept) {
        HUB->tpr = tpr_kept;
        tpr_kept = 0;
    }
}

/* The real clock's ticks since the last look, made game time at the pace */
static void clock_run (void)
{
    unsigned t = hy_ticks (), d = t - last;

    last = t;
    if (HUB->paused || HUB->hold || !HUB->tpr || HUB->starting || ((HUB->scene & SCENE_LINE) && HUB->scene != HUB->scene_d)) {
        return;                                 /* (And a test's scene a line waits for: no time for it, as it's put in
                                                **   place.  And none as the game starts, what waits on it served meanwhile
                                                **   (waiting's): the first look here counted every tick since the Hydra
                                                **   was switched on, up to 27 game minutes at the menacing pace, and the
                                                **   first denizens began that far behind the clock, OPEN.md's W21) */
    }
    while (d) {                                 /* (64 ticks at a time: in 16 bits, cc65's longs slow, and this
                                                **   each time round) */
        t = d > 64 ? 64 : d;
        d -= t;
        acc += t * HUB->round;
        if (acc >= HUB->tpr) {
            advance (acc / HUB->tpr);
            acc %= HUB->tpr;
        }
    }
}

unsigned char __fastcall__ wstart (char** argv);   /* (Part dungeon_begin's: the start-up, attached and started) */

/* The swapped parts' images read into banks of its own (dir/dq0w.ovl: dq0w.cfg's OV1 ..., 8K each, as make.js
** packs them, ../dq0/ovlpack.js: each bank packed, read and unpacked in place by the unpack library, the linker's fill
** ($FF) put back after its bytes), and the world's own four, all of it the game's library's (modules/dq0lib,
** ../dq0/dq0lib.inc: 2026-11-09): 0, or not 0 */
unsigned char __fastcall__ ovl_load (const char* dir);


int trfd = -1;                                  /* (The traces' kinds' words, kept open: wtrword.c's, trace.h) */

/* (The main RAM's again, 2026-11-03: every refusal's words, two parts' copies spared before them) */
void __fastcall__ no_way (unsigned why)
{
    hub_map (0);                                /* (A chunk may be in the window, its portal just read: a journey's leg's,
                                                **   a step's: told to the hub's, not into the chunk) */
    event (E_NOWAY, 0, why);
    HUB->pc.ready = HUB->now;
    HUB->pc_going = IDLE;
}

/* Anyone beside the character, in its zone or not (zone_step's first look, its part's swaps spared: a thing handled, no
** one near, has no grope to ask, every handling's own, three parts' copies: the user's D17, 2026-11-03) (the hub's header
** in the window after) */
unsigned char __fastcall__ near_sq (unsigned x, unsigned y)
{
    const struct actor* a;
    unsigned char k;

    hub_map (0);
    for (k = NACTORS, a = HUB->actor; k; --k, ++a) {
        if (a->state && a->sn == HUB->pc.sn && a->x - x + 1 <= 2 && a->y - y + 1 <= 2) {
            return 1;
        }
    }
    return 0;
}

/* Square x, y stepped onto with nothing for zone_step to do (part engage's and back, a walk's every square): no one beside it,
** on no close-in nor in the dark, neither rubble nor water there (the hub's header in the window after) */
unsigned char __fastcall__ quiet_sq (unsigned x, unsigned y)
{
    unsigned char k, *p;

    if (near_sq (x, y) || pfeel || act.foe || (HUB->pc.move & (BM_WET | BM_AIR))) {
        return 0;
    }
    k = (p = at (sn_, x, y)) != 0 && TILE (*p) != T_RUBBLE && !C->wany && !C->air;
    hub_map (0);
    return k;
}

/* (A grope, part engage_test's fumble_try: none with no one beside it, things.h's fumbled) */

/* A command in hand at the real paces (the hub's ui_cmd, the UI's: Enter to its answer's news): 1, the denizens'
** intents wait (they'd copy parts in, and draw outfits, a quarter second and more of the world's time in the
** kernel's foreground with the UI's), a quarter second at most, each line's own; then 0, on with them (wbody.c's
** den_intents looks between them).  A long job's free pass (keys_hold's) goes before it, the second time.  The hub's
** header in the window */
static unsigned char kfree, kcut, kmore, kburn; /* (kmore: the free pass over, the minute's own passes after it still
                                                **   free, the lights' row's alone (kburn, as it's walked): main's,
                                                **   dq0hold's hole, 2026-11-14) */
static struct gw gui, gden, gburn;                   /* (The library's one give-way's states: ui_first's, den_held's) */
unsigned char ui_first (void)
{
    if ((HUB->pace & 3) == 3 || !HUB->ui_cmd) { /* (The real paces: its pace's, not tpr, 0 in a long wait as well,
                                                **   2026-11-03: a line typed then its answer first too) */
        gui.st = 0;
        return 0;
    }
    if (kfree == 2 && kmore <= kburn) {
        return 0;                               /* (Not another row's in the minute's own passes: kmore's) */
    }
    kcut |= kfree & 1;
    return gw_held (&gui, GW_PACE | GW_NOKEYS);  /* (Each line's own: GW_CMD real ticks, the library's one give-way,
                                                **   2026-11-19; a quarter second before.  A line by its seq, and its keys'
                                                **   number: a new line's Enter before its seq's posted held too, the
                                                **   last's hold run out not carried to it) */
}

/* The world's long jobs (HOUSE.md's holding back: a denizen's things drawn, the traces' journal taken in, the lights'
** minute and the sconces, the map making's things, a look about as a body falls: each a tenth of a second of the
** world's time and more; not a denizen's plain intent, a word of the game's own) hold back for a line being typed
** too, from its first key (the hub's ui_keys; the turns pace never, the game turning on no one's typing), so none's
** under way as its Enter comes.  KEY_HOLD ticks at most from the first one held back, those ticks running on through a
** line's answer, a steady typist's lines one hold; then a pass of the main loop goes free (kfree, main's, from the
** pass's top: every row walked in it, 2026-11-14): what's
** begun in it isn't stopped by keys; an Enter stops it, its answer first, but that once (kcut): the next free pass
** isn't stopped by one either, a kit given way to being drawn again from the start, and a steady typist's Enters
** stopping each try for good otherwise (the denizens behind it in the ring with it).  Then they hold back again:
** late by that, not starved.  A minute begun in it goes free on through its own passes after (the sconces', the time
** it believes: kmore, the lights' row's alone), the rest held again from the first asked then, KEY_HOLD ticks of their
** own: not riding the minute's passes, a journal come due as they went flushed with the keys on the line (dq0hold's
** held2, 2026-11-14).  1, it waits for the keys (a command's own ui_first's, a quarter second).  The hub's header in
** the window */
#define KEY_HOLD        GW_KEYS                 /* (The one give-way's, hub.h's) */
static unsigned kt0;
static unsigned char keys_hold (void)
{
    if ((HUB->pace & 3) == 3 || !(HUB->ui_keys | HUB->ui_cmd) || (kmore & kburn)) {
        return 0;                               /* (The minute's own passes: free, its clock not begun by them) */
    }
    if (!kt0) {
        kt0 = (hy_ticks () - 1) | 1;            /* (ui_first's t0's; its free pass main's, at the top of a pass) */
    }
    return (!kfree || kmore) && !HUB->ui_cmd;
}

/* A long job, as it's due and as it goes: 1, it gives way (a command in hand, or a line being typed) */
unsigned char ui_long (void)
{
    hub_map (0);
    return keys_hold () || ui_first ();
}

/* The denizens' intents held for a line being typed too (dq0hold's, 2026-11-06), as the minds and the senses hold:
** from the first key KEY_HOLD ticks at most, then on till its Enter (its command's hold ui_first's) or the keys let
** go; not keys_hold's free pass and hold again, the denizens three seconds behind at most, not slowed while the keys
** go on.  Each line's own (the hub's ui_keys, as the minds' gks and the senses' hks): a line let go and typed again
** before a pass saw no keys held again, not the last's hold run out, 2026-11-14.  1, held */
static unsigned char dj;                        /* (The early jobs walked: the denizens' intents main's job, main's) */
unsigned char sc_look;                          /* (A test's scene in place at the turns pace: its intents held till the
                                                **   pass's late jobs have looked at the bodies it moved, wscene.c's whole) */
unsigned char den_held (void)
{
    if (sc_look && dj) {
        return 1;                               /* (As main's job alone: a turn's wait takes them) */
    }
    hub_map (0);
    if ((HUB->scene & SCENE_LINE) && HUB->scene != HUB->scene_d) {
        return 0;                               /* (A line's test scene to put in place: the minds' intents carried out,
                                                **   their settle let end, so they come round to theirs; the UI's line
                                                **   waits.  Not a scene no line waits for (dq0hold's SO_DUE, made due as
                                                **   a line's typed): its hold kept, dice2, 2026-11-25) */
    }
    if (!dj) {
        return ui_first ();                     /* (Not main's job: a turn's wait, the populations' (wkept.c's) as
                                                **   before, the command in hand alone) */
    }
    hub_map (0);
    if (HUB->ui_cmd) {
        return gw_held (&gden, GW_REST) || ui_first ();   /* (A look one way's rest awaited at the real paces,
                                                **   the maker's chunk: the denizens' parts and outfits not drawn beside
                                                **   it, the look across's pause, speed7's; else a command in hand's own
                                                **   hold, its free passes') */
    }
    return gw_held (&gden, GW_PACE | GW_REST);  /* (The look's rest, or a line's keys: the library's one give-way) */
}

/* What's queued after the character's long task (activity.h's), the next popped as it's free, the last planned first:
** a thing walked over to, taken up, or walked on to; a gathering's next, part gather's; a blow's close-in: struck, or walked
** on; a search's end, a room's next stop; a timed work's end (a step of the reach's); a journey's next leg, or its end,
** part way_out's.  What its handler says (2 busy still, 1 looked at, 0 free; batter_on's, fight_on's after it); 0 none
** queued */
unsigned char gath_on (void);                   /* (Part gather's: wshoot.c's) */

unsigned char (* const next_[]) (void) = { take_up, gath_on, close_on, searched, work_done, travel_on };

/* (act.s's: act_plan, and act_next, the top popped; the record's offsets its own, held to activity.h's here) */
typedef char ACT_AT[offsetof (struct pc_activity, gath) == 2 && offsetof (struct pc_activity, q) == 9 &&
    offsetof (struct pc_activity, nq) == 15 ? 1 : -1];

unsigned char act_next (void);

/* ---- The world's own work as it falls due (ENGINE-CRITIQUE.md's 7: the scheduler table).  Each job a row: its trigger
** (due: its period's time come, or a flag or a count another's work set; none, each pass), its give-way rule (held: 1,
** it waits this pass, the UI's command or a line being typed first, D17's; none, it never waits) and its handler.  The
** main loop walks the early rows before the intents are taken, the late ones after the clock's moved and the long task
** stepped, each in its order; a row's rule asked only as it's due (ui_long and den_held count the time they hold from
** their first asking).  The table's columns three arrays, jobs.s's walk (the main RAM's room) */

static unsigned char uf;                        /* (The UI's command in hand at the real paces, ui_first's, this pass) */

static unsigned char chart_due (void)
{
    return chart_late;
}

/* The map making's state made again, and a sconce's light, as a thing's handled (chart_late's: | 2 the sconce's, | 1
** the map's things) */
static void chart_job (void)
{
    if (chart_late & 2) {
        chart_late &= ~2;
        sconce_lights (1);                      /* (A sconce's light, a thing handled: wkept.c's) */
    }
    if (chart_late & 1) {
        chart_late &= ~1;                       /* (It may give way, and so be late again) */
        chart_now ();                           /* (The map making's things, as what it carries has changed: part item_store's) */
    }
}

static unsigned char trace_due (void)
{
    return tr_n >= TR_FLUSH;
}

/* The passings journalled taken into the traces' store: part trace_store's, giving way as a command comes; 160,000 cycles of
** the world's and a part's swap, on whichever answer it fell: 2026-11-03 */
unsigned char __fastcall__ sw_pre (const void* stub);   /* (jobs.s's: the job's first part copied in, in slices a line's
                                                **   Enter breaks off at the real paces; 0 broken off, the job let be,
                                                **   due still: rt3's, 2026-12-10, RT1 stage 3 (b)) */
static void trace_job (void)
{
    if (sw_pre ((const void*) tr_flush)) {
        tr_flush (TF_SOME);
    }
}

/* The soonest an actor's long task is done (the hub's dtask, t_live one's under way: the one-path plan's step 2,
** 2026-11-26), made the sooner by one to be done at e (wport.c's, wdig.c's: the clock's low word) */
unsigned t_end;
unsigned char t_live;
void __fastcall__ t_due (unsigned e)
{
    if (!t_live || (int) (e - t_end) < 0) {
        t_end = e;
    }
    t_live = 1;
}

void __fastcall__ t_cut (unsigned char k)
{
    hub_map (0);
    if (k) {
        k = (k - 1) << 2;                       /* (Actor k's (its entry plus 1) long task broken off: a blow at it, a
                                                **   wound; the hub's header in the window after.  Its dtask's verb,
                                                **   DTASK4's, by a byte's index: the main RAM's room, one16d's) */
        ((unsigned char*) HUB->dtask)[k] = 0;
    } else {
        pc_hit = 1;                             /* (The character's, hard: its long task's stop, as it's free) */
    }
}

typedef char DTASK4[sizeof (struct dtask) == 4 ? 1 : -1];
typedef char DTLID_FD[DT_LID == 0xFD ? 1 : -1];
unsigned char __fastcall__ t_cut_k (unsigned char kind)
{
    if ((unsigned char) (kind - I_GOTO) <= I_ROUSE - I_GOTO || kind == I_CLIMB || kind == I_RISE) {
        __asm__ ("lda %v", bk);                /* (Its dtask's verb, HUB->dtask[bk].verb: DTASK4, the main RAM's room) */
        __asm__ ("asl a");
        __asm__ ("asl a");
        __asm__ ("tay");
        __asm__ ("lda %w,y", (unsigned) (HUB_WINDOW + offsetof (struct hub, dtask)));
        __asm__ ("cmp #253");                   /* (DT_LID, 0xFD: DTLID_FD) */
        __asm__ ("bne %g", not_lid);
        return DO_DOWN;                         /* (At a lock's work on its robbery's way: a deed of its mind's posted
                                                **   with the robbery, before it began (the mind leaves it be meanwhile),
                                                **   let be, a wait, as a senseless body's is: wbody.c's; one7's) */
not_lid:
        t_cut (bk + 1);                         /* (Body bd's, by another intent of its mind's, of kind kind (wbody.c's
                                                **   den_intents): another deed of the body's, a step, a blow, a climb, a
                                                **   rise or a lying down, a rouse; not what it does as it goes on with
                                                **   what it decided (a light lit, a thing taken up, a wait); a door's
                                                **   wport.c's own) */
    }
    return bd.doing;
}

static unsigned char __fastcall__ tasks_due (void)
{
    return t_live && (int) (t_end - (unsigned) HUB->now) <= 0;
}

static unsigned char den_due (void)
{
    return DEN_INTENTS () || tasks_due ();      /* (And an actor's long task come to its end: den_run's) */
}

unsigned char was_busy;                         /* (main's: its E_READY to come; jobs.s's lockstep's too) */
#define REST_IDLE       600                     /* (Ticks free before a look one way's rest is asked: three seconds, the
                                                **   player reading, not typing on; a line come, none: 2026-11-18) */
static unsigned free_t;                         /* (main's: the character free again, E_READY told, then) */
static unsigned char look_due (void)
{
    return (den_saw || (HUB->way_want.st == WW_MADE && !was_busy && !HUB->pc_task.kind && !(HUB->ui_keys | HUB->ui_cmd) &&
        (unsigned) (hy_ticks () - free_t) >= REST_IDLE) || (!HUB->tpr && HUB->way_want.st && !HUB->pc_task.kind)) &&
        !move.on;                               /* (At the turns pace the rest now, wanted or made, before its E_READY:
                                                **   the look's own answer, whatever the keys' timing, the user's Ti4,
                                                **   2026-11-25; look_job's) */   /* (A rest as nothing's in hand, the senses' own
                                                **   rule (dq0p.c's look_rest: WW_MADE again as a line's in hand): at the
                                                **   turns pace not a job owed as a line waits on the quiet, round and round
                                                **   (dq0ahead's hang, lock2's) */
}

/* A body fallen: looked at again, the things too; or a look one way's rest, the chunk its eyes reached made since, the
** character free (its E_READY told: after the prompt, part intent_more's) */
static void look_job (void)
{
    if (den_saw) {
        see (0);
    } else {
        look_rest ();
    }
}

static unsigned char dseq_due (void)
{
    return HUB->den_seq != dseq && (HUB->tpr || HUB->ui_eq == (unsigned char) HUB->eq_head);   /* (At the turns
                                                **   pace not till the UI's seen to the events: the senses' record a stir
                                                **   it hasn't told yet reads not looked at again under it, lock2's) */
}

/* A blow left by part engage (fdef: fight_on's, fight_go's) struck now, from the main RAM: part fight_blows copied in, and not
** part engage back after it for its return alone (speed10's, 2026-11-22); what it strikes with reckoned first if part
** engage left that too (a fight begun: one19c's) */
static void blow_left (void)
{
    if (fdef & 2) {
        if (fdef & 4) {
            fstrike = strike_of ();
        }
        pc_blow ();
    }
    fdef = 0;
}

static unsigned char uf_held (void)
{
    return uf || HUB->iq_head != HUB->iq_tail || (!HUB->tpr && HUB->ui_giving) || ui_long ();   /* (And a line's keys
                                                **   from its first, KEY_HOLD ticks
                                                **   at most, ui_long's: a look asks the bodies' look itself, T2's,
                                                **   2026-11-22, bodies_first.  At the turns pace while a command's
                                                **   being given too (ui_giving): a body its line changed (a sleeper
                                                **   woken by a filch, the minds' reply) told after the intents the
                                                **   line sends, not before them as the tasks' timing let a pass of
                                                **   the world's come between the minds' reply and the UI's intent
                                                **   ("Time passes." after the stir or before it, dq0pcrob's and
                                                **   dq0robheld's games parted by the layout: rt2's, Ti4).  And an intent in the ring: taken first, at the next pass's top.  A
                                                **   line entered as this pass went on (uf its top's, none in hand then):
                                                **   the senses' look of the bodies asked before its intent was taken,
                                                **   95,000 cycles, dq0lookfar's turn left 666,845; held for the line's
                                                **   whole hold instead, a look ahead after it waited on it, a pause of
                                                **   1,900,000: speed10's, 2026-11-22) */
}

/* The denizens' bodies' changes: what it sees of them, looked at again, the UI told if it sees them otherwise, not on
** its way somewhere: once stirred's.  Not while the UI's command is in hand at the real paces, nor while a line's typed
** (uf_held): the senses' look of them after its answer's begun, 2026-11-01; a look that needs them asks it itself
** (bodies_first, T2's, 2026-11-22) */
unsigned char dlit[NACTORS];                    /* (Each actor carrying a light lit: its reach, entry k; wlink.c's) */
unsigned lmx[NACTORS], lmy[NACTORS];           /* (Where each lit one was last told: wlink.c's DL_MOVED) */
unsigned char lms[NACTORS];

static void dseq_job (void)
{
    unsigned char k;

    for (k = 0; k < NACTORS && !dlit[k]; ++k) {
    }
    if (k < NACTORS) {
        den_lights (DL_MOVED);                  /* (An actor carrying a light lit: moved, the light layer near it,
                                                **   part den_errands's, the one-path plan's lights, 2026-11-23) */
    }
    hub_map (0);
    dseq = HUB->den_seq;
    if ((!move.on || move.how == A_DIGGING) && dens_seen ()) {
        hub_map (0);
        if (!HUB->pc_task.kind || pon || HUB->pc_task.asking || !task_news ()) {
            view (V_STIR);                      /* (Something new seen as it digs or waits: told, then asked) */
        }
    }
    hub_map (0);
}

static unsigned char burn_due_ (void)
{
    kburn = 1;                                  /* (The lights' row walked: keys_hold's, till the walk's end) */
    return HUB->round && (burn_ask || HUB->now >= burn_due);
}

static unsigned char start_burn (void)          /* (START_BURN's: the start's, the real paces'; not once its time
                                                **   believed's pass is held, burn_held: the main loop's next pass that's
                                                **   free then, rt3's) */
{
    return HUB->tpr && burn_due_ () && !burn_held;
}

#pragma code-name (pop)

/* The lights' minute (burn_due: a minute on, a rest's ten; or at once, burn_ask: a light's change, the time it believes
** alone, TS_ASK, the sconces' pass, BA_SCONCES), once the game's begun (WQ_START's, its clock a game carried on's).
** The time it believes alone not here: burn_run's, part burning not copied in for it (rt3's) */
#pragma code-name (push, "SW_burning_CODE")     /* (burns_now's: the main RAM's room, 2026-11-18) */
#pragma rodata-name (push, "SW_burning_RODATA")
void s_burn_job (void)
{
    if (burn_ask & BA_SCONCES) {                /* (A minute in two passes: the sconces' on their own, a part's swap and
                                                **   its passes of the store, a command coming between, 2026-11-04) */
        burn_ask &= ~BA_SCONCES;
        sconce_lights (0xFF);
    } else {
        burns_now ();                           /* (The lights burnt down, a game minute's: part burning's; a command's answer
                                                **   first, some 200,000 cycles of the world's) */
        if (npools & ~PC_WOKE) {
            time_kept (POOL_TIME);                       /* (Lamp oil's pools: the user's H15) */
        }
    }
    hub_map (0);
}
#pragma code-name (pop)
#pragma rodata-name (pop)
void burn_job (void);                           /* (Its stub, bank.s's) */

/* The lights' row's job (rt3's, 2026-12-10, RT1 stage 3 (b)): the time it believes alone (TS_ASK), if the burning's
** look isn't due, its own pass (tsense, part time_believed): no light looked at, its next look as it was, so nothing
** else moves for it, part burning not copied in for it; else part burning copied in, then its work (s_burn_job's).
** Each part's copy in slices a line's Enter breaks off at the real paces (sw_pre): broken off, the rest not done, its
** due as it was (burn_ask).  The time believed held by the one give-way (2026-11-19: at the turns pace not held, at
** the real paces while anything's in hand: a line's typed, its Enter come as it began and the command waiting on it,
** 200,000 cycles, the menacing turn's first letter 713,000; a command; a look one way's rest awaited, the senses' and
** the maker's), or its copy broken off: asked again at the next pass that's free (GW_ALL's), nothing copied while it
** waits.  It was the next minute's look: the game's first rest since it began (the referee's RS_EXERT, rest_go's,
** minutes of it) left to the first line's intent, in its window (dq0pcfelled's played and normal first "d", the time
** believed's pass held as the UI told the start: 40,000 to 60,000 cycles, rt3's, 2026-12-10) */
static void burn_run (void)
{
    burn_held = 0;
    if (HUB->tpr && HUB->iq_head != HUB->iq_tail) {
        burn_held = 1;                          /* (An intent in the ring at the real paces: taken first, the next pass,
                                                **   uf_held's rule: a look's first words told let ui_cmd go before
                                                **   the world has its intent, slowlook's, 2026-12-26) */
        return;
    }
    if (burn_ask & BA_BODIES) {                 /* (The bodies' time, a minute's: s_burns_now's; its part's copy broken
                                                **   off by an Enter, the pass due still) */
        if (sw_pre ((const void*) bled) && !ui_long ()) {   /* (Looked at again after the copy, as den_run does) */
            burn_ask &= ~BA_BODIES;
            bled ();
            hub_map (0);
        }
        return;
    }
    if (burn_ask == TS_ASK && HUB->now < burn_due) {
        if (gw_held (&gburn, GW_LOOK | GW_ALL) || !sw_pre ((const void*) tsense)) {
            burn_held = 1;
            return;
        }
        HUB->tb.due = 0;
        burn_ask = 0;
        tsense ();
        hub_map (0);
    } else if (sw_pre ((const void*) burn_job)) {
        burn_job ();
    }
}

/* The denizens' intents carried out (part den_bodies's den_intents); but a denizen's things to make (I_KIT) at the
** ring's tail made by part kit_run, part den_bodies not copied in for it, nor back after it as it gives way to a
** command come (its intent left in the ring, kit_off's): a small part's copy instead, 3,000 cycles.  Part den_bodies's
** 40,000 copied back to return through it were in a climb's first letter's window (dq0pcfelled's "d", played, F1:
** even2's, 2026-11-25) */
unsigned char kit_run (void);                   /* (Part kit_run's: 1, other intents to carry out after the kits) */
static void den_run (void)
{
    hub_map (0);
    if (tasks_due ()) {
        if (!sw_pre ((const void*) den_tasks)) {
            return;                             /* (Its copy broken off by a line's Enter: the job due still, rt3's) */
        }
        den_tasks ();                           /* (The actors' long tasks come to their end: part den_limbs's) */
        hub_map (0);
    }
    if (DEN_INTENTS () && (HUB->di[HUB->di_tail].kind != I_KIT || kit_run ()) && sw_pre ((const void*) den_intents)
        && !den_held ()) {
        den_intents ();                         /* (Part den_bodies copied in first, in slices a line's Enter breaks
                                                **   off: sw_pre's, rt3's.  Its give-way looked at again after the
                                                **   copy, as den_intents looks before each intent: a line's first key
                                                **   come as it was copied, none taken, the job due still; called, it
                                                **   would only have looked and gone back (dq0hold's line typed again,
                                                **   its first key in the copy at 37 bytes, rt3's, 2026-12-10) */
    }
}

/* (Part kit_run: the kits at the ring's tail, as den_intents does them, the bleeding seen to first, the minds rung
** after; 1, an intent of another kind next) */
#pragma code-name (push, "SW_kit_run_CODE")
#pragma rodata-name (push, "SW_kit_run_RODATA")
extern unsigned char kit_s;                     /* (jobs.s's: kit_give's way back out of it, its stacks) */
void kit_arm (void);
unsigned char s_kit_run (void)
{
    static struct msg km;
    static unsigned char t;                     /* (Static, the main RAM's, as km: none of it on the C stack, kit_give's
                                                **   way out; nor in the part's image, the parts it calls copied over it) */

    kit_arm ();                                 /* (Its stacks as it's called, for kit_give: a draw given way to a
                                                **   line in hand left at once, not through its parts copied back in,
                                                **   cmd2's, 2026-11-26) */
    while (hub_map (0), (t = HUB->di_tail) != HUB->di_head && HUB->di[t].kind == I_KIT) {
        if (den_held ()) {
            kit_s = 0;
            return 0;
        }
        memcpy (&km, &HUB->di[t], sizeof km);
        if ((bleeds | poisoned) && (unsigned) HUB->now - (unsigned) body_at >= 600) {
            bled ();
        }
        den_other (&km);
        hub_ring (T_DENIZENS);
        if (kit_off & KO_GAVE) {
            kit_off &= ~KO_GAVE;
            kit_s = 0;
            return 0;                           /* (The rest after the UI's command's answer, this one again) */
        }
        hub_map (0);
        HUB->di_tail = (t + 1) % DI_SIZE;
    }
    kit_s = 0;
    return t != HUB->di_head;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* The table, a row a job, in the order they're walked (row r: each column's [r]) */
unsigned char (* const jobs_due[]) (void) = {
    /* Early: before the intents are taken */
    0,                                          /* (Every pass, its own look: the chunks the maker stocked, stocks) */
    chart_due,                                  /* (A thing handled: chart_late) */
    trace_due,                                  /* (TR_FLUSH passings journalled) */
    den_due,                                    /* (The denizens' intents, as they come) */
    /* Late: after the clock and the long task's step */
    look_due,                                   /* (A body fallen, den_saw; not on the move) */
    dseq_due,                                   /* (The denizens' bodies changed, the hub's den_seq) */
    burn_due_                                   /* (The lights' minute, burn_due; or at once, burn_ask) */
};
unsigned char (* const jobs_held[]) (void) = {
    0, ui_long, ui_long,
    den_held,                                   /* (Not while the UI's command is in hand at the real paces, its answer
                                                **   first: ui_first's; nor while a line's typed, from its first key three
                                                **   seconds at most: den_held's, none of it its parts' swaps each time
                                                **   round, nor its news told as the Enter comes (a denizen's things only,
                                                **   keys_hold's, till 2026-11-06: dq0hold's, the senses' and the minds'
                                                **   with it) */
    ui_long, uf_held, ui_long
};
void (* const jobs_run[]) (void) = {
    stocks,                                     /* (Their things put down, marked so) */
    chart_job, trace_job,
    den_run,                                    /* (The denizens' intents carried out) */
    look_job, dseq_job, burn_run                /* (burn_run: burn_job's, its copies broken off by an Enter, rt3's) */
};
#define JOBS_EARLY      (0 | 8 << 8)            /* (jobs' rows: the first's offset, the end's times 256, 2 a row) */
#define JOBS_LATE       (8 | 14 << 8)
void __fastcall__ jobs (unsigned rows);        /* (jobs.s: the rows from the first to the end, each due run if it
                                                **   doesn't wait) */

/* (jobs.s's lockstep, the turns pace's quiet, reads these: the table's rows, move's on its first) */
typedef char LS_READS[sizeof jobs_due == 14 ? 1 : -1];

#define ROM_STALE "dq0w: the game ROM chip (U36) doesn't match this game: program it again\r\n"   /* (a1b's) */

int main (int argc, char* argv[])
{
    static struct msg m;
    static unsigned char took;                  /* (Static: the main RAM's room, 2026-11-06; was_busy too, look_due's) */

    if (argc < 4 || (took = ovl_load (argv[3])) != 0 || wstart (argv)) {
        if (took == 2) {                        /* (Its code in the paged ROM another build's: dq0lib.inc's) */
            write (2, ROM_STALE, sizeof ROM_STALE - 1);
        }
        return 1;                               /* (Attached, and started: part dungeon_begin's) */
    }
    while (hub_map (0), !HUB->quit) {         /* (The hub at $8000 again, each time round) */
        while (hy_sem_try (HUB->sem[T_WORLD]) == 0) {
        }
        sc_put ();                              /* (A test's scene, its part done here, no intent's body in hand, if
                                                **   it's due: SC_PUT's; part scene's, wscene.c) */
        if (!HUB->tpr && ui_behind () == 1) {
            continue;                           /* (The turns pace: the UI behind on the events, its pass not run) */
        }
        if (!(HUB->ui_keys | HUB->ui_cmd)) {
            kcut = kmore = 0;                   /* (Nothing in hand: all begun again) */
            kfree = kt0 = 0;
        } else if (kfree) {
            if (!kmore) {
                kt0 = 0;                        /* (Its free pass over: the keys' hold again, keys_hold's, from the
                                                **   first asked) */
            }
            if (!(kmore = burn_ask != 0)) {
                kfree = 0;                      /* (A minute's passes all of it, its own alone: the rest held, their
                                                **   hold begun as they're asked, not riding them, 2026-11-14) */
            }
        }
        if (kt0 && (!kfree || kmore) && (unsigned) (hy_ticks () - kt0) >= KEY_HOLD) {
            kfree = 1 + kcut;                   /* (KEY_HOLD ticks held: this pass free, keys_hold's; from its top, so
                                                **   every row's walked in it: given mid-pass, a kit's look in the
                                                **   intents, the rows before it not walked free and held a whole hold
                                                **   again, dq0hold's, 2026-11-14) */
            kcut = kmore = 0;
        }
        uf = ui_first ();                       /* (The UI's command in hand at the real paces, its answer first: the
                                                **   world's own periodic work waits for it, a quarter second at most:
                                                **   ui_first's; the long jobs, as they fall due, ui_long's: a line being
                                                **   typed too, and looked at then, this pass perhaps long since begun) */
        if (!HUB->ui_cmd) {
            tin = 0;                            /* (Nothing in hand; a new line's seq, its intent not yet taken) */
        } else if (HUB->cq.seq != lsq) {
            lsq = HUB->cq.seq;
            tin = 0;
        }
        dj = 1;                                 /* (The denizens' intents, as main's job, each held as their row is:
                                                **   den_held's, a line's keys from its first, not its command alone; a
                                                **   line typed as they were carried out, an intent's parts' copies
                                                **   begun in its window, 40,000 cycles each: speed10's, 2026-11-22) */
        jobs (JOBS_EARLY);                      /* (The early jobs: the chunks stocked, the map making's, the traces',
                                                **   the denizens' intents) */
        dj = 0;
        hub_map (0);
        if (!uf || HUB->ui_eq == (unsigned char) HUB->eq_head)
        while ((ui_stuck || ui_state () != 1) && hub_take (&m)) {                    /* (A command in hand at the real paces, and news not yet seen to by the
                                                **   UI (a round's blow it's behind): its words told first, the next
                                                **   intent's parts not copied in beside them, ui_first's hold (GW_CMD at
                                                **   most; ui_cmd let go as the news says something, events'); dq0fightcmd's
                                                **   wait typed mid-round, its first letter 1M cycles, fix2, 2026-11-24.
                                                **   The world's events alone, not the denizens' (ui_dq): theirs are heard
                                                **   news, told at the real paces only in a quiet after the answer (the
                                                **   UI's news_wait), so none of them is a line's first words; a denizen's
                                                **   turn as a look was typed kept its intent till the UI had read its
                                                **   sound, after the look's first words, its parts' copies and the senses'
                                                **   look all in the reading's longest pause: dq0lookfar's look across,
                                                **   93%, one14's) */
            if (m.who) {
                HUB->ireq.state = REQ_POSTED;   /* (A things deed of the character's (WHO_DEED: one20c's, one20d's: the one-path
                                                **   plan's step 11): its request the hub's ireq as the UI wrote it, its
                                                **   kind the intent's, kept to be served at the pass's end, where the
                                                **   request was (things ()'s: the late work done first; its answer
                                                **   the request's reply, hub_reply's: the UI rung); no E_READY
                                                **   for it till its time's spent (ans_go's), nor a part copied in as
                                                **   it's taken (D17's), as the request had none) */
                continue;
            }
            tin = 1;                            /* (The line whose intent it is: a task it begins not held for it,
                                                **   pc_held's; a task begun in the pass its line came in, 2026-11-06) */
            lsq = HUB->cq.seq;
            if (m.kind != I_ASK) {
                was_busy = 1;                   /* (Its E_READY as it's free; but a sound's question (I_ASK, the UI's
                                                **   as a task goes) none, the task's own has it: one come as a step's
                                                **   time was up made a second E_READY, the step asked for and told
                                                **   twice, the soak's seed 141, 2026-11-06.  A question's yes, I_GO_ON,
                                                **   comes only as its task is paused, asking: its E_READY still to come) */
            }
            if (!HUB->pc.doing || m.kind == I_QUIT) {
                intent (&m);
                blow_left ();                   /* (Senseless, nothing it means is done: the UI's line, typed before
                                                **   it knew, not taken; its E_READY as it comes round.  The quit taken,
                                                **   whatever: 2026-11-13, the user's) */
            }
        }
        if (!ui_stuck && ui_state () == 1) {
            continue;                           /* (The turns pace: the UI to see to what the intents told first, ui_state's) */
        }
        if (hub_posted (&HUB->wreq)) {
            answer ();                          /* (The UI's: the save, a close look) */
        }
        clock_run ();
        stepping ();                            /* (The long task as the clock goes: a walk a square at a time) */
        jobs (JOBS_LATE);                       /* (The late jobs: a body fallen, the denizens' bodies, the lights' minute) */
        sc_look = 0;                            /* (A scene's bodies looked at: its intents now, wscene.c's whole) */
        kburn = 0;
        if (!(((unsigned char) HUB->pcsum.cond & C_UNCONSCIOUS) | pc_ko)) {
            pc_down = 0;                        /* (A blow's knockout latched as its reply came, wfight.c's: seen
                                                **   though it's over before this pass looks, 2026-11-13) */
        } else {
            out_still (0);                      /* (Senseless: its bearings off as it falls, its shock rolls due asked
                                                **   as their time comes, part bearings's: the user's, 2026-11-21) */
        }
        pc_ko = 0;
        ++HUB->beat[T_WORLD];
        wait_pace ();                           /* (A long wait at the real paces: as fast as the turns pace goes) */
        if (!HUB->tpr && turns_run ()) {
            continue;                           /* (The turns pace: the denizens catching up) */
        }
        if (move.on && ready_now () && !HUB->pc_task.asking && !pc_held ()) {
            arrive ();
        }
        if ((was_busy || (act.fight & 1) || HUB->pc.doing) && !move.on && ready_now () && !HUB->pc_task.asking &&
            !pc_held ()) {
            if (HUB->pc.doing) {
                HUB->pc.doing = DO_ROAM;        /* (Come round: told as it's free, E_READY, always, idle or not as it fell:
                                                **   the UI's busy from the blow that felled it.  Felled at its prompt, a
                                                **   hostile beside it (act.fight), and come round in shock, it was taken for
                                                **   idle still (fight_on's 3) and never told: every line after held for good,
                                                **   the quit too, dq0pcfelled's, 2026-12-27) */
                was_busy = 1;
            }
            if (pc_waited & 1) {
                pc_waited = 2;                  /* (2: its body's time owed as it's free, below) */
                tsense ();                      /* (Its time believed: woken, part time_believed's, before it's free) */
                ask_look (LK_EYES);             /* (A wait's end: its eyes, as time's gone, the senses') */
            }
            took = act_next ();                 /* (What's queued after its long task, the next popped) */
            if (!took && HUB->pc_task.kind == LT_BATTER) {
                took = batter_on ();            /* (A battering's next blow, or what came of it told) */
            }
            if (!took && (HUB->pc_task.kind == LT_FIGHT || act.fight)) {
                took = fight_on (!was_busy);    /* (Fighting on's next blow, or begun: part engage's; 3, idle still) */
                blow_left ();
            }
            if (took == 1) {
                see (0);
            } else if (!took) {
                HUB->pc_task.kind = LT_NONE;    /* (Its long task over) */
                if (HUB->now >= body_due || ((pc_waited & 2) && (bleeds || poisoned || (HUB->pcsum.cond & (C_BLEEDING | C_POISONED)) ||
                    HUB->pcsum.health != H_FINE))) {
                    bled ();                    /* (Its body's time up to now first, the lights' minute's else: a
                                                **   sleep's last wants, "You're getting hungry.", told before it's
                                                **   free, not after its prompt, 2026-11-18; a wait's or a sleep's
                                                **   end hurt as the lights' minute would, the watch no matter (fw4:
                                                **   not a fight's steps, dq0handy's reach)) */
                    hub_map (0);
                }
                if (!HUB->tpr && !HUB->paused && !HUB->hold && HUB->eq_head != go_eq) {
                    turn ();                    /* (The turns pace: the denizens' turn at what's told first, as its
                                                **   line may come at once: a line typed fast finding them where a slow
                                                **   one doesn't, 2026-11-04, the life soak's) */
                    was_busy = 1;               /* (Struck in it: not free yet, fought on or not, then told.  Else its
                                                **   E_READY once what that turn set going is done, the turns it gives the
                                                **   denizens and the jobs it makes due (a chunk a mind asked for stocked:
                                                **   lockstep's 1, was_busy its quiet's look put off), turns_run's: none
                                                **   of it after the prompt, under the next line, at the turns pace.  But
                                                **   a reach's steps (rs_live) told at once but for such a job, its next
                                                **   step given after its last's words with no stop between them (a thing
                                                **   got out, then taken: dq0stopsweep's, lock2's, 2026-11-25) */
                    if ((act.fight & 1) || !ready_now () || !rs_live || lockstep ()) {
                        continue;
                    }
                }
                if (den_saw) {
                    see (0);                    /* (A look owed, what an answer changed (things's den_saw, the reply
                                                **   first): made before it's free, at every pace, not left to a gap
                                                **   between the next lines, under one typed (one3's, D17) */
                }
                took = HUB->eq_head == go_eq;
                event (E_READY, 0, 0);          /* (The character free again: the UI takes its next line) */
                way_told = 0;                   /* (A body in its way told in that answer, not this one's) */
                free_t = hy_ticks ();
                if (took) {
                    go_eq = HUB->eq_head;       /* (Its word alone: no turn for it) */
                }
                took = 0;
            }
            was_busy = took == 2;
            pc_waited &= 1;                     /* (A wait's end owed this round only: a knockout's 1 kept) */
        }
        if (pc_tired) {                         /* (Tired a level more by strenuous work: asked, soft, as it goes on,
                                                **   "You're tiring.  Keep digging?", part long_task's; a battering's bare
                                                **   part stopped short of hurting it, its question: part intent_few's) */
            tired_ask ();
        }
        if (ireq_due ()) {                      /* (A deed of the character's come to the ring meanwhile taken now, as the
                                                **   request was served: jobs.s's) */
            things ();                          /* (The UI's: the things; after the clock's moved on for an intent,
                                                **   so the denizens see it moved, as before the things were here) */
        }
        hub_sleep (uf || (!HUB->tpr && HUB->ui_cmd && !move.on && !was_busy) ? 8 : move.on || was_busy ? 2 : 4);
                                                /* (Nothing under way: asleep on the doorbell, an intent
                                                **   waking it at once; the clock on from the ticks gone.  The UI's
                                                **   command in hand at the real paces: its jobs and its steps held
                                                **   (ui_first's), the longer, its requests and intents waking it as
                                                **   ever: fewer passes of its own in the answer's time, 2026-11-06; at
                                                **   the turns pace too, as nothing's under way, 2026-12-27) */
    }
    event (E_BYE, 0, 0);
    return 0;
}

/* ==== The ways across a room worked out (way's: see the way across a room, above): the main RAM's, part ways's till
** rt3's, 2026-12-09 (its copy in a climb's window gone, RT1's stage 3; the paged ROM's room part serve's) */
#pragma code-name (push, "CODE")
#pragma rodata-name (push, "RODATA")

/* A climb's ways (the room's, from where the character stands) worked out before its part's swapped in (I_CLIMB's:
** s_climb's link_here asks them first), here in part ways with ways_go, called from the main code: no part to put back
** after it, nor part climb swapped out for ways_go and in again: one swap the fewer on every "d" (the headroom
** rule's, dq0fightmid's "d, played", 2026-11-20).  Down alone (d, I_CLIMB's way), plainly: not
** up (a pit, a ledge ahead climbed first, the ways not wanted), not a jump nor down a well, not with a rope here */
void __fastcall__ s_ways_first (unsigned char d)
{
    unsigned char r;

    hub_map (0);                                /* (The hub's header in the window: here's) */
    here ();
    if (d == DIR_DOWN && !HUB->ropes && (r = room_of (sn_, mx, my)) != 0xFF) {
        ways (r, cx_, cy_);
        way (cx_, cy_);                         /* (Its ways now: wneed's) */
        wfresh = 1;
    }
    hub_map (0);                                /* (The hub's header in the window again, room_of's chunk or not: climb's
                                                **   here reads it) */
}

/* C's trap on its square x, y that's set, and set off as it's walked on; or NULL (part ways's own: part across's trap_at) */
static struct trap* __fastcall__ trap_at21 (unsigned char x, unsigned char y)
{
    struct trap* t = C->trap;
    unsigned char n;

    for (n = C->ntraps; n; --n, ++t) {
        if (t->x == x && t->y == y && TS_SET (t->state) && t->trigger != TT_DOOR) {
            return t;
        }
    }
    return 0;
}

/* (The one way-finder, walk.h's, the game's library's: in the ways' bank; a square reached, its time and the first
** trap on its way) */
#undef WC_NEW
#undef WC_WAY
#include "walk.h"

/* Square wk_v reached from wk_u by way wk_e (walk.h's wk_reach), its floor wk_dz above u's: its time from the start
** (u's and the step's, by the pace: cost's, more on steps; a diagonal seven feet), and the first trap on its way (u's,
** else its own, WC_TRAP).  The main RAM's: the library calls it back, its own bank at $A000 (romChecked's), the rest
** of part ways the paged ROM's (rt3's, 2026-12-09: its copy in a climb's window gone, RT1's stage 3) */
#pragma code-name (push, "CODE")
static void reached (void)
{
    static unsigned t, c;

    c = cost (wk_dz, ((wk_v8 & WC_STEPS) != 0) | (wk_e >= 4 ? SC_DIAG : 0));   /* (A diagonal: seven feet) */
    t = WAYS_T[wk_u];
    WAYS_T[wk_v] = t + c < t || t + c > 0xFFFE ? 0xFFFE : t + c;
    WAYS_TRAP[wk_v] = (t = WAYS_TRAP[wk_u]) != 0xFFFF ? t : wk_v8 & WC_TRAP ? wk_v : 0xFFFF;
}
#pragma code-name (pop)

/* The ways from (fx, fy) to every square of room r's floor and walls it can walk to (walk.h's search, a step at a
** time, in the four ways' order: the first way to each found kept, as the one way's search was), in the ways' bank;
** the chunk in the window after.  Its squares by the rule (walk.h's wk_row), the character's: in a room a door a
** way (WK_HANDS: walked up to; one it has handled opened as it goes, across's), along a passage none (WK_NODOOR: the
** walk stops at its doors); no square a denizen's on, nor one with a trap it knows of (it goes round), one hidden on
** it the way's (WC_TRAP: it stops there, on_way's) */
#pragma bss-name (push, "BSS")       /* (A row of squares read in: the part's own, while it runs) */
static unsigned char wrow[CW], wdoor[CW];
static signed char werow[CW];
#pragma bss-name (pop)
#pragma bss-name (push, "BSS")       /* (Its locals its part's own: no part swapped in while it runs;
                                                **   the main RAM's room, 2026-11-18) */
void __fastcall__ s_ways_go (unsigned char r, unsigned char fx, unsigned char fy)
{
    static struct room* p;
    static struct trap* q;
    static struct portal* o;
    static unsigned i;
    static unsigned char x, y, u, d, b;

    if (r == 0xFF) {                            /* (In a passage: the squares within 12 of it, the chunk's: the box kept
                                                **   in the chunk, its corner never wrapped below it) */
        wox = fx > 12 ? fx - 12 : 0;
        woy = fy > 12 ? fy - 12 : 0;
        wow = wox + 25 > CW ? CW - wox : 25;
        woh = woy + 25 > CW ? CW - woy : 25;
    } else {
        p = &C->room[r];
        wox = p->x - 1;
        woy = p->y - 1;
        wow = p->w + 2;
        woh = p->h + 2;
    }
    b = ovbank[OVBANKS + 1];
    wk_rules = r == 0xFF ? WK_NODOOR : WK_HANDS;
    for (y = woy; (unsigned char) (y - woy) < woh; ++y) {  /* (Its squares read in, a row at a time: the chunk's bank,
                                                **   then the ways'; past the chunk's edge, none) */
        if (y >= CW) {
            continue;
        }
        for (x = wox; (unsigned char) (x - wox) < wow; ++x) {
            if (x >= CW) {
                continue;
            }
            u = C->tile[y][x];
            d = WD_NONE;
            if (TILE (u) == T_DOOR) {
                o = portal_at (x, y);
                d = WD_PORTAL (o);
            }
            if (T_PASS (u)) {
                if (den_on (rx0 + x, ry0 + y) || ((q = trap_at21 (x, y)) != 0 && !(q->state & TS_HIDDEN))) {
                    d |= WD_NO;                 /* (Nor onto a denizen, nor a trap it knows of: it goes round) */
                } else if (q) {
                    d |= WD_TRAP;
                }
            }
            wrow[x] = u;
            wdoor[x] = d;
            werow[x] = C->elev[y][x];
        }
        wk_row (wrow, wdoor, CW);               /* (Their cells, by the rule: the row's whole, those read in used) */
        hy_bank (b);
        for (x = wox; (unsigned char) (x - wox) < wow; ++x) {
            if (x < CW) {
                i = (unsigned) y << CW_BITS | x;
                WAYS_CL[i] = wrow[x];
                WAYS_EL[i] = werow[x];
            }
        }
        (hub_map) (at_bank);
    }
    hy_bank (b);
    wk_cl = WAYS_CL;
    wk_el = WAYS_EL;
    wk_ring = WAYS_Q;
    wk_reach = reached;
    wk_x0 = wox;
    wk_y0 = woy;
    wk_w = wow;
    wk_h = woh;
    wk_qh = wk_qt = 0;
    wk_stop = 0xFFFF;
    i = (unsigned) fy << CW_BITS | fx;
    WAYS_T[i] = 0;
    WAYS_TRAP[i] = 0xFFFF;
    wk_seed (i);
    wk_search ();
    (hub_map) (at_bank);
}
#pragma bss-name (pop)

#pragma code-name (push, "SW_go_to_CODE")       /* (go_to's own part's, 2026-10-31: part ways's room) */
#pragma rodata-name (push, "SW_go_to_RODATA")
/* The square the ways reach nearest chunk square *tx, *ty (go_to's: a place the character can't stand on itself, a
** cave's rock about its middle): 1, it in *tx, *ty; 0 none (the chunk in the window after) */
unsigned char __fastcall__ s_ways_near (unsigned char* tx, unsigned char* ty)
{
    unsigned char x, y, qx, qy, bx = 0xFF, by = 0, d, dy, best = 0xFF;

    hy_bank (ovbank[OVBANKS + 1]);
    for (y = 0; y < woh; ++y) {
        qy = woy + y;
        for (x = 0; x < wow; ++x) {
            qx = wox + x;
            if (qx >= CW || qy >= CW || (WAYS_CL[(unsigned) qy * CW + qx] & WC_NEW)) {
                continue;
            }
            d = qx > *tx ? qx - *tx : *tx - qx;
            dy = qy > *ty ? qy - *ty : *ty - qy;
            if (dy > d) {
                d = dy;
            }
            if (d < best) {
                best = d;
                bx = qx;
                by = qy;
            }
        }
    }
    (hub_map) (at_bank);
    if (bx == 0xFF) {
        return 0;
    }
    *tx = bx;
    *ty = by;
    return 1;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part legs: the character's legs (slice 4.1b; the user's, 2026-10-21: "A serious fracture to the leg should make
** it more difficult to walk ... don't forget stumbles and falling prone with leg wounds"; 2026-10-22: "For a leg or
** hip, that means no walking, but crawling may still be possible if one arm and one leg still work"; "You can stand and
** hop with one good leg.  Hopping would be quite slow (crawl speed), and would tire you at the strenuous work rate.  A
** crutch could be used to move at walk speed"; "No good arms makes crawling impossible, and both arms are required if
** both legs are unusable.  Also, getting up with no good arms would be difficult, should probably require an agility
** check"): getting up, prone (the book's Rise, the referee's P_RISE); a move's start, prone or its legs not whole (up
** first, or crawling; not at all); how fast its legs go (paced's: a limp the referee's steps, a hop a crawl's pace and
** strenuous work, a crutch a walk at most, a crawl), each way told once as it changes.  Its own part, the main RAM's
** room (HOUSE.md's hands and limbs) */
#pragma code-name (push, "ROMCODE")     /* (Part legs's till rt3's, 2026-12-10: dq0wrom's, its copies in a
                                                **   line's window gone, RT1's stage 3) */
#pragma rodata-name (push, "RODATA")

#define POSE_T          10                      /* (Tenths: a body's position changed, but the Rise) */
static unsigned char lfast;                     /* (A faster pace refused, told: lsaid the legs' way last told) */
static unsigned char lgood, agood;              /* (Its legs it can stand on, its arms that work: limbs_now's) */
unsigned char pmode;                            /* (The way said: GA_CRAWL, GA_HOP; 0 the best it can: wgame.c's) */

static void limbs_now (void)
{
    unsigned char l;

    hub_map (0);
    l = HUB->pcsum.limbs;
    lgood = 2 - ((l & LB_LEG_L) != 0) - ((l & LB_LEG_R) != 0);
    agood = 2 - ((l & LB_ARM_L) != 0) - ((l & LB_ARM_R) != 0);
}

/* The legs' way told, once it changes (E_BEAT: w its WB_* and more; 0, walking whole again: nothing) */
static void __fastcall__ legs_told (unsigned w)
{
    if ((unsigned char) w != lsaid) {
        lsaid = w;
        if (w) {
            event (E_BEAT, 0, w);
        }
    }
}

/* Getting up, prone (the book's Rise, I_RISE's and a move's): the referee's (P_RISE: always, or its test,
** HarnMaster's house's for one seriously or grievously hurt, or with no good arm); none, no leg to stand on.  Timed, a
** round of its time; told (WB_RISEN, | 256 on its feet already; WB_NOT_UP, | 256 its legs won't bear it); 1 on its
** feet.  (In a fight, the referee's own: RS_ATTACK's O_RISE) */
void __fastcall__ s_pose_pc (unsigned char pos);
unsigned char s_limbs_go (void);
void s_limbs_pace (void);
unsigned char __fastcall__ s_rise_pc (unsigned char timed);

/* Part legs's one stub (the main RAM's room): what's asked, op (L_*, a position said, getting up) */
unsigned char __fastcall__ s_legs (unsigned char op)
{
    if (op == L_PACE) {
        s_limbs_pace ();
        return 0;
    }
    if (op == L_GO) {
        return s_limbs_go ();
    }
    if (op & 0x80) {
        s_pose_pc (op & 7);                     /* (A position said: I_RISE's, slice 4.6's) */
        return 0;
    }
    return s_rise_pc (op);
}

unsigned char __fastcall__ s_rise_pc (unsigned char timed)
{
    unsigned char ok;

    limbs_now ();
    hub_map (0);
    if (HUB->pc.pos != POS_PRONE) {             /* (Crouched, kneeling, sitting: up, a moment; no test) */
        if (HUB->pc.pos && lgood) {
            HUB->pc.pos = POS_STANDING;
            event (E_BEAT, 0, WB_RISEN);
            if (timed) {
                busy (POSE_T);
            } else {
                pextra = POSE_T;
            }
            return 1;
        }
        event (E_BEAT, 0, HUB->pc.pos ? WB_NOT_UP | 0x100 : WB_RISEN | 0x100);
        HUB->pc.ready = HUB->now;
        return !HUB->pc.pos;
    }
    if (!lgood) {
        event (E_BEAT, 0, WB_NOT_UP | 0x100);   /* (No leg to stand on: no time) */
        HUB->pc.ready = HUB->now;
        return 0;
    }
    ok = G_OK (test_w (P_RISE, 0));             /* (The ruleset's: always, or a test) */
    hub_map (0);
    if (timed) {
        busy (ROUND_T);
    }
    if (ok) {
        HUB->pc.pos = POS_STANDING;
        event (E_BEAT, 0, WB_RISEN);
        return 1;
    }
    event (E_BEAT, 0, WB_NOT_UP);
    return 0;
}

/* A move's start (intent's: a walk, a step, a climb, walking over to a thing or a foe, a disengage), the character
** prone or its limbs not whole: not at all (no leg to stand on, nor arms enough to crawl: told); prone, up first (the
** move a round the later), unless it crawls (said, or it can't stand: no leg, standing it falls), failing it no move;
** on one leg, a crawl said, down to crawl.  1 if there's no move */
unsigned char s_limbs_go (void)
{
    limbs_now ();
    hub_map (0);
    if (HUB->pcsum.cond & C_STUCK) {
        event (E_BEAT, 0, WB_STUCK);
        HUB->pc.ready = HUB->now;
        return 1;
    }
    if (!lgood && HUB->pc.pos != POS_PRONE) {
        HUB->pc.pos = POS_PRONE;                /* (No leg to stand on: down, to crawl) */
        event (E_BEAT, 0, WB_FALLEN);
    }
    if (HUB->pc.pos == POS_PRONE) {
        if (!lgood || (pmode == GA_CRAWL && agood && (lgood || agood == 2))) {
            return 0;                           /* (Crawling: it can't stand, or it's said, and it can) */
        }
        if (!s_rise_pc (0)) {
            busy (ROUND_T);                     /* (Still down: its round spent, no move) */
            return 1;
        }
        pextra = ROUND_T;
        return 0;
    }
    if (HUB->pc.pos >= POS_KNEELING) {
        return !s_rise_pc (0);                  /* (Kneeling, sitting: up first, a moment) */
    }
    if (pmode == GA_CRAWL && lgood < 2 && agood) {
        HUB->pc.pos = POS_PRONE;                /* (On one leg, a crawl said: down to crawl) */
    }
    return 0;
}

/* The character's body's position changed as it says (I_RISE's: "crouch", "kneel", "sit", "lie down", "stand"; the
** hub's pc_pos to pos, POS_*: HOUSE.md's body position): up (standing) the Rise from prone (s_rise_pc), a moment
** else; down to another a moment (POSE_T: crouched, kneeling, sitting; prone), from prone the Rise first; there
** already, told so, no time; no leg to stand on, up to none but prone.  Told (E_BEAT WB_POSED, its position times 256,
** | 0x8000 there already) */
void __fastcall__ s_pose_pc (unsigned char pos)
{
    hub_map (0);
    if (ST_HID (HUB->pc.state) && pos == POS_STANDING) {
        hid_op (HO_END | HW_OUT);               /* (Up: out of hiding) */
    }
    if (pos == POS_STANDING || (HUB->pc.pos == POS_PRONE && pos != POS_PRONE)) {
        if (s_rise_pc (1) && pos != POS_STANDING) {
            hub_map (0);
            HUB->pc.pos = pos;                  /* (Up from prone, its round the Rise's) */
            event (E_BEAT, 0, WB_POSED | (unsigned) pos << 8);
        }
        return;                                 /* (Up, or still down: told) */
    }
    if (HUB->pc.pos == pos) {
        event (E_BEAT, 0, WB_POSED | (unsigned) pos << 8 | 0x8000);
        HUB->pc.ready = HUB->now;
        return;
    }
    HUB->pc.pos = pos;
    event (E_BEAT, 0, WB_POSED | (unsigned) pos << 8);
    busy (POSE_T);
}

/* How fast its legs go (paced's, the character prone or its legs not whole, or a way said): prone, a crawl (a crawl's
** pace: three times a walk's time a square, the house's; tiring as a walk does); one leg, a crutch held (a thing long and
** sturdy: its kind's KF_LONG) a walk at most, else a hop (a crawl's pace, tiring as strenuous work does, GA_WORK); no
** faster pace (told); a limp (its legs hurt: the referee's steps the slower already) told; each way told once */
void s_step_loud (void);
static void legs_pace (void);

void s_limbs_pace (void)
{
    hub_map (0);
    if ((HUB->pcsum.cond & C_STUNNED) && pace_ > GA_WALK) {
        pace_ = GA_WALK;                        /* (In shock: a run is that walk, HOUSE.md's) */
        pst = HUB->pcsum.gstep[GA_WALK];
    }
    legs_pace ();
    hub_map (0);
    if (pace_ < NGAITS) {                       /* (The pace it's really going at, for all that asks and tells: a limit's
                                                **   above, in legs_pace; hopping is a crawl's pace, GA_WORK's tiring) */
        HUB->pc_going = pace_ + 1 | (HUB->pc_going & GOING_DARK);
    }
    /* In the dark, a walk or faster gone at: its words and its dangers (dark_way, s_dark_end), by that pace; none crawling,
    ** hopping or crouched, nor in water to the waist or swimming, whose hands go first (the user's, 2026-11-04) */
    hub_map (WORLD_BANK);
    rush_ = WREC->dwater[0].swim || (WREC->dwater[0].wet & 0x7F) >= 3;   /* (Its water, the world's by who) */
    hub_map (0);
    rush_ = feel_ && pace_ > GA_SLOW && pace_ < NGAITS && !rush_ ? pace_ : 0;
    s_step_loud ();                             /* (How loud its steps are: slice 4.5's) */
}

static void legs_pace (void)
{
    unsigned i = 0;
    unsigned w;
    unsigned char k = 0;

    limbs_now ();
    hub_map (0);
    w = HUB->pcsum.gstep[GA_WALK] * 3;
    w = w > 255 ? 255 : w;
    if (HUB->pc.pos == POS_CROUCHED) {          /* (Crouched: a low walk, a slow walk's pace at most: the house's) */
        if (pace_ > GA_SLOW) {
            pace_ = GA_SLOW;
            pst = HUB->pcsum.gstep[GA_WALK];
            mul_ = 2;
        }
        return;
    }
    if (HUB->pc.pos == POS_PRONE) {
        pst = w;
        mul_ = 1;
        pace_ = GA_CREEP;
        legs_told (WB_CRAWL);
        return;
    }
    if (lgood == 2) {
        legs_told (HUB->pcsum.limp ? WB_LIMP : 0);
        return;
    }
    while (pmode != GA_HOP && (i = items (i, IN_X | IN_ACTOR, 0)) != 0) {
        if ((ip->flags & I_HELD) && (k = ip->kind) != 0) {
            hub_map (KIND_BANK);
            if (CATALOGUE[k].form & KF_LONG) {
                break;                          /* (A crutch: held, long and sturdy) */
            }
            k = 0;
        }
    }
    hub_map (0);
    if (pace_ > GA_WALK && !lfast) {
        event (E_BEAT, 0, WB_NO_RUN);           /* (No faster than a walk on one leg) */
    }
    lfast = pace_ > GA_WALK;
    if (pace_ > GA_WALK) {
        pace_ = GA_WALK;
        pst = HUB->pcsum.gstep[GA_WALK];
    }
    if (i && k) {
        legs_told (WB_CRUTCH | (unsigned) k << 8);
        return;
    }
    pst = w;
    mul_ = 1;
    pace_ = GA_WORK;                            /* (Hopping: strenuous work, the user's) */
    legs_told (WB_HOP);
}

/* How loud the character's steps are, as a move starts (paced's, the pace it goes at: the hub's pc_noise, HOUSE.md's
** sound and stealth, every actor's): a slow walk or a walk 2, a jog 3, a run 4, a sprint 5, hopping 3; a creep (a
** crawl, a low creep) moving quietly, by its Stealth (the book's, Skills 9; D15: tested as it starts, again as its
** position or its stratum changes or after QUIET_T, the grade setting the steps' loudness): a critical success 0, a
** marginal one 1, a marginal failure 2, a critical one 3; low the easier (crouched a step, prone two); metal armour
** worn (six pounds of it or more: mail, plate) a level more */
#define QUIET_T         3000                    /* (Tenths: five minutes) */

void s_step_loud (void)
{
    unsigned char l, g, q;                      /* (On the C stack: the main RAM's none) */

    clank_weigh ();                             /* (Its armour weighed, if it's to be: the main RAM's, paced's too) */
    g = pace_;
    q = HUB->pc_qp;
    if (ST_HID (HUB->pc.state) && g != GA_CREEP) {
        hid_op (HO_END | HW_OUT);               /* (Moving at any pace but a creep: out of hiding) */
    }
    if (g == GA_CREEP) {
        l = HUB->pc.sn << 3 | HUB->pc.pos; /* (Its position and its stratum, D15's: a stair tested anew) */
        if (q != l || !HUB->pc_qg || (unsigned) HUB->now - HUB->pc_qat >= QUIET_T) {
            HUB->pc_qp = l;
            q = HUB->pc.pos;
            HUB->pc_qat = (unsigned) HUB->now;
            wsteps = q == POS_PRONE ? 2 : q == POS_CROUCHED ? 1 : 0;
            l = test_w (P_STEALTH, 0);
            hub_map (0);
            HUB->pc_qg = l;
        }
        l = HUB->pc_qg;
        l = (signed char) l == G_WELL ? 0 : (signed char) l == G_PASS ? 1 : (signed char) l == G_FAIL ? 2 : 3;
    } else {
        HUB->pc_qp = 0xFF;                      /* (Not moving quietly: tested again as it begins) */
        l = g == GA_WORK ? 3 : g < GA_WALK ? 2 : g;
    }
    HUB->pc_noise = l + HUB->pc_clank;          /* (Mail's chink, plate's clank: wlimbs.c's equip_now's) */
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part hide_self: hiding oneself (A12, 2026-11-04: HOUSE.md's hiding oneself; the book's Stealth, Skills 9: it presumes
** reasonable cover, or poor light; it can't be tried in the sight of one watching).  Every actor's by this code: where
** it can hide (cover_of), hidden, out again; the looks at one hidden are the denizens' (dq0d's part hiding), the character's
** own at a denizen too, the senses leaving it out of what it sees (dq0p's dens.c).  Its time the act table's hide row,
** every actor's; and an actor's search here too (wsearch.c's den_search: the one-path plan's stage 2, 2026-11-21) */
#pragma code-name (push, "SW_hide_self_CODE")
#pragma rodata-name (push, "SW_hide_self_RODATA")
#pragma static-locals (push, off)
#define COVER_BULK      40                      /* (A thing big enough to hide behind: pints.  A cask, a table, a chest; */
#define HEAP_BULK       8                       /*   a heap to get into: straw, furs) */

static void __fastcall__ h_said (unsigned char w)
{
    event (E_BEAT, 0, WB_POSED | HW_WORDS | (unsigned) w << 8);
}

/* The cover on square x, y (a thing big enough on it or beside it, a heap on it, a doorway it stands in, rubble beside
** it), and the dark (lit, 0: its square unlit): its steps, the low three bits, 0 none: neither; what it is (HW_*)
** times 8, the thing's kind in the hub's pc_hw */
static unsigned char __fastcall__ cover_of (unsigned char sn, unsigned x, unsigned y, unsigned char lit)
{
    unsigned i = 0;
    unsigned char how = HW_SHADOW, s = 0, j, b, c, f, kp;
    unsigned dx, dy;
    unsigned char* p;

    while ((i = items (i, IN_SQUARE, 0)) != 0) {
        if (ip->sn != sn || (ip->flags & I_HIDDEN) || (dx = ip->x - x + 1) > 2 || (dy = ip->y - y + 1) > 2) {
            continue;
        }
        j = ip->kind;
        hub_map (KIND_BANK);
        b = CATALOGUE[j].bulk;
        c = CATALOGUE[j].cap_bulk;
        f = CATALOGUE[j].flags;
        kp = CATALOGUE[j].keeps;
        hub_map (0);
        if (b >= COVER_BULK) {
            how = HW_BEHIND;
            HUB->pc_hw = j;
            s = 2;
            break;
        }
        if (dx == 1 && dy == 1 && b >= HEAP_BULK && c && !(f & K_CONTAINER) && !(kp & KF_ON)) {
            how = HW_HEAP;
            HUB->pc_hw = j;
            s = 2;
            break;
        }
    }
    if (!s) {
        p = at (sn, x, y);
        if (p && TILE (*p) == T_DOOR) {
            how = HW_DOORWAY;
            s = 1;
        }
        for (j = 0; !s && j < 8; ++j) {
            p = at (sn, x + head_x[j], y + head_y[j]);
            if (p && TILE (*p) == T_RUBBLE) {
                how = HW_RUBBLE;
                s = 1;
            }
        }
    }
    hub_map (0);
    if (!lit) {
        s += 2;
    }
    return s | how << 3;
}

static unsigned char h_here (void)
{
    unsigned char d;

    hub_map (SIGHT_BANK);
    d = SIGHT->dark;
    hub_map (0);
    return cover_of (HUB->pc.sn, HUB->pc.x, HUB->pc.y, !d);
}

void __fastcall__ s_hid_op (unsigned char op)
{
    struct actq aq;                             /* (The act table's hide row: its ten seconds, every actor's) */
    unsigned char k, c;
    struct actor* q;
    unsigned char* p;

    hub_map (0);
    if (op & HO_STOP) {
        if ((op & 0x7F) == LT_HIDE && ST_HID (HUB->pc.state)) {
            op = HO_END | HW_OUT;
        } else {
            event (E_TASK, 0, TE_IDLE);
            return;
        }
    }
    if (op == HO_THING) {
        k = HUB->ireq.kind;
        if (k != IO_GET && k != IO_DROP && k != IO_SHUT && k != IO_FILL && k != IO_HIDE && k != IO_COMBINE && k != IO_THROW &&
            (k < IO_HOLD || k > IO_DOUSE)) {
            return;
        }
        op = HO_END | HW_OUT;
    }
    if (op & HO_DEN) {                          /* (Body bd's, its mind's) */
        k = op & 7;
        if (k == HD_IN) {
            if (bd.state == 1 && !dlit[bk] && (c = cover_of (bd.sn, bd.x, bd.y, !unlit_at (bd.sn, bd.x, bd.y))) & 7) {
                                                /* (Not with a light lit: the character's own, HW_LIGHT, every actor's) */
                bd.state = 1 | (1 + (c & 7)) << 1;
            }
            act_get (aq, AC_HIDE);
            bd.ready += aq.r.time;
            hub_map (0);
            return;
        }
        if (k == HD_FOUND) {
            if (ST_HID (HUB->pc.state)) {
                HUB->pc_hw = bk + 1;
                pc_hit = 1;                     /* (Its long task stopped, hard) */
                op = HO_END | HW_FOUND;
            }
        } else {
            bd.state = 1;
            if (k == HD_SPOT) {
                HUB->pc_hw = bk + 1;
                h_said (HW_SPOT);
            }
            return;
        }
    }
    if (op & HO_END) {
        if (ST_HID (HUB->pc.state)) {
            HUB->pc.state = 1;
            h_said (op & 0x1F);
        }
        return;
    }
    switch (op) {
    case HO_GO:
        c = HW_ALREADY;
        if (HUB->pc.state < 2) {
            c = HW_LIGHT;
            if (!HUB->alight[0]) {
                c = HW_BARE;
                for (k = 0, q = HUB->actor; k < NACTORS; ++k, ++q) {   /* (The book: not in the sight of one watching) */
                    hub_map (0);
                    if (q->state && q->sn == HUB->pc.sn && !DO_UNAWARE (q->doing) && q->doing != DO_DOWN &&
                        q->attitude < AT_ALLIED && (p = at (q->sn, q->x, q->y)) != 0 && (*p & T_VIS)) {
                        hub_map (0);
                        HUB->pc_hw = k + 1;
                        c = HW_SEEN;
                        break;
                    }
                }
                hub_map (0);
                if (c == HW_BARE && (h_here () & 7)) {
                    act_get (aq, AC_HIDE);
                    busy (aq.r.time);           /* (Begun, as part door_work's begun: its first words told) */
                    act.work = LW_HIDE;
                    act_plan (AK_WORK);
                    task (LT_HIDE, went);
                    HUB->pc_task.what = 0;
                    act.cut = 0;
                    evb = 0;
                    event (E_TASK, 0, E_TASK_W1 (TE_BEGUN, LT_HIDE));
                    return;
                }
            }
        }
        h_said (c);
        hub_map (0);
        HUB->pc.ready = HUB->now;
        return;
    case HO_DONE:
        if (HUB->alight[0] || !((c = h_here ()) & 7)) {
            h_said (HUB->alight[0] ? HW_LIGHT : HW_BARE);
            return;
        }
        HUB->pc.state = 1 | (1 + (c & 7)) << 1;
        if (HUB->pc.pos == POS_STANDING) {
            HUB->pc.pos = POS_CROUCHED;
        }
        memset (HUB->hlook, 0, NACTORS);
        h_said (c >> 3);
        return;
    case HO_MOVED:
        if (!((c = h_here ()) & 7)) {
            HUB->pc.state = 1;
            h_said (HW_OPEN);
        } else {
            HUB->pc.state = 1 | (1 + (c & 7)) << 1;
        }
        return;
    case HO_SEARCH:                             /* (A hidden denizen seen to, the search's Awareness at its cover's steps) */
        for (k = 0, q = HUB->actor; k < NACTORS; ++k, ++q) {
            hub_map (0);
            if (q->state > 1 && q->sn == HUB->pc.sn && (p = at (q->sn, q->x, q->y)) != 0 && (*p & T_VIS)) {
                hub_map (0);
                wsteps = 1 - ST_HID (q->state);
                if (G_OK (test_w (P_SEARCH, 0))) {
                    hub_map (0);
                    q->state = 1;
                    if (k == bk) {
                        bd.state = 1;           /* (The body last in hand's copy too: beat_seen reads it, hold round 5's) */
                    }
                    ++HUB->den_seq;
                    HUB->pc_hw = k + 1;
                    h_said (HW_SPOT);
                }
            }
        }
        hub_map (0);
        return;
    case HO_BLOW:                               /* (bd struck, from hiding or at one hiding) */
        if (bd.state > 1) {
            bd.state = 1;
            HUB->pc_hw = bk + 1;
            h_said (HW_LEAP);
        }
        /* (fall through) */
    case HO_BLOWN:
        if (ST_HID (HUB->pc.state)) {
            HUB->pc.state = 1;
            HUB->pc_hw = bk + 1;
            h_said (op == HO_BLOW ? HW_FOUND : HW_STRIKE);
        }
        return;
    }
}
#pragma static-locals (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part burning: the lights burning (slice 4.1's: DUNGEON.md's light, HOUSE.md's burning) */
#pragma code-name (push, "SW_burning_CODE")
#pragma rodata-name (push, "SW_burning_RODATA")

/* Every light lit burns down as the clock goes, wherever it is (carried, put down, set in a sconce: but not one its
** keepers tend, I_TENDED, nor one that never burns down, a glow, the theme's), a game minute at a time: the store's
** few lit records gone through once a minute (burn_due, the main loop's), the minutes since the last taken off each
** one's fuel (a chunk's things paged out caught up as they're read in: ipage.c's).  So no lighting, putting out or
** filling has any work for it, nor the record any room (a minute's pass of the store, in assembly, and this part's
** swap: off every hot path).  In its last ten minutes it's burning low, told if it's the character's; at none it goes
** out (a candle burnt away, gone; a lantern dry, a torch burnt out, kept to be renewed), told if it's the
** character's, or one it sees (E_TASK's TE_LOW, TE_OUT: b its kind, TO_SEEN not the character's), the light layer
** about one lying there out of date (E_LIGHT: the senses'); the character's light made again and looked about in (its
** only light gone, in the dark: its long task stopped hard, part long_task's task_out); and the minutes left of the light it
** carries in the hub (pc_fuel: the status line's) */
void __fastcall__ task_out (unsigned char b);   /* (Part long_task's) */
unsigned long burn_due;
unsigned char burn_ask;                         /* (The minutes left made again at once: a light's change) */
static unsigned char burn_on;                   /* (The first minute begun) */
static unsigned long burn_at;                   /* (The minutes burnt up to: the last one's end) */

/* The character's light's minutes left (f, its brightest's: 0xFFFF it never burns down), in words for the status
** line, the hub's pc_left ("torch 40m", "lantern 5h59m"; "" none: the UI's main RAM's room, as the referee's
** words, pcstatus, are its) */
static void __fastcall__ left_words (unsigned f)
{
    char* e = HUB->pc_left;

    *e = 0;
    if (!HUB->alight[0] || f == 0xFFFF) {
        return;
    }
    strncpy (e, HUB->pc_lamp, 12);
    e[12] = 0;
    e += strlen (e);
    *e++ = ' ';
    if (f >= 60) {
        utoa (f / 60, e, 10);
        strcat (e, f % 60 < 10 ? "h0" : "h");
        e += strlen (e);
    }
    utoa (f % 60, e, 10);
    strcat (e, "m");
}

void s_burns_now (void)
{
    struct msg lm;                              /* (On the C stack: the main RAM's room) */
    struct item q;
    const struct burn* b;
    struct item* p;
    unsigned char* sq;
    unsigned i, j, d, left, bf, wx, wy, wd;
    unsigned char mine, r, best, out, seen, ww, ws, low = 0, more = 0, same = 0, asked = burn_ask;
    char ln[14];

    hub_map (0);
    burn_ask = 0;
    if (!burn_on) {
        burn_on = 1;                            /* (The first: a minute from now, the game begun or carried on) */
        burn_at = HUB->now;
    }
    for (d = 0; HUB->now >= burn_at + 600; ++d) {   /* (The minutes gone, a minute at a time: no long division; none,
                                                **   a light's change, I_LIGHT's, the minutes left made again) */
        burn_at += 600;
    }
    if (HUB->pc_task.mins) {
        HUB->pc_task.done = (unsigned) ((HUB->now - pt0) / 600);   /* (A long task's minutes done, as they go by) */
    }
    best = out = seen = 0;
    bf = 0xFFFF;
    for (i = 0; (i = items (i, IN_FLAGS | IN_SQUARE | IN_ACTOR | IN_ITEM | IN_PORTAL | IN_DEN, I_LIT)) != 0; ) {
        memcpy (&q, ip, sizeof q);
        for (j = i; (p = item_at (j))->where == IW_ITEM; j = p->x) {   /* (Up to whoever has it, or where it lies) */
        }
        ww = p->where;                          /* (Copied: the window moves) */
        ws = p->sn;
        wx = p->x;
        wy = p->y;
        wd = p->owner | p->hide << 8;           /* (A denizen's own: its number) */
        mine = ww == IW_ACTOR && !wx;
        hub_map (KIND_BANK);
        r = mine ? CATALOGUE[q.kind].light : 0;
        if (!q.id || (q.flags & I_TENDED) || !(b = burn_of (q.kind))) {
            more |= mine;                       /* (A light of its own lit that lasts: no other's burning low told) */
            if (r > best) {                     /* (The brightest it carries: never burning down) */
                best = r;
                bf = 0xFFFF;
            }
            continue;
        }
        left = q.fuel > d ? q.fuel - d : 0;
        item_at (i)->fuel = left;
        if (r > best) {
            best = r;
            bf = left;
        }
        if (left) {
            if (mine && left > BURN_LOW) {
                more = 1;                       /* (Another of its lights lit with more left) */
            } else if (mine && q.fuel > BURN_LOW) {
                low = q.kind;                   /* (Burning low now: told below, if it's the last of them) */
            }
            continue;
        }
        burn_ask = 1;                           /* (Its minutes left made again, the next time round) */
        if (!b->fuels) {
            item_at (i)->kind = 0;              /* (Burnt away: a candle gone) */
        } else {
            item_at (i)->flags &= ~I_LIT;       /* (A lantern dry, a torch burnt out: to be renewed) */
        }
        if (mine) {
            out = q.kind;                       /* (The character's: its light made again, below) */
            continue;
        }
        if (ww == IW_DEN) {                     /* (A denizen's own, carried: its actor's lights made again, the light
                                                **   layer near it; seen, told as one lying there is (the one-path
                                                **   plan's lights, 2026-11-23: part den_acts's) */
            hub_map (0);
            for (r = 0; r < NACTORS && (!(HUB->actor[r].state & 1) || HUB->actor[r].did != wd); ++r) {
            }
            if (r < NACTORS) {
                BD_GET (r);
                den_lights (DL_OUT);
                if (bd.sn == HUB->pc.sn && (sq = at (bd.sn, bd.x, bd.y)) != 0 && (*sq & T_VIS)) {
                    hub_map (0);
                    evb = q.kind;               /* ("The torch gutters and goes out.") */
                    event (E_TASK, 0, E_TASK_LIGHT_W1 (TE_OUT, LT_NONE, 1, 0));
                    seen = 1;
                }
            }
            continue;
        }
        if (ww != IW_SQUARE && ww != IW_PORTAL) {
            continue;                           /* (The character's own, put away) */
        }
        lm.kind = E_LIGHT;                      /* (One lying there: the light layer about it out of date) */
        E_LIGHT_SN (lm) = ws;
        E_LIGHT_SX (lm) = wx;
        E_LIGHT_SY (lm) = wy;
        hub_map (0);
        lm.t = HUB->now;
        hub_event (&lm);
        if (E_LIGHT_SN (lm) == HUB->pc.sn && (sq = at (E_LIGHT_SN (lm), E_LIGHT_SX (lm), E_LIGHT_SY (lm))) != 0 &&
            (*sq & T_VIS)) {
            hub_map (0);
            evb = q.kind;                       /* ("The torch gutters and goes out.": one it sees) */
            event (E_TASK, 0, E_TASK_LIGHT_W1 (TE_OUT, LT_NONE, 1, 0));
            seen = 1;
        }
    }
    if (low && !more) {
        hub_map (0);
        evb = low;
        event (E_TASK, 0, E_TASK_LIGHT_W1 (TE_LOW, LT_NONE, 0, 0));              /* ("Your torch is burning low.": the last lit it carries; one of two,
                                                **   once the other is too, or out) */
    }
    if (d) {
        hub_map (0);                            /* (The hub's header in the window: the things' walk above leaves the
                                                **   catalogue's bank or the store's there; ui_cmd read from it, the load
                                                **   guard's, 2026-11-20) */
        if (kowed && !HUB->ui_cmd) {
            hub_map (DEN_BANK);
            mine = KEPT_DONE (KEPT_AT, kowed - 1);
            hub_map (0);
            if (mine) {
                kept_late (kowed - 1);          /* (A stratum's populations owed, a real pace's: its kept rooms lit as
                                                **   they're done, wkept.c's, a minute's look; not while a command's
                                                **   in hand, its answer first) */
            }
        }
        hub_map (0);
        if (HUB->tpr) {
            burn_ask |= BA_SCONCES;             /* (The rooms' lights by their sconces, a minute's: one burnt out, its
                                                **   keepers gone: wkept.c's; next time round at the real paces, not in
                                                **   a long wait) */
        } else {
            sconce_lights (0xFF);
        }
    }
    if (out || seen) {
        if (out) {
            light_now ();                       /* (Its light made again: another lit still, or none) */
            hub_map (KIND_BANK);
            memcpy (ln, CATALOGUE[out].name, sizeof ln);
            hub_map (0);
            HUB->pc_left[0] = 0;                /* (Its words too, the next time round) */
            same = HUB->alight[0] && !strncmp (HUB->pc_lamp, ln, sizeof ln) ? TO_ANOTHER : 0;   /* (Another of its name lit
                                                **   still: "One of your torches ...") */
        }
        see (0);                                /* (Looked about in the new light) */
        hub_map (0);
        if (out && (sq = at (HUB->pc.sn, HUB->pc.x, HUB->pc.y)) != 0 && !(*sq & T_VIS)) {
            task_out (out);                     /* (In the dark: its long task stopped, part long_task's) */
        } else if (out) {
            hub_map (0);
            evb = out;
            event (E_TASK, 0, TE_OUT | same << 8);  /* ("Your torch gutters and goes out.": another lit still, or a
                                                **   room's own light) */
        }
        view (V_DARK);
    } else {
        hub_map (0);
        HUB->pc_fuel = bf;
        left_words (bf);
    }
    hub_map (0);
    for (i = 0, mine = HUB->pc.move; i < NACTORS; ++i) {
        if (HUB->actor[i].state) {
            mine |= HUB->actor[i].move;         /* (Any body in bad air as it last stepped) */
        }
    }
    burn_due = burn_at + (wait_on () && !(mine & BM_AIR) && !(HUB->alight[0] && HUB->pc_fuel <= BURN_LOW + WAIT_SLICE / 600) ?
        WAIT_SLICE : 600);                      /* (The next look a minute on; resting, ten, its light not near burning
                                                **   low, nor any body in bad air or water: the long durations' coarser
                                                **   ticks, 2026-10-28; the clock's slices end there, slice's) */
    if (bleeds || poisoned || (HUB->pcsum.cond & (C_BLEEDING | C_POISONED)) || HUB->pcsum.health != H_FINE || (mine & BM_AIR) ||
        HUB->now >= body_due) {
        if (HUB->tpr) {
            burn_ask |= BA_BODIES;              /* (A pass of its own at the real paces, burn_run's, as the sconces': a
                                                **   line entered since the minute began goes before it; else the
                                                **   referee's reply and this part copied back, 300,000 cycles, came
                                                **   between a look's first words and the rest: slowlook's, 2026-12-26) */
        } else {
            bled ();                            /* (The bodies' time with it: the bleeding, the character's wounds,
                                                **   part tend's, slice 4.3's; nothing to tell, no part swapped in) */
        }
    }
    hub_map (0);
    if (asked || HUB->now >= HUB->tb.due) {
        if (HUB->tpr) {
            burn_ask |= TS_ASK;                 /* (A pass of its own at the real paces: the next time round) */
        } else {
            tsense ();                          /* (The time of day it believes brought up to now, at its due or at
                                                **   once: a light's change, a wait, a black-out ... part time_believed's) */
        }
    }
}

#pragma code-name (pop)
#pragma rodata-name (pop)
