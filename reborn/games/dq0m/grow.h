/*
** grow.h - (dq0m) a purpose-built chunk grown in the main RAM: built.c's (overlay 1) and pass.c's (overlay 2), and
** their stubs (bank.s)
*/

#include "../dq0/hub.h"                       /* (theme.h's struct style: a style's proportions, the styles file's,
                                                **   uses.c's US_STYLE copying the chunk's into sty) */
extern const struct style* SP;                  /* The chunk's stratum's (make.c's: sty) */
extern struct edges me;                         /* (make.c's: the chunk's being made) */
extern struct style sty;
extern unsigned char cstyle;                    /* (The chunk's style: its stratum's, or a mixed stratum's natural
                                                **   part's ST_NATURAL: make.c's) */

/* place.c (dr the main RAM's, the rest overlay 9's, bank.s's stubs): the maker's dice, keyed, and its placers
** (ENGINE-CRITIQUE.md's §5).  A purpose (DP_*):
** what a number decides, its key's; each one's key the one its placer always had (the doors', pass.c's; the
** fixtures', fixtures.c's; the sconces' the portals' make's own), so the dungeons are as they were.  A new purpose
** from DP_SEEDED on (its key the stratum's seed too).  dkey (purpose, where) for chunk L, then dr (n) as often as
** wanted: 0 to n - 1 */
enum { DP_DOOR, DP_MAT, DP_WINDOW, DP_PORTC, DP_TRAP, DP_DTRAP, DP_MAKE, DP_FORT, DP_SCONCE, DP_SEEDED,
    DP_FURNITURE,                               /* (A room's furniture, the user's, 2026-11-16: its own, the stratum's
                                                **   seed's, no other's rolls moved by it) */
    DP_NONE = 0xFF };
void __fastcall__ dkey (unsigned char p, unsigned b);
unsigned char __fastcall__ dr (unsigned char n);
enum { DH_CAVERN, DH_AIR, DH_WET, DH_SKY, DH_PWATER, DH_WELLS, DH_SLOPE, DH_RING, DH_VAULT, DH_ROT, DH_ROTU, DH_MIXED,
    DH_DIAMOND, DH_N };                         /* A number of its own (place.c's dhash, the main RAM's: each the
                                                **   hash its maker always had, kept: caves.c's, sky.c's, plan.c's,
                                                **   uses.c's, make.c's mixed third): a, b, c and the stratum's seed s */
unsigned __fastcall__ dhash (unsigned char p, unsigned long s, unsigned a, unsigned b, unsigned c);
enum { RS_GROW, RS_STOCK };                     /* A stream's (dice.h's rseed, a layout's rolls one after another):
                                                **   chunk L's grower's, its stock's */
unsigned long __fastcall__ rstream (unsigned char p);

/* A placer (place.c's placers[]: a row each): its stage (PG_*), its sites (SI_*: a room, a room's side, a door: its
** dice keyed by the room, room * 4 + side, the door's square), its dice's purpose (DP_NONE none), its odds (a chance
** in sides of the style's byte at odds; sides 0, always), what a site mustn't be (a room's flags R_*, a door's state
** PS_*), the use a room must have (U_ANY any), its qualifiers (PQ_*), where in its site it goes (WH_*: its hook's),
** what it makes (0: its hook's choice), and its hook, called with the site (place.c's PR the row) */
struct placer {
    unsigned char   stage, site, purpose, odds, sides, clear, use, flags, where, kind;
    void __fastcall__ (*put) (unsigned char at);
};
enum { PG_WALLS, PG_TRAPS, PG_STOCK, PG_SCONCES, PG_END };  /* Fixtures.c's portals placed, its traps; stock.c's
                                                **   marks; sconce.c's sconces */
enum { SI_ROOM, SI_WALL, SI_DOOR };
#define U_ANY           0xFF
#define PQ_DEFENCE      0x01                    /* (Always in a fortified stratum's defences: defended's) */
#define PQ_WATER        0x02                    /* (Only where the chunk has water: uses.c's uwater) */
enum { WH_WALL, WH_DOOR, WH_FLOOR, WH_MIDDLE, WH_WEST, WH_BYWALL };  /* A room's wall a passage runs beside; a
                                                **   door's square; its floor, room round it to walk; its middle; by its
                                                **   west wall, halfway along; its floor beside a wall */
extern const struct placer* PR;                 /* (The row being placed: its hook's) */
void __fastcall__ place (unsigned char stage);
unsigned char __fastcall__ defended (unsigned char r);  /* Room r one of a fortified stratum's defences */
void __fastcall__ put_window (unsigned char at);    /* (The hooks, bank.s's stubs: fixtures.c's, overlay 5's) */
void __fastcall__ put_portc (unsigned char at);
void __fastcall__ put_trap (unsigned char at);
void __fastcall__ put_dtrap (unsigned char at);
void __fastcall__ put_mark (unsigned char at);      /* (stock.c's, overlay 7's) */
void __fastcall__ put_sconce (unsigned char at);    /* (sconce.c's s_put_sconce, part sconces's: its stub) */

/* uses.c (overlay 7's): a built stratum's plan of uses (DUNGEON.md: built to a plan) */
unsigned char __fastcall__ uses (unsigned char step, unsigned char arg);
enum { US_STYLE, US_PLAN, US_FLOOR, US_THING, US_SIGN, US_UNDER };   /* The style arg's copied into sty (make.c's,
                                                **   for each chunk); the chunk's rooms given their uses (built.c's,
                                                **   sorted); their floors and ceilings by them (once they're zoned);
                                                **   what room arg & 7 has lying about (its die arg >> 3: a kind, or
                                                **   0), its use's mark (place.c's row a kitchen's well), the mark
                                                **   room arg's use under the chunk's older layer left (stock.c's) */
struct ustate {                                 /* (uses.c's us: what a chunk's plan of uses left for its stock) */
    unsigned char   fort, water, layer, ruin, nl, purpose, age, ring, a;
};
extern struct ustate us;
#define ufort           us.fort                 /* (The chunk's stratum fortified (SP_FORT), the chunk's water) */
#define uwater          us.water
#define ulayer          us.layer                /* (The chunk's layer of its history, theme.h's SG_*; a ruin after */
#define uruin           us.ruin                 /*   it, EN_*, or 0xFF: US_PLAN's) */
unsigned char __fastcall__ layer_at (unsigned char sn, unsigned cx, unsigned cy);  /* Which of stratum sn's layers
                                                **   chunk (cx, cy) is now (SG_*: stratagen's; uses.c's, a stub) */
extern const char* libpath;                     /* (The game's lib folder: dq0m.c's, its third argument) */
extern unsigned char sc_said, sc_sky, sc_air, sc_furn;     /* (A test's start, dq0 -S's: the hub's SC_* and its numbers,
                                                **   dq0m.c's copy, the main RAM's for the overlays) */

extern struct chunk* L;
extern const struct edges* E;
extern unsigned char mx, my;

unsigned char __fastcall__ join (unsigned char a, unsigned char b);    /* (Stubs: overlay 2's o_join ...) */
unsigned char crossings (void);
void __fastcall__ grow_built (struct chunk* c, const struct edges* e, unsigned long seed);  /* (Overlay 1's) */
void __fastcall__ grow_caves (struct chunk* c, const struct edges* e, unsigned long seed);  /* (Overlay 3's) */
void slants (void);                             /* A tunnel's zigzag cut (overlay 1's, caves.c's: the caves', and a built
                                                **   stratum's passages on the diagonal) */
void __fastcall__ water_plan (unsigned char n);    /* A stratum's water traced over its plan (overlay 5's: plan.c,
                                                **   slice 4.9's) */
void __fastcall__ wet_chunk (struct chunk* c, const struct edges* e);  /* Its water (overlay 6's: slice 4.9's) */
void __fastcall__ air_pocket (struct chunk* c, const struct edges* e);  /* Its air (overlay 3's: 2026-10-31) */
void __fastcall__ sky (struct chunk* c, unsigned char n);  /* What shows the sky (overlay 9's: sky.c): chunk c's skylights
                                                **   and windows on the surface, or (c 0) stratum n's shafts */
struct region* __fastcall__ rg (unsigned char sn, unsigned char rx, unsigned char ry);  /* (plan.c's, the main RAM's) */
void __fastcall__ fixtures (struct chunk* c);   /* Its materials, windows, portcullises, traps (overlay 5's) */
void __fastcall__ sconces (struct chunk* c, unsigned x0, unsigned y0);  /* Its rooms' sconces, as it's first stocked
                                                **   (part sconces's, sconce.c: after stock's, in its list) */
struct sthing* __fastcall__ put_down (unsigned char kind, unsigned char sn, unsigned x, unsigned y,
    unsigned char qty, unsigned char hide);    /* (stock.c's: a thing listed in sk) */
void __fastcall__ place_pieces (unsigned char n);   /* The theme's pieces in stratum n given their places, as its plan
                                                **   is grown (overlay 4's: plan.c) */
unsigned char __fastcall__ cavern (unsigned char m);    /* A great cavern's part (overlay 8's: caves.c, slice 4.10's) */

/* make.c: a chunk being made ahead held as a command's in hand, given up as a request comes for another (the growers'
** checkpoints, in their loops: nothing as a chunk's made for a reader); one made ahead (1, or 0: given up, or no room) */
void ahead_check (void);
#define AH_HOLD         25                      /* (Ticks asleep at most as it gives way: dq0m.c's, ahead.c's cut) */
unsigned char ahead_key (void);                 /* (bank.s's: a line's keys or its command in hand at the real paces) */
void ahead_cut (void);                          /* (bank.s's: a grower's slice's end, as it makes one ahead: ahead_check
                                                **   if ahead_key; RT1's stage 3, 2026-12-06) */
unsigned char __fastcall__ make_ahead (unsigned char sn, unsigned cx, unsigned cy);

/* ahead.c (overlay 10's): the chunks made ahead, the cache's slots they're in (free to the readers): each slot's key
** and state (AH_MADE, AH_ROCK: solid rock, nothing grown; its style, AH_STYLE), the next to make (ahead_next: 1, its
** place in nsn, ncx, ncy), where one goes (ahead_room), a slot's taken by a chunk asked for (ahead_move: its chunk made
** ahead into slot j, 0xFF another free one, else let go) */
struct akey {
    unsigned char   sn;
    unsigned        cx, cy;
};
#define AH_MADE         0x80
#define AH_ROCK         0x40
#define AH_STYLE        0x0F
extern struct akey ah_k[NAHEAD];
extern unsigned char ah_f[NAHEAD];
extern unsigned char ahb, nah;                  /* (The maker's own banks for them: the first, the slots in them) */
void ahead_init (void);                         /* (Its banks, as the maker starts) */
extern unsigned char ah_ver;                    /* (The cache's chunks changed, counted) */
extern unsigned char nsn;
extern unsigned ncx, ncy;
unsigned char __fastcall__ ahead_at (unsigned char sn, unsigned cx, unsigned cy);  /* Its slot, or 0xFF */
unsigned char __fastcall__ ahead_found (unsigned char sn, unsigned cx, unsigned cy);   /* A reader's slot it's in, or
                                                **   0xFF */
void __fastcall__ ahead_drop (unsigned char k);
void ahead_none (void);
unsigned char ahead_room (void);
unsigned char ahead_next (void);
unsigned char ahead_still (void);               /* (The one being made ahead still wanted) */
unsigned char ahead_mine (void);                /* (The one being made ahead the character's eyes want) */
void __fastcall__ ahead_take (unsigned char j, unsigned char k);   /* (Slot j's into cb, to finish into slot k) */
unsigned char __fastcall__ ahead_keep (unsigned char k);   /* (cb, grown ahead, into slot k: 1, or 0) */
extern struct chunk cb;                         /* (make.c's: the chunk grown) */

/* changes.c: the change records (world.h's: the world's) laid over a chunk made again; what's been seen, kept */
void changes_init (void);
int changes_save (void);                        /* The seen maps into the save's folder: 0, or -1 (part seen_save's) */
int changes_restore (void);                     /* And back (part seen_save's) */
unsigned char __fastcall__ changes_over (struct chunk* k, unsigned x, unsigned y);     /* 1: it's been stocked */
void __fastcall__ stock (const struct chunk* c, unsigned x0, unsigned y0);              /* stock.c's: listed in sk */
extern struct stock sk;
void __fastcall__ seen_keep (unsigned char s);
void __fastcall__ seen_over (struct chunk* k);
void __fastcall__ pl_get (unsigned char sn, unsigned idx, struct region* to);      /* A big plan's region (plan.c's: */
void __fastcall__ pl_put (unsigned char sn, unsigned idx, const struct region* from);  /*   changes.c's pages) */
void __fastcall__ pl_new (unsigned char sn);
void pl_flush (void);

/* map.c */
void draw_map (void);                           /* (Part map's: ../dq0/swap.inc) */

/* bank.s */
void __fastcall__ setbank (unsigned char b);
unsigned char getbank (void);
void __fastcall__ bread (unsigned char bank, const void* from, void* to, unsigned n);
void __fastcall__ bwrite (unsigned char bank, void* to, const void* from, unsigned n);
extern unsigned char ovbank[];                  /* (bank.s's, OVMAX of them: OVLS, the build's count of dq0m.cfg's) */

/* make.c: a hub's bank reached from an overlay (its bytes copied to the main RAM, or from it, or set) */
void __fastcall__ hub_get (unsigned char bank, const void* from, void* to, unsigned n);
void __fastcall__ hub_put (unsigned char bank, void* to, const void* from, unsigned n);
void __fastcall__ hub_set (unsigned char bank, void* to, unsigned char c, unsigned n);
extern unsigned char detail_bank;               /* (changes.c's: the regions' details' cache, plan.c's) */
