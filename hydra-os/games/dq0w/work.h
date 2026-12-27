/*
** work.h - (dq0w) the world's work on the portals and the traps (DUNGEON.md: portals; traps, pits and other nasty
** surprises): what the main code (dq0w.c: door_work, its work ()) and the work's swapped parts (wdoor.c, wblow.c,
** wwin.c, wtrap.c: ../dq0/swap.inc) share, in the main RAM; and the change records written (store.c).
*/

#ifndef _WORK_H
#define _WORK_H

#include "activity.h"

/* ---- dq0w.c's digging (the character's, parts dig_spell, game_files, engage_test, pc_dig; a tunneller's spell by part dig_spell's too, wdig.c's: the
** one-path plan's digging, 2026-11-23) */
struct dig {
    unsigned char   d;                          /* DIR_N ... DIR_W, DIR_DOWN */
    unsigned char   mat;                        /* What it's into (rs.h's MAT_*: the referee judges the tools) */
    unsigned char   rock;                       /* The rock last told (rock.h's RK_*: dig_spell's; RK_NONE as it's
                                                **   begun) */
    unsigned        need, done;                 /* Half-feet (P_DIG's: bare hands half a foot a spell) */
    unsigned        x, y;                       /* The square dug */
    unsigned char   sn;                         /* The digger's stratum and stand (dig_spell's: the character's, or */
    unsigned        sx, sy;                     /*   an actor's, its caller's to set) */
    unsigned char   found;                      /* (dig_spell's: a hidden door dug into, 0x10 | its stuff; 0x20 hidden
                                                **   by magic; 0) */
    signed char     grade;                      /* (dig_spell's: its grade, as returned) */
    unsigned char   wear;                       /* (dig_spell's, an actor's: the wear its spell did the tool, key) */
    char            key[8];
};
extern struct dig dig;
void dig_on (void);                             /* (Part dig_on's) */
signed char __fastcall__ dig_spell (unsigned char who);  /* (Part dig_spell's, dq0w.c's) A spell of digging, every actor's:
                                                **   who 0 the character, an actor's entry plus 1, DIG_RECORD a
                                                **   record's; its grade, DS_ROOF, DS_CANT */
#define DIG_RECORD      (NACTORS + 1)           /* (dig_spell's who: a record's spell, away from the character; */
#define DIG_ASK         0x40                    /*   | DIG_ASK, only whether anything it has bites; */
#define DIG_LOOK        0xFF                    /*   DIG_LOOK, a wall looked at, the character's: wall_look) */
#define DS_ROOF         0x7F                    /* (dig_spell's: poor rock come down on a spell gone badly, */
#define DS_CANT         (-128)                  /*   nothing it has bites into it) */
/* The act row a spell of digging's end is told by, every actor's (the dig deed, one10's: act_noise by who, the
** one rule): a hidden door dug into (dig_spell's found, 0x10), digfound's; through (its half-feet all dug), dug's; poor
** rock come down, roof's; else dig's.  Begun, digbegin's (its first spell's time too) */
#define DIG_ROW(g, f, thru) ((f) & 0x10 ? AC_DIGFOUND : (thru) ? AC_DUG : (g) == DS_ROOF ? AC_ROOF : AC_DIG)
#define DIG_HOW(g)      ((g) == G_WELL || (g) == G_PASS ? D_GOOD : (g) == G_FAIL ? D_POOR : (g) == DS_ROOF ? D_ROOF : D_SLIP)
                                                /* (A spell's end told by its grade, every actor's: E_DIG's how, the
                                                **   character's; an actor's E_DIG:den's out, step 11's (c)) */
extern unsigned wear_did;                       /* (things.c's wear: the thing worn an actor's, its did; 0 the
                                                **   character's) */
void __fastcall__ wear (const char* key, unsigned char by);  /* (Part look_more's: things.c) A tool worn by a spell of work */

/* ---- store.c: the change records (world.h's), the world's alone to write */
void __fastcall__ change (unsigned char sn, unsigned x, unsigned y, unsigned char tile, signed char elev,
    unsigned char link);                        /* Kept, and made in its chunk (the window moved) */
void stocks (void);                             /* The chunks the maker stocked marked so (STOCKED) */
void __fastcall__ kept_wait (unsigned char n);  /* (Part sconces's) Stratum n's populations waited for (the denizens') */
void __fastcall__ kept_late (unsigned char sn);  /* (Part kept_late's, wkept.c) Its populations done late: its stocked kept rooms lit */
unsigned char __fastcall__ sconce_lights (unsigned char reach);  /* (Part sconces's: wkept.c) The rooms' lights by their
                                                **   sconces' (the chunks round the character, reach 0xFF; the chunk just
                                                **   stocked, SL_STOCKED, its first square rec's; else those within
                                                **   reach): 1 if one changed */
#define SL_STOCKED      0xFE
void answer (void);                             /* The hub's wreq answered (part ui_requests's) */
void world_keep (void);                         /* (Part game_rules's: wgame.c) The world's part of the save, world.dat */
void pc_asked (void);                           /* (Part game_rules's) The hub's wreq, WQ_START's or WQ_SET's, answered */
void __fastcall__ store_begin (unsigned char resume);   /* The game's generation, its stamps (part game_files's: wfile.c) */
void store_put (void);                          /* (The record in rec kept: part change_put's, as change is) */

/* ---- The work: what's to be done (dq0w.c's work () sets it), and what came of it (the parts') */
struct work {
    unsigned char   who;                        /* Whose work (Phase 3C's one path, 2026-11-02): 0 the character's, else
                                                **   an actor's entry plus 1 (wport.c's: body bd, its intent's I_PORTAL,
                                                **   by the same parts; the referee asked of it, nothing told the UI but
                                                **   out, the parts' E_PORTAL outcome, no trap sprung, PP_KNOWN not set) */
    unsigned char   out;
    unsigned char   sn;                         /* The character's stratum */
    unsigned char   what;                       /* PA_*, or W_STEP; a battering's W_BLOW, W_GONE as it goes */
    unsigned char   pd;                         /* The way from where the character stands to the portal */
    unsigned char   link;                       /* PA_BAR's: the widest bar to hand, its width (0 none); a search's:
                                                **   1, as it goes (quietly); PA_BREAK's: 1, a soft thing strikes */
    unsigned        px, py;                     /* The portal's square (or NO_SQ: about the character) */
    unsigned        fx, fy;                     /* Where the character stands (or came from); the reply's where it is
                                                **   after (a pit's: where it climbs out to) */
    unsigned        tx, ty;                     /* (The trap's square) */
    unsigned long   tt;                         /* The time it took (and it was out for), tenths */
    unsigned char   climb;                      /* The reply's: a pit's climb out (feet, or 0); */
    unsigned char   res;                        /*   1 if nothing was there to work (2: somewhere new, a window
                                                **   climbed through); a search's as it goes, 1 if it found something */
    unsigned char   armed;                      /* (The portal's trap: 1 known of, | TS_HIDDEN not; 0 none) */
    unsigned char   through;                    /* (Climbed through a window: on its far side) */
    unsigned char   hb;                         /* (The striker's own hurt by its blows at a thing: the worst, told */
    unsigned        hw;                         /*   once they're done; hw's E_OUT, E_STOPPED) */
    unsigned char   hm, hs;                     /* (The part battered's harm: its mask, its shift in the portal's; */
    unsigned char   was;                        /*   its harm as the battering began) */
    unsigned char   open;                       /* (An opening's words, PO_*, held till the look after it: told with what
                                                **   it shows, dq0w.c's revealed; 0 none) */
    unsigned char   plan;                       /* (1: begun, dq0w.c's door_work: a timed work's test not made, its
                                                **   time and its long task's kind given, task (LT_*: 0 none, done at
                                                **   once); 0: done, a timed work's at its time's end, the test made
                                                **   then, no time more but what came of it (HOUSE.md's long tasks) */
    unsigned char   task;
    unsigned char   n;                          /* (A battering's blows so far: its actor's slot's, put in by its deed
                                                **   and taken back after, the character's pc_task done, an actor's
                                                **   dtask; the one-path plan's step 3, 2026-11-27) */
    unsigned char   ask;                       /* (A battering's: a bare part's blow stopped short of hurting it, to
                                                **   be asked; */
    unsigned char   qs;                         /*   the door it was, warned once: its stratum plus 1, its square) */
    unsigned        qx, qy;
    struct portal   pq;                         /* (The portal worked, as it was) */
    struct trap     tq;                         /* (The trap) */
    struct msg      m;                          /* (An event told; an actor's search's sight, WK_SIGHT) */
};
extern struct work wk;
#define WK_SIGHT        ((unsigned char*) &wk.m)    /* (An actor's search (wsearch.c's: no event of its own told,
                                                **   wk.m free): the squares about it it sees, a byte a row of the
                                                **   seven, a bit a square, its own the middle's; wtrap.c's to read) */
#define WK_DEN          0x80                    /* (work ()'s d | WK_DEN, but a search's (its d its form: SF_KNOCK): the deed body bd's, its actor's entry plus 1 in
                                                **   wk.who; else the character's: the one door deed, every actor's, the
                                                **   one-path plan's step 3, 2026-11-27) */
#define W_BLOW          0xFD                    /* (A battering under way: its next blow as the character's free; */
#define W_GONE          0xFE                    /*   the part given way at the last, told as it's free) */
#define BLOWS           12                      /* (A battering's blows at most: its long task's length) */
#define BLOW_T          30                      /* (A blow's time, tenths: its strenuous work, the referee's to tire
                                                **   the character by) */
/* (act.cut, activity.h's: the character's long task stopped, hard or by the player; a battering's blows given up,
** wblow.c's) */

unsigned char __fastcall__ work (unsigned char what, unsigned x, unsigned y, unsigned char d);   /* (Part work_done's:
                                                **   dq0w.c's s_work) The one door deed's work, the routing once: every actor's */
void doors (void);                              /* (Part doors's) A door worked, or a window's shutters */
void blows (void);                              /* (Part blows's) A portal broken by blows: begun, or its next blow */
void portals (void);                            /* (Part portals's) A portcullis or a window worked */
void traps (void);                              /* (Part traps's) A trap stepped onto, disarmed; a door gone over */
void tsearch (void);                            /* (Part tsearch's: wtsrch.c) A search (PA_SEARCH: the character's, an
                                                **   actor's) */
void revealed (void);                           /* (Part revealed's: dq0w.c) An opening told, with what it shows beyond */

/* dq0w.c's: the world's events told the UI, its one sender (the hub's header in the window after): kind, who, w1 and
** evb its b (then 0); the work's (wk.m: a, its w2 the character's y, E_NOISE's w1 its x) */
extern unsigned char evb;
void __fastcall__ event (unsigned char kind, unsigned char who, unsigned w1);
void __fastcall__ work_told (unsigned char kind, unsigned w1, unsigned char a);

/* dq0w.c's: the referee asked (kind, a, b; its w1 ww1, its steps wsteps, 0 after): its grade, wres its result */
signed char __fastcall__ ask_w (unsigned char kind, unsigned char a, unsigned char b);
extern unsigned char wres;
extern signed char wsteps;

#endif
