/*
** world.h - Dingus Quest Zero's dungeon, as its tasks keep it (DUNGEON.md): strata, each grown whole in outline as
** anyone first comes to it (its plan: a grid of regions, 8 by 8 chunks each), then made a chunk (32 by 32 squares)
** at a time as anyone comes near, from the stratum's seed and the chunk's place.  The maker (games/dq0m, a task of
** its own: plan.c, make.c, built.c) grows the plans and makes the chunks, into the hub's shared segment (the plans
** two to a bank, the chunks' cache three to a bank), so the world and the denizens read them (chunk.c's at ()),
** asking the maker for a chunk that isn't there yet.  The strata's records and the cache's table are in the hub's
** world bank (hub.h's WORLD_BANK, struct wrec), the requests in its header; each task keeps a copy of the strata's
** records of its own (strata[], sync_strata) for when a chunk is in the window.
**
** The frame: every stratum's squares are in one frame, 16 bits each way, so that a way down comes out under where
** it went in.  A stratum's bounds are a rectangle in it (x0, y0, w, h); its regions and chunks are counted from its
** x0, y0.  Elevations: a square's floor in feet above its stratum's datum (signed char); the datum, feet above the
** way in (the top stratum's 0, deeper ones less).
**
** The window: the world's code sees a bank at a time at $8000: the hub's header (hub_map (0)), a stratum's plan, or
** a chunk.  at () puts a square's chunk in the window (making it if it must) and gives the square; what it gives is
** good till the next call that moves the window.
*/

#ifndef _WORLD_H
#define _WORLD_H

#include "../dq0/level.h"

#define CW              32                      /* A chunk's squares, each way */
#define CW_BITS         5                       /*   (CW's: a square's chunk by a shift, cc65 dividing slowly) */
#define INSET(o)        ((o) + (((o) & (CW - 1)) < 2 ? 2 - ((o) & (CW - 1)) : ((o) & (CW - 1)) > CW - 3 ? \
                         (CW - 3) - ((o) & (CW - 1)) : 0))     /* A link's square (its offset from the stratum's x0, or
                                                **   y0: a variable, it's read more than once) two squares or more
                                                **   from its chunk's edges: room for the room it comes out in, inside
                                                **   the chunk, with the edge's ways */
#define RCH             8                       /* A region's chunks, each way */
#define RW              (CW * RCH)              /* A region's squares, each way (256: 1,280 feet) */
#define MAXSTRATA       8                       /* The strata's records in the hub (struct wrec's, every task's copy),
                                                **   a cache (move 2.8: no fixed count of strata, but the stratum's
                                                **   number, a byte's): stratum n's in its slot n & 7 (STRATUM (n), its
                                                **   n there to say so), the rest in the save folder (stSS.dat: the
                                                **   world's, as it makes way for one) */
#define SLOT(n)         ((n) & smask)            /* (Its slot: smask MAXSTRATA - 1, but dq0 -C's 1, two slots, the tests'
                                                **   strata put out soon: hub.c's, set as a task attaches) */
#define STRATUM(n)      strata[SLOT (n)]
extern unsigned char smask;
#define PLAN_BANKS      4                       /* The hub's banks for the plans (two to a bank: a slot's), */
#define CACHE_BANKS     8                       /*   and for the chunks (three to a bank) */
#define NCSLOTS         (CACHE_BANKS * 3)
#define AH_BANKS        8                       /* The maker's own banks for the chunks it makes ahead (three to a
                                                **   bank: as many as it gets, up to these; the user's, 2026-11-18) */
#define NAHEAD          (AH_BANKS * 3)
#define PLAN_BANK(n)    (1 + (SLOT (n) >> 1))   /* (Banks of the hub's segment: stratum n's slot's) */
#define PLAN_AT(n)      ((struct region*) (0x8000 + ((n) & 1) * 0x1000))
#define PLAN_MAX        (0x1000 / sizeof (struct region))   /* Regions in a plan, at most */
#define CACHE_BANK(k)   (1 + PLAN_BANKS + (k) / 3)
#define CHUNK_AT(k)     ((struct chunk*) (0x8000 + ((k) % 3) * CHUNK_SIZE))

/* Squares: the low four bits a kind; T_SEEN: the character has seen it; T_VIS: it sees it now; T_HOLE: under or beside what
** shows the sky (sky.c's, 2026-11-03; on a T_UP, a skylight, no way up: the map's mark); T_DRAWN: on the map it draws (the senses', as it sees it, mapping as it goes on paper: DUNGEON.md,
** the map kept; the map its chunk's kept.map).  T_RUBBLE: a passage's square fallen in (age's, slice 4.10's: the
** maker's, a passage's, never by a room or a doorway), climbed over slowly, cleared by digging.  T_CUT: rock a
** diagonal way's corner cuts through (the user's, 2026-10-31: passages off the compass): not stood on, seen past, the
** two squares of the diagonal it's a corner of walked between (chunk.c's slant) */
enum { T_ROCK, T_FLOOR, T_WALL, T_DOOR, T_CORR, T_STEPS, T_WINDOW, T_UP, T_DOWN, T_PIT, T_RUBBLE, T_CUT };
#define T_SEEN          0x80
#define T_VIS           0x40
#define T_MARK          0x40                    /* (A grower's, the same bit: a square reached) */
#define T_HOLE          0x20
#define T_DRAWN         0x10
#define TILE(t)         ((t) & 0x0F)
extern const unsigned char t_kinds[16];         /* (Each kind's: 1 it can be stood on; slant.s's, the maker's make.c) */
#define T_PASS(t)       (t_kinds[TILE (t)] & 1) /* Not rock, a wall, a window, a pit, a cut */
#define T_INSIDE(t)     (TILE (t) == T_FLOOR || TILE (t) == T_STEPS || TILE (t) == T_UP || TILE (t) == T_DOWN || \
                         TILE (t) == T_PIT)
#define T_CLEAR(t)      (TILE (t) != T_ROCK && TILE (t) != T_WALL)  /* The eye sees past it (a window too) */
#define STEP_MAX        2                       /* The rise or fall a step can take, in feet, */
#define STAIR_MAX       4                       /*   and on steps */

/* ---- A chunk: its squares and its areas (rooms, their zones), its openings; squares in the chunk's own
** coordinates, 0-31 */

#define NROOMS          6
#define NZONES          12
#define NOPEN           6
struct zone {                                   /* A rectangle of a room's floor, a plane, and its ceiling */
    unsigned char   x, y, w, h;
    unsigned char   room;
    signed char     z;                          /* Its northwest square's floor (feet above the datum) */
    signed char     gx, gy;                     /* Its slope: quarter-feet a square, east and south */
    unsigned char   ceil, cmid, cwall;          /* Its ceiling: C_*, its height at the middle and at the walls */
};
struct room {
    unsigned char   x, y, w, h;                 /* Its floor (its walls round it) */
    unsigned char   flags;                      /* R_* */
    unsigned char   kind;                       /* What it was built for (U_*: DUNGEON.md's built to a plan; a
                                                **   cave's chamber U_CAVE), what the theme calls it by */
    unsigned char   z0, nz;                     /* Its zones */
};
#define R_VISITED       0x01
#define R_LIT           0x02                    /* (Its own light: a glow, the style's; or its sconce's torch lit, the
                                                **   world's, ROOM_LIT: DUNGEON.md, light kept) */
#define R_MURDER        0x04                    /* (A gatehouse's: murder holes in its vault) */
#define R_SCONCE        0x08                    /* (Built with sconces on its walls: the style's odds, stock.c's) */
#define R_CAVERN        0x10                    /* (A great cavern's part: the one room across the chunks its region's
                                                **   cavern touches, each chunk's its part, slice 4.10's: caves.c's) */
/* A room's use, its kind (the theme's words: its rooms' eight, then its uses'); a cave's chamber U_CAVE (kept in 8
** bytes, struct room: the tasks index their rooms by a shift) */
enum { U_CHAMBER, U_HALL, U_CELL, U_VAULT, U_CRYPT, U_GALLERY, U_CAVE, U_STORE, U_KITCHEN, U_PANTRY, U_BARRACKS,
    U_ARMOURY, U_CHAPEL, U_QUARTERS, U_SOLAR, U_WELL, U_CISTERN, U_GATEHOUSE, U_GUARDROOM, U_WORKSHOP, NUSES };
struct opening {                                /* An opening that isn't a door */
    unsigned char   kind;                       /* O_* (level.h) */
    unsigned char   x, y;
    unsigned char   sill;                       /* Feet above the floor (a window's) */
    unsigned char   link;                       /* The stratum's link (struct stratum's) it is, or 0xFF */
};
/* A portal (DUNGEON.md): a fixture between two areas, on its square (a door's T_DOOR) */
#define NPORTALS        16
struct portal {
    unsigned char   x, y;
    unsigned char   kind;                       /* PK_* */
    unsigned char   state;                      /* PS_* */
    unsigned char   lock;                       /* A mechanical lock's difficulty, the steps worse picking it goes
                                                **   (0: none) */
    unsigned char   mat;                        /* PM_* (a window's: its shutters', else its bars') */
    unsigned char   tough;                      /* Its body: the net harm it takes before it fails (each blow's
                                                **   impact less its material's resistance), by its material, its
                                                **   size, its thickness and its state (part_body's) */
    unsigned char   bar;                        /* The way (DIR_*) from it to the side it's barred from (a
                                                **   portcullis's: the side its winch is on) */
    unsigned char   parts;                      /* A window's (PP_*: any of them; none, an empty frame), a
                                                **   portcullis's bars */
    /* Its make (the maker's, with its own dice: fixtures.c's), what an observer judges (examine the door) */
    unsigned char   size;                       /* Its opening, in feet: its width (the low four bits), its height */
    unsigned char   thick;                      /* Its leaf's thickness, in eighths of an inch (a door's, shutters',
                                                **   bars': whole inches) */
    unsigned char   qual;                       /* Its state as made and as the years have left it: 0 rotten ...
                                                **   4 sound ... 9 new */
    unsigned char   feat;                       /* PF_* */
    unsigned char   harm;                       /* The harm it's taken so far (of tough; a window's, its part
                                                **   that's outermost now: its shutters closed, its glass, its bars) */
};
enum { PK_DOOR, PK_WINDOW, PK_PORTCULLIS, PK_DRAWBRIDGE, PK_GATE, PK_GRATE, PK_HATCH, PK_SLIT };
#define PP_GLASS        0x01                    /* (Sight through, not missiles; till it's broken) */
#define PP_SHUTTERS     0x02                    /* (Open or closed: PS_OPEN; barred, as a door is) */
#define PP_BARS         0x04                    /* (Sight and missiles through, not movement) */
#define PP_SKY          0x08                    /* (A window on the surface, the top stratum's alone, up a light well: the
                                                **   sky seen through it, never climbed through: 2026-11-03) */
#define PP_FOUND        0x40                    /* (Its lock or its far side's bar found by the character, tried: told as it
                                                **   lies from then on, the user's, 2026-11-02) */
#define PP_KNOWN        0x80                    /* (A door the character has opened or shut: a walk out of a room
                                                **   opens it again, as it goes; any other it must open, asked) */
#define PS_OPEN         0x01
#define PS_LOCKED       0x02
#define PS_BARRED       0x04
#define PS_WARDED       0x08                    /* (A magical lock: with the powers) */
#define PS_BROKEN       0x10                    /* Its lock or its bar burst (it won't lock or bar again) */
#define PS_HIDDEN       0x20                    /* A secret door: like the wall round it, till a search finds it */
#define PS_MAGIC        0x40                    /* (Hidden by magic: found only by magical means, the referee's) */
#define PS_WRECKED      0x80                    /* Broken down (its body gone): open for good, it won't shut (a
                                                **   portcullis: its bars bent or broken apart, jammed, a gap in it) */
enum { PM_WOOD, PM_IRONBOUND, PM_IRON, PM_STONE };
#define PF_GRILLE       0x01                    /* A door's features: a little window in it, a grille across it; */
#define PF_PEEP         0x02                    /*   a spy-hole, its cover on the bar's side; */
#define PF_BRACKETS     0x04                    /*   brackets for a bar, on the bar's side (barred: its bar in them,
                                                **   an item of its own, items.h's IW_PORTAL); */
#define PF_STUDS        0x08                    /*   studded with iron (a wooden one's); */
#define PF_HINGES       0x10                    /*   its hinges on the bar's side (else the far side's); */
#define PF_DOUBLE       0x20                    /*   two leaves (a wide one's) */
#define PORTAL_STATE    0xFE                    /* (A change record's link for a portal's state: tile its state,
                                                **   elev its parts) */
#define PORTAL_HARM     0xFB                    /* (And for the harm it's taken: tile it) */
#define TRAP_STATE      0xFC                    /* (And for a trap's: tile its state, elev its knowers) */
#define STOCKED         0xFD                    /* (And a chunk's things put down: x, y its first square; the record
                                                **   only a mark) */
#define DUG             0xFA                    /* (And a hole dug part way, its square's: tile its half-feet dug,
                                                **   elev the way, DIR_DOWN or the heading into the wall or the rock;
                                                **   the world's to read, nothing in the chunk; or, elev 16 and more, a
                                                **   room searched whole so far, wroom.inc's, on its corner's wall square) */
#define ROOM_LIT        0xF9                    /* (And a room's light, its sconce's, on its square: tile R_LIT or 0,
                                                **   the room it's in its own light or not) */
#define AIR_STATE       0xF8                    /* (And a chunk's air, its pocket's, on its middle square: tile its air
                                                **   now, AQ_*, 0 burnt off; elev its aat, 2026-10-31) */
#define WELL_WET        0xF7                    /* (And a well's water on its square, the world's as it makes the well's
                                                **   foot: wwell.c's, 2026-11-06: tile its surface, feet above the datum,
                                                **   the level of its room's water or its passages', if they had none) */
#define CH_TILE(l)      ((l) < WELL_WET || (l) == 0xFF)    /* (A square's record: its kind, its floor, its link) */
/* A window (T_WINDOW, PK_WINDOW) and an arrow slit (T_WINDOW, PK_SLIT, always open) are seen through (the senses'),
** but a window's closed shutters; a portcullis (T_DOOR, PK_PORTCULLIS) is seen through, up or down.  A window's glass
** and bars are items of their own (a pane, bars: items.h's IW_PORTAL, on its square), as a door's bar is (on the
** square on its bar's side) */

/* A trap (DUNGEON.md): a hazard on its square, the floor (or a door) it looks like till it's found; an open pit's
** square T_PIT, in plain sight (a covered one's too, once it's given way).  What it does is the referee's (its
** harm); the world sets it off, as it's walked on (a plate's, a wire's) or its door's opened */
#define NTRAPS          6
struct trap {
    unsigned char   x, y;
    unsigned char   kind;                       /* TK_* */
    unsigned char   trigger;                    /* TT_* */
    unsigned char   state;                      /* TS_* */
    unsigned char   hide;                       /* Hidden: how well, the steps worse a search for it goes */
    unsigned char   power;                      /* A pit's depth in feet; else how hard it strikes, its impact more
                                                **   (1-9: the referee's points; half that the steps worse it is to
                                                **   dodge or resist, to make out and to disarm) */
    unsigned char   know;                       /* The factions that know of it, a bit each (TRAP_KB: the hub's actor's
                                                **   faction, 0-7, 0 those of none), the denizens' (the user's,
                                                **   2026-11-23: each faction knows its own traps, set as its lair's
                                                **   placed, the world's own_traps; another's once one of it finds it,
                                                **   noticed or searched for); the character's TS_HIDDEN, its own.  One
                                                **   in plain sight (hide 0) known to all.  Kept with its state
                                                **   (TRAP_STATE's elev, the knowers only ever added to) */
};
#define TRAP_KB(f)      (1 << ((f) & 7))        /* (Faction f's bit in a trap's know) */
#define TRAP_KNOWN(t, kb)   (!(t)->hide || ((t)->know & (kb)))  /* (Trap t known to those of knowers' bit kb) */
enum { TK_PIT, TK_COVERED, TK_SPIKED, TK_DEADFALL, TK_BLADE, TK_DARTS, TK_GAS, TK_ALARM };   /* A pit (open,
                                                **   covered, spiked and covered), a deadfall, a scything blade,
                                                **   darts or needles, gas, an alarm */
enum { TT_PLATE, TT_WIRE, TT_DOOR };            /* Set off: a plate trodden, a wire tripped, its door opened */
#define TS_SPRUNG       0x01
#define TS_DISARMED     0x02
#define TS_BROKEN       0x04
#define TS_ASSESSED     0x08                    /* Its mechanism made out (a disarm's first check: never deadly) */
#define TS_KEEN         0x10                    /*   and made out well (a critical success: the disarm easier) */
#define TS_HIDDEN       0x20                    /* (Found by a search, as a secret door is, */
#define TS_MAGIC        0x40                    /*   or hidden by magic: by magical means only) */
#define TS_SET(s)       (!((s) & (TS_SPRUNG | TS_DISARMED | TS_BROKEN)))   /* (It would go off) */

/* The materials (rs.h's MAT_*) of a room's floor, walls and ceiling (struct chunk's mat[r]), and of its passages'
** (mat[NROOMS]: their floors, the rock round them and over them: the rock's, dug or cut) */
enum { MP_FLOOR, MP_WALL, MP_CEIL };

struct chunk {
    unsigned char   sn;                         /* Its stratum */
    unsigned        cx, cy;                     /* Its place, in chunks from the stratum's x0, y0 */
    unsigned char   nrooms, nzones, nopen;
    struct room     room[NROOMS];
    struct zone     zone[NZONES];
    struct opening  open[NOPEN];
    unsigned char   nportals;
    struct portal   portal[NPORTALS];
    unsigned char   tile[CW][CW];
    signed char     elev[CW][CW];
    unsigned char   mat[NROOMS + 1][3];         /* Its rooms' materials (MP_*), and its passages' */
    unsigned char   ntraps;
    struct trap     trap[NTRAPS];
    unsigned char   pceil;                      /* Its passages' ceiling, feet above their floor (a built one's: its
                                                **   small rooms' too, the builders' one height) */
    struct ckept {                              /* The character's memory of it (DUNGEON.md, the map kept: the senses',
                                                **   as it looks about; the maker's to keep with its seen squares): */
        unsigned    m;                          /*   when it last saw any of it (KEPT_CLOCK's), */
        unsigned char q;                        /*   how well it kept it then (0-100: 0 never seen; the referee's
                                                **   summary's mapmind, mapping as it goes, half that not, the more
                                                **   for its passings), */
        unsigned char n;                        /*   its passings, the times it's come to see it again (KEPT_PASS
                                                **   or more out of its sight: 255 at most), */
        unsigned    map;                        /*   and the map its T_DRAWN squares are on (that map's item's id: 0
                                                **   none), */
        signed char dq;                         /*   how true they're drawn (the referee's grade, the hub's pc_drawn
                                                **   as it was first drawn on that map: rs.h's G_*; 0 untested), */
        unsigned char dsk;                      /*   and the north believed in then (the hub's pc_skew: drawn by it,
                                                **   so drawn turned and put off, a wrong map unknowing); */
        unsigned char sk;                       /*   the north it believed in as it last saw it (the hub's pc_skew:
                                                **   travel's, slice 4.2's, its way there off by how far its belief's
                                                **   gone since) */
    }               kept;
    /* Its water (slice 4.9: DUNGEON.md, water), the maker's from its region's (the plan's RW_*): the squares under it, a
    ** bit each (wet[y], x's low three bits the bit), and each room's water, then its passages' (wlev[NROOMS]): a still
    ** pool's surface, feet above the datum, a square under it as deep as that's above its floor; or (its bit in
    ** wruns) running water, a stream's, its depth in feet wherever it runs; WL_NONE none */
    unsigned char   wet[CW][CW / 8];
    signed char     wlev[NROOMS + 1];
    unsigned char   wruns;
    unsigned char   wany;                       /* (Any of its squares under water: 1) */
    /* Its air (2026-10-31: DUNGEON.md's bad air), the maker's from the chunk's place (caves.c's air_pocket), the change
    ** records' after (AIR_STATE: a pocket burnt off, its afterdamp): a pocket of bad air in one of its rooms, round
    ** its middle */
    unsigned char   air;                        /* (rs.h's AQ_*: its kind times 16, its strength; 0 none) */
    unsigned char   ax, ay, ar;                 /* (Its middle, the chunk's square, and its reach, squares) */
    unsigned char   aat;                        /* (Whitedamp's: the clock's high word, its low 7 bits, as it was left:
                                                **   an explosion's afterdamp clears four of them on) */
};
#define WL_NONE         (-128)
#define WET_BIT(c, x, y)    ((c)->wet[y][(x) >> 3] & (1 << ((x) & 7)))     /* (Chunk c's square x, y under water) */
/* (A chunk's kept: the clock in 25.6 seconds, 16 bits, its tenths' middle bytes, no long division (the hub's header in
** the window); a passing, seen again 4 minutes or more after it was last; the referee's mapfade, minutes a tenth lost,
** in those units (KEPT_UNIT: 60 / 25.6 a minute, near enough, and one more; shifts, no multiplying), twice as long for 4
** passings, four times for 12: hub.h's TR_MORE, a trace's rule) */
#define KEPT_CLOCK      (*(unsigned*) ((unsigned char*) &HUB->now + 1))
#define KEPT_PASS       9
#define KEPT_UNIT(f)    (((unsigned) (f) << 1) + ((f) >> 2) + ((f) >> 4) + 1)
#define KEPT_FADE(f, n) (KEPT_UNIT (f) << TR_MORE (n))
/* How well the character knows square x, y's place, a reader's of the chunks (the world's, the denizens', the senses':
** at ()'s chunk in the window after): its chunk's passings (0 never seen; TR_MORE's points of them, a well-known place's,
** 1 at 4, 2 at 12), the senses' to count as it looks about (slice 4.2's: the bearings kept the easier where it's
** familiar, the lead's to wire) */
#define KEPT_KNOWN(sn, x, y)    (at ((sn), (x), (y)) ? C->kept.n : 0)
/* A place forgotten (HOUSE.md's travel, slice 4.2's): its chunk's memory under a tenth as it is now (what's left of
** kept.q, a tenth lost each KEPT_FADE: the map's rule, dq0m/map.c's memory, the senses' kept, the world's kept_left).
** Its seen squares known no longer: a walk in the dark doesn't go by them, travel doesn't find the way there; and seen
** again it's remembered afresh (its old marks wiped, its rooms no longer visited: the senses') */
#define KEPT_GONE       10
#define CHUNK_SIZE      0x0AA0                  /* Three to a bank */
typedef char chunk_fits[sizeof (struct chunk) <= CHUNK_SIZE ? 1 : -1];

/* ---- A stratum, and its plan */

/* A region of the plan: what it is, the lie of the rock at its northwest corner, and the ways across its north and
** west edges (a square along the edge, 0-255; or NO_WAY) */
struct region {
    unsigned char   kind;                       /* RG_* */
    signed char     z;                          /* Feet above the datum, halved */
    unsigned char   flags;
    unsigned char   n, w;                       /* Its north edge's way across, its west edge's */
    unsigned char   water;                      /* RW_*: the water the plan traced through it (slice 4.9's) */
};
enum { RG_ROCK, RG_HALLS };
#define RW_STREAM       0x01                    /* (A region's water: a stream runs along its passages, its chambers'
                                                **   hollows pooled; */
#define RW_LAKE         0x02                    /*   its chambers flooded, a lake's, where a stream ends; */
#define RW_WELL         0x04                    /*   water under it: a built stratum's wells and cisterns sunk to it, a
                                                **   cave's lowest hollows pooled) */
#define NO_WAY          0xFF

/* A link: a way between strata (a stairway, a ladder, a shaft), its two ends' squares the same in the frame */
#define NLINKS          8
struct link {
    unsigned char   kind;                       /* O_STAIRS_DOWN, O_LADDER_DOWN ... (this stratum's end of it) */
    unsigned char   to;                         /* The other stratum */
    unsigned        x, y;                       /* Its square */
    unsigned char   dug;                        /* Made by someone in the dungeon (LD_DUG, a shaft dug): the grower leaves
                                                **   its square alone (the change records have it); or a shaft open to the
                                                **   sky (LD_SKY, the maker's by the seed: sky_links, 2026-11-03), grown as
                                                **   any link is, but no stratum's bounds go round it */
};
#define SKY_DEEP        2                       /* (The deepest stratum a shaft open to the sky reaches: three in all) */
#define LD_DUG          1
#define LD_SKY          2
#define LD_WELL         5                       /* (A well's shaft, LD_DUG's and its own bit: the world's as it's first
                                                **   wanted, its foot on the stratum below under it: wwell.c's, 2026-11-06) */

struct stratum {
    unsigned char   made, n;
    unsigned char   style, age, name;           /* ST_*; centuries; the theme's name */
    int             datum;
    unsigned long   seed;
    unsigned        x0, y0, w, h;               /* Its bounds in the frame, in squares */
    unsigned char   rw, rh;                     /* Its regions, each way */
    unsigned char   plan;                       /* Its plan's bank (the world's own) */
    unsigned char   nlinks;
    struct link     link[NLINKS];
};
extern struct stratum strata[MAXSTRATA];         /* (This task's copy of the hub's: STRATUM (n), by its slot) */
void sync_strata (void);                        /* The world bank's copied (the hub's header in the window after) */

/* The chunks' cache: what each slot holds (the hub's) */
struct cslot {
    unsigned char   used, sn;
    unsigned        cx, cy;
    unsigned        stamp;                      /* When it was last found */
};

#define CS_FRESH        2                       /* (A slot's used: stocked as it was made, its STOCKED record not yet
                                                **   the world's; the maker never makes way for it till it is) */

/* ---- The change records (DUNGEON.md: changing the dungeon): what's changed in the dungeon, each a record (its
** stratum, its square, what it became: its kind, its floor, the link it is; or a portal's state, its harm, a trap's
** state, a chunk stocked), written by the world only (dq0w/store.c), read by the maker as it makes a chunk again
** (dq0m/changes.c: laid over it).  Kept by region (RW squares each way, from the stratum's x0, y0: a chunk's in one),
** in pages of the hub's change banks (CHANGE_BANKS, CH_PER_PAGE records a page, a region's in as many pages as it
** needs), the pages' table the world bank's (struct wrec's cpage); a region's records all in its pages, or none of
** them.  With a save folder (the hub's savedir) the pages are a cache: a region that falls out of it written to its
** file there (rgSXXYY.dat, a version of it: the region files, below; a header, then its records) and read again
** as it's wanted, so no count of records limits the dungeon, only the card; without one, a full cache keeps no more */
struct change {
    unsigned char   sn;
    unsigned        x, y;
    unsigned char   tile;                       /* Its kind (but the seen bit); a portal's, a trap's state ... */
    signed char     elev;                       /* Its floor; a portal's parts */
    unsigned char   link;                       /* The stratum's link it is (an opening), or 0xFF; or what it is:
                                                **   PORTAL_STATE, PORTAL_HARM, TRAP_STATE, STOCKED, DUG */
};
#define CHANGE_BANKS    2
#define CH_PAGE         256                     /* A page's bytes */
#define CH_PER_PAGE     (CH_PAGE / sizeof (struct change))
#define NCPAGES         (CHANGE_BANKS * (0x2000 / CH_PAGE))
#define CHANGE_AT(p)    ((struct change*) (0x8000 + ((p) & 31) * CH_PAGE))  /* (Page p in its bank, CHANGE_BANK (p):
                                                **   hub.h's) */
struct cpage {                                  /* A page of the change records (struct wrec's) */
    unsigned char   used;                       /* (0: free) */
    unsigned char   sn, rx, ry;                 /* Its region */
    unsigned char   n;                          /* Its records */
    unsigned char   dirty;                      /* Changed since its region's file was written (or read) */
    unsigned        stamp;                      /* When its region was last wanted */
};
#define CH_MAGIC        0x4843                  /* "CH": the save's changes.dat (the store's: CH_MAGIC, its generation,
                                                **   CH_VER; then the region files' stamps: the save's and the most
                                                **   given, hub.h's vsaved and vhi) */
#define CH_VER          2
struct chead {
    unsigned        magic;
    unsigned        gen;                        /* (changes.dat's: CH_VER, then it) */
    unsigned        n;
};
typedef char change_fits[sizeof (struct change) == 8 && CH_PER_PAGE == 32 ? 1 : -1];

/* ---- The save folder's region files (DUNGEON.md: no fixed size): a store's records for a region (the change
** records', rgSXXYY.dat; the things', itSXXYY.dat; the denizens', dnSXXYY.dat; the seen maps', smSXXYY.dat: S its
** stratum, XX YY its region, in hex), each written whole as a new version of it, the name's last letter its slot (t,
** 1, 2: ".dat", ".da1", ".da2"), its header first (struct vfh: the game's generation, its stamp).  Read: the newest version that's valid, by the hub's vsaved and vbase (the
** last save's, or this session's: never one a session wrote and ended without its save); written: over a version
** that's neither the save's nor (with three slots: the things', read as they're written) the newest, so a crash
** loses no more than the save didn't have (the record store's, ../dq0/rp.h: every writer's and reader's) */
struct vfh {
    unsigned        magic;                      /* VF_MAGIC */
    unsigned        gen;                        /* The game's (wrec's cgen) */
    unsigned        n;                          /* Its records */
    unsigned long   stamp;                      /* When it was written: past the hub's vlo, up to its vhi */
};
#define VF_MAGIC        0x4656                  /* "VF" */
#define VF_BLOCK        0x10000UL               /* (The stamps a session or a save may give: hub.h's vlo to vhi) */
/* (The record store's calls, ../dq0/rp.inc: rp_name, a region's file's name; rp_open, its newest valid version's fd,
** past its header; rp_make, a new version begun; rp_done, its header written, and it closed) */

/* A request to the maker (one for each task that asks: the world's, the denizens', the senses', the UI's) */
struct mreq {
    RQH;                                        /* (hub.h's protocol; kind: M_*) */
    unsigned char   sn;
    unsigned        cx, cy;                     /* M_CHUNK's chunk */
};
enum { M_PLAN, M_CHUNK, M_SAVE, M_RESTORE,     /* A stratum's plan and links down (its record set), a chunk; the seen
                                                **   maps written to the save, read back (the plans grown again); */
       M_SLOT };                                /* stratum sn's slot made way for (its chunks in the cache theirs no
                                                **   more, what's seen of them kept) and its plan grown again (its
                                                **   record in the slot already, made: none of its links added) */
#define NO_SQ           0xFFFF
#define DOOR_KEY(sn, x, y)  (0x8000U | (((unsigned) (x) * 37U + (unsigned) (y) * 101U + (sn) * 4099U) & 0x7FFF))
                                                /* (A door's key: the number in its size and thick, by the locked
                                                **   door's stratum and square, the high bit a door's; a box's key its
                                                **   box's own number, under it: Phase 3C's, wport.c's) */
#define W_STEP          0xFF                    /* (The world's work: a trap stepped onto, from where it came) */
enum { ASK_WORLD, ASK_DENIZENS, ASK_SENSES, ASK_UI, NASK };

/* ---- plan.c (the maker's): a stratum grown whole, in outline */
void __fastcall__ plan_stratum (unsigned char n);   /* strata[n] (its bounds, style, seed, links already set) */
void __fastcall__ links_down (unsigned char n);     /* Stratum n's own links down (its plan grown) */
struct edges;
void __fastcall__ chunk_edges (unsigned char sn, unsigned cx, unsigned cy, struct edges* e);
                                                /* A chunk's edges, from the plan (built.c's struct edges) */

/* ---- make.c (the maker's): a chunk made into the cache */
unsigned char __fastcall__ make_chunk (unsigned char sn, unsigned cx, unsigned cy);    /* Its slot */

/* ---- chunk.c (the world's, the denizens'): the chunks reached */
void __fastcall__ chunks_init (unsigned char me);   /* me: ASK_WORLD ... */
void __fastcall__ ask_maker (unsigned char kind, unsigned char sn, unsigned cx, unsigned cy);  /* And wait */
unsigned char* __fastcall__ at (unsigned char sn, unsigned x, unsigned y);  /* Its square (NULL: outside the
                                                **   stratum), its chunk in the window */
extern struct chunk* C;                         /* at ()'s chunk */
extern unsigned char cx_, cy_;                  /* at ()'s square in it */
signed char __fastcall__ elev_at (unsigned char sn, unsigned x, unsigned y);
unsigned char __fastcall__ step_ok (unsigned char sn, unsigned x, unsigned y, unsigned char d);   /* Walkable to d */
unsigned char __fastcall__ breadth (unsigned char sn, unsigned x, unsigned y, unsigned char d);   /* That step a wide
                                                **   passage's breadth alone, no way on (the senses' part perceive's) */
unsigned char __fastcall__ slant (unsigned char sn, unsigned x, unsigned y, unsigned char h);    /* Heading h (odd)
                                                **   a diagonal way: past two corners not stood on, one a cut */
unsigned char __fastcall__ step8 (unsigned char sn, unsigned x, unsigned y, unsigned char h);  /* Walkable heading h:
                                                **   the four as step_ok, a diagonal a diagonal way's */
#define STEP8(sn, x, y, h)  step8 (sn, x, y, h)
unsigned char __fastcall__ way_ok (unsigned char sn, unsigned x, unsigned y, unsigned char h);  /* A way on heading
                                                **   h: walkable, not a wide passage's breadth (the senses' part perceive's) */
unsigned char __fastcall__ ways_from (unsigned char sn, unsigned x, unsigned y, unsigned char h);    /* The ways on
                                                **   heading h (of the eight), not behind nor breadth: how many, one
                                                **   in way_on (a heading) */
extern unsigned char way_on, way_room;
unsigned char __fastcall__ room_of (unsigned char sn, unsigned x, unsigned y);  /* Its room in C (0xFF: none) */
unsigned char __fastcall__ zone_of (unsigned char sn, unsigned x, unsigned y);  /* Its zone in C (0xFF: none) */
struct portal* __fastcall__ portal_at (unsigned char x, unsigned char y);   /* C's portal on its square x, y */
unsigned char __fastcall__ wall_tile (struct room* p, unsigned char d, unsigned char k);  /* A wall's kth square
                                                **   (wall_x, wall_y: the chunk's), but its corners: 1, or 0 past its end
                                                **   or past the chunk's edge (no square of the chunk's: walledge's) */
extern unsigned char wall_x, wall_y;

/* ---- built.c: a purpose-built chunk grown (the chunk in the window, its edges' ways and the ground given) */
struct edges {
    unsigned char   way[4];                     /* N, E, S, W: a square along the edge, or NO_WAY */
    int             ground[4];                  /* The ground at the chunk's corners: NW, NE, SW, SE */
    unsigned char   x0, y0, x1, y1;             /* The squares in the stratum's bounds (the rest rock) */
    unsigned char   nland;                      /* Links in the chunk: their squares, and their strata.links */
    unsigned char   lx[4], ly[4], ln[4];
    unsigned char   water;                      /* Its region's water (RW_*: the plan's, slice 4.9's; 0xFF none,
                                                **   dq0 -W's, the maker's wet_chunk passing it over) */
    unsigned char   poor;                       /* The rock poor about it (shale at its middle: rock.h's rock_bed,
                                                **   slice 4.10's, the more fallen in) */
    int             depth;                      /* (Its feet below the way in at its north-west corner: the air's) */
};
void __fastcall__ grow_built (struct chunk* c, const struct edges* e, unsigned long seed);

/* The world's keyed dice (wdice.c, part wdice's: dice2, 2026-11-24): the generator's state a function of the game's seed,
** its dice offset, the moment, and a and b (what the roll's for, WD_*, | what it's about; and more of that), the dice
** after it random ()'s; the hub's bank 0 left in */
#define WD_FALL         0x1000                  /* (A thing let fall, where it lies: | its item, or its kind) */
#define WD_DROP         0x2000                  /* (A denizen's weapon let fall: b its did) */
#define WD_SHOT         0x3000                  /* (A missile's fall: its stray, its flight on, lost: | its shooter's
                                                **   square, b its mark's) */
#define WD_LINE         0x4000                  /* (A thing thrown at a square, a body it passes struck (one17b's): | its
                                                **   thrower's square, b where it comes down) */
void __fastcall__ wkey (unsigned a, unsigned b);
unsigned __fastcall__ wroll (unsigned n);      /* (A roll after the key, 0 ... n - 1: a test's rig's face, else random's) */

#endif
