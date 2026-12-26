/*
** things.h - (dq0w) the item store, the world's alone: things.c (its code in the main RAM, its swapped parts' and
** the catalogue's bank's), kinds.c (the catalogue), items.s (its records reached)
*/

/* ---- The main RAM's (things.c's, items.s's) */
struct item* __fastcall__ item_at (unsigned i); /* Item i's record, its bank in the window (items.s) */
unsigned __fastcall__ items (unsigned i, unsigned char in, unsigned x);  /* The next record after i in use and in
                                                **   one of in's places (IN_*), at x (IN_X) or with one of x's flags
                                                **   (IN_FLAGS): its number (0: none), ip its record, in the window */
extern struct item* ip;
#include "activity.h"                           /* (What the character's doing: struct pc_activity, act) */
#define IN_SQUARE       (1 << IW_SQUARE)
#define IN_ACTOR        (1 << IW_ACTOR)
#define IN_ITEM         (1 << IW_ITEM)
#define IN_PORTAL       (1 << IW_PORTAL)
#define IN_DEN          (1 << IW_DEN)
#define IN_X            0x80
#define IN_FLAGS        0x40
void owned (void);                              /* The things a look saw (the senses' record's) made their own, as
                                                **   the senses did as they saw them (make_own: no two alike) */

/* ---- The item store's paging (ipage.c, part item_pages's: bank.s's stubs): the chunks whose things are in the store, a
** table in the world's own bank (ovbank[OVBANKS]), and a chunk's things' records as they're read in or written out
** (the map); a chunk's things in its region's file, a group (its place in the region: x, and y times 8; its count; the
** clock as it was written, CLOCK_256's: its lights caught up, burnt down by the minutes since, as it's read in) */
#define NIRES           64
#define NNONE           16
struct ires {
    unsigned char   used, sn;
    unsigned        cx, cy;
    unsigned        stamp;                      /* When it was last wanted */
};
struct ipg {
    struct ires     r[NIRES];
    unsigned        stamp;
    unsigned char   lsn;                        /* (The chunk the character was in, as it_near last looked: its
                                                **   stratum plus 1, 0 none yet) */
    unsigned        lcx, lcy;
    struct {
        unsigned char sn, rx, ry;
    }               none[NNONE];                /* (Regions known to have no file of things yet: none read in
                                                **   for them, a part's swap spared; a region put out, none: sn its
                                                **   stratum plus 1, 0 the entry free) */
    unsigned char   nnext;
    unsigned        map[NITEMS];
};
#define IPG             ((struct ipg*) 0x8000)
#define IP_MAGIC        0x5049                  /* "IP": items.dat's table, after the store's banks */
struct igroup {
    unsigned char   at;
    unsigned        n;
    unsigned        m;
};
unsigned char it_room (void);                   /* A record made free (a chunk's things put out): 1, or 0 */
unsigned char __fastcall__ it_need (unsigned char sn, unsigned cx, unsigned cy);    /* A chunk's things in the store
                                                **   (read in, if they aren't): 1, or 0 */
unsigned char __fastcall__ it_out (unsigned char sn, unsigned cx, unsigned cy);   /* (Part item_page_io's) A chunk's things
                                                **   written to its region's file, their records freed: 1, or 0 */
unsigned char __fastcall__ it_in (unsigned char sn, unsigned cx, unsigned cy);    /* (Part item_page_io's) Read in: 1 (2, its region
                                                **   has no file), or 0 */
void __fastcall__ it_flush (unsigned char sn);   /* (Part item_pages's) Stratum sn's chunks' things all put out (its slot
                                                **   made way for: dq0w.c's slot_for) */
unsigned char __fastcall__ st_out (unsigned char sn);   /* (Part strata_out's: sfile.c) A stratum's record to its file */
unsigned char __fastcall__ st_in (unsigned char sn);    /* (Part strata_out's) Read back into its slot: 1, or 0 none */
unsigned char __fastcall__ stratum_in (unsigned char m);    /* (Part dungeon_begin's: dq0w.c) Stratum m in its slot: 1, or 0
                                                **   (not made yet) */
void sky_note (void);                           /* (Part time_believed's: dq0w.c) The sky's opening by the character noted for the reckoning; */
void sky_list (void);                           /*   the daylight's emitters near it made again */
unsigned char __fastcall__ sky_ask (unsigned w);    /* (Part shaft's: dq0w.c) The daylight's emitters, a shaft's going, a thing let fall */
#define SA_GO           0x8000
#define SA_UP           0x0100
#define SA_JUMP         0x0200
#define SA_END          0x2000
#define SA_HERE         0x1000
#define SA_WET          0x4000
unsigned char it_near (void);                           /* The chunks round the character's in the store, as it comes into
                                                **   one (dq0w.c's see, as it's moved) */
unsigned char rope (void);                      /* (Part rope_tie's: wrope.c: IO_HIDE's, IO_ROPE) */
unsigned char __fastcall__ rope2 (unsigned w);  /* (Part rope_untie's: wrope2.c) */
unsigned char __fastcall__ rope3 (unsigned w);  /* (Part rope_set's: wrope3.c) */
unsigned char __fastcall__ well (unsigned w);   /* (Part well's: wwell.c, a well's shaft, dq0w.rop's: read in first) */
#define WL_DOWN         0x0000                  /* (The well within reach's shaft, to climb down: its link, 0xFF none, 0xFE
                                                **   choked, told; */
#define WL_ROPE         0x2000                  /*   a rope's drop down it, wrope.h's R_*'s: 2, or 0; */
#define WL_NEAR         0x4000                  /*   part well_drop's asks: the well within reach, 1 or 0; its shaft, as WL_DOWN's
                                                **   but untold; its foot there, the window on it: 1 or 0) */
#define WL_SHAFT        0x6000
#define WL_FOOT         0x8000
unsigned char well_put (void);                  /* (Part well_drop's: wwell2.c, the thing named let fall into a well, down a shaft;
                                                **   its words the things', IR_*) */
#define HF_DEEP         0x40                    /* (A fall's, s_fall's: into deep water, three feet or more, the book's;) */
#define HF_SHALLOW      0x20                    /*   into shallow water: rs.h's GR_*'s, not the referee's HF_*) */
void __fastcall__ start (const char* dir);      /* (Part dungeon_begin's: dq0w.c) The world's start, once it's attached */
void __fastcall__ keep (unsigned char back);    /* The store kept (items.dat), or read back */
extern unsigned ilim;                           /* (things.c's: the records used, at most) */
extern unsigned ihigh;                          /* (things.c's: every record from it on free; raised as one's taken) */
extern unsigned irs;                            /* (things.c's: a thing's own numbers, made) */
#define OVBANKS         OVLS                    /* (dq0w.cfg's OV1 ..., the build's count: the parts' images; and four more, the world's
                                                **   own: ipage.c's, ovbank[OVBANKS]; the ways across a room's,
                                                **   dq0w.c's, ovbank[OVBANKS + 1]; the traces' store's, wtrace.c's,
                                                **   ovbank[OVBANKS + 2] and [OVBANKS + 3]; the outfits' file, outfit.c's,
                                                **   OF_BANK (0) and (1)) */
extern unsigned char ovbank[OVBANKS + 6];
#define OF_BANK(k)      ovbank[OVBANKS + 4 + (k)]    /* (The outfits' file whole, read in as it's first opened: a denizen's kit's
                                                **   sections from it, not the card, each a seek and a read some 140,000
                                                **   cycles, a command's first letter behind them, fix2, 2026-11-24) */

/* ---- The swapped parts' (bank.s's stubs) */
unsigned char serve (void);                     /* (Part serve) The hub's ireq answered (but its state): 1 if what lies
                                                **   about has changed (the world looks again) */
unsigned char things_req (void);                /* The same, what's carried listed, a tool's wear, by part things_listed alone */
void __fastcall__ items_begin (const char* dir);    /* (Part game_files) The catalogue into the hub (dir's dq0w.cat), the store
                                                **   emptied, a game carried on its read, its light */
void __fastcall__ stock_down (unsigned char k); /* (Part item_store) Cache slot k's chunk's things put down (the maker's
                                                **   list, the world bank's stock) */
unsigned __fastcall__ lay_body (unsigned char kind, unsigned char sn, unsigned x, unsigned y);   /* (Part item_store) A denizen's
                                                **   remains put down where it fell (KI_BODY, KI_BONES) */
unsigned char puzzle (void);                    /* (Part game_rules: wgame.c) The hub's ireq, IO_PUZZLE's, answered (but its
                                                **   state): 1 if what lies about has changed */
void __fastcall__ take_go (const struct msg* m);    /* (Part game_rules) I_TAKE's walk begun; or, m under NTKINDS (its one stub, the
                                                **   main RAM's room), that theme's kind come into the character's hands:
                                                **   its take rule, if it has one */
unsigned char take_up (void);                   /* (Part game_rules) Its thing taken up, the walk done: 0 not (E_READY to
                                                **   tell), 1 taken (the UI's to go on), 2 walking on to it */
unsigned char take_rest (void);                 /* (Part game_rules: things.c) A count to take up, walked over to first, taken
                                                **   as it gets there (IR_NONE: none) */
unsigned char __fastcall__ near_sq (unsigned x, unsigned y);   /* (dq0w.c's) Anyone beside square x, y */
unsigned char __fastcall__ fumble_try (unsigned char k);   /* (dq0w.c's part engage_test) */
#define near_one()      (hub_map (0), near_sq (HUB->pc.x, HUB->pc.y))   /* (Anyone beside the character: zone_step's parts
                                                **   spared; the callers' own, their parts', not the main RAM's: one20d's) */
#define fumbled(k)      (near_one () && fumble_try (k))   /* (A grope while engaged, a thing of kind k handled: 1 if it
                                                **   failed, its words in the hub's text: part engage_test's) */
extern unsigned char wet0_;                     /* (WET0's: the character's water where it stands, the world
                                                **   bank's dwater[0] by who, step 12's; the hub's header back after) */
#define WET0()          (hub_map (WORLD_BANK), wet0_ = WREC->dwater[0].wet, hub_map (0), wet0_)
extern unsigned char noinit;                    /* (dq0 -I: no grope's test while engaged: the tests') */
unsigned char __fastcall__ in_reach (unsigned n);
unsigned char __fastcall__ carry (unsigned n, unsigned char hand_first);
/* The reach (HOUSE.md's, 2026-10-26: part things's): how readily a thing comes to hand, by where it is, its time owed as a
** handling's done, the character's next spell's (dq0w.c's busy, pextra) */
unsigned __fastcall__ handy (unsigned i);       /* (Whether thing i is handy: 0, or the thing it's in that isn't open
                                                **   to the hand) */
void __fastcall__ reach_from (unsigned n);      /* (Thing n got out, to hand) */
void __fastcall__ reach_to (unsigned c);        /* (Container c reached into: a thing put in it, looked for in it) */
unsigned char __fastcall__ tool_reach (const char* keys);    /* (Part errands's: a tool used got out, the first carried of one
                                                **   of those keys, each 0-ended, an empty one last: 1 a step begun) */
unsigned __fastcall__ reach_done (unsigned char said);  /* (What's owed added, its time back; said, a pack taken off
                                                **   for it told; then none owed) */
#define RD_SAID         0x01                    /* (reach_done's: a pack taken off for it told; */
#define RD_LONG         0x02                    /*   a long task's, not added: its length the more, the caller's) */
extern unsigned rtime, roff, pextra;            /* (What's owed: its time, tenths; the pack taken off for it) */
extern unsigned char rsteps, rbody;             /* (Its steps, a fight's rounds: its levels; one, on the body) */
/* The reach's steps (part pc_dig's, 2026-11-02, the user's: each its words, its time, its grope; HOUSE.md's) */
struct step {                                   /* A step of a long task (ENGINE-CRITIQUE.md's step planner, 3.3): */
    unsigned char edge;                         /*   what its end does, SE_* (an edge of the tree: a pack taken off, a level
                                                **   reached into, a thing got out, put back, set down, taken up ...); */
    unsigned char say;                          /*   its words, the UI's: SV_* | SM_* (hub.h's; E_TASK's TE_BEGUN
                                                **   kind; the verb alone I_WAIT's task, the long task's kind); */
    unsigned char what;                         /*   its thing's kind, as it's said; */
    unsigned thing;                             /*   the thing it's done to (its handle: the item); */
    unsigned apart;                             /*   the thing told apart in its words ("the spent torch"; 0 none); */
    unsigned time;                              /*   its time, tenths (engaged, a round) */
};
enum { SE_OFF = 1, SE_IN, SE_ON, SE_DROP, SE_TRY, SE_OUT, SE_LIGHT, SE_STOW, SE_UP, SE_HAND, SE_BACKIN, SE_PLACE, SE_SLING };   /* (A
                                                **   pack taken off; a level reached into, held open, a thing got out;
                                                **   a pack put on; a thing let fall, set down; a spark struck; a light
                                                **   blown out; one lit from another; put in the pack; taken up; a
                                                **   tool got out to hand; put back; put in its place (a sconce, a
                                                **   sheath); slung) */
extern struct step rstep;                       /* (Part reach_steps's: the step under way) */
unsigned char __fastcall__ reach_step (unsigned n, unsigned c);   /* (Thing n got out, container c reached into: 1 if a
                                                **   step's begun, the handling to wait, its caller's nothing done;
                                                **   0 go on.  c RS_TOOL: n a tool, got out, put away after its use) */
#define RS_TOOL         0xFFFF
unsigned char __fastcall__ reach_do (unsigned w);   /* (Part reach_do's: RO_*, or an intent's tool's keys: s_reach_do's) */
enum { RO_END, RO_ASK, RO_REPLY, RO_FUMBLED, RO_GO, RO_REDIP, RO_SPILL, RO_HONE, RO_NEWL };
#define RS_GO           0xFFFB                  /* (reach_step's c: the step rstep, begun, the caller's) */
#define RS_FIRE         0xFFFC                  /* (reach_step's c: n a fire-maker, a tool's steps and its tries; 2 empty) */
#define RS_BACK         0xFFFE                  /* (reach_step's c: the pack back on, its own step) */
unsigned char __fastcall__ rs_for (unsigned n);  /* (Part reach_more's: the hand the pack goes in; or RF_*) */
#define RF_DRAW         0xFFF0                  /* (A tool's next step set: 1; 0 on with its use) */
#define RF_FIRE         0xFFF1                  /* (A fire-maker's: the same, its tries; 2 empty) */
#define RF_TRIED        0xFFF2                  /* (A try's end: its roll, told) */
#define RF_CUT          0xFFF3                  /* (The sequence over part way: the pack off told) */
#define RF_PICKS        0xFFF4                  /* (An intent's tool got out first: lockpicks; a digger's; the door's key, wk's) */
#define RF_DIGGERS      0xFFF5
#define RF_DOORKEY      0xFFF7
#define RF_ROLL         0xFFF6                  /* (The dark's test of the hands, its grade's good: 1; in the light 1) */
void rs_did2 (void);                            /* (Part water_depth's: a step's end, part reach_do's rs_did's SE_HAND on) */
unsigned char __fastcall__ rs_more (unsigned char w);  /* (Part hands_free's: 0 hands made free for rs_tool, 1 a step's begun; 1 a
                                                **   step's end, part reach_do's rs_did's SE_HAND on) */
#define RF_TELL         0x8000                  /* (| TE_*: a word to the UI, E_TASK's, b rstep.what; TE_BEGUN's kind rstep.say) */
extern unsigned rs_tool;                        /* (The tool in use; a fire-maker to hand, part things's flame's) */
extern unsigned char rs_free;
extern unsigned handled;                        /* (The thing a request handles: never put away to free a hand for its tool) */
extern unsigned left_lit;                       /* (Part hands_free's: a light the hands' rule set down burning, 0 none) */
void __fastcall__ lit_back (unsigned char k);   /* (Part hands_free's: it taken up again as a walk starts, k the intent's kind; left behind
                                                **   told, | LB_GO, the walk begun) */
#define LB_GO           0x80
extern unsigned char rs_using;                  /* (A tool's: 1 out; 2 caught, a fire-maker's) */
#define LW_REACH        0xFE                    /* (act.work's: a step of the reach, its end RO_END's) */
#define LW_ASK          0xFC                    /* (act.work's: the UI's request kept, its end come (a step of the reach
                                                **   done, the handling owed; a timed work's time up): told the UI,
                                                **   E_TASK's TE_ASKED, and its end done as the UI comes to it, IO_ASKED;
                                                **   the one-path plan's step 2, one2's: the UI's command kept and asked
                                                **   again before, main.c's reach 3 to 6) */
extern unsigned char kst;                       /* (dq0w.c's: that end's state, KS_*) */
#define KS_ARMED        1                       /* (Due as it's free: work_done's LW_ASK) */
#define KS_OWED         2                       /* (Told the UI, TE_ASKED: its IO_ASKED awaited) */
#define KS_DONE         4                       /* (A timed work's end: the request again with IO_DONE) */
#define KS_RE           8                       /* (The kept request served again: not kept again) */
#define KS_TIMED        16                      /* (ans_plan's: a timed work begun, its end armed as its wait's begun) */
#define KS_CUT          32                      /* (The reach's steps stopped, the UI's IO_CUT: nothing asked again) */
#define KS_WALK         64                      /* (The pack on before a walk off, "take all"'s next out of reach: asked
                                                **   again at its end, the walk the UI's then, as it was) */
unsigned char ask_kept (void);                  /* (Part reach_do's: LW_ASK as it's free; 2 busy) */
unsigned char ask_serve (void);                 /* (Part reach_do's: the UI's IO_ASKED answered, the request kept served) */
extern unsigned rs_pack;                        /* (The pack off for this handling) */
extern unsigned char rs_ok, rs_st, rs_paid, rs_after_on, rs_live;
extern unsigned lw_x, lw_y;                     /* (dq0w.c's: a timed work's square; a redip's, things.c's rs_old, rs_down) */
extern unsigned char den_saw;                   /* (wbody.h's: the world to look about again) */
extern struct msg lw_m;
void equip_now (void);                          /* (wlimbs.c's) */
void __fastcall__ intent_more (struct msg* m);  /* (dq0w.c's part intent_more) */
void __fastcall__ intent_few (struct msg* m);   /* (dq0w.c's part intent_few) */
extern unsigned char held_k[2], held_h[2];      /* (The main RAM's, things.c's: what the character holds, the main
                                                **   hand's kind first, and the hands they're in, IH_*: held_kinds') */
void held_kinds (void);
unsigned char __fastcall__ shand_of (unsigned char s);  /* (The hand that holds the thing that strikes: the hub's
                                                **   pc_shand) */
void light_now (void);
void ix_make (void);                            /* (What it carries, for the UI's first words: part tell_apart's) */
unsigned char __fastcall__ tell_apart (unsigned n);
unsigned char __fastcall__ doff_feet (unsigned n);  /* (A thing taken off, no hand free: at its feet, part work_done's) */
void __fastcall__ slide (unsigned n);          /* (Part inside's: what's on thing n's lid slid off as it's opened, told; | SL_QUIET,
                                                **   a denizen's opening, untold: every actor's, 2026-11-17) */
#define SL_QUIET        0x8000
void __fastcall__ name_apart (unsigned i, char* d);    /* (Its name told apart, into d: part tell_apart's) */  /* (Its state's word, AW_*, beside another of its kind at hand: part serve's) */
void __fastcall__ go_to (unsigned x, unsigned y);

/* (The things' words: items.h's SA_*, said.txt's SA rows, coded in things_text: narration as data, stage 5) */

/* ---- The lights burning (slice 4.1's: DUNGEON.md's light, HOUSE.md's burning): how each kind burns, and what renews
** it (kinds.c's burns, in the catalogue's bank: a light's whole life and its fuels; a fuel's measure and what it is) */
struct burn {
    unsigned char   kind;                       /* (KI_*) */
    unsigned char   life;                       /* A light's whole life (a fuel's, what a whole one holds): tens of
                                                **   minutes of burning */
    unsigned char   fuels;                      /* FU_*: a light's, those that renew it (0: none, it burns away); a
                                                **   fuel's, what it is */
};
#define NBURNS          11
#define FU_OIL          0x01
#define FU_PITCH        0x02
#define FU_DRAW         0x04                    /* (Used up as it's drawn with: charcoal, chalk, a pencil, a quill, ink;
                                                **   HOUSE.md's things used up, 2026-10-26: no light, no fuel) */
#define BURN_LOW        10                      /* Burning low: its last ten minutes (the house rule's) */
extern const struct burn burns[NBURNS];
struct snap {                                   /* (What breaks as it's used: kinds.c's snaps, a missile's, slice 4.7's) */
    unsigned char   kind;                       /* (KI_*) */
    unsigned char   chance;                     /* (In a hundred, shot or thrown) */
};
#define NSNAPS          1
extern const struct snap snaps[NSNAPS];
unsigned char __fastcall__ s_use_up (unsigned n, unsigned char by);  /* (dq0w.c's part portals: thing n used up by minutes,
                                                **   or a lot by one; gone, told: 1, else 0) */
unsigned body_ask (void);                       /* (Part tend's, wtend.c: the bodies' time told the referee: those dead
                                                **   of it, | 0x100 minutes told (one18b's).  Asked by
                                                **   bled () alone, which tells them: a death in its reply is every
                                                **   cause's died (who), one15c's) */
unsigned char __fastcall__ use_key (const char* key);   /* (Part portals's: a thing used up by its key, IO_USE) */
extern unsigned chart_w[5];                     /* (things.c's: the map making's things handy, by their keys, part disengage's
                                                **   chart_now's: a sheet, a map, a point, a quill, ink) */
const struct burn* __fastcall__ burn_of (unsigned char k);  /* How kind k burns (a copy), or 0: never (a glow), or no
                                                **   fuel; the catalogue's bank left in the window */
unsigned char fill (void);                      /* (Part refill, its room) The hub's ireq, IO_FILL's: a light renewed */
/* The water, hunger and thirst (part water's, wwater.c: slice 4.9's) */
unsigned __fastcall__ wade (unsigned w);        /* (Part water's, dq0w.c's) Actor w >> 8 (0 the character, else body bd)
                                                **   come onto its square at its step (w's low byte): the time more
                                                **   its step takes (rubble, wading, swimming), every actor's (the one
                                                **   step's, one13's): spent (the character's walk shifted on, an
                                                **   actor's ready) */
#define WADE_WHO(who)   ((unsigned) (who) << 8)
unsigned __fastcall__ water (unsigned char k);  /* (Part waterskin's, wwater.c's s_water: W_FILL a waterskin filled, the
                                                **   things' IO_FILL: IR_*, IR_NONE not a waterskin's) */
enum { W_AT, W_FILL };
unsigned char __fastcall__ water_at (unsigned char well);  /* (Part water_depth's, wwater.c's: the water's depth where the
                                                **   character stands, feet, | WET_RUNS, 0 dry; well, a well beside
                                                **   it first, 1; WA_BODY body bd's square's) */
#define WA_BODY         2
void __fastcall__ swim_still (unsigned char dive);   /* (Part water's: treading water, a dive; | SS_DEN body bd's tread) */
#define SS_DEN          0x80
void burns_now (void);                          /* (Part burning: dq0w.c) The lights burnt down by the minutes gone */
extern unsigned long burn_due;                  /*   (when the next minute's due: the main loop's) */
void chart_now (void);                          /* (Part item_store) */
extern unsigned char chart_late;                /* (things.c's: the map making's state to make again: the main loop's) */
extern unsigned char burn_ask;                  /*   (or at once: a light's change; | TS_ASK, the time's */
#define TS_ASK          2                       /*   alone: a wait begun or ended, a black-out ..., part time_believed's; */
#define BA_SCONCES      4                       /*   BA_SCONCES, a minute's second pass, part burning's; */
#define BA_BODIES       8                       /*   BA_BODIES, the bodies' time's, the real paces') */
#define CLOCK_256       (*(unsigned*) ((unsigned char*) &HUB->now + 1))   /* (The clock in 25.6 seconds, 16 bits: its
                                                **   tenths' middle bytes, no long division: ipage.c's stamps) */
/* ---- A thing handled, one handler a verb for every actor (part handle's: things.c, one9's, the one-path rewrite's step
** 4; one-path.md's 3.3, 3.4): handle (v, n) does verb v (HV_*) with thing n for actor hwho (0 the character, else body
** bd, its entry plus 1), its other hc (a put's holder, ccomp its compartment, HC_IN or HC_ON by the prep; a handing's
** receiver, 0 the character, else an actor's entry plus 1, | HC_KEPT into its pack first): IR_OK done, its row's time
** spent (the character's took, an actor's ready); else refused, nothing done, no time (Ti1), the character told why.  The
** adapters: the catalogue's o_handle, the character's (the names, the reach's steps); wthings.c's s_den_things and
** wfetch.c's den_fetch, an actor's (its slot, told as it's seen) */
unsigned char __fastcall__ handle (unsigned v, unsigned n);
enum { HV_PUT, HV_TAKE, HV_DON, HV_DOFF, HV_HOLD, HV_HAND };
extern unsigned char hwho, hmode;
extern unsigned hc;
extern unsigned wpend_c, wpend_a;
extern char* wend;
#define HC_IN           0xFE                    /* (ccomp's, a put's by the prep: its first in it; HC_ON on it) */
#define HC_ON           0xFF
#define HC_KEPT         0x100                   /* (hc's, a handing to the character: into its pack first, the market's) */
#define HQ_COUNT        1                       /* (hmode's: a count's handling, s_moved's: its way kept open till its last,
                                                **   its words but the way's cut, wend's) */
/* ---- Where a thing's worn (part worn's: wworn.c, the user's, 2026-11-10; HOUSE.md's worn places) */
unsigned char __fastcall__ worn_at (unsigned n, unsigned who);   /* (Thing n to be worn by actor who (0 the character,
                                                **   else body bd): 0, its place in wplace; else SA_*, or 0xFF (the
                                                **   character's words said): the catalogue's don's, wthings.c's) */
extern unsigned char wplace;
void __fastcall__ worn_put (unsigned n, unsigned char how);    /* (Where thing n's worn, in words: WH_*) */
enum { WH_LIST, WH_LOOK, WH_DEN, WH_THEY };    /* (The inventory's ", on your left hand" (else ", worn"); a look's
                                                **   " on your left hand", after "worn"; a denizen's " on its left hand";
                                                **   a person's " on their left hand", the user's, 2026-11-17) */
unsigned char worn_which (void);                /* ("Take off the ring", worn in two places or more: IR_WHICH, asked by
                                                **   place; else 0) */

extern unsigned char ans_op, ans_was;          /* (dq0w.c's: the time a deed answered takes, the world's to spend as the
                                                **   reply's gone: things.c's ans_plan, wgame.c's take_up) */
extern unsigned ans_t, ans_w2;
#define TAKE_T          20                      /* (A thing taken up's time, thrown's: ans_plan's, take_up's) */
#define LOOK_IN_T       30                      /* (A look into a thing, onto it; a taste: three seconds; a puzzle's rule */
#define TASTE_T         30                      /*   done, five: the world's to spend, the UI's waits till the one-path */
#define PUZZLE_T        50                      /*   plan's step 2, 2026-11-26: ans_plan's, wgame.c's puzzle) */
#define ANS_WAIT        0x7F                    /* (ans_op's: a quiet wait, I_WAIT's w2 ans_w2; else the deed's kind, the
                                                **   light rule's; | ANS_SEE, looked about first) */
#define ANS_SEE         0x80
void ans_go (void);                             /* (Part intent_few's, dq0w.c) Its time spent (ans_op, cleared): the I_WAIT
                                                **   or I_LIGHT the UI posted after the answer once, the world's own */

#include "tprim.h"                              /* (The things' primitives: who holds a thing, one let lie, the one-path plan's) */
