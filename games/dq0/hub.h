/*
** hub.h - Dingus Quest Zero's tasks' meeting place: a shared segment (hy_seg_create) the UI makes and the others
** attach to (its number an argument of theirs), its bank 0 the header and the queues between the tasks, its other
** banks the world's state.  Every task keeps it at $8000 (hub_map), but for the moments an overlay's or a bank of
** its own is there (bank.s's stubs and copies put it back).
**
** The tasks (each a program): the UI (dq0: the screen, the keys, the words), the world (dq0w: the clock, the
** dungeon, the rules of the place), the denizens (dq0d), the referee (a program a ruleset: dq0harn ...: every rules
** question), the sound (dq0s), the maker (dq0m), the senses (dq0p), the command parser (dq0c: assembly, a line's
** verdict).  Each queue has one task that writes it and one that reads it, so none needs a lock: an entry is written
** whole, then the index that shows it.  A task waiting for its queues waits on its doorbell, a counting semaphore its
** writers release.
**
** The clock is the world's: now, in tenths of a second of game time; a round of the ruleset's (round tenths) takes
** tpr real ticks (200 a second) at the pace the player chose.
*/

#ifndef _HUB_H
#define _HUB_H

#include <stddef.h>
#include "rs.h"
#include "level.h"
#include "../dq0w/world.h"
#include "items.h"
#include "theme.h"

#define HUB_MAGIC       0x5144                  /* "DQ" */
#include "dq0ver.h"                             /* HUB_VERSION, the build's (games/dq0/hubgen.js): 1 to 255, a hash of
                                                **   every number and layout these headers give (obj/gen/dq0hub.json's,
                                                **   the versions apart), so every task built from them agrees and one
                                                **   built from others doesn't attach (hub_attach); nothing to bump by
                                                **   hand (it was, 2 to 56 till 2026-11-24: git log has what each was) */
#define HUB_BANKS       (1 + PLAN_BANKS + CACHE_BANKS + 1 + ITEM_BANKS + 6 + CHANGE_BANKS + 1 + 1)   /* Bank 0: the header, the
                                                **   clock, the doorbells, the rings and the requests' slots; then the
                                                **   plans' banks and the chunks' (world.h); the catalogue's, and the
                                                **   items' (items.h); the denizens' events; the senses' look
                                                **   (LOOK_BANK); the theme (THEME_BANK); the records the tasks share,
                                                **   each bank its keeper's: the senses' (SIGHT_BANK), the UI's
                                                **   (UI_BANK), the world's (WORLD_BANK); the change records' pages
                                                **   (CHANGE_BANK: world.h's, the world's); the commands' text (CMD_BANK:
                                                **   the UI's, the command parser's to read); the kinds (KIND_BANK) */
#define KIND_BANK       (1 + PLAN_BANKS + CACHE_BANKS)  /* The catalogue's kinds, in a bank of their own (the outfits'
                                                **   room, 2026-10-27: NKINDS records at $8000, items.h's struct kind),
                                                **   every task's to read, a kind's record copied out (beside bank 0,
                                                **   its U the header's: a task that puts back the bank register alone
                                                **   finds the header again); */
#define CAT_BANK        (CMD_BANK + 1)          /*   the rest of the catalogue: how lights burn, what's thrown how
                                                **   far, the things' words and the code that handles things (the
                                                **   world's alone: dq0w.cfg's CAT, its window put back by hub_map) */
#define CATALOGUE       ((struct kind*) 0x8000)
#define ITEM_BANK(i)    (KIND_BANK + 1 + (i) / (0x2000 / sizeof (struct item)))
#define ITEM_AT(i)      ((struct item*) 0x8000 + (i) % (0x2000 / sizeof (struct item)))
#define HUB_WINDOW      ((unsigned char*) 0x8000)
#define DEN_BANK        (KIND_BANK + 1 + ITEM_BANKS)     /* The denizens' events (DQ_SIZE of them, a ring: the world's) */
#define DQ_SIZE         64
#define DQ_AT           ((struct msg*) 0x8000)
#define SND_AT          ((char*) 0x8000 + DQ_SIZE * sizeof (struct msg))    /* The sounds (SOUND.md), after them: the
                                                **   sound task's table (dq0s.dat), SND_REC bytes a sound, its words
                                                **   first ("a scurrying", 0-ended; "": none): each kind's two (the
                                                **   denizens' task's kinds by number: its step, its noise), then the
                                                **   world's; cleared as the hub's made, the sound task puts it there */
#define LOOK_BANK       (DEN_BANK + 1)  /* The senses' own (dq0p/view.c): the squares round the character as a look
                                                **   about works them out, a grid of them (cast.s's): no other task's */
#define THEME_BANK      (LOOK_BANK + 1)  /* The game's theme (theme.h: the UI's, read in as it starts), and its pieces'
                                                **   places (the maker's), the player's shortcuts (ALIAS_AT) and the names given (NAMES_AT) */
#define ALIAS_AT        ((struct talias*) 0x9080)   /* The player's shortcuts (the UI's: struct talias, TALIASES of
                                                **   them and one more), in the theme bank after its pieces' places */
#define NAMES_AT        ((struct tname*) 0x9800)    /* The names the character's given (the UI's: struct tname, TNAMES
                                                **   of them), in the theme bank after its pieces' places */
#define SND_REC         32
#define SND_WORDS       20
#define SND_KINDS       32
#define SND_WORLD       16
#define DTEXT           160                     /* (The denizens' referee slot's text: hub.h's dslot) */
#define NFIGHTS         8                       /* The fights' words (the world's, after the sounds: a ring of them,
                                                **   an E_FIGHT's x[3] which; the UI words what it reads) */
#define EF_A_FLEES      0x80                    /* (An E_FIGHT's x[3] |: the attacker flees too, a blow between two
                                                **   actors (FF_FLEES the defender's then): one16's; its ring's place
                                                **   the low bits, % NFIGHTS) */
#define EF_A_SEEN       0x10                    /* (An E_FIGHT's x[3] |: the attacker seen; the defender, EF_D_SEEN: each
                                                **   where it is as the world tells it, dq0w.c's ef_seen, beat_seen's 1,
                                                **   the UI's one judgment of the blow (blows.c's o_fight_said), not the
                                                **   senses' last look's list, a step behind it: hold round 3's, P3) */
#define EF_D_SEEN       0x20
#define FIGHT_AT        ((struct fight*) (SND_AT + (2 * SND_KINDS + SND_WORLD) * SND_REC))
struct fight {
    char            att[12], def[12];           /* The attacker's name and the defender's ("": the character) */
    unsigned        out;                        /* The tenths one knocked senseless is out for */
    unsigned char   which;                      /* Whose a fumble or a stumble was (RS_ATTACK's a), | FW_FIRST */
    char            text[DTEXT - 27];           /* The referee's words (RS_ATTACK's four lines) */
};
#define FW_FIRST        0x80                    /* (which's: a tactical advantage's blow, struck first: the engage
                                                **   initiative test's, the striker the quicker) */
#define FW_SHIELD       0x20                    /* (which's: the defender, a creature, blocked with its shield: rs.h's
                                                **   AF_SHIELD, "it fends off the blow with its buckler", 2026-10-29) */
#define FW_MISSILE      0x10                    /* (which's: a missile's, shot: rs.h's RS_MISSILE, slice 4.7's; */
#define FW_THROWN       0x08                    /*   | FW_THROWN, a thing thrown; */
#define FW_STRAY        0x04                    /*   | FW_STRAY, a miss's stray at one beside the mark: rs.h's
                                                **   MS_STRAY, 2026-10-30) */
#define FW_AGAIN        0x40                    /* (which's: the one knocked senseless out already, struck as it
                                                **   lay: rs.h's AF_AGAIN, no new black-out told) */

/* The traces' journal (slice 4.1, DUNGEON.md's traces on the floor): each passing over a square as it's made, the
** world's (a square of the character's walk, an actor's step, a coarse move's), in the denizens' events' bank after
** the fights' words, in two rings, the denizens' and the character's own, each passing written whole, then its count.
** The world's traces' store (dq0w/wtrace.c, in banks of its own) takes them in as it can; the denizens read the
** character's, to follow its scent (dq0d.c's: a hunter by smell).  A stay is journalled as passings (TR_MORE's): a
** denizen's as it stands or rests (I_TROD's TS_STAY: no passing, its TQs there in stay), and a lair's keepers' where
** they live (each a passing and the most stays), the minds'; the character's is its time on a square, from the
** passing in its ring before (the one that brought it there) to the one that took it off, as the store takes it in.
** Both counts 0 as the hub's made, its bank cleared (hub_create's: never the board's RAM's, nor a game's before in the
** session, its passings taken in as the world's own, or a hunter's to follow: trailclr's, 2026-12-17) */
#define NJOURNAL        64                      /* (The denizens' passings in the ring) */
#define NTRAIL          64                      /* (The character's) */
struct tstep {
    unsigned char   kind;                       /* Whose: the denizens' task's kind (kinds.txt's, by number); 0 the
                                                **   character */
    unsigned char   sn;
    unsigned char   head;                       /* The way it went (H_*), | TS_NOWAY: none known (a coarse move's,
                                                **   come from somewhere else), | TS_LIT: a flame carried (its smoke),
                                                **   | TS_STAY: a stay only, no passing */
    unsigned char   stay;                       /* A denizen's stay there, in TQs (the denizens' ring's; the
                                                **   character's ring's not kept: found as the store takes it in) */
    unsigned        x, y;
    unsigned long   t;                          /* When it passed */
};
#define TS_STAY         0x20
#define TS_NOWAY        0x40
#define TS_LIT          0x80
struct tjournal {
    volatile unsigned n, pn;                    /* The passings written so far: the denizens', the character's (each
                                                **   at its count's place in its ring) */
    struct tstep    e[NJOURNAL];
    struct tstep    p[NTRAIL];
};
#define TJ_AT           ((struct tjournal*) (FIGHT_AT + NFIGHTS))

/* The traces read (I_TRACE's reply: the world's, the UI bank's tread, struct uirec's): the floor where the character
** stands, and the kinds' traces about it, the clearest first, as much of them as the referee's grade reads; and its
** words (the world's, as the things' are: the UI's overlays have no room for them), said by the UI as E_VIEW's V_TRACED
** comes (words.c's, overlay 2: look (16)) */
#define NTRAILS         3
#define TR_TEXT         400
#define SNDQ            4                       /* (The sounds kept for a quiet: struct uirec's snd_q, rt2's) */
#define ECHO_Q          320                     /* (The lines entered at the turns pace not yet taken, their words: struct
                                                **   uirec's echo_q, more than the queue's QMAX holds of their parts) */
struct trail {
    char            name[12];                   /* Its kind's name ("": the character's own) */
    char            what[24];                   /* Its marks' words ("small clawed feet"), or its scent's ("a musky
                                                **   smell") */
    unsigned char   n;                          /* How many passings: TP_* (the world's own, as it's read: its count) */
    unsigned char   ago;                        /* How long since the last: TA_* */
    unsigned char   head;                       /* The way the last went (H_*; 0xFF not known) */
    unsigned char   big;                        /* 1: its kind large (a heavy tread, a strong smell) */
    unsigned char   kind;                       /* Whose (the denizens' kinds' number: 0 the character) */
    unsigned char   strength;                   /* How clearly it shows, or how strongly it smells, now (its
                                                **   clearest square's, as it's read: TR_MORE's passings in it) */
    unsigned        age;                        /* (The world's: how long since, in its TQs, four minutes) */
};
#define TR_HEAVY        6                       /* (A scent's strength that hangs heavy, the words') */
enum { TRC_FLOOR, TRC_TRACK, TRC_SMELL, TRC_WALL };    /* I_TRACE's how: the floor looked at (sight, no test), the
                                                **   Tracking test, a smell (a notice test of smell); the wall ahead
                                                **   looked at (its rock, slice 4.10's: dq0w.c's part dig_spell, wall_look) */
enum { TRR_OK, TRR_DARK, TRR_NOSE, TRR_NONE };  /* Its result: read; too dark to see the floor; no sense of smell;
                                                **   nothing found */
enum { TP_ONE, TP_FEW, TP_SEVERAL, TP_MANY };   /* (A trail's passings: one, two or three, up to eleven, more) */
enum { TA_NOW, TA_RECENT, TA_HOURS, TA_DAY, TA_LONG };  /* (Since the last: under five minutes, an hour, ten hours,
                                                **   two days; longer) */
#define TD_SWEPT        7                       /* (The floor's dust: swept clean) */
struct tread {
    unsigned char   how;                        /* TRC_* */
    unsigned char   result;                     /* TRR_* */
    signed char     grade;                      /* The referee's (G_*: 0, no test) */
    unsigned char   floor;                      /* The floor's material (rs.h's MAT_*) */
    unsigned char   dust;                       /* Its dust: 0 none ... 6 deep; TD_SWEPT, swept clean */
    unsigned char   trod;                       /* 1: its dust or its earth disturbed (marks the eye sees) */
    unsigned char   smoke;                      /* Smoke on the air (a smell's): 0 none, 1 faint, 2 strong */
    unsigned char   ntr;
    struct trail    tr[NTRAILS];
};

/* The places kept lit (DUNGEON.md: light kept), in DEN_BANK after the traces' journal: the denizens' task's, written as
** it decides a stratum's populations (each lair of a kind that keeps lights, kinds.txt's f: its chunk, its keepers'
** range, how many of them live), read by the maker as it first stocks a chunk (a room within a keeping's range has a
** sconce, its torch lit and tended: stock.c's) and by the world (a keeping gone, its torches no longer tended: they
** burn down from then).  Each stratum marked as its populations are decided: the world waits for that before a
** stratum's first chunk is made, so a chunk's always stocked the same.  Kept with the game (the denizens' dens.dat,
** after their bank) */
#define NKEPT           64
struct keep {
    unsigned char   sn;                         /* Its stratum */
    unsigned char   range;                      /* The squares about its chunk's middle its keepers keep lit (their
                                                **   kind's range, kinds.txt's) */
    unsigned char   live;                       /* Its keepers alive (0: gone, all dead: kept no longer) */
    unsigned char   cx, cy;                     /* Its lair's chunk */
    unsigned        lid;                        /* Its lair's number (the denizens' records') */
};
struct kept {
    unsigned char   done[32];                   /* Each stratum's populations decided (a bit each: KEPT_DONE) */
    unsigned char   n;                          /* The keepings */
    unsigned char   gen;                        /* Counted on as one's gone */
    struct keep     at[NKEPT];
};
#define KEPT_AT         ((struct kept*) (TJ_AT + 1))
#define KEPT_DONE(k, n) ((k)->done[(n) >> 3] & 1 << ((n) & 7))

/* A name the character's given (the UI's, dq0/names.c: DUNGEON.md's names), in the theme bank (NAMES_AT): a thing
** ("name my sword Linda": by its id, struct item's, never another's), a room ("call this room the Mausoleum": by
** its floor), an ally (the denizens' task's own name, "name the rat Grub", recorded here too, so no other name takes
** it).  Kept in the save (game.dat's end).  Any task may read it (the theme bank in the window): a room's name the
** way to it (the UI's room_named finds one in a line's words) */
/* A shortcut the player's made (the UI's, dq0/alias.c: "alias x is dig down"), in the theme bank (ALIAS_AT): a word
** standing for a line; TALIASES of them, then one more, a replacement asked about.  Kept in the save */
#define TALIASES        16
struct talias {
    char            word[16];                   /* The word ("x"; "": a free entry) */
    char            line[96];                   /* The line it stands for ("dig down") */
};
typedef char talias_fit[(char*) (ALIAS_AT + TALIASES + 1) <= (char*) NAMES_AT ? 1 : -1];

#define TNAMES          48
#define NAME_LEN        20
struct tname {
    unsigned char   what;                       /* NM_* (NM_NONE: a free entry) */
    unsigned char   sn;                         /* A room's: its stratum, */
    unsigned        x, y;                       /*   its floor's northwest square (the frame's: struct sight's rx,
                                                **   ry), a square in it; a thing's: x its id */
    unsigned char   w, h;                       /*   its floor, in squares (struct sight's rw, rh) */
    char            kind[14];                   /* What it is: a thing's kind's name ("sword"), an ally's ("giant
                                                **   rat") */
    char            name[NAME_LEN];             /* The name as it's said ("Linda", "the Mausoleum"): its words
                                                **   capitalised; matched without its "the", the case aside */
};
enum { NM_NONE, NM_ITEM, NM_ROOM, NM_DEN };
typedef char names_fit[TNAMES * sizeof (struct tname) <= 0x800 ? 1 : -1];  /* (The theme bank's last 2K) */

/* The records the tasks share, out of bank 0 (it keeps the header, the clock, the doorbells, the rings and the
** requests' slots), each in a bank of its own at $8000: a reader copies out what it needs (hub_get's, or its own
** hub_mem ...: the bank in the window, the bytes copied, the header back), so no pointer into one outlives the next
** hub_map; a writer puts it back the same way, or writes it in place with the bank in the window and nothing else
** read meanwhile */
#define SIGHT_BANK      (THEME_BANK + 1)        /* The senses': what the character perceives (struct sight: the
                                                **   senses' after each look about, the denizens it sees the world's) */
#define SIGHT           ((struct sight*) HUB_WINDOW)
#define WAY_AT          0x1000
#define WAY_SEEN        ((struct wayseen*) (HUB_WINDOW + WAY_AT))  /* (A look one way's own, after it: level.h's) */
#define WAY_NEAR_AT     0x0E00
#define WAY_NEAR        ((struct wayseen*) (HUB_WINDOW + WAY_NEAR_AT))  /* (Its near part's, told first: LK_NEAR's, made
                                                **   before the far part's look; the UI's to read as the near's told) */
/* The sound layer (slice 4.5's: DUNGEON.md's perception as layers), the senses', in SIGHT_BANK after a look one way's
** own: a pulse from the character's square over the squares round it (SND_R each way), how far a sound goes between
** it and each square it reaches, round corners, through what lets sound through (a shut door or a closed window
** muffling it, DOOR_SND squares more; a room's wall four a square of it, SOUND.md's; not the rock), a square's byte its
** squares (SND_COST), SND_AIR if a shut door, a closed window or a wall was on the way (the air doesn't pass: the air
** layer's), SND_NONE not reached; the
** background's sources with it (water, wind: their squares and levels).  Worked out as a denizen's senses ask and it's
** out of date (ok 0: the character moved, the world's doors or squares changed, E_LIGHT); any task reads it while
** it's ok (the world's E_DEN, what lies between: wbody.c's between) */
#define SOUND_AT        0x1100
#define SND_R           20
#define SND_W           (2 * SND_R + 3)         /* (A row: a border square each side, never reached) */
#define DOOR_SND        2                       /* (A shut door's squares more: SOUND.md's) */
#define SND_NONE        0xFF
#define SND_AIR         0x40
#define SND_COST(c)     ((c) & 0x3F)
#define NBGS            8
struct sndhead {
    unsigned char   ok;                         /* 1: worked out, for the character on sn at x, y */
    unsigned char   sn;
    unsigned        x, y;
    unsigned char   nbg;                        /* The background's sources: their squares, their levels (and their */
    struct { unsigned x, y; unsigned char lv; } bg[NBGS];  /*   kinds, BG_*, times 16) */
};
#define SNDHEAD         ((struct sndhead*) (HUB_WINDOW + SOUND_AT))
#define SND_GRID        ((unsigned char*) (HUB_WINDOW + SOUND_AT + 48))
#define SND_SQ(dx, dy)  (SND_GRID[((dy) + SND_R + 1) * SND_W + (dx) + SND_R + 1])  /* (dx, dy from x, y: SND_R at most) */
#define SND_QUEUE       (SOUND_AT + 48 + SND_W * SND_W)    /* (The pulse's queues, its own) */
#define UI_BANK         (SIGHT_BANK + 1)        /* The UI's (struct uirec): the map, the things' words */
#define UIREC           ((struct uirec*) HUB_WINDOW)
#define WORLD_BANK      (UI_BANK + 1)           /* The world's (struct wrec): the strata's records, the chunks' cache's
                                                **   table */
#define WREC            ((struct wrec*) HUB_WINDOW)
#define CHANGE_BANK(p)  (WORLD_BANK + 1 + (p) / 32)    /* The change records' page p's bank (world.h's CHANGE_AT: the
                                                **   world writes them, under the hub's change_lock) */
#define CMD_BANK        (WORLD_BANK + 1 + CHANGE_BANKS)    /* The commands' text (the hub's cq: a line, or the world's
                                                **   words, at $8000: the UI writes it, dq0c reads it) */

/* The tasks, and so their doorbells */
enum { T_UI, T_WORLD, T_DENIZENS, T_REFEREE, T_SOUND, T_MAKER, T_SENSES, T_COMMANDS, NTASKS };

/* An entry of a queue: an intent (to the world), or an event (from it) */
#define KT_ROLE         0x01                    /* (I_KIT's a: its role's things, */
#define KT_LAIR         0x02                    /*   its lair's own, */
#define KT_PURSE        0x04                    /*   its personal things) */
#define KT_DIG          0x80                    /* (I_KIT's a, slice 4.11's: no things, but a tunneller's dig, the
                                                **   denizens' ring's: who the actor plus 1, b the heading it digs
                                                **   (H_*), x[2] what it digs with (DG_*), x[0] x[1] as its other
                                                **   intents'; a spell of digging at a time, the world's, by the
                                                **   character's rules: dq0w/wdig.c; w1 w2 the square it digs.  Who
                                                **   0, a record's, away from the character: its spell at once,
                                                **   untested, x[2] its stratum, x[0] its tools, slice 4.11's rest) */
#define KT_TRAPS        0x40                    /* (I_KIT's a, who 0: a lair of folk placed, the traps set underfoot in
                                                **   its chunk its faction's (b), known to it from now on (world.h's
                                                **   struct trap's know: the world's own_traps, wstep.c's; the user's,
                                                **   2026-11-23); w1 w2 its home square, x[2] its stratum) */
#define KT_BUILD        0xC0                    /* (I_KIT's a, a builder's (slice 4.11's rest): a door broken down put
                                                **   up again, or a way dug in walled up: w1 w2 its square, b the
                                                **   heading to it; who as KT_DIG's, a record's x[2] its stratum: the
                                                **   world's wdig.c, a spell, a wall six) */
#define DG_CLAWS        0x01                    /* (KT_DIG's x[2]: its claws, a burrower's (kinds.txt's ways d), */
#define DG_PICK         0x02                    /*   a pick it carries, */
#define DG_SPADE        0x04                    /*   a shovel, a spade or a mattock it carries) */
#define RB_HIDE         1                       /* (I_ROB's x[2]: the takings hidden at its home, */
#define RB_HOARD        2                       /*   or put in its faction's hoard there) */
#define RB_PURSE        1                       /* (I_ROB's x[3]: the character at rest robbed unawares, its coins
                                                **   alone (the book's Legerdemain: a purse cut), the mind's; */
#define RB_CAUGHT       2                       /*   caught at it (its Awareness the better), nothing taken; */
#define RB_ASLEEP       4                       /*   the world's, to the UI: E_TASK TE_ROBBED's w1 high byte, asleep) */
struct msg {
    unsigned char   kind;                       /* I_* or E_* */
    unsigned char   who;                        /* The actor (0: the character) */
    unsigned char   a, b;                       /* By kind */
    unsigned        w1, w2;
    unsigned long   t;                          /* An event's game time */
    unsigned char   x[4];
};
#include "dq0msg.h"                             /* (Each kind's fields, by name: the build's, from games/dq0/msgs.def;
                                                **   the comments below say what they mean, msgs.def where they sit) */

/* Intents: what an actor means to do (the UI's for the character, the denizens' for theirs) */
enum {
    I_NONE, I_WAIT,                             /* w1: tenths (0: a round), or minutes (a's WA_MIN: a long duration,
                                                **   over 100 minutes, 65,535 at most); a | WA_SLEEP: asleep (the
                                                **   long task LT_SLEEP); w2: 1, quietly (a thing's handling);
                                                **   | a long task's kind times 256, a timed work's (LT_*: the
                                                **   things', HOUSE.md's long tasks, its words begun the UI's, its
                                                **   end the UI's again as the character's free, not stopped), and
                                                **   its thing's kind times 2 (the catalogue's: the long task's
                                                **   what, 0x80 | it) */
    I_GO,                                       /* a: a heading (level.h's H_N ... H_NW); w1, w2: the door or the
                                                **   passage's mouth that way meant (a square it sees: 0, any) */
    I_CLIMB,                                    /* a: DIR_UP or DIR_DOWN (the stairway or ladder in the room);
                                                **   | I_JUMP, down: jumped (a ledge, a shaft: a fall) */
    I_TURN,                                     /* a: the heading to face (H_N ... H_NW) */
    I_LIGHT,                                    /* a: 1 a light of the character's lit, 0 put out (its light the
                                                **   things' already, alight[0]: the world takes the time, looks) */
    I_DIG,                                      /* a: a direction (DIR_N ... DIR_W, DIR_DOWN) */
    I_PORTAL,                                   /* a: what's done to the door it faces (PA_*); b: which (PW_*: a
                                                **   door or a portcullis, a window or a slit, either); w1, w2: the
                                                **   one meant (its square: 0, the one it faces); x[0]: PA_BAR's bar
                                                **   to hand, its width (the things': 0, none); x[1] what it strikes
                                                **   a thing with (SK_*: the world's fstrike, the world's to set) */
    I_GOTO,                                     /* w1, w2: a square in its room it sees, walked up to */
    I_STEP,                                     /* w1: a heading (H_N ... H_NW), | STEP_KEEP its facing kept; w2:
                                                **   squares */
    I_QUIT,                                     /* The game's end (the UI's: the hub's quit, the world's to set; every
                                                **   task ends, the world first) */
    I_ATTACK,                                   /* a: the actor struck at (its entry plus 1), b: the aim (Z_*): a
                                                **   round's (the world's: the character busy for it, the blow posted
                                                **   in the world's ffoe, and struck: the referee asked, E_FIGHT), and
                                                **   fighting on (LT_FIGHT: a blow each round after it); while it
                                                **   fights, its target changed, struck at as it's next free; x[1]
                                                **   what it strikes with (SK_*: the world's fstrike), x[2] the hand
                                                **   it's in, if that's said (IH_*: the world's fshand; 0, the world's
                                                **   to find; I_PORTAL's and I_CLOSE's x[2] the same) */
    I_ENTER,                                    /* (The denizens' own, below) A body come into the world's keeping */
    I_LEAVE,                                    /*   gone from it (no longer an actor) */
    I_ROUSE,                                    /*   its wait cut short */
    I_DONE,                                     /*   the denizens' turn done (the turns pace's: the hub's den_go) */
    I_TAKE,                                     /* A thing taken up, walked over to first (the UI's, the thing out of
                                                **   reach: IO_GET's IR_NOT_HERE): w1, w2 the square it lies on (as
                                                **   I_GOTO's), t the thing (its item: the reply's); the world walks
                                                **   there (again, as long as the walk gets it nearer) and takes it up,
                                                **   E_TAKEN.  a 1: walked over to it alone (any other command whose
                                                **   thing is out of reach, IR_NOT_HERE: the UI's to carry it out
                                                **   again, as the character's free; no E_TAKEN) */
    I_STOP,                                     /* The character's long task stopped (the player's "stop"): a its kind
                                                **   named (LT_*: "stop digging"; LT_NONE whatever it is); w1 1, a
                                                **   command taking over (a fight's: fought on after it, if an enemy
                                                **   engages it still); E_TASK */
    I_GO_ON,                                    /* A soft interruption answered: go on (E_TASK's TE_ASK*: "yes") */
    I_ASK,                                      /* A soft interruption the UI perceived itself (a sound heard): w1 its
                                                **   kind (TE_ASK_HEARD); the long task paused, asked (E_TASK) */
    I_CLOSE,                                    /* A blow at a denizen out of reach (as I_ATTACK's: a the actor plus
                                                **   1, b the aim, x[1] what it strikes with): walked up to first, a
                                                **   walk (HOUSE.md's engagement: it ends beside it, or engaged by
                                                **   another, no blow), then struck; engaged already, refused (E_TASK
                                                **   TE_ENGAGED) */
    I_LOOK,                                     /* A look one way (HOUSE.md's, slice 4.0: "look north", "look at the
                                                **   door"): ahead, as the character faces (the UI turns it first),
                                                **   w1 tenths; the senses asked (LK_WAY), E_VIEW V_LOOKED */
    I_DISENGAGE,                                /* Away from the foes engaging the character (HOUSE.md's, the book's
                                                **   disengage): w1 the way (H_*; 0xFF, away from them), w2 1 a
                                                **   flight (run on, once free of them; not engaged, a run from the
                                                **   nearest foe); E_TASK TE_BREAK, or TE_FREE */
    I_TRACE,                                    /* The traces about the character read (slice 4.1, DUNGEON.md's traces
                                                **   on the floor): w1 how (TRC_*: the floor looked at, the Tracking
                                                **   test, a smell), and a sniff's way times 256 (H_*; 0xFF about
                                                **   it), w2 the tenths it takes (0: the world's own); the UI bank's
                                                **   tread, E_VIEW V_TRACED, then the time */
    I_TROD,                                     /* (The denizens', who 0: for one out but not an actor, or an
                                                **   actor's stay) A passing kept, a coarse move's (roam's): w1 w2
                                                **   its square, x[2] its stratum, x[1] its kind, a the way it
                                                **   faces; b the TQs it stayed there (a lair's keepers' where they
                                                **   live); a | TS_STAY, a stay alone, no passing (an actor's,
                                                **   standing or resting) */
    I_SWEPT,                                    /* (The denizens', who 0) A chunk kept swept (a lair of a kind that
                                                **   sweeps its floors, K_SWEEPS, placed): w1 w2 a square in it, x[2]
                                                **   its stratum */
    I_KIT,                                      /* (The denizens', who 0, after I_SWEPT: part den_bodies's test) A denizen's things made as its lair's placed
                                                **   (the outfits' gear, 2026-10-27: games/dq0/outfits.txt's role
                                                **   by its kind, the world's draw): x[1] its kind, t its number (the
                                                **   denizens' id), w1 w2 its lair's home square, x[2] its stratum;
                                                **   its things filed there (items.h's IW_DEN) till it dies; a what
                                                **   it's drawn (KT_*: its role's things, as its lair's placed; its
                                                **   lair's own, with its first denizen's; its personal things, as
                                                **   it's first met), b its kind's faction (a hoard's), x[0] its
                                                **   standing (its personal things': kinds.txt's) */
    I_ROB,                                      /* A robbery or a filch, every robber's (kinds.txt's ways r; the
                                                **   character's "rob the bandit", one17b's), of victim t (0 the
                                                **   character, else an actor plus 1), helpless beside it: what it
                                                **   holds (but a light lit) and its pennies carried off on its body
                                                **   (I_LOOT: I_STASH's w1 w2 at its lair, 2026-11-23), a round's
                                                **   work; E_TASK TE_ROBBED; the takings' keep (I_STASH's too): x[2]
                                                **   RB_HOARD, w1 w2 its faction's leader's home (its hoard there, b
                                                **   its kind's faction: the takings in it), RB_HIDE, hidden at its
                                                **   home (kinds.txt's keeps), 2026-10-27; x[3] RB_PURSE, the
                                                **   victim at rest robbed unawares, its coins alone, | RB_CAUGHT,
                                                **   caught at it: nothing, its rest stopped (2026-11-06; TE_ROBBED's
                                                **   w1 high byte the how).  The things' deeds (I_FETCH ... I_TEND,
                                                **   below) were this kind's errands, its a (FE_*), till one20's */
    I_RISE,                                     /* Getting up, prone ("get up", "stand", "rise": the book's Rise, a
                                                **   round, the referee's P_RISE; E_BEAT WB_RISEN or WB_NOT_UP: slice
                                                **   4.1b's); or to the body's position w1 (POS_*: "crouch", "kneel",
                                                **   "sit", "lie down", a moment; E_BEAT WB_POSED: slice 4.6's) */
    I_TRAVEL,                                   /* A journey to a place the character knows ("go back to the
                                                **   Mausoleum": HOUSE.md's travel, slice 4.2's): w1 w2 its square
                                                **   (a room named, its floor's northwest square: the names' struct
                                                **   tname), x[2] its stratum, x[0] x[1] its floor's size; b the
                                                **   name's entry (NAMES_AT's), TRV_IN the way in (the world's to
                                                **   find), TRV_KIND | a room's kind (the last of that kind it was in,
                                                **   the world's to find); a leg at a time, each a walk (LT_TRAVEL);
                                                **   E_TASK TE_BEGUN, TE_THERE ..., b the same */
    I_LOAD,                                     /* A launcher loaded ("nock an arrow", "load the crossbow": slice
                                                **   4.7's): the one in hand, a missile of its family carried set to
                                                **   it, its load's time; E_TASK TE_LOADED (b 1 already), or
                                                **   TE_NO_SHOT (b SH_NONE, SH_SPENT) */
    I_GATHER,                                   /* The missiles lying about gathered again ("gather the arrows":
                                                **   slice 4.7's): a their family (items.h's FM_*: 0 any), each one
                                                **   seen within twelve squares walked over to and taken up, into its
                                                **   carrier (a quiver); E_TASK TE_GATHERED, b how many */
    I_NOISE,                                    /* A noise made (the plan for the verbs not done yet, 2026-11-09: say,
                                                **   a knock, a war cry): a its loudness (SOUND.md's: 1 a whisper, 3 a
                                                **   word said, 6 a yell), b what it is, w1 w2 its square (0: the
                                                **   character's); heard by its loudness, sleepers woken, others turned
                                                **   to it, a foe come to look (b NZ_VOICE, NZ_KNOCK).  The world's: its
                                                **   E_NOISE, two seconds' work (part intent_more's, 2026-11-10) */
    /* The things' deeds and the body's (the one-path rewrite's step 11, one20's: each its own kind, the character's
    ** and every actor's the same, I_ROB's errands (its a, FE_*) before; in their order, the world's ranges by it).
    ** Each carries the denizens' head (I_DEN: its mind's doing and face, 0xFF either as it is; the character's 0,
    ** read by none); t the thing (I_ITEM's), 0 the world's to choose where it says so */
    I_FETCH,                                    /* (An ally's errand: thing t taken up where it lies (w1, w2), its own
                                                **   then; E_TASK TE_FETCHED; wfetch.c's) */
    I_GIVE,                                     /* A gift: thing t (a count w1 of a lot, 0 all; w2 1 kept, the
                                                **   market's) handed to b (0 the character, else an actor plus 1),
                                                **   every giver's, the character's "give" too (one17c's: its test the
                                                **   world's, wfetch.c's gift) */
    I_RECEIVE,                                  /* (The market's: the payer's coins, or the goods sold, t, a count w1
                                                **   of a lot, taken and kept by the actor (slice 4.8's)) */
    I_DROP,                                     /* (Phase 3C's one path, the things' rest, 2026-11-04: what it holds,
                                                **   no weapon, no light, let fall where it stands: the drop row's) */
    I_PASS,                                     /* (Food it holds handed to actor b less 1 beside it; or t PN_*, a
                                                **   spare weapon or light the fellow needs: I_HAND's, the world's to
                                                **   choose) */
    I_THROW,                                    /* (Thing t thrown at square w1, w2, b MN_HARD hard: things.c's
                                                **   s_throw_at, every thrower's (the character's by its things'
                                                **   request, IO_THROW), one17's) */
    I_EMPTY,                                    /* (P4, P5, 2026-11-18: thing t's things put out at its feet (w1 0),
                                                **   or into thing w1, its liquid too (H11, 2026-11-19); */
    I_PLACE,                                    /*   thing t put down on square w1, w2 within its reach: wempty.c's;
                                                **   no mind posts them yet) */
    I_STOW, I_PUT, I_DON, I_DOFF,               /* (The one-path plan's stage 2, things and robbery, 2026-11-23: the
                                                **   act table's rows, wthings.c's: its thing t put away (coins its
                                                **   purse, else its pack); put in or on thing w1 (w2 1 on it) within
                                                **   its reach or its own; worn (a wearable alone); taken off, into a
                                                **   hand, else its pack, else at its feet; */
    I_DRAG,                                     /*   heavy thing t lying beside it shoved a square away from it (w2 0)
                                                **   or dragged toward it, it a square back (w2 1): wdrag.c's; */
    I_HAND,                                     /*   thing t it holds handed to actor w1 less 1 beside it, by the
                                                **   receiver's take rule (its hands, what it lifts): the give row's,
                                                **   I_PASS's food too.  The minds' (2026-11-23), t 0 the world's to
                                                **   choose: I_STOW its loot held (coins, jewels, its takings), I_DON
                                                **   its best armour carried that's better than it wears (TW_ARMOUR's),
                                                **   I_HAND a spare of its own a fellow needs (w2 PN_*, I_PASS's),
                                                **   I_DRAG a heavy thing beside it pulled to brace a shut door beside
                                                **   it) */
    I_STASH,                                    /* (A robber home with its takings (the user's C10, 2026-11-23:
                                                **   carried on its body till its lair, items.h's I_LOOT): each put
                                                **   down at w1 w2, x[2] the keep (RB_HOARD, RB_HIDE) and b the
                                                **   faction, as I_ROB's are: wthings.c's) */
    I_HOLD,                                     /* (Its thing t taken in hand from where it carries it, the
                                                **   character's hold, every actor's: the hold row and its reach,
                                                **   wthings.c's; one8's) */
    I_EAT, I_DRINK,                             /* (Eating and drinking, every actor's (one18's, the one-path rewrite's
                                                **   step 10: wfeed.c's, part feed): a meal of food it carries (t the
                                                **   thing named, 0 the world's choice), an actor's at its lair's
                                                **   larder too; b pints drunk (FD_VESSEL from what it carries) */
    I_TEND,                                     /* (A wound bound, every tender's (one18b's: waid.c's, part aid): b
                                                **   the patient (0 the character, else an actor plus 1: itself too),
                                                **   w1 TG_*) */
    I_TAKEOUT, I_WASH, I_RIP, I_SWAP,           /* (The character's things deeds no mind posts yet (one20c's): a thing
                                                **   taken from another, a cloth washed, torn up, its hands' things
                                                **   changed over; a its request's kind, the hub's ireq its names, as its
                                                **   I_DROP ... I_PLACE and its lights' I_LIGHT (a | IO_STEPS): who
                                                **   WHO_DEED, the world's main loop's, served as the request was) */
    I_HIDE, I_SHUT, I_USE, I_SEARCH, I_SEEK,
    I_BUILD, I_PUZZLE, I_LOOKIN,                /* (The same (one20d's): a thing hidden or a rope tied, a thing that closes
                                                **   worked (its timed work's end too), a thing used up, a search's
                                                **   finds, a search's thing sought, a door hung or a way walled up, the
                                                **   theme's puzzle's command, a thing looked into: main.c's deed_of) */
    I_TREAD,                                    /* (An actor under water making for the surface: its swim tested now,
                                                **   the character's "swim" alone (I_WAIT's WA_TREAD), the world's
                                                **   swim_still, every body's: the minds', the user's Ac4 "Short of
                                                **   air", step 12's) */
    NINTENTS
};
#define WHO_DEED        0xFF                    /* (An intent of the UI's who: a things deed of the character's (I_DROP ...,
                                                **   one20c's, one20d's), its request the hub's ireq as things () wrote it,
                                                **   the world's main loop keeps it to serve at its pass's end and answers
                                                **   it as the request was (the reply's state, the UI rung).  Every other
                                                **   intent of the UI's who 0) */
#define AIM_HARD        0x10                    /* (I_ATTACK's b: a throw, thrown hard: twice as far, 10 less) */
#define AIM_GRAPPLE     0x08                    /* (I_ATTACK's b: a grapple, | its move, rs.h's GM_*: the referee's
                                                **   RS_GRAPPLE; GM_LETGO the hold let go, GM_BREAK a held denizen's
                                                **   try to break free, the world's: HOUSE.md's grappling, 2026-11-09) */
#define AIM_SHOT        0x40                   /* (I_ATTACK's b, | the aim: a shot or a throw, not a blow (slice
                                                **   4.7's: the world's missiles, the referee's RS_MISSILE), the
                                                **   UI's with x[1] SK_OF the launcher's kind or the thing
                                                **   thrown's; a denizen's, its mind's, with what it carries) */
enum { SH_OK, SH_NONE, SH_SPENT, SH_RANGE, SH_LINE, SH_WAY, SH_GONE, SH_HANDS, SH_CANT };   /* (E_TASK TE_NO_SHOT's b:
                                                **   why no shot: nothing to shoot with, no missile for it, out of
                                                **   range, no clear line (a wall, a door, glass), someone in the way,
                                                **   the target gone, its hands full for the launcher, the referee's
                                                **   none) */
#define TRV_IN          0x3F                    /* (I_TRAVEL's b, E_TASK's: the way in, where the character began; */
#define TRV_KIND        0x80                    /*   | a room's kind (world.h's U_*); */
#define TRV_ON          0x40                    /*   E_TASK's | under way, not as it begins) */
/* The denizens' intents (their ring, the hub's di: the minds', for their actors' bodies, the world's to carry out
** by the character's rules): who the actor's entry plus 1; x[0] what it's doing now (DO_*: the world keeps it, and
** tells as one notices the character or loses it), x[1] the heading it faces (0xFF: either, as it is).  I_STEP: a
** square (w1 the heading, H_*, | STEP_COARSE: no time, nothing heard, a coarse move's; w2 1, | STEP_FEELS its kind
** with no darkvision: in the dark it feels its way, its step's time twice, the world's, 2026-10-22), a what it's heard as
** (DE_MOVED, DE_NOISE), b how loud; I_GOTO: a dash, to w1 w2 (two squares off at most: past the character), a and b
** as I_STEP's; I_CLIMB: come along with the character up or down, to w1 w2 beside it, x[2] its stratum; I_WAIT: w1
** tenths; I_ATTACK: a the one struck at (0 the character), b the aim (Z_*); I_ENTER: w1 w2 its square, x[2] its
** stratum, a its step, b 1 if it's bleeding, t when it's ready; I_LEAVE; I_ROUSE: free w1 tenths from now (w2 1:
** whenever it was free; 0: if it was later); I_DONE (who 0): w1 the turn it's done (the hub's den_go: the turns
** pace's, the world going on once it's in), t the clock then */
#define WA_MIN          1                       /* (I_WAIT's a, E_TIME's b: w1 in minutes, a long duration's) */
#define WA_SLEEP        2                       /* (I_WAIT's a, E_TIME's b: asleep, LT_SLEEP's; */
#define WA_REST         4                       /*   with it, a rest: its words a sleep's, lying down, but awake, LT_WAIT's:
                                                **   the user's, 2026-11-03) */
#define WA_TREAD        8                       /* (I_WAIT's a: treading water, the minute's swim tested now, the world's
                                                **   swim_still: "swim" alone, hmove.c's, 2026-11-10; */
#define WA_DIVE         16                      /*   under on purpose, its breath held a minute: "dive") */
#define WA_PRAY         32                      /* (I_WAIT's a: a prayer's hour, its end the world's: "pray", one20's) */
#define LONG_T          60000U                  /* (The tenths a duration's sixteen bits are given at most: past
                                                **   them, 100 minutes, it's in minutes, to 65,535 of them, some 45
                                                **   days: I_WAIT's WA_MIN, the long task's mins) */
#define STEP_COARSE     0x200
#define STEP_FEELS      2                       /* (I_STEP's w2: a kind that can't see in the dark, HOUSE.md's) */
#define STEP_SCENT      0x400                   /* (I_STEP's w1, the heading none: the way the character's scent goes,
                                                **   the world's to find, x[2] the hunter's nose; none found, a wait, its
                                                **   doing DO_ROAM) */

/* A scent (slice 4.1, HOUSE.md's traces: the user's, 2026-10-21, "some denizens have rather keen sense of smell, and
** may be able to follow a scent for much longer than an hour"): left by a kind of its smell's strength s (kinds.txt's
** smell, 0-9: the character's own its sweat's), read by a nose n (kinds.txt's nose; the character's, its smell sense
** over 3), it lasts SCENT_LIFE TQs (four minutes each: a hound's of the character's days, a rat's most of a day, a
** man's of a rat's an hour), its strength halving each doubling of its age; one rule, the world's (its reading,
** wtrace.c's faded) and the minds' (a hunter's trail, dq0d.c's scent), and the place rain and running water will speed
** it (slice 4.9) */
#define TQ              2400                    /* (Four minutes, in tenths: the traces' time) */
#define SCENT_LOG(s, n) ((unsigned char) ((s) + (n)) < 3 ? 1 : (unsigned char) ((s) + (n)) > 16 ? 14 : (s) + (n) - 2)
#define SCENT_LIFE(s, n) (1U << SCENT_LOG (s, n))

/* A trace strengthened by its passings (the user's, 2026-10-22: "repeated passage or occupancy should enhance prior
** smells"; the numbers the user's to think about): a point more at 4, another at 12.  A print's clearness by the
** passings over its square; a scent's strength (s above, each point its life doubled) by its passings and its stays
** there, a passing each TQ spent on the square (the character's time there, a denizen standing or resting, a lair's
** keepers where they live: the traces' journal's).  One rule, wherever a trace is reckoned: the world's reading
** (wtrace.c's found, and its words by the strength: TR_HEAVY), a hunter's way on the store's trail (wtrscent.c; the
** minds' on the journal's, dq0d.c's scent, the fresh part of it, the store's older trail the rest), and the
** character smelt in still air (its reach the further by its stay where it stands: dq0d.c's senses) */
#define TR_MORE(n)      (((n) >= 4) + ((n) >= 12))

/* Events: what's happened, in the world's terms (the UI words them; the denizens and the sound hear them) */
enum {
    E_NONE, E_TIME,                             /* Time passed for who: w1 tenths, or minutes (b's WA_MIN: the
                                                **   character's wait, its I_WAIT's a as b, WA_SLEEP too) */
    E_READY,                                    /* who can act again */
    E_BYE,                                      /* The world's ending */
    E_ARRIVE,                                   /* who's somewhere new: w1 how (A_*), 256 the first time there,
                                                **   and (up or down) the link's kind (O_*) times 4096 */
    E_NOWAY,                                    /* who can't: w1 why (N_*) */
    E_VIEW,                                     /* What who sees has changed: w1 why (V_*) */
    E_DIG,                                      /* who's digging: w1 how it goes (D_*) times 256, and the feet to go
                                                **   (D_NO_TOOL: what it's into, MAT_* + 1); a spell's b its tool's
                                                **   place (the hub's dig_tool: the low two bits), the rock it's in
                                                **   (rock.h's RK_*) times 16, and 8 if that's new to it */
    E_NOISE,                                    /* A noise: a how loud (0-9), b what made it (NZ_*), w1 w2 its square
                                                **   (the denizens') */
    E_LEDGE,                                    /* who's come to a ledge: w1 its rise (a signed char: a fall less) */
    E_CLIMB,                                    /* who's climbing: w1 how it goes (K_*) times 256, and the feet to go */
    E_PORTAL,                                   /* who's worked a door: w1 what came of it (PO_*) times 256, and
                                                **   the portal's kind (PK_*); a search's a its reach (the
                                                **   squares searched those nearer than it, squared: the UI's things'
                                                **   search the same, IO_SEARCH's to) */
    E_HARM,                                     /* who's been harmed (the referee's RS_HARM): w1 its cause (HC_*),
                                                **   its worst wound's band times 256 (0: unhurt), E_OUT, E_CAUGHT; a fall's E_DEEP,
                                                **   E_SHALLOW, into water */
    E_TRAP,                                     /* A trap and who: w1 its kind (TK_*) and its trigger (TT_*) times
                                                **   16, what came of it (TO_*) times 256 */
    E_DEN,                                      /* (The denizens' own, their queue's: DENIZENS.md's events) A
                                                **   denizen's done something: who the actor plus 1, a what (DE_*),
                                                **   b how loud (0 silent ... 9), w1 w2 its square, x[0] its stratum,
                                                **   x[1] its kind (the denizens' task's), x[2] 1 if it's on a square
                                                **   the character sees now (the senses' marks), x[3] what lies
                                                **   between it and the character, of a loud one on its stratum (the
                                                **   squares of wall and rock on the line, 15 at most, and the shut
                                                **   doors times 16: SOUND.md) */
    E_LEFT,                                     /* who's gone up the way out, open (w1 EL_WAY), or a shaft to the sky (EL_SKY):
                                                **   out of the dungeon, solved or not; or (EL_RULE + the rule) a theme's
                                                **   take rule done as the thing's taken up: the UI's words (theme.c's) */
    E_FIGHT,                                    /* (The denizens' too, their queue's) A blow struck: who the attacker
                                                **   (0 the character, else the actor plus 1), a the defender (the
                                                **   same), b how loud, w1 w2 the attacker's square, x[0] its stratum,
                                                **   x[1] how it came out (O_*; FO_GONE: the one struck at out of
                                                **   reach), x[2] what it left them in (FF_*), x[3] its words (the
                                                **   ring's: FIGHT_AT) */
    E_LIGHT,                                    /* A light or an obstruction changed (the senses' light layer out of
                                                **   date near it: DUNGEON.md's perception as layers): a door opened
                                                **   or shut, a square dug (the world's change records), a its
                                                **   stratum, w1 w2 its square */
    E_TAKEN,                                    /* who's walked over to a thing and taken it up (I_TAKE's): w1 how it
                                                **   went (items.h's IR_*: IR_OK taken, its time and its light the UI's
                                                **   to ask, as for any thing handled, no E_READY till then; IR_FIXED a
                                                **   portal's part, or a thing fixed where it stands, the UI's to see
                                                **   to), w2 the light it carried before (the hub's alight[0]) */
    E_TASK,                                     /* who's long task (the hub's pc_task): w1 what came of it (TE_*), its
                                                **   kind (LT_*) times 256; b (TE_NOT's) the kind the stop named */
    E_BEAT,                                     /* who's walk, as it goes (DUNGEON.md: moving): w1 the beat (WB_*), its
                                                **   side (WS_*) times 256; or its battering's (WB_TELLS ...) */
    E_BEARING,                                  /* who's bearings (slice 4.2's: the hub's pc_skew and pc_lost, the
                                                **   world's): w1 BRG_LOST, it knows now it's lost them; BRG_KNOWN,
                                                **   set right, come back into a room it knows; and the time of day it
                                                **   believes (the hub's tb, 2026-10-31): BRG_SKY, the sky seen, b its
                                                **   phase (SKP_*), the time it believes set by it */
    NEVENTS
};
enum { BRG_NONE, BRG_LOST, BRG_KNOWN, BRG_SKY };
#define EL_WAY          0x10                    /* (E_LEFT's w1: past the UI's ending's END_*, its own stub: theme.c's) */
#define EL_SKY          0x11
#define EL_RULE         0x12
enum { SKP_NONE, SKP_DAWN, SKP_DAY, SKP_DUSK, SKP_NIGHT, SKP_SUN, SKP_STARS, SKP_HIGH, SKP_LOW, SKP_SUN_WATCHED,
    SKP_STARS_WATCHED,                          /* (E_BEARING BRG_SKY's b: the sky seen, the time read by it: grey light
                                                **   above, daylight, the light fading, the dark; the sun read by the
                                                **   north it believes in, the stars; the sun high, low, its bearings
                                                **   lost; the sun or the stars watched a while, their way across the
                                                **   sky: the time, and north, known; b's high four bits, SKS_*, what
                                                **   showed it */
    SKP_TOO_HIGH, SKP_CHOKED, SKP_LET_FALL, SKP_ROPE,
    SKP_GAVE = 0x10, SKP_NO_ROPE = 0x20 };      /* (Past the phases' four bits: a rope's, 2026-11-04, a phase of none with
                                                **   a way shown: time.c's) */    /* (And, w1's high byte, b none, a shaft's refusals, the
                                                **   time.c words' room: its mouth too high to reach, barred at the top,
                                                **   choked below; a thing let fall down it) */
#define SKY_LAMPS       4
enum { SKS_WAY, SKS_WINDOW, SKS_SKYLIGHT, SKS_SHAFT, SKS_DEEP };    /* (What shows the sky, E_BEARING BRG_SKY's b's high
                                                **   four bits: the way out, a window on the surface, a skylight, a shaft
                                                **   from the top stratum, one below it: its light alone) */
enum { SKY_NONE, SKY_LIGHT, SKY_OPEN };         /* (The hub's tb.sky: a sky in sight, a test's poke: none; its light
                                                **   alone, from deep below or overcast, light or dark; the open sky,
                                                **   the sun or the stars in it) */
enum { TG_HOURS, TG_SLEEP, TG_OUT };            /* (The hub's tb.how: the hours awake; a sleep, a black-out) */
#define TB_LOST         360                     /* (The hub's tb.unc: minutes off either way it may be, at which it has
                                                **   no idea of the hour) */
#define TB_NONE         0xFFFF                  /* (The hub's tb.lfuel, ahung: no light, no meal, to go by) */
enum { DE_MOVED, DE_NOISE, DE_NOTICED, DE_LOST, DE_RALLY, DE_SNORE, DE_TALK, DE_ALARM, DE_PASTIME,
    DE_UP = 16, DE_HANGS = 24,                  /* (A door broken down put up again by a builder: at the door's
                                                **   square, slice 4.11's rest) */
    DE_WALLS,                                   /* (A way dug into its home walled up by a builder: at its square) */
    DE_TURNS, DE_PRIES,                         /* (A key turned in a box's lock, a box's lid forced: wfight.c's den_pry,
                                                **   the act table's lidkey, lidforce, heard as the character's are,
                                                **   2026-11-19) */
    DE_SEARCHES,                                /* (A search about it begun: the act table's search, its noise the
                                                **   character's busy noise, told seen or heard: wsearch.c's, the
                                                **   one-path plan's stage 2, 2026-11-21) */
    DE_BATTERS,                                 /* (A blow at a door, each one, an actor's battering: wport.c's) */
    DE_DRAGS,                                     /* (A heavy thing shoved or dragged, its strain: the act table's drag,
                                                **   the character's, wdrag.c's, every actor's, 2026-11-23) */
    DE_CLOSES,                                 /* (From here on, the minds deaf to it (dq0d.c's hear: one range).
                                                **   Closed with the character, its attack begun, its first blow the next:
                                                **   the character's own first words the other way round, the user's
                                                **   "The bandit closes with you.", 2026-11-17) */
    DE_AIMS,                                    /* (Its shot at the character begun: "The bandit takes aim at you.", the
                                                **   character's "You take aim at ..." the other way round, 2026-11-18) */
    DE_CRY, DE_CRYCUT,                            /* (A cry of pain, hurt by the world (a fall, a trap: wstep.c's
                                                **   den_harm), and one cut short, dead of it: told only where it's
                                                **   heard, as any noise, the user's, 2026-11-23; the minds deaf to it,
                                                **   as to a blow) */
    DE_BACKS,                                   /* (A step out of an enemy's zone, its disengage (one16b's, every actor's:
                                                **   the character's I_DISENGAGE the other way round, "The bandit backs
                                                **   away from you.", fleeing "breaks away from"): told seen, its foe and
                                                **   its flight x[2]'s, DX_*; the minds deaf to it, its step heard) */
    DE_FIGHTS,
    DE_SEEM0, DE_SEEM1, DE_SEEM2, DE_SEEM3,     /* (Its attitude to the character shown, DE_SEEM0 + its AT_*: told seen, */
    DE_SEEM4, DE_SEEM5 };                       /*   "The bandit seems hostile now.": the minds' as one caught robbing it
                                                **   takes it to heart, one17b's; heard, nothing) */
                                                /* (DE_FIGHTS: an attack begun at another actor: seen, its close-in, "The bandit
                                                **   closes with the giant rat."; heard, at a bout's start alone, "You
                                                **   hear fighting ahead." (the user's, 2026-12-01: by the hearing rule,
                                                **   once a bout): its foe and DX_BOUT x[2]'s) */
#define DX_BOUT         0x02                    /* (E_DEN's x[2], DE_BACKS' and DE_FIGHTS': its seen bit 1, a bout begun, */
#define DX_FLEE         0x04                    /*   fleeing; its foe, 0 the character, else an actor's entry plus 1,
                                                **   times 16) */
                                                /* E_DEN's what: a step, a
                                                **   noise of its own (a squeak, a growl), the character sensed, lost
                                                **   (its senses' own); a successor rallying its fellows at its post
                                                **   (the denizens', a shout: told seen or heard, the UI's, 2026-10-30);
                                                **   a sleeper's snore, those on watch talking as they go, the alarm
                                                **   raised by one on its rounds finding a body (the day's, 2026-10-31:
                                                **   told seen or heard, as a rally); a pastime's sound, DE_PASTIME +
                                                **   its PT_* (dice rattling, a song: heard), a pastime let go as one
                                                **   rises to act, DE_UP + its PT_* (seen: "The bandit lets the dice
                                                **   fall."), leisure's, 2026-10-31; and an actor's act the character's
                                                **   same act is told by no event of the one set (its build, its lid's
                                                **   key and forcing, its search begun, a blow at a door, its drag: the
                                                **   character's told by its things' words or the work's beats; its
                                                **   close-in, aim, disengage and attack begun: the character's the UI's
                                                **   own first words; an attitude shown, a mind's).  An actor's act the
                                                **   character's is told by an event of the one set (a door, a
                                                **   portcullis, a window worked: E_PORTAL; a timed work begun: E_TASK
                                                **   TE_BEGUN; a dig: E_DIG) is told by that event, its den form
                                                **   (msgs.def's :den, E_DEN's witness frame: step 11's stage (c), one20f;
                                                **   the DE_* codes that numbered them, DE_DIG ... DE_DIGFOUND, gone) */
#define DEN_TOLD(k, o)  ((unsigned) (k) << 8 | (o)) /* (An actor's act told by its kind k's den form, its outcome o: the
                                                **   world's den_told's what (an E_DEN's DE_* alone, k none); k E_PORTAL,
                                                **   E_DIG, | DEN_W a window's shutters, or DEN_TASK | its long task's
                                                **   LT_* an E_TASK TE_BEGUN: the act table's told, its kind's byte) */
#define DEN_W           0x40                    /* (A window's shutters, not a door's: E_PORTAL:den's a 1) */
#define DEN_TASK        0x80
enum { NZ_WORK, NZ_BLOW, NZ_VOICE, NZ_KNOCK,    /* E_NOISE's b: work's (a dig's, a door forced ...), a blow at a thing
                                                **   (a battering's, each blow: the sound task's); a voice (words said,
                                                **   a yell, a speech: the sound task's none), a knock (I_NOISE's, 2026-11-10:
                                                **   a foe that hears either comes to look, the denizens' hear) */
    NZ_CLICK, NZ_BAR,                           /* (Quiet: a key turned, a lock picked; a bar lifted or set: heard close
                                                **   by, the sound task's *click and *bar, the minds' as any noise; the
                                                **   user's, 2026-11-17, "A key, a bar and a pick make quiet sounds") */
    NZ_DOOR };                                  /* (A door opened, shut, burst or held: the minds' to hear, as an
                                                **   actor's E_PORTAL:den ...; the sound task's none, E_PORTAL's its own:
                                                **   the act table's, dq0w/acts.txt, 2026-11-19) */
enum { SK_BEST, SK_PUNCH, SK_KICK, SK_HEAD };   /* A blow struck with (the world's fstrike): the best it holds (the
                                                **   best weapon in its hands, the referee's; else the fists: the UI's
                                                **   with nothing named, its hands empty), a fist, a foot, the head */
#define SK_OF(k)        ((unsigned char) ((k) + SK_HEAD))    /* (A kind, the catalogue's, as a striker: the thing named,
                                                **   or the one in its hands the UI chose, and no other: a weapon of the
                                                **   referee's as itself, anything else as the referee treats it; a
                                                **   soft thing one attempt, no harm, the world's: HOUSE.md's fights and
                                                **   portals, 2026-10-22.  Past the parts of it, so any kind fits,
                                                **   2026-11-03: not a flag and seven bits) */
#define SK_IS_KIND(s)   ((unsigned char) (s) > SK_HEAD)
#define SK_KIND(s)      ((unsigned char) ((s) - SK_HEAD))
#define SK_WITH         0x40                    /* (The long task's what, a battering's: its striker the thing named,
                                                **   the world's fstrike's kind, not a part of it times 16) */
#define FO_GONE         0xFF
#define FO_BLED         0xFE                    /* (E_FIGHT's x[1]: no blow, but the attacker dead of its bleeding) */
#define FO_BOUND        0xFD                    /*   (or its bleeding bound, the referee's: slice 4.3's) */
#define FO_HURT         0xFC                    /*   (or hurt by the world: a fall, a trap, its words the referee's
                                                **   harm's, the ring's third line; the step's, 2026-11-23) */
#define FO_DROWNED      0xFB                    /*   (or drowned: no words but its death's, step 7's, one15's) */
#define FO_POISONED     0xFA                    /*   (or dead of a toxin, the referee's bodies' time: one15b's) */
#define FO_CAUGHT       0xF9                    /*   (or a robber caught at it by its victim (wfight.c's s_den_rob, every
                                                **   robber's, one17b's): who the robber, def the victim; the victim's mind
                                                **   to take it to heart as a blow) */
#define FO_GIFT         0xF8                    /*   (or a gift taken or spurned (wfetch.c's gift, every giver's, one17c's):
                                                **   who the giver, def the receiver, x[3] the giver's grade, w1 the
                                                **   gift's band (its worth to the receiver, its food: E_FIGHT:gift's);
                                                **   no blow, nothing told: the receiver's mind's to take it to heart (the
                                                **   minds' fought) */
#define FO_BLEEDS       0xF6                    /*   (or an actor still bleeding, a minute gone (wtend.c's s_bled, one18b's):
                                                **   who and def the bleeder; its mind's to bind it or not (I_TEND)) */
#define FO_FED          0xF7                    /*   (none since one19's: an actor's meal or drink, its want the referee's,
                                                **   told it by the world's act, wfeed.c's; its mind reads it) */
#define FO_STARVED      0xF5                    /*   (or dead of want, hunger or thirst, the referee's bodies' time (one19's:
                                                **   every body's want the ruleset's): told as a death, as FO_POISONED; the
                                                **   lowest FO_*: below it a blow's O_*) */
#define FF_A_DOWN      0x01                    /* E_FIGHT's x[2]: the attacker knocked senseless, */
#define FF_A_DEAD       0x02                    /*   dead, */
#define FF_D_DOWN       0x04                    /*   the defender senseless, */
#define FF_D_DEAD       0x08                    /*   dead, */
#define FF_FLEES        0x10                    /*   a denizen in it fleeing now, */
#define FF_PRONE        0x20                    /*   one fallen (a stumble), */
#define FF_STOPPED      0x40                    /*   a strike stopped by armour (rs.h's AF_STOPPED, AF_STOPPED_D), */
#define FF_FUMBLE       0x80                    /*   a weapon fumbled */
#define I_JUMP          0x80
#define I_WELL          0x40                    /* (I_CLIMB's: a well named, down its shaft: wwell.c's, 2026-11-06) */
#define STEP_KEEP       0x100                   /* (I_STEP's: backing up, a step aside) */
#define E_OUT           0x4000                  /* (E_HARM's: knocked senseless a while) */
#define E_DEEP          0x1000                  /* (E_HARM's, a fall's: into deep water, shallow: 2026-11-06, a well's foot */
#define E_SHALLOW       0x2000                  /*   or any shaft's with water at it) */
#define E_CAUGHT        0x8000                  /*   (and a fall stopped, a hold grabbed) */
#define E_STOPPED       0x8000                  /*   (an HC_STRUCK's: the blows stopped, the striker too hurt) */
#define O_FELL          15                      /* (E_ARRIVE's link kind: fallen down a shaft, jumped; a kind of its
                                                **   own since the long slopes, 8 and 9, 2026-11-02) */
#define O_WELL          12                      /* (And a well's shaft climbed, down or up; fallen or jumped down it into */
#define O_WELL_FELL     13                      /*   its water: the user's "a real shaft", 2026-11-06; E_ARRIVE's w1 |
                                                **   E_MOUTH_LIT, down it, its mouth far above in a lit room) */
#define E_MOUTH_LIT     0x400

enum { A_WALKED, A_DOWN, A_UP, A_START, A_DIGGING, A_CROSSED, A_CLIMBING, A_CLIMBED, A_WENT_TO, A_RESUMED,
       A_STOPPED, A_STEPPED };                  /* E_ARRIVE's how (A_DIGGING, A_CLIMBING: the world's own, a spell
                                                **   of work, a round's climbing; A_STOPPED: on its way, at a trap;
                                                **   A_STEPPED: a small move, I_STEP's) */
enum { N_NO_EXIT, N_SHUT, N_NO_STAIRS, N_NO_DIG, N_CLOSED, N_DEN, N_DOOR };    /* E_NOWAY's why: no way that way, the way out
                                                **   shut, no stairs, nothing to dig there, the portcullis that way
                                                **   down, a denizen in the way (the actor times 256) */
enum { V_TURNED, V_LIT, V_DARK, V_STIR, V_FACING, V_SETOFF, V_LOOKED = 8, V_TRACED = 16 };   /* E_VIEW's why (V_STIR: a
                                                **   denizen come into sight, gone from it, or doing something else;
                                                **   V_FACING: a turn begun, its look to come, V_TURNED; V_LOOKED: a
                                                **   look one way's, I_LOOK's: 8, look.c's look (8); V_TRACED: the
                                                **   traces read, I_TRACE's, the UI bank's tread: look (16)) */
#define DN_HANDS        0x40                    /* (D_NO_TOOL's: a chisel and a hammer carried, not both in hand; */
#define DN_LIT          0x20                    /*   and a light in hand, to set down first) */
enum { D_BEGUN, D_GOOD, D_POOR, D_SLIP, D_THROUGH, D_SOLID, D_NO_TOOL, D_AGAIN, D_ROOF, D_FOUND, D_PORTAL, D_BETTER };  /* E_DIG's how (D_AGAIN: begun on
                                                **   a hole dug part way before, the world's DUG record's; D_ROOF:
                                                **   a spell gone badly in poor rock, the roof come down on the hole,
                                                **   two feet of it in the rock filled again: slice 4.10's) */
enum { TE_STOPPED, TE_HIT, TE_NEAR, TE_ASK_SEEN, TE_ASK_TIRED, TE_ON, TE_NOT, TE_IDLE, TE_CANT, TE_ASK_HEARD,
       TE_ENGAGED, TE_FAR, TE_AWAY, TE_ASK_HURT, TE_FIGHT, TE_NO_FOE, TE_BREAK, TE_FREE, TE_LOW, TE_OUT, TE_ROBBED,
       TE_BEGUN, TE_ASK_SHORT, TE_LEARNT, TE_THERE, TE_FORGOT, TE_UNSURE, TE_ASTRAY, TE_ELSEWHERE,
       TE_BODY,                                 /* (TE_BODY: what time did to its body, a venom's course, a wound
                                                **   healed, the bleeding: the referee's words, RS_DESCRIBE b 4's,
                                                **   slice 4.3's) */
       TE_NO_SHOT, TE_LOADED, TE_GATHERED, TE_READIED,
       TE_PACKED, TE_FUMBLE, TE_KINDLED,        /* (The reach's: a pack left off as it's stopped part way, b its kind,
                                                **   0x80 at its feet; a step's grope failed, the world's own, b its kind;
                                                **   a fire-maker's try's end, b 1 it caught) */
       TE_FETCHED,                              /* (An ally's fetching, a gift taken, slice 4.8's: b the actor plus 1, FT_*
                                                **   times 16; the thing's kind w1's high byte) */
       TE_ASKED,                                /* (The UI's request kept, its end come: w1's high byte its kind as asked, b its
                                                **   to's low byte, | IO_DONE a timed work's end; the UI asks it, IO_ASKED, and
                                                **   words what it did: main.c's s_kept_end, one2's) */
       TE_GIFT,                                 /* (The character's gift, the world's (one17c's): b the receiver plus 1,
                                                **   GF_* times 16; the thing's kind w1's high byte) */
       TE_FED,                                  /* (The character's meal, its drink refused, the world's (one18's): b
                                                **   FD_*) */
       TE_TENDED,                               /* (The character's wound bound, the world's (one18b's): b TD_*, its
                                                **   words the referee's, the UI bank's things_text) */
       TE_PRAYED };                             /* (The character's prayer's hour up, the world's (one20's): b 0 no deity,
                                                **   else 1-4 its Ritual test's grade, CF ... CS; the deity's name the UI
                                                **   bank's things_text) */
                                                /* (TE_GIFT's: b the receiver plus 1,
                                                **   GF_* times 16; the thing's kind w1's high byte) */
                                                /* (The missiles', slice 4.7's: no shot, b why, SH_*; a
                                                **   launcher loaded, b 1 if it was already; the missiles gathered, b how
                                                **   many; a launcher taken up to shoot, its kind times 256) */
                                                /* (The last five a journey's, I_TRAVEL's, slice 4.2's, b its place,
                                                **   | TRV_ON under way: there, or there already; the place or the way
                                                **   there not remembered, or no longer; its bearings lost, known, so
                                                **   it can't tell which way it lies; lost its way, forty legs gone,
                                                **   or no way on that it knows of; on another stratum) */
                                                /* E_TASK's: stopped as
                                                **   the player asked; stopped hard, by a wound or a blow (HOUSE.md:
                                                **   all wounds), by a hostile in sight within 30 feet; asking, soft
                                                **   (something new seen, tiring); carried on, the answer yes; not
                                                **   the task named (its kind the hub's pc_task's); no task to stop;
                                                **   one that can't be stopped now (a climb part way); asking, a
                                                **   sound heard (the UI's, I_ASK); stopped hard, come into an enemy's
                                                **   zone (HOUSE.md's engagement: b the enemy plus 1, | TE_STILL if it
                                                **   was engaged with it already, or a close-in refused, engaged); a
                                                **   close-in's target out of reach still (b it plus 1); an enemy
                                                **   newly engaged the quicker, backing away (b it plus 1: the engage
                                                **   initiative test's tactical advantage, a disengage); asking, a
                                                **   fight's, badly hurt (b its health, rs.h's H_*: "You're badly
                                                **   hurt.  Keep fighting?"); fighting on begun (b the foe plus 1, a
                                                **   hostile engaging it; | TE_STILL, turned to it, its target beaten;
                                                **   | TE_QUIET, begun by the player's blow, unworded); a fight's end,
                                                **   no foe left (b 1: in shock, in no state to fight); a disengage
                                                **   begun (b the foe plus 1; w's high byte 0 backing away, 1 a
                                                **   flight, 2 a run from one not engaging it); none (b 0 not
                                                **   engaged, 1 nothing near to flee, 2 no way back open); a light
                                                **   the character carries burning low, its last ten minutes (b its
                                                **   kind; slice 4.1's: told, no question); a light gone out, its
                                                **   fuel burnt (b its kind; w's high byte: TO_SEEN, one it sees lying
                                                **   there, TO_ANOTHER, another of its name burning still; its own,
                                                **   its only light, its long task stopped hard with it, | the task's
                                                **   kind: a climb's and a fight's go on); robbed as
                                                **   it lay helpless (I_ROB's: b the robber plus 1; told only if
                                                **   something was taken); a timed work begun, a battering (HOUSE.md's
                                                **   long tasks: its first words at once, its outcome as its time's
                                                **   done: the world's), b its what (the long task's: so b of a stop
                                                **   or a question of a task with one, TE_STOPPED ... TE_NEAR,
                                                **   TE_ASK_SEEN, TE_ASK_TIRED, TE_ASK_HEARD, TE_ASK_SHORT); asking,
                                                **   a battering's, a bare part's blow that would hurt it stopped
                                                **   short (once a door: "Keep at it?"); a skill opened as it's used
**   (the referee's: Drawing, by the first map drawn, slice 4.2's;
**   told, no question) */
#define TE_STILL        0x80
#define TO_ANOTHER      0x80                    /* (TE_OUT's w's high byte: another of its name lit still, */
#define TO_SEEN         0x40                    /*   one it sees lying there; the task's kind below them) */
#define TE_QUIET        0x40
enum { WB_QUIET, WB_TURN, WB_SIDE, WB_DOOR, WB_OPENS, WB_UP, WB_DOWN, WB_CROSS,     /* E_BEAT's: a quiet stretch
                                                **   (HOUSE.md: every 30 feet), the way turns, a side passage, a door
                                                **   passed, it opens out, it rises, it falls; a room crossed, as the
                                                **   walk leaves it (to a door, a passage's mouth: the user's); */
       WB_TELLS, WB_GIVES, WB_ON,                /*   a battering's as it goes (the user's, 2026-10-22): the first blow
                                                **   that marks it, the one that leaves it giving, every fourth blow
                                                **   else; */
       WB_FEEL, WB_FELT, WB_THING, WB_TRIP, WB_STUMBLE, WB_HIT, WB_OFF, WB_SHORT, WB_SIDES,     /* (The dark's, 2026-10-22:
                                                **   HOUSE.md's walking in the dark: a walk set out on, its heading
                                                **   times 256 and its gait faster than feeling its way times 4096 (0:
                                                **   feeling its way); what its hands met, FA_* times 256; its foot on a
                                                **   thing in its way, its kind times 256 (the catalogue's); fallen over
                                                **   it, stumbled over it and on; run into what's there, FA_* times
                                                **   256, its gait times 4096; gone over an edge, a drop's or a pit's
                                                **   (FA_*), the fall after; stopped short at it); */
       WB_SWAT,                                 /* (The world's: a blow at a denizen with a soft thing, one attempt, no
                                                **   harm, the actor plus 1 times 256, the thing the world's fstrike's:
                                                **   "You swat at the rat with the cloak, but it seems ineffectual.",
                                                **   the user's, 2026-10-22); */
       WB_SPENT,                                /* (The world's: a thing used up, its kind times 256, HOUSE.md's things
                                                **   used up: "Your charcoal is worn to nothing.", 2026-10-26); */
       WB_DROP, WB_PICKS, WB_DRAWS, WB_READIES, /* (The hands and limbs', slice 4.1b's, every actor's: b whose, 0 the
                                                **   character, else the actor plus 1: a thing let go of, fumbled, its
                                                **   kind times 256 (the catalogue's), told after the blow's words (in
                                                **   the denizens' ring, a fight's) or the harm's; a weapon a denizen
                                                **   let go of taken up again, its kind times 256; a denizen's weapon
                                                **   drawn (from its belt, its carrier: the outfits', 2026-10-27); a
                                                **   denizen's shield taken in hand from its back, its kind times 256
                                                **   (2026-10-29); */
       WB_RISEN, WB_NOT_UP, WB_FALLEN,          /*   got to its feet (the book's Rise), struggling and still down, fallen
                                                **   prone (a stumble failed, a leg giving way); */
       WB_LIMP, WB_HOP, WB_CRUTCH, WB_CRAWL, WB_STUCK, WB_NO_RUN,     /* the character's walk: limping, its legs
                                                **   hurt; hopping on its one good leg; walking with a crutch, its kind
                                                **   times 256; crawling; not able to move; no faster than a walk on
                                                **   one leg; */
       WB_POSED,                                /*   its body's position changed as it said, the position times 256,
                                                **   | 0x8000 there already: slice 4.6's); */
       WB_WATER, WB_SWIM, WB_UNDER, WB_DOUSED,  /* (The water's, slice 4.9's, the character's: come into
                                                **   it, its band times 256 (0 out of it, 1 a foot or two, 2 waist-deep, 3
                                                **   out of its depth), | 0x8000 running; swimming, | 0x100 well, | 0x200
                                                **   up again from under; gone under, | 0x100 drowned; its flames put out) */
       WB_BROKE,                                /* (A weapon or a shield broken, its kind times 256: every actor's, the book's) */
       WB_SEARCH,                               /* (A room searched whole, as it goes, 2026-11-02: RSW_* times 256,
                                                **   search.c's words: dq0w's wroom.inc) */
       WB_EATS, WB_HANDS, WB_THREW, WB_FELL,    /* (A denizen's: what it holds eaten, handed to its fellow, thrown to the
                                                **   character, falling short of it, its kind times 256: wtake.c's, 2026-11-04) */
       WB_DOUSE,                                /* (A light put out as one settles to rest, its kind times 256: every
                                                **   actor's, the user's, 2026-11-17, "A rest puts a burning light out
                                                **   first") */
       WB_DOUSE_NEAR,                           /* (One within its reach, not carried: the user's, 2026-11-18, L6) */
       WB_DOUSE_MORE,                           /* (Another of the kind before it, within its reach) */
       WB_SLIP, WB_BLAZE,                       /* (Lamp oil on the floor, the user's H15, 2026-11-21, every actor's:
                                                **   slipped in it and fallen; set alight, wpool.c's) */
       WB_STOWS, WB_PUTS, WB_TAKES, WB_DONS, WB_DOFFS, WB_HANDS_TO,     /* (A denizen's things, the character's own acts,
                                                **   wthings.c's (the one-path plan's stage 2, things and robbery,
                                                **   2026-11-23), seen: its thing put away; put in another (w2 that one's
                                                **   kind, | 0x100 on it); taken from another (w2 its kind); worn; taken
                                                **   off; handed to another (w2 that one plus 1): E_BEAT:things */
       WB_LIGHTS,                               /* (A light of its own lit by a denizen, its kind times 256: the one-path
                                                **   plan's lights, 2026-11-23, wlink.c's; "You light the torch." the
                                                **   character's own) */
       WB_TRAP,                                 /* (A trap an actor set off, seen: w1's high byte its outcome (TO_*)
                                                **   and its kind (TK_*) times 16; the step's, every actor's, 2026-11-23) */
       WB_HOLDS,                                /* (A denizen's thing taken in hand, the character's hold: one8's) */
       WB_FILLS,                              /* (A denizen's light filled, its kind times 256: "You fill the lantern ..."
                                                **   the character's own; one11's) */
       WB_FUMBLES,                              /* (A denizen engaged fumbling a weapon it draws or takes up (the book's
                                                **   grope, every actor's: HOUSE.md's, one16b's), its kind times 256:
                                                **   "You fumble for the sword." the character's own) */
       WB_TOSSES,                               /* (A denizen's thing thrown at a square not the character's, its kind times
                                                **   256: the throw at a square every actor's, one17's; WB_THREW, WB_FELL
                                                **   at the character's) */
       WB_ROBS,                                 /* (An actor robbing another, seen (one17's: the robbery every pair's, the
                                                **   world's to judge): gone through its things, its victim plus 1 times
                                                **   256, | 0x1000 a filch, its purse: E_BEAT:rob; caught at it, told as a
                                                **   blow, FO_CAUGHT, one17b's) */
       WB_DRINKS,                               /* (A denizen's drink, seen (one18's: every eater's, wfeed.c's; WB_EATS its
                                                **   meal): "You drink your fill." the character's own) */
       WB_SURFACE };                            /* (The water's: a dive's minute up, striking out for the surface, its b 1;
                                                **   0 come up already, treading water: the world's, one20's) */
enum { RSW_BEGUN, RSW_GOES_ON, RSW_ALREADY, RSW_WALL, RSW_CORNER, RSW_MIDDLE, RSW_ROUND, RSW_END, RSW_FLOOR, RSW_DONE,
       RSW_THING };                             /* (WB_SEARCH's what: b 1 by touch; it begun, gone on with, done before;
                                                **   along a wall, round a corner, the floor inside, a room of one stop;
                                                **   a thing's time up, w2 its item, the UI to ask the things; the block's,
                                                **   w2, x[0..1] its middle; it done; a thing begun, w2 its kind, RC_*
                                                **   times 16 with it) */
enum { RC_PLAIN, RC_HEAP, RC_HOLDS, RC_BODY };  /* (What a thing is, to a search: nothing in it, looked over; things hidden
                                                **   in it, a kind that isn't a container or a surface with a size it
                                                **   hides, its cap_bulk; a container; a body) */
#define IOS_THING       0x200                   /* (IO_SEARCH's to, a room searched whole's, | SF_TOUCH: a thing's item, what
                                                **   came of going through it, its things found; */
#define IOS_FLOOR       0x100                   /*   the things hidden about square x, y) */
enum { FA_NONE, FA_WALL, FA_DOOR, FA_BARS, FA_DROP, FA_RISE, FA_PIT, FA_TRAP };   /* (What stops a walk, met: the world's
                                                **   ahead, in the dark, or a straight walk's end; FA_TRAP, one it knows
                                                **   of, across's) */
#define LEDGE_MET       120                     /* (E_LEDGE's w1, as a signed byte, past it: what a straight walk came
                                                **   to, FA_* (2026-11-02); a ledge's feet at most it) */
enum { WS_AHEAD, WS_LEFT, WS_RIGHT };           /* E_BEAT's side (or a turn's way) */
enum { K_BEGUN, K_ON, K_BACK, K_FELL, K_UP, K_DOWN, K_JUMPED, K_NOHOLD, K_HELD, K_SLID };    /* E_CLIMB's how: begun, on, slipped
                                                **   back, fallen, up, down; jumped down (a ledge, a shaft); no hold
                                                **   found yet (at its foot: nothing to slip back, nor to fall); its
                                                **   grip kept, struck or hurt part way (HOUSE.md: holding on); slid back
                                                **   to a pit's floor, the climb ended (D13's, slice 4.4's) */
enum { PA_OPEN, PA_CLOSE, PA_UNLOCK, PA_FORCE, PA_SEARCH,     /* I_PORTAL's: what's done (a door's opened, ... */
       PA_RAISE, PA_LOWER, PA_BREAK, PA_THROUGH, PA_DISARM,    /*   a portcullis raised, a window's glass broken,
                                                **   climbed through, a trap disarmed: one in reach, or the door's; */
       PA_LIFT,                                 /*   a door's bar lifted out, a window's pane or its bent bars; */
       PA_EXAMINE,                              /*   looked at closely: the UI's own (the hub's wreq, WQ_EXAMINE:
                                                **   its record copied into the hub's pview); */
       PA_BAR, PA_BEND,                         /*   a door barred again (a bar carried, or in reach, set in its
                                                **   brackets); bars bent (a portcullis's; a window's, forced); */
       PA_LOCK,                                 /*   a thing's lock locked (IO_SHUT's); */
       PA_CHECK,                                /*   a door gone over for traps, its own (2026-10-22: a search's test,
                                                **   10 seconds); */
       PA_PICK,                                 /*   a lock picked, no key tried (a door's, a thing's: "pick the lock",
                                                **   the user's, 2026-11-17; PA_UNLOCK its key first, if one fits); */
       PA_SLAM };                               /*   a door slammed: shut, louder (the character's "slam the door", a
                                                **   denizen's as it flees: the one-path plan's stage 2, closures,
                                                **   2026-11-21) */
enum { WQ_SAVE, WQ_EXAMINE, WQ_START, WQ_SET }; /* The hub's wreq's kinds */
#define WY_NO_INIT      0x100                   /* (WQ_START's y: dq0 -I, the tests', no engage initiative test nor
                                                **   a grope's test while engaged: their fights' dice as they were) */
#define WY_NO_BEAR      0x200                   /* (And dq0 -N, the tests': the character's bearings never tested, as
                                                **   one that knows north's: their compass words where they went) */
enum { WS_PACE, WS_STANCE, WS_PAUSE, WS_AUTO }; /* WQ_SET's what: the character's pace (x, GA_*: 0xFF as it is; |
                                                **   GA_SAID, said outright) and its watchfulness (y, WA_*); its stance
                                                **   (x, rs.h's D_*); the game paused (x 1) or going on (x 0) */
#define GA_SAID         0x80                    /* (A pace said outright, faster than feeling the way: a jog, a run, a
                                                **   sprint, "walk quickly"; said in the dark, the walk goes at it there,
                                                **   its dangers, 2026-10-22) */
#define GA_CRAWL        0x40                    /* (And the way its legs go said: crawling, "crawl", prone or on one leg; */
#define GA_HOP          0x20                    /*   hopping, "hop"; neither, the best it can: slice 4.1b's) */
enum { PW_ANY, PW_DOOR, PW_WINDOW };            /* I_PORTAL's b: a door or a portcullis, a window or a slit */
enum { SF_ABOUT, SF_NEAR, SF_WALL, SF_FLOOR, SF_FOR, SF_ON, SF_ROOM };   /* (PA_SEARCH's b, 2026-10-22: the search's form,
                                                **   HOUSE.md's searching: about it, as far as it sees; within reach, nearby; a
                                                **   wall's, the heading it's on times 16; the floor nearby; for a
                                                **   thing (the things' IO_SEEK's name, the time to find it I_PORTAL's
                                                **   w1); on or in a thing (IO_SEEK's): the world's, | SF_TOUCH in the
                                                **   dark, by touch) */
#define SF_TOUCH        0x08
#define SF_TRAPS        0x10                    /* (SF_ON's: for traps, said: a thing's traps told) */
#define SF_KNOCK        0x80                    /* (SF_WALL's, | the heading times 16: knocked along, by ear, P_NOTICE_SOUND,
                                                **   its hidden doors alone: a knock, 2026-11-10) */
enum { PO_NONE, PO_OPENED, PO_CLOSED, PO_IS_OPEN, PO_IS_SHUT, PO_LOCKED, PO_BARRED, PO_UNBARRED, PO_PICKED,
       PO_NOT_PICKED, PO_NO_PICKS, PO_NO_LOCK, PO_FORCED, PO_HELD, PO_FOUND, PO_NOTHING,   /* E_PORTAL's (a door's, */
       PO_RAISED, PO_HEAVED, PO_LOWERED, PO_IS_UP, PO_IS_DOWN, PO_NO_WINCH, PO_TOO_HEAVY, PO_NOT_PORTC,   /* a
                                                **   portcullis's: by its winch, by hand; */
       PO_NO_SHUTTERS, PO_BENT, PO_BARS_HOLD, PO_SHATTERED, PO_SMASHED, PO_NOTHING_THERE, PO_IN_WAY, PO_SLIT,
       PO_CLIMBED, PO_NO_CLIMB, PO_SLIPPED, PO_NOT_WINDOW,  /*   a window's: its bars bent, its glass broken, its
                                                **   shutters smashed, climbed through; */
       PO_TRAPPED, PO_FOUND_TRAP,               /*   a known trap on a door; a search's traps, told as found; */
       PO_BROKE_DOWN, PO_GIVING, PO_HOLDING, PO_NO_MARK,   /*   blows at it: it gives way, it's giving, it holds
                                                **   (marked), they make no mark; */
       PO_WRECKED, PO_LIFTED, PO_BAR_FAR, PO_NO_BAR, PO_SET_FAST, PO_PANE_OUT, PO_BARS_OUT, PO_BARS_BROKEN,
                                                /*   broken down: it won't shut; a bar lifted out, one on the far
                                                **   side, none to lift; bars set fast; a pane worked out, bent bars
                                                **   lifted out, bars broken out; */
       PO_REBARRED, PO_NO_BRACKETS, PO_IS_BARRED, PO_SHUT_FIRST, PO_BURST, PO_NO_BAR_HELD, PO_BAR_SHORT,
                                                /*   a bar set in its brackets again, none this side, barred already,
                                                **   open, burst open once (it won't bar), no bar to hand, one too
                                                **   short to span it; */
       PO_GAP, PO_JAMMED,                       /*   a portcullis's bars broken through, its bars forced apart (it
                                                **   won't move); */
       PO_SOFT,
       PO_KEYED, PO_KEY_LOCKED, PO_NO_KEY, PO_IS_LOCKED,   /* (A door's key, every actor's, Phase 3C's: unlocked
                                                **   with its key, locked with it, no key that fits (a lock), locked
                                                **   already) */
       PO_BLOCKED,                              /* (A heavy thing stands against it, beside it on its way through: it
                                                **   won't open, every actor's; the verbs plan's B4, wdrag.c's braced) */
       PO_SLAMMED };                            /* (Slammed shut, every actor's: PA_SLAM's, 2026-11-21) */                               /*   a blow at it with a soft thing, one attempt, no harm (the thing
                                                **   the world's fstrike's, the user's, 2026-10-22) */
#define PO_SHOWS        0x80                    /* (E_PORTAL's w1, an opening's: what it shows beyond told with it, as
                                                **   the look after it found it, 2026-10-22: a what, WB_*, | 4 lit; b
                                                **   the room's kind; w2 how far it's seen, squares: the world's
                                                **   revealed) */
enum { TO_SPRUNG, TO_DODGED, TO_RESISTED, TO_CHOKED, TO_OPENED, TO_NOTICED, TO_FOUND, TO_DISARMED, TO_NOT_YET,
       TO_FUMBLED, TO_CANT, TO_PIT, TO_NONE, TO_ASSESSED, TO_PUZZLED, TO_CLEAN, TO_KNOWN };   /* (TO_CLEAN, TO_KNOWN:
                                                **   PA_CHECK's, 2026-10-22: none found on the door, one known of) */  /* E_TRAP's: set off, dodged, its gas resisted or choked on, a pit's
                                                **   cover fallen in (no one on it); noticed in passing, found by a
                                                **   search; disarmed, not yet, set off disarming it, no means to
                                                **   (magic), a pit (gone round, not disarmed), none in reach */

/* The requests between the tasks: one protocol.  Each request is in bank 0, its owner's slot (the referee's slots,
** the maker's mreq, the world's ireq and stock, the senses' look, the denizens' sway and dsave, the maker's mapq),
** and begins with the same header (struct rqh: level.h's RQH).  The asker writes the request, then hub_post: from
** (itself), its seq, state REQ_POSTED, and the owner's doorbell rung; then hub_wait: asleep on its own doorbell
** (never spinning) till the reply's there (a ring for something else, taken meanwhile, rung again once it's there).
** The owner, rung, answers what's posted (hub_posted), then hub_reply: REQ_DONE, and the asker's doorbell rung.  The
** asker takes the reply and sets REQ_FREE.  A task that asks on another's behalf, in its slot, while that one waits
** (the maker in the world's referee slot, the world's things in the UI's) is the one rung */
#define REQ_FREE        0
#define REQ_POSTED      1
#define REQ_DONE        2
struct rqh {
    RQH;
};

/* The command parser's request (dq0c, games/dq0c: assembly, its offsets the build's from these, hubgen.js's):
** the UI's.  Its text is in CMD_BANK at $8000 (len bytes, a 0 after): a line to match (CQ_MATCH), the world's words
** (CQ_WORLD: three lists, each 0-ended: the words the world names things by, the names given, the deities'), or
** nothing (CQ_NONE: the round trip alone, timed).  The reply's res: 1 the line parses, 0 it doesn't, -1 too long
** or nesting too deep; 0 for the others.  A line's reply has the command it makes too: its struct cmd (below,
** CMD_SIZE bytes) in CMD_BANK at $8000 + CQ_CMD, made as the character faces face (its ways as it faces kept so:
** CQ_REL | n, the UI's to make the compass's as the command's carried out; but one with a way by the compass, made by
** face) */
enum { CQ_NONE, CQ_MATCH, CQ_WORLD };
#define CQ_WORDS        1024                    /* The world's words' text, at most (dq0c keeps that much) */
#define CQ_CMD          0x1000                  /* (Past the text) */
#define CMD_SIZE        63
#define CQ_REL          0x10                    /* A way as the character faces (CQ_REL | 0 ahead, 2 its right ...) */
struct cq {
    RQH;                                        /* (kind: CQ_*) */
    unsigned char   bank;                       /* CMD_BANK (the UI's, as it makes the hub: dq0c finds it here) */
    unsigned        len;                        /* The text's bytes */
    signed char     res;                        /* The reply's */
    unsigned char   face;                       /* A line's: the way the character faces (H_N ... H_NW) */
};

/* A command: what an actor means to do, one structure whoever's it is (a line the player typed, the command
** parser's: dq0c, by the verbs, commands.verbs; a denizen's mind's), for the world to apply to what it names, the same
** way for every actor: an action (actions.h's VB_*, the catalogue's: commands.actions) and its roles.  A thing a role
** names is said as the player said it (its word, its kind, which of several, where it lies) and found among those
** the actor perceives as the command's carried out (the UI's, for the character).  The parser fills it by the roles the
** grammar's derivation gives a line's words (2026-11-17, phase B: commands.ebnf's <name:role>, dq0c's cmdmatch.s's
** cm_roles): the thing; the other thing, its preposition with it (where it's put, what it's taken from, given to); what
** it's done with (the other, PR_WITH); the hand; a place on the body (the other, CF_WORN); a list's later thing (the
** other, CF_LIST); quoted words' place.  Each thing named by its last word and the one before it ("the iron key":
** "iron key"), a part of the place by its kind (its word the one before it: "the far side": "far") */
struct cthing {
    unsigned char   kind;                       /* OB_* (dq0.h's): a part of the place (a door, the stairs ...);
                                                **   OB_NONE: a thing, by its word */
    unsigned char   sel;                        /* SL_*: which of several (SL_THE: none said) */
    unsigned char   n;                          /*   (SL_NTH's: the second 2) */
    unsigned char   lies;                       /* The way it lies, if that's said ("the door to my left": CQ_REL | 6;
                                                **   0xFF: none) */
    unsigned        x, y;                       /* Its square, once it's found (0, 0: not yet) */
    char            word[16];                   /* Its word as typed ("sword"; "#12", a thing named: names.c's), or
                                                **   "" */
};
enum { SL_THE, SL_ANY, SL_IT, SL_ALL, SL_CLOSEST, SL_LARGEST, SL_SMALLEST, SL_LEAD, SL_NTH, SL_ME,
    SL_OTHER, SL_LIT, SL_UNLIT, SL_OPEN, SL_SHUT, SL_EMPTY,
    SL_NEW = 28, SL_SPENT = 31, SL_FULL = 47 };  /* (SL_SPENT, "the spent torch": a light or a fuel burnt out; SL_FULL,
                                                **   "the full sack": SL_EMPTY's low bits, the n 1, 2; 2026-11-06) */                              /* (SL_NEW, "a new torch", "a fresh torch", "another torch" (the user's,
                                                **   2026-11-02): not in a hand, not burning: the world's, its low bits
                                                **   SL_UNLIT, the request's n 1) */
                                                /* (Which: the one there is, or the one meant; any one; it, the last
                                                **   thing named; all of them; the closest, the largest, the smallest,
                                                **   the one in the lead; the nth; the character; the other, one not
                                                **   the one named first; by its state, lit, not lit, open, closed,
                                                **   with nothing in it: the things', the world's to choose) */
enum { DF_NONE, DF_PLACE, DF_LAST, DF_NEAR, DF_FRONT, DF_TARGET, DF_HAND };   /* The thing a verb takes when none's
                                                **   said (commands.verbs' unsaid): none (it must be said), where the
                                                **   character is, the last thing named, that or else what's near
                                                **   (which, asked), what's in front, the target (else the nearest
                                                **   foe), what's in hand */
enum { LT_NONE, LT_WALK, LT_CLIMB, LT_DIG, LT_SEARCH, LT_WAIT, LT_SLEEP, LT_TALK, LT_BATTER, LT_FIGHT,  /* A long
                                                **   task's kind (a verb's: commands.verbs' task); LT_FIGHT fighting
                                                **   on, the world's (HOUSE.md's); */
       LT_TRAVEL,                               /*   a journey to a place named, a leg at a time (I_TRAVEL's: each leg
                                                **   a walk, slice 4.2's); */
       LT_STUDY, LT_DISARM, LT_PICK, LT_FORCE, LT_HEAVE, LT_BEND, LT_WIND, LT_PRISE, LT_TRACK, LT_SNIFF, LT_FILL,
       LT_HIDE, LT_TIE, LT_TEND,                /* (LT_TIE: a rope tied off and let down, 2026-11-04; LT_TEND: first aid, a wound treated, the UI's timed work: slice
                                                **   4.3's) */
       LT_KEY,                                  /* (A door's key turned, got out by a tool's steps first, 2026-11-04) */
       LT_DIP };                                /* (A torch dipped: LT_FILL a lantern's, each its own words, 2026-11-06) */
                                                /*   the timed work (HOUSE.md's long tasks, the user's, 2026-10-22:
                                                **   its first words at once, its outcome as its time's done, decided
                                                **   then): a trap's mechanism made out, a trap disarmed, a lock
                                                **   picked, a door forced (or a chest, a window's shutters), a
                                                **   portcullis heaved up, bars bent, a winch wound, a window's pane
                                                **   worked free, a track read, a smell, a light filled, a thing
                                                **   hidden; a window climbed through LT_CLIMB's (no stopping it part
                                                **   way) */
enum { SV_OFF = 0x20, SV_OFFDOWN, SV_ON, SV_LETBURN, SV_LAYLIT, SV_LAYLIT2, SV_DOWN2, SV_DIP,
       SV_IN, SV_OPEN, SV_GETOUT, SV_LETFALL, SV_PUTAWAY, SV_BLOWOUT, SV_BLOWDARK, SV_LIGHT,
       SV_SETDOWN, SV_TAKEUP, SV_HONE, SV_KINDLE, SV_SHEATHE, SV_SLING, SV_SCONCE, SV_INPACK,
       SV_INPACK2, SV_LEAVE, SV_KEEP };                  /* A step of a long task (the world's step planner, things.h's struct
                                                **   step: the reach's, HOUSE.md's, each its own time): its words, in a long
                                                **   task's kind's place (E_TASK's TE_BEGUN, I_WAIT's task: LT_STEP set, the
                                                **   verb the low 5 bits): a pack on the back taken off, into a hand or set
                                                **   at its feet, put back on; a light let fall burning, laid down lit (the
                                                **   other hand's too), the other of two alike set down, a torch dipped;
                                                **   a container's level reached into, held open, a thing got out; let
                                                **   fall, put away, blown out (to the dark), lit from another, set down,
                                                **   taken up, sharpened, a spark struck, sheathed, slung, set in a
                                                **   sconce, put in the pack (too); a light left behind (the hands' rule's,
                                                **   a walk begun, no hand free for it: 2026-11-17).  Those before SV_IN
                                                **   are never told apart by what they're like ("the spent torch": main.c's
                                                **   reach_said) */
#define LT_STEP         0x20                    /* (A long task's kind past LT_DIP: a step, SV_*) */
enum { SM_NEW = 0x40, SM_OLD = 0x80, SM_OTHER = 0xC0 };   /* (A step's words' word, | SV_*: "the new torch", "the old", "the
                                                **   other" (of two alike); its words' alone: the long task's kind, I_WAIT's,
                                                **   the verb, as E_TASK's light form has 6 bits of it) */
#define SM_ALL          0xC0
#define SV_AT_START(k)  (((k) & ~SM_ALL) == SV_DIP || ((k) & ~SM_ALL) == SV_HONE || ((k) & ~SM_ALL) == SV_KINDLE || \
                         ((k) & ~SM_ALL) == SV_BLOWDARK)   /* (A step's words told as it begins: a work set to ("You set
                                                **   to dipping the torch.", "You strike a spark."), a question; the rest
                                                **   as it's done, its change made (part reach_do's RO_END): a stop part way
                                                **   leaves it undone and untold, the game telling nothing that didn't
                                                **   happen, reach1's, 2026-11-20) */
#define MN_CAREFUL      0x01                    /* (struct cmd's manner: carefully, slowly, quickly, quietly, hard, */
#define MN_SLOW         0x02                    /*   gently, firmly) */
#define MN_QUICK        0x04
#define MN_QUIET        0x08
#define MN_HARD         0x10
#define MN_GENTLE       0x20
#define MN_FIRM         0x40
#define CF_NOVERB       0x01                    /* (struct cmd's flags: no verb said: a way, or a thing, alone; */
#define CF_HALF         0x02                    /*   a half turn, "turn half left": an eighth; */
#define CF_UNSAID       0x04                    /*   its thing not said: its verb's (dflt) to fill; */
#define CF_STRANGE      0x08                    /*   no verb, and the line's first word one the game doesn't know:
                                                **   "bribe the goblin", a verb it hasn't; */
#define CF_ASKED        0x10                    /*   the UI's: a blow's question put, its command kept, not carried
                                                **   out now: choose.c's; */
#define CF_WORN         0x20                    /*   the other a place on the body: "on my left hand" (its word "left
                                                **   hand"), worn.c's to make one of, or not; */
#define CF_LIST         0x40                    /*   the other a list's later thing: "attack the rat and the goblin") */
enum { HN_NONE, HN_LEFT, HN_RIGHT, HN_BOTH, HN_OTHER, HN_OFF, HN_MAIN };   /* (The hand said: struct cmd's hand, "in my
                                                **   left hand" ... "in my main hand") */
struct cmd {
    unsigned char   action;                     /* VB_* */
    unsigned char   actor;                      /* Whose: 0 the character, an actor's entry plus 1 */
    unsigned char   flags;                      /* CF_* */
    unsigned char   dir;                        /* A way: a heading (level.h's H_*), GO_UP, GO_DOWN, CQ_REL | n; 0xFF */
    unsigned char   how;                        /* HOW_* (dq0.h's): up to the thing, through it */
    unsigned char   prep;                       /* PR_* (dq0.h's): the other thing's part (in it, on it, from it,
                                                **   with it, at it, to it) */
    unsigned char   aux;                        /* The verb's own (commands.verbs' aux): the things' request it is
                                                **   (IO_*), a door's work (PA_*), the denizens' sway (SW_*), what a
                                                **   blow strikes with (SK_*), a stance (D_*) */
    unsigned char   manner;                     /* MN_*: how (the adverbs said: "carefully", "hard") */
    unsigned char   order;                      /* An ally's request (OR_*: the first said) */
    unsigned char   dflt;                       /* DF_*: the thing its verb takes unsaid */
    unsigned char   skill;                      /* The skill it tests (rs.h's P_* plus 1; 0 none) */
    unsigned char   task;                       /* LT_*: a long task's kind */
    unsigned char   n;                          /* A number said ("move south 4 squares"; "1", a choice) */
    struct cthing   obj, other;                 /* The thing it's done to, and the other */
    unsigned char   hand;                       /* The hand said (HN_*: "take the torch in my left hand"), 0 none */
    unsigned char   quote;                      /* Quoted words said: their first letter's place in the line, + 1; 0 none */
};
typedef char cmd_fits[sizeof (struct cmd) == CMD_SIZE ? 1 : -1];   /* (dq0c's, games/dq0c/cmdmean.s's CM_*) */

/* A referee slot: a request (rs.h's RS_*) and its reply, and the reply's words.  Slot 0 is the world's (its
** requests change things), slot 1 the UI's; the denizens' task's its own (dslot: DSLOT, DTEXT of its text) */
#define REQ_TEXT        1024
struct req {
    RQH;                                        /* (kind: RS_*) */
    unsigned char   actor, other;               /* Who asks about whom */
    signed char     steps;                      /* The circumstances (rs.h's steps): + better, - worse */
    unsigned char   a, b, c;
    unsigned        w1, w2;
    unsigned char   x[32];                      /* By kind: a reply's effects (rs.h's), a summary ... */
    signed char     grade;                      /* The reply's: G_BADLY ... G_WELL */
    unsigned char   result;
    char            text[REQ_TEXT];             /* A request's path, or a reply's words (lines, a 0 at the end) */
};
enum { SLOT_WORLD, SLOT_UI, NSLOTS };

/* The referee's keyed dice's keeping (dice.inc's, phase C, dice2, 2026-11-24): the moment the counts are for (its low
** 16 bits), each tag's count of requests at it (n: no two requests one roll), the lanes as the game's seed and dice
** offset leave them (base: 0 not yet), and own: 1 a test's own stream (RS_DICE's
** seed, t_rules), no keys; 2 the last request rigged (below) */
struct dkey {
    unsigned        t;
    unsigned char   base[4];
    unsigned char   n[8];
    unsigned char   own;
};

/* A test's rigged dice (phase C, dice2, 2026-11-24: the referee's, set by a test's scene, tests/lib/dq0.js's sc.rig; a
** referee that has them: dq0harn, ../dq0/dice.inc's): a request that matches an entry has its first dice show the
** entry's faces, the rest falling as its key has them.  The first entry that matches has it: its kind (rs.h's RS_*: 0
** the table's end), its a (a test's purpose, a blow's aim: RIG_ANY any), its actor (0 the character, an actor's entry
** plus 1: RIG_ANY any), while its uses last (RIG_ANY every time; used, the referee's count, 0 as the test sets it),
** its faces (0 none more; none at all, the dice as they fall: an entry that keeps a request from those after it).
** In no game but a test's */
#define RIG_N           7
#define RIG_FACES       5                       /* (A blow's two tests, its impact, its place, then the shock's) */
#define RIG_ANY         0xFF
#define RIG_WORLD       0xFE                    /* (An entry's kind: the world's own rolls, dq0w/wdice.c's wroll: a its WD_*'s top
                                                **   four bits, its faces the rolls' values plus 1, every time) */
struct rig_e {
    unsigned char   kind, a, actor, uses, used;
    unsigned char   face[RIG_FACES];
};
struct rig {
    struct rig_e    e[RIG_N];
};

/* An actor: a denizen near the character, a mind and a body; and the character, actor 0, whose body is a struct actor
** too, the first in the hub's table of bodies (bodies[], by who: ONE-PATH.md's stage 1), its mind the UI's (the
** player's).  A denizen's mind is the denizens' task's (dq0d: its records
** its own, in its own banks): it decides what the actor means to do, and says so (its intents, the hub's di: hub.h's
** the denizens' intents).  Its body is the world's, as the character's is: the world carries out its intents by the
** character's rules (a square at a time, its time added to ready; a blow, the referee asked), keeps the character
** out of its way, adds it to what the character perceives, tells what it does (the denizens' events), and bumps
** den_seq as it changes what the character may see of them.  At the turns pace the world moves the clock on through
** what the character does a slice at a time (TURN_SLICE tenths), and gives the denizens their turn (the hub's
** den_go, rung) at each, and at the same clock after work of its own (events told: the character arrived, its work
** done); they act only then, and say when they've done (I_DONE), the world carrying out their intents meanwhile and
** going on once it's in: the same game whatever the tasks' timing */
#define NACTORS         8
#define TURN_SLICE      100
#define ST_HID(s)       ((s) >> 1)              /* (An actor's state's hiding: 0 not hidden; else 1 + its cover's steps) */
struct actor {
    /* Its body (the world's) */
    volatile unsigned char state;               /* 1: a body in the dungeon (from the denizens' I_ENTER till it's
                                                **   gone: I_LEAVE, or dead); 0 none; | its hiding times 2 (ST_HID:
                                                **   HOUSE.md's hiding oneself, every body's, the character's too: step
                                                **   12's, one21; the senses leave one not 1 out of what the character
                                                **   sees) */
    unsigned char   sn, face;
    unsigned long   ready;                      /* When it can act again */
    unsigned char   step;                       /* Tenths of a second to walk a square (a hurried step half that) */
    unsigned char   pos;                        /* Its body's position (POS_*: standing, prone ...) */
    unsigned char   gait;                       /* The pace it goes at (rs.h's GA_*: a walk, till their paces come) */
    unsigned char   move;                       /* How its legs move it (rs.h's C_MOVE bits, the referee's, down 12: 1
                                                **   lame, half its pace; 2 crawling or hopping, a third; 4 stuck: slice
                                                **   4.1b's) */
#define BM_NOT_UP       0x80                    /* (Its move's: down, a failed try to rise told: not again till it
                                                **   rises, falls or is wounded, the world's wfight.c, 2026-11-02) */
#define BM_WET          0x08                    /* (Its move's: in water as it last stepped, the world's (part water's): its
                                                **   water's time the more at its next step too, out of it, one13's) */
#define BM_AIR          0x10                    /* (Its move's: in bad air as it last stepped, the world's (its water's
                                                **   record's air, part water's): every body's, the minds' to leave it,
                                                **   step 12's; never the dead's, who don't breathe: the world's
                                                **   breathes (), part water's) */
    unsigned char   arm;                        /* Its weapon let fall, its kind (0 none), */
    unsigned        dropped;                    /*   and where it lies (an item: to take up again; | DR_OWN, its own,
                                                **   the outfits' gear, not a thing made as it fell) */
#define DR_OWN          0x8000
    unsigned        x, y;                       /* (These, its doing and its name as struct sight's den: copied whole) */
    unsigned char   doing;                      /* What it's doing (DO_*: watching, coming, keeping off: it senses the
                                                **   character); DO_DOWN as it lies senseless, every body's (the
                                                **   character's, actor 0's, that or DO_ROAM alone, its mind the
                                                **   player's: knocked out by a blow or a harm, the world's, till it
                                                **   comes round and is free; no intent of the UI's taken meanwhile but
                                                **   the quit, and the UI takes no line, 2026-11-13, the user's; step
                                                **   12's, one21) */
    /* Its mind (the denizens') */
    char            name[12];                   /* ("": the entry free) */
    unsigned char   den;                        /* Its record (the denizens' task's) */
    unsigned char   attitude;                   /* Its attitude to the character (AT_*, its record's: the denizens'
                                                **   task's; a hostile one fights it) */
    unsigned char   faction;                    /* Its faction (the denizens' task's: kinds.txt's, the theme's) */
    unsigned char   foe;                        /* Its foe among the actors: the one it's fighting (the minds' target),
                                                **   else one of a faction hostile to its own, met (near, sensed): it
                                                **   plus 1, or 0 (till they fight, they keep off one another); its
                                                **   engagement's, the world's zones (one16b's) */
    unsigned char   kind;                       /* Its kind (kinds.txt's, by number: the sounds' table's, SND_AT) */
    unsigned char   remains;                    /* What it leaves dead (items.h's KI_BODY, KI_BONES) */
    unsigned char   timid;                      /* 1: a shy kind (the referee's: shaken, it flees); | RS_KILLER, a killer
                                                **   (the referee's: it finishes one senseless; kinds.txt's ways k) */
    unsigned        did;                        /* Its denizen's number (the denizens' record's id: its things',
                                                **   items.h's IW_DEN, the outfits' denizens' gear, 2026-10-27; 0
                                                **   none; a beast's | DID_BEAST), */
#define DID_BEAST       0x8000                  /* (A beast's did: its own, as the folk's, the things it takes up its
                                                **   own, its mouth full with one, 2026-11-24; but no outfit made, its
                                                **   lair's home not read in for it: the code review's finding 1, all
                                                **   beasts' did 0, one beast's things every beast's.  Neither it nor
                                                **   folk: the dead, who don't breathe, the world's breathes ()) */
    unsigned        hx, hy;                     /*   its lair's home square, where its things are filed (the store's
                                                **   chunk there kept while it's an actor: ipage.c's), */
    unsigned char   hsn;                        /*   on this stratum */
    unsigned char   body;                       /* Its body (BD_*, its kind's: kinds.txt's): how it gets up, fails to,
                                                **   and falls, worded (the UI's) */
    /* Its heart (the denizens': HOUSE.md's morale, the field and the bonds, the user's, 2026-10-29) */
    signed char     heart;                      /* Its morale's steps as last reckoned (the field about it and its
                                                **   bonds to its leaders: as it engages, and as one near it falls):
                                                **   the world's blow carries it to the referee (RS_ATTACK's x[0]), its
                                                **   courage tested with it as it's wounded */
    unsigned char   lead;                       /* Its influence skill (the referee's summary's lead) */
    unsigned char   power;                      /* How mighty (the referee's summary's power: a foe's fearsomeness) */
    unsigned char   mood;                       /* How it's doing, as its fellows see it (AM_*) */
    unsigned char   serve;                      /* Its record's (the truth while it's an actor): the weeks it had served
                                                **   its leaders as the game began (a leader's, it had led), */
    unsigned char   contact;                    /*   and how much it's been with them, 0-255 (its bonds' growth) */
    unsigned char   bonds;                      /* Its bonds to its leaders as last reckoned (points: the denizens', to
                                                **   see; 2026-10-30) */
};
#define TW_ARMS         0x01                    /* (A denizen's I_TAKE's a, what it wants, Phase 3C's one path: a weapon
                                                **   in hand, it having none; */
#define TW_FOOD         0x02                    /*   food, hungry; */
#define TW_LOOT         0x04                    /*   coins, jewels, a robber's: the world's to choose the first lying in
                                                **   its reach by the take rule, wfetch.c's; none, the nearest within
                                                **   four squares told its mind in the hub's dig_t, TW_SEEN | its
                                                **   offsets, dx + 8 and dy + 8 times 16: only what it senses, seen by
                                                **   light or its darkvision, a line clear between, or underfoot, not
                                                **   hidden, the user's, 2026-11-17) */
#define TW_SEARCH       0x08                    /* (And its own search first, a robber's where it last sensed the
                                                **   character: a minute's, its reach, what's hidden there found by its
                                                **   sheet, wtake.c's) */
#define TW_ARMOUR       0x10                    /* (Armour better than it wears, folk's: a kind it doesn't wear, worth
                                                **   more than the best it does, the world's to judge; its mind's I_DON
                                                **   0 to wear it after, 2026-11-23) */
#define TW_SEEN         0xFE00
#define TW_GOT          0xFC00                  /* (The hub's dig_t: it's taken up a thing it wanted that isn't a
                                                **   weapon (armour, loot, food), the world's: its mind's to see to it
                                                **   (I_DON 0, a robber's I_STOW 0) at its next look, 2026-11-23) */
#define TW_CAUGHT       0xFB00                  /* (The hub's dig_t: caught at a filch, the world's (one17's: the contest
                                                **   the world's): its mind's to know, nothing taken, its foe awake) */
#define TW_ATE          0xFD00                  /* (The hub's dig_t: it's eaten what it held, the world's: its mind's to
                                                **   know, and clear by an I_TAKE of no wants) */
#define TG_GO           0x02                    /* (I_TEND's w1: the character's begun, its plan the world's already (IO_TREAT's); */
#define TG_END          0x04                    /*   its end, the world's own: its time up) */
enum { TD_BEGUN, TD_DONE, TD_WORDS, TD_SHOCK, TD_FAR, TD_NEAR, TD_HANDS };  /* (A tend's: E_TASK TE_TENDED's b, IO_TREAT's
                                                **   reply x: its first words, its end's (the referee's, the UI bank's
                                                **   things_text), refused by them; in shock, the patient not beside it,
                                                **   won't let it near, no hands for it) */
#define FD_VESSEL       0x80                    /* (I_DRINK's b: from water it carries, not where it stands or a well) */
enum { FD_NOFOOD, FD_NODRINK };                /* (The character's eating and drinking refused, the world's (one18's):
                                                **   E_TASK TE_FED's b, nothing to eat, nothing to drink; a meal and a
                                                **   drink told as every eater's, E_BEAT WB_EATS and WB_DRINKS) */
#define MEAL_RATION     3                       /* (A ration's meals, every eater's: a meal a third of one, the character's
                                                **   measure (HOUSE.md's); a lot's first ration begun its fuel, the meals
                                                **   eaten of it) */
#define PN_ARMS         1                       /* (I_PASS's t: what a fellow beside it needs handed it, a weapon (it has
                                                **   none), */
#define PN_LIGHT        2                       /*   a light (none of its own); 0 food: the world's to choose a spare of
                                                **   its own, the minds' to see the need: 2026-11-23) */
enum { FT_TOOK, FT_GAVE, FT_GONE, FT_HEAVY, FT_HANDS, FT_FEET, FT_GOT, FT_FAR,
       FT_STOLEN, FT_BARE, FT_ATE, FT_FULL,
       FT_ROBS, FT_ROBFAR, FT_AWAKE };          /* (The character's robbery, the world's (one17b's): begun, its victim
                                                **   gone through (thing RB_PURSE: a filch, its purse); refused, out of
                                                **   reach; awake and free.  E_TASK TE_FETCHED's b's high
                                                **   bits: taken up, handed over, gone from where it lay, too heavy
                                                **   for it, its hands full, set down at the character's feet (its own
                                                **   hands full), a gift taken, no way to it; taken from it by the
                                                **   character's robbery, nothing to be had (wfight.c's s_den_rob); the character's
                                                **   hands full and no room, a thing handed it refused, one9's) */
enum { GF_OFFER, GF_FAR, GF_DOWN, GF_NOHEED, GF_NOUSE, GF_SPURNS };   /* (The character's gift, the world's (one17c's):
                                                **   E_TASK TE_GIFT's b's high bits: offered; refused, the receiver out of
                                                **   reach, senseless, mindless, a beast offered what isn't food; spurned,
                                                **   the giver's test failed badly (an insult): not taken) */
#define GW_SWAY         0x07                    /* (The hub's gwel: each actor's welcome to a gift, its mind's (one17c's,
                                                **   the gift's test the world's): its kind's sway plus 4 (steps, -4 to
                                                **   +2), GW_MINDLESS mindless (nothing sways it: no gift taken); */
#define GW_MINDLESS     0x07
#define GW_MEANS        0x38                    /*   its means' band times 8, kinds.txt's standing (0-4), GW_BEAST a beast
                                                **   (the giver's Animalcraft, food alone welcome; its means the least); */
#define GW_BEAST        0x28
#define GW_HUNGRY       0x40                    /*   hungry (food the more welcome, 2 steps), */
#define GW_VERY         0x80                    /*   very hungry (4) */
#define GW_HUNGER       0xC0
#define AM_HURT         0x01                    /* (An actor's mood: wounded, */
#define AM_BERSERK      0x02                    /*   berserk, its courage's test's; */
#define AM_LEADS        0x04                    /*   a successor at its leader's post: succession's, 2026-10-30; */
#define AM_STEADY       0x08                    /*   steady: its heart whole, its courage never tested (a scene's
                                                **   setting, a test's: the fights' kin that stands, 2026-10-30); */
#define AM_DRUNK        0x10                    /*   in drink, from its leisure's cups a while (its blows two steps
                                                **   worse, struck at two easier: the world's, 2026-10-31); */
#define AM_FOE          0x40                    /*   fighting another actor, not the character: its target an
                                                **   actor's (the minds' md.target, one16's), the look's "fighting." */
#define AM_STALKS       0x20                    /*   a hunter by smell: it stalks what it comes at (at a walk: wbody.c's) */
#define AM_HUNTS        0x80                    /*   a beast hungry, hunting (its prey its target, its kill finished,
                                                **   a killer or not; meat where it lies eaten: the minds', one19b's, B9) */
enum { BD_TWO, BD_FOUR, BD_SERPENT, BD_MANY, BD_WINGS, BD_NONE, NBODIES };
enum { AT_HOSTILE, AT_UNFRIENDLY, AT_WARY, AT_INDIFFERENT, AT_FRIENDLY, AT_ALLIED };   /* An attitude, the worst
                                                **   first (DENIZENS.md): attacks on sight; threatens, keeps off;
                                                **   watches, won't help; minds its own business; talks, helps; comes
                                                **   with the character, takes its requests */

/* The character's way with a denizen (the UI asks the denizens' task: the hub's sway, REQ_*, its doorbell; the
** denizens' task finds the one meant, among those the character sees, by its name or its kind's, and asks the
** referee in the UI's slot, lent it while the UI waits): words to sway it (the referee's test, by the kind's mind:
** an animal's by P_ANIMALS alone; words want a tongue in common), a request to an ally, a name given to one, a
** look at how it seems, a blow (a stand-in for the fights) */
enum { SW_LOOK, SW_TALK, SW_PERSUADE, SW_DECEIVE, SW_THREATEN, SW_CALM, SW_BEFRIEND,
       SW_WAKE, SW_TAUNT,                       /* (2026-11-09, the plan for the verbs not done yet, batch B3's: a
                                                **   sleeper woken, its attitude deciding what follows; one goaded from
                                                **   its post, a contest of Rhetoric, hostile if it works.  Till then
                                                **   the denizens' SR_CANT; dq0d.c's cap[] by them) */
       SW_ATTACK, SW_ORDER, SW_NAME,           /* (A gift the giver's deed since one17c's: its intent, I_GIVE,
                                                **   judged by the world, wfetch.c's gift; SW_GIVE, the minds' sway, before) */
       SW_BUY, SW_SELL, SW_PRICE, SW_OFFER, SW_HAGGLE,  /* (The market, 2026-11-02: a thing bought from one, sold to
                                                **   one, its price asked, what it would give, haggled over (order 1:
                                                **   the character's, sold); the goods the sway's item, its worth ix
                                                **   (farthings, its condition's), its count iy; the coins, each side's
                                                **   pennies, coin and its, their counts ncoin and nits; the reply's ix
                                                **   the price, pennies) */
       SW_ENTERTAIN };                         /* (One entertained: sung to, played or danced for, the referee's
                                                **   performing skill by the order: PF_*) */
                                                /* (The character's robbery and filch the world's since one17b's: its
                                                **   intent, I_ROB, judged by wfight.c's s_den_rob, every robber's;
                                                **   commands.verbs' rob and filch, aux AX_ROB, AX_FILCH) */
#define AX_ROB          0x40                    /* (commands.verbs' rob's aux: H_SWAY's, hdens.c's rob_go; */
#define AX_FILCH        0x41                    /*   filch's, its coins alone) */
enum { PF_ANY, PF_SING, PF_PLAY, PF_DANCE };    /* (SW_ENTERTAIN's order: the best of them, or the one said) */
enum { OR_NONE, OR_FOLLOW, OR_WAIT, OR_HOME, OR_FETCH, OR_OPEN, OR_CLOSE, OR_UNLOCK,
       OR_LOCK, OR_BAR, OR_UNBAR, OR_FORCE, OR_PICK };   /* An ally's request (SW_ORDER's): follow the character, wait
                                                **   where it is, go back to its own
                                                **   ways, fetch a thing; a door opened, shut, unlocked (its square ix,
                                                **   iy: 2026-11-02, the minds' I_PORTAL); locked, barred, its bar
                                                **   lifted out, forced, its lock picked (a door's, a window's, a
                                                **   portcullis's: the character's own acts, the one-path plan's stage
                                                **   2, closures, 2026-11-21) */
enum { SR_OK, SR_NONE, SR_FAR, SR_TONGUE, SR_BEAST, SR_MINDLESS, SR_AS_FAR, SR_NOT_ALLY, SR_CANT, SR_DOWN,
       SR_WONT, SR_NO_GOODS, SR_POOR, SR_BROKE, SR_SPURNED };   /* (The market's, 2026-11-02: it won't trade with the
                                                **   character, it has no such thing to sell, the character hasn't
                                                **   the money, it hasn't, it takes offence at the haggling) */
                                                /* A sway's result: done (a test's: grade, was, now), none such in
                                                **   sight, too far (an animal's out of reach), no tongue in common,
                                                **   an animal (words don't reach it), mindless, as far as that way
                                                **   goes, not an ally, it can't (yet), senseless (it hears nothing) */
struct sway {
    RQH;                                        /* (kind: SW_*) */
    char            word[16];                   /* The one meant (a name, a kind's word; "": the nearest, or every
                                                **   ally, an order's) */
    unsigned char   prep;                       /* (The command's: struct cmd's prep, other's word, order) */
    char            word2[16];                  /* A name given; a thing to fetch */
    unsigned char   order;                      /* OR_* (SW_ORDER's) */
    unsigned char   result;                     /* (The reply's:) SR_* */
    signed char     grade;                      /*   the referee's (G_*: 0, no test) */
    unsigned char   was, now;                   /*   its attitude before and after (AT_*) */
    unsigned char   beast;                      /*   its mind: 1 an animal */
    char            name[12];                   /*   its name (an ally's own, capitalised; else its kind's) */
    unsigned        t;                          /*   the tenths it took the character */
    unsigned        item, ix, iy;               /* (The UI's: a thing to fetch, its item and where it lies; a gift's
                                                **   worth in farthings, ix, and 1 if it's food, iy; slice 4.8's) */
    unsigned char   actor;                      /* (The reply's: the actor it was, plus 1; the market's request: the
                                                **   one the goods were found on, plus 1; another's, the one a
                                                **   capital named, plus 1, | SWA_MEANT: the UI's den_meant) */
};
#define SWA_MEANT       0x80
#define SWO_ALL         0x80                    /* (sw.order's, 2026-11-10: to all in earshot, one test: SW_PERSUADE a
                                                **   speech (orate, P_ORATE), SW_DECEIVE dead or asleep feigned to every foe
                                                **   that senses it (pretend, P_ACT); the reply's ix those swayed or fooled,
                                                **   iy those it reached, word2 a speech's tongue) */
#define SW_COIN(s)      (((unsigned*) (s)->word2)[0])   /* (The market's, in word2, its words the UI's own: the */
#define SW_ITS(s)       (((unsigned*) (s)->word2)[1])   /*   character's pennies and the actor's, their counts: */
#define SW_NCOIN(s)     ((s)->word2[4])                 /*   2026-11-02, the denizens' main RAM's room) */
#define SW_NITS(s)      ((s)->word2[5])
#define SW_FCOIN(s)     (((unsigned*) (s)->word2)[3])   /* (And their farthings, a price under a penny's: 2026-11-03) */
#define SW_FITS(s)      (((unsigned*) (s)->word2)[4])
#define SW_NFCOIN(s)    ((s)->word2[10])
#define SW_NFITS(s)     ((s)->word2[11])
#define SW_FARTHINGS    0x8000                  /* (sw.ix's reply: the price in farthings, not pennies) */

#define IQ_SIZE         16                      /* The UI's intents */
#define DI_SIZE         8                       /* The denizens' (their actors': hub.h's struct actor) */
#define EQ_SIZE         128                     /* The world's events (each reader its own place) */

struct hub {                                    /* Bank 0, at $8000 */
    unsigned        magic;
    unsigned char   version;
    unsigned char   seg;
    unsigned char   sem[NTASKS];                /* Each task's doorbell */
    unsigned char   task[NTASKS];               /* Each task's number (0: none) */
    unsigned char   beat[NTASKS];               /* Each task's heartbeat: bumped as it works */
    struct cq       cq;                         /* The command parser's request (dq0c's) */
    /* The clock (the world's: tick, then now, then tick again, so a reader sees it whole: hub_now) */
    volatile unsigned char tick;
    volatile unsigned long now;
    unsigned        round;                      /* The ruleset's round, tenths of a second */
    unsigned        tpr;                        /* Real ticks a round, at the pace (0: turns; and while a long wait
                                                **   or a sleep runs as the turns pace does, the world's wait_pace) */
    volatile unsigned char paused, hold, quit;  /* Paused (Escape: the UI's request, WQ_SET), held (a question), ending
                                                **   (the UI's I_QUIT): the world's */
    unsigned char   pace;
    unsigned char   test_start;                 /* (dq0 -T: the character begins at a way down, for the tests; 2,
                                                **   -T twice: by the theme's first piece on the top stratum) */
    unsigned char   resume;                     /* A game carried on from its save (the world restores, not begins) */
    char            savedir[39];                /* The dungeon's folder in the save's (dq0 -d: life.h's), or "" (none) */
    unsigned char   dice;                       /* (dq0 -R n, the tests': the dice's own offset, the game's seed's the
                                                **   same: every task's streams mixed with it, the dungeon not) */
    unsigned long   seed;
    char            pcstatus[16];               /* The character's state, the referee's words ("UP 3") */
                                                /* (Where it is, the way it faces, when it can act again: its body's,
                                                **   actor 0's, the bodies' below: pc_stratum, pc_x ... their old names) */
    char            pc_lamp[14];                /* The brightest light the character carries, named (its reach the
                                                **   world's alight[0]; its minutes left pc_fuel: the status line's) */
    struct rs_summary pcsum;                    /* The character's summary (the referee's: its senses ...) */
    /* A look about asked of the senses (dq0p: the world asks, as the character's moved, turned, lit a light; kind
    ** LK_*): the squares it sees marked, what it perceives recorded in the senses' bank's sight, the denizens it sees
    ** with it (the world's bodies, the senses deciding which are seen); the senses' memory theirs to keep (the
    ** squares seen, a room come into, R_VISITED: DUNGEON.md's perception as layers) */
    struct {
        RQH;
        unsigned char first;                    /* The first time there (| LF_ARRIVE: come into a room, the senses
                                                **   to say if it's the first time, by their memory; the reply's) */
        unsigned char ch;                       /* (The reply's: 1 a denizen come into sight, gone, doing otherwise) */
        unsigned    wx, wy;                     /* A walk's start (the squares walked felt, remembered: LK_LOOK's), */
        unsigned char wd, wn;                   /*   its first way (DIR_*) and its squares (0: none) */
    }               look;
    /* The map: the UI asks the maker, which draws its window round the character into the UI bank's map (each row a
    ** line, 0-ended) */
    struct rqh      mapq;
    /* The dungeon (world.h): the maker's requests (the strata's records and the cache's table the world bank's) */
    struct mreq     mreq[NASK];
    /* The things (items.h: the item store, the world's alone): a request of them (the UI's: what's carried, a thing
    ** handled ...), their words for the UI (what's carried); and a chunk's things put down (the senses' request, as a
    ** look comes to one the maker's stocked and the world hasn't yet: the world bank's stock) */
    struct ireq     ireq;                       /* (Their words the UI bank's things_text) */
    struct rqh      stock;
    struct portal   pview;                      /* A portal looked at closely (PA_EXAMINE's: the world's record of
                                                **   it, but bar: 1 the character's on its bar's side) */
    /* The change records' lock (a semaphore: the world writes them, the maker reads them: world.h's), and a request
    ** to the world (the UI's: WQ_*): the game kept (WQ_SAVE: the change records, and the world's own, world.dat,
    ** written to the save folder); a portal looked at closely (WQ_EXAMINE: x, y its square on the character's stratum,
    ** its record into pview; res 1 if there's none there); the game begun (WQ_START, before the UI's things: x the
    ** ruleset's round, y the pace, | WY_NO_INIT dq0 -I's, a and b a new game's pace and watchfulness, the
    ** character's file's: the world sets the clock's, and a game carried on, the hub's resume, is the save's
    ** world.dat's); the character's state or the game's set (WQ_SET: a what, WS_*, x and y its values) */
    unsigned char   change_lock;
    struct {
        RQH;
        unsigned    x, y;
        unsigned char res;
        unsigned char a, b;
    }               wreq;
    char            dig_name[8];                /* A dig's tool named (its key, "-" a thing that's no tool; "": the best
                                                **   to hand), the world's from dig_kind as the dig begins, */
    char            dig_better[8];              /*   a better one to hand than that (told once: 2026-11-03), */
    unsigned char   dig_kind;                   /*   and the kind named, the UI's ("with the knife": 0 none) */
    char            dig_tool[4][8];             /* A dig's spells' tools, the referee's choices (their keys), in turn */
    unsigned char   dig_wear[4];                /*   and the wear each spell did (E_DIG's b, which: the world runs on */
                                                /*   ahead of the UI's reading of its events, the turns pace) */
    /* The UI's intents to the world */
    volatile unsigned char iq_head, iq_tail;    /* Written at head (the UI), read at tail (the world) */
    struct msg      iq[IQ_SIZE];
    /* The world's events, to everyone: each reader keeps its own place */
    volatile unsigned eq_head;                  /* Events written so far (the world's) */
    struct msg      eq[EQ_SIZE];
    /* The referee's slots: the world's, the UI's, and the denizens' task's (a short one: DTEXT of its text) */
    struct req      slot[NSLOTS];
    unsigned char   dslot[sizeof (struct req) - REQ_TEXT + DTEXT];
    /* The bodies (ONE-PATH.md's stage 1, the user's choice of 2026-11-17: the character actor 0): every actor's body
    ** in one table by who, as the intents, the events and the referee's requests name an actor (0 the character, a
    ** denizen's entry plus 1), the world's; the character's mind the UI's (the player's), the denizens' near it their
    ** task's (their records its own, in its own banks); and a save asked of the denizens' task (its records written
    ** to the save folder's dens.dat) */
    union {
        struct actor bodies[1 + NACTORS];       /* Every body, by who: bodies[0] the character's, bodies[k + 1] actor[k] */
        struct {
            struct actor pc;                    /* Actor 0, the character's body: its stratum, square, facing, when it
                                                **   can act again, its position and its pace (the world's); state 1
                                                **   from the game's start, | its hiding (ST_HID, every body's: step
                                                **   12's, one21); not kept yet, the rest (built/2026-11-17-actor0.md).
                                                **   Every task reads it by its body's
                                                **   names, HUB->pc.x ... (its old ones, pc_x, pc_y, pc_stratum,
                                                **   pc_face, pc_ready, pc_pos and gait, laid over its fields, gone:
                                                **   step 11's (d), one20f) */
            struct actor actor[NACTORS];        /* The denizens near the character (their bodies the world's, their
                                                **   minds their task's): actor[k] is bodies[k + 1] */
        };
    };
    struct rqh      dsave;
    volatile unsigned char den_seq;             /* Bumped as the world changes what the character may see of the
                                                **   actors */
    volatile unsigned pc_tx, pc_ty;             /* Where the character's move ends (the world's: no denizen goes
                                                **   there, nor onto the character) */
    /* The denizens' events (E_DEN, E_FIGHT: what their bodies do), to everyone: the world writes them in their own
    ** bank (DEN_BANK), each reader keeps its own place, as in the world's; nobody waits for them, and each perceives
    ** them or not by its own senses (DENIZENS.md) */
    volatile unsigned dq_head;                  /* Events written so far (the world's) */
    /* The theme's puzzle (theme.h: the theme in THEME_BANK): the way out opened (the world's, as it judges a command
    ** of the puzzle's by the theme's rules: items.h's IO_PUZZLE) */
    volatile unsigned char way_open;
    struct sway     sway;                       /* The character's way with a denizen (the UI's request) */
    /* The character's pace and watchfulness (DUNGEON.md: moving; the world's, set as the player says, the UI's request
    ** WQ_SET, and kept with the game, world.dat; the referee's to word, RS_DESCRIBE b 3), the pace it's going at now
    ** (the world's: as a move starts, till it's there and has looked about), and its body's position (the world's, as
    ** the referee says it's fallen, or got up: POS_*).  Its pace (gait, rs.h's GA_*) and its position (pc_pos) are its
    ** body's, actor 0's, the bodies' above */
    unsigned char   watch;                      /* WA_* */
    unsigned char   pc_lump;                    /* (dq0 -J, the tests': the reach in one lump, no steps, things.c's part reach_steps, PL_*) */
    unsigned        rs_out[2], rs_home[2], rs_place;   /* (The tools a use got out, the world's, part reach_more's, each where it came from, 0 anywhere;
                                                **   the place a thing's being put away in: A25's, 2026-11-03) */
    unsigned char   rs_nout;
    unsigned char   ropes;                      /* (Ropes in place in the dungeon, the world's: 0, none looked for as a climb starts:
                                                **   wrope.c's, kept with the game) */
    unsigned char   rope_in;                    /* (The last two overlays read from their file, dq0w.rop: the world's, as a climb, a dig
                                                **   or a rope's first wanted them: wrope.c's, the start's time, 2026-11-04) */
    const char*     ldir;                       /* (The game's lib folder, the world's argument: its own memory) */
    unsigned char   rlo, rhi;                   /* (The climb's rope's help: the feet above the foot it runs between; rhi 0, none:
                                                **   dq0w.c's part climb_on) */
    volatile unsigned char pc_going;            /* The pace it's going at plus 1 (0: not moving), | GOING_DARK: by
                                                **   feel; not moving, GOING_BOLD, a pace said outright in the dark */
    /* (A fight's choices, every body's, are its intent's (step 12's, one21e): the character's blow posted, its aim, what
    ** it strikes with, its hand and its stance the world's (dq0w.c's pfoe, paim, pstrike, pshand, pstance, from its
    ** I_ATTACK, I_CLOSE and I_PORTAL and the UI's WQ_SET), an actor's its intent's and its arm; each side's told the
    ** referee in its blow's request, RS_ATTACK's strike, hand and stance, rs.h's) */
    /* The character's bearings (slice 4.2's: DUNGEON.md's bearings underground): the north it believes in against the
    ** true one, the world's to keep from the referee's tests (P_BEARING) and a landmark's setting it right; every
    ** task that works the place uses the true facing, the UI's words, the parser's compass and the map the believed */
    unsigned char   pc_skew;                    /* Eighths of a turn: its believed heading the true one plus this, & 7
                                                **   (0 for one that knows north: the referee's summary's northsense) */
    unsigned char   pc_lost;                    /*   and 1 if it knows it's lost its bearings ("facing NE?"): right after
                                                **   pc_skew, task.c's o_facing_words reads the two at once */
    unsigned char   pc_sides;                   /* A dark walk's: what its hands found at its last step, left and right
                                                **   (2 bits each, 0 nothing, 1 a wall, 2 a shut door) and its heading (bits
                                                **   4-6): E_BEAT's WB_SIDES as they change (2026-11-02) */
    /* The character's time of day believed (DUNGEON.md's the time of day believed; the user's, 2026-10-31: "Timekeeping
    ** should also be a fuzzy thing, unless there is some place where you can actually see outside"): the hour it
    ** believes it is against the true one (the world's clock and the hour the game began), the world's to keep from the
    ** referee's tests (rs.h's TIME_STEPS) as the hours go by awake, a sleep, a black-out, and from the clues (its light's burning,
    ** its hunger, the sky seen); kept with the game (world.dat).  The UI's words of the time, and its waits "until
    ** dawn", go by it; the clock, the denizens' days and what happens, by the true one */
    struct tbelief {
        int         skew;                       /* Minutes: the hour it believes it is the true one plus this (-720 on,
                                                **   under 720) */
        unsigned    unc;                        /*   and how far off it knows it may be, either way (0: it knows;
                                                **   TB_LOST or more: it has no idea) */
        unsigned long due;                      /* The clock (tenths) of its next reckoning (the world's part time_believed: an hour
                                                **   on, five minutes where the sky may be seen, a minute while it's gone;
                                                **   or at once, the burning's burn_ask: a light's change, a wait begun
                                                **   or ended, a black-out, another stratum, the way out opened) */
        unsigned    at;                         /* The clock's minute it was last reckoned at (0: not yet, a new game) */
        unsigned    gone;                       /* The clock's minute it fell asleep or senseless at (0: awake) */
        unsigned    mins;                       /* Minutes awake since its last hour's test */
        unsigned    hours;                      /* Hours since it last knew the time (the drift's growth) */
        unsigned    lfuel;                      /* Its light's minutes left as its belief was set by it (TB_NONE: no
                                                **   light of its own burning down), the clock's minute then, */
        unsigned    lat;
        int         lskew;                      /*   and its belief then */
        unsigned    lunc;
        unsigned    ahung;                      /* Its hunger as its belief was set by its meal (TB_NONE: none yet), */
        int         askew;                      /*   and its belief then */
        unsigned    aunc;
        unsigned    hung;                       /* Its hunger as last reckoned (a meal seen as it falls) */
        unsigned char hour0;                    /* The hour of the day the game began (the environment's dq0hour, else
                                                **   dusk, as dq0d's; 0x80 and more, the denizens' no day: dusk) */
        unsigned char sky;                      /* A sky in sight by a test's poke (SKY_*; 0: the world's own look) */
        unsigned char skysn;                    /* The stratum the sky may be seen from (0xFF none): the character's */
        unsigned char told;                     /* The sky's phase last told (SKP_*: 0, none in sight) */
        unsigned char watched;                  /* Minutes it's watched the sky (in sight through a wait) */
        unsigned char how;                      /* What last clouded it (TG_*: TG_HOURS the hours, or a fix since) */
        unsigned char sun;                      /* The daylight's reach now, squares (0 night; 2 dawn, dusk; 4 day: the
                                                **   lamps' at the skylights, the windows and the shafts, the senses',
                                                **   as the true clock has it: part time_believed's, at the parts' edges) */
        unsigned char nsky;                     /* The sky's openings near it, as it last moved (part item_pages's: the emitters */
        unsigned    skx[SKY_LAMPS], sky_[SKY_LAMPS];    /*   of the daylight falling in: their squares, the senses' lamps) */
        unsigned char nigh;                     /* The sky's opening it's come by since the last reckoning, SKS_*, as a
                                                **   move ended or a look went by it (0 none; part item_pages's) */
    } tb;
    /* The denizens' intents to the world (their actors' bodies': hub.h's the denizens' intents), a ring: written at
    ** di_head (the denizens' task: a full one waited on), read at di_tail as each is carried out (the world: it rings
    ** the denizens as it has) */
    volatile unsigned char di_head, di_tail;
    struct msg      di[DI_SIZE];
    volatile unsigned char den_go;              /* The denizens' turn, at the turns pace (the world's: bumped as it
                                                **   gives them one, a slice's or its own work's) */
    /* An actor's senses (DUNGEON.md's perception as layers: the senses answer for every actor; the denizens ask, for
    ** their minds, as one decides): whether it senses the character, seen by the light layer (the character lit,
    ** by its own light or where it stands: the kind's sight, else its darkvision, the less as its eyes are still
    ** used to more light than is there, its eyes' adapting the senses' to keep at the kind's rate; a line clear),
    ** heard (as it works, within the kind's hearing); and how far it may move with the answer standing (a far one's:
    ** the coarse answer, no line cast) */
    struct {
        RQH;
        unsigned char who;                      /* The actor (its entry) */
        unsigned char sight, dark, hear, eyes;  /* Its kind's (kinds.txt's): squares it sees the character lit, and
                                                **   unlit; it hears it; its eyes' adapting to the dark (tenths to a
                                                **   16th of a level darker; 0: at once) */
        unsigned char nose;                     /*   and how far it smells it in still air (squares: its kind's nose
                                                **   over 3, slice 4.1's, and the character's stay's points, TR_MORE's;
                                                **   the air layer's to carry further downwind) */
        unsigned char noise;                    /*   a noise of the character's (the world's E_NOISE: its loudness,
                                                **   1-9), heard or not (SN_HEARD alone); 0: the character as it is,
                                                **   its own noise (pc_noise) as it's busy (slice 4.5's) */
        unsigned char res;                      /* (The reply's) SN_* */
        unsigned char slack;                    /* (The reply's) squares it may go, the answer standing (0: none) */
        unsigned char cost;                     /* (The reply's) how far a sound goes from the character to it, the
                                                **   sound layer's (round corners, a shut door DOOR_SND squares more;
                                                **   0xFF past it) */
    }               dsense;
    volatile unsigned char ui_cmd;              /* The UI's: a line taken and its command in hand (its words not yet
                                                **   all out): the senses' look gives way to it a while (dq0prompt:
                                                **   the UI answering at once, the world's answers its) */
    volatile unsigned char ui_keys;             /* The UI's: a line being typed, from its first key (odd, each line's
                                                **   own: a hold begun again as it changes, a line typed again after the
                                                **   last let go though the gap went unseen, 2026-11-06), or entered, not taken up
                                                **   yet, 2, or held for the character, 4 (else its Enter's ui_cmd: the turns pace's turn
                                                **   held for a line being typed alone, dq0w.c's turn_held, one1's): the world's long jobs hold back, ui_long's, a typist's own
                                                **   time and so no answer's first letter behind one (2026-11-04); the
                                                **   denizens' intents, the minds' deciding and the senses' answers to
                                                **   them too, three seconds at most while the keys go on (2026-11-06) */
    volatile unsigned ui_kt;                    /* The UI's: since when ui_keys is what it is, in ticks (said before
                                                **   it): the work held from there whichever task it's come to (the
                                                **   one give-way, gw.s: GW_KEYS), not each task its own three seconds from when it
                                                **   looks, a mind's and then the senses' for it (2026-12-24) */
    unsigned char   starting;                   /* The game's still starting (the UI's, till the world's first look):
                                                **   nothing yet to hear, the sound's naps the longer: the start's
                                                **   time, 2026-11-03 */
    volatile unsigned char ui_giving;           /* The UI's: a line's command being given, its intents not all sent
                                                **   (from the line taken till its command's done: a throw's taking
                                                **   in hand, then the throw).  At the turns pace the world gives no
                                                **   turn and moves its clock on meanwhile, nor with an intent in its
                                                **   ring: so the game turns on its commands, not on how the tasks'
                                                **   timing falls between a command's intents (2026-10-31) */
    volatile unsigned char ui_eq, ui_dq;        /* The UI's: the world's events and the denizens' it's told and done what
                                                **   it does about (their counts' low bytes, as a pass of its loop ends: a
                                                **   question asked of a sound heard, senselessness waited out).  At the
                                                **   turns pace the world waits for them, the clock and the character's next
                                                **   step alike: so what the UI does about them falls at the same moment
                                                **   of the game whatever the tasks' timing (2026-11-04, the life soak's) */
    volatile unsigned char w_hush;              /* The world's: the news it's held a turn of the character's long task
                                                **   for, counted (dq0w.c's turn_held: the turns pace's, Ti4) */
    volatile unsigned char ui_hush;             /* The UI's: the last w_hush it has seen a quiet after (TURN_QUIET ticks
                                                **   from its words' being out on the console to a look at its keys, none
                                                **   on the line, or a line held for the character, 4; every event the
                                                **   world posted read, ui_eq and ui_dq: hush.s's t_hush).
                                                **   The world holds the turn till it's w_hush: a line whose first key
                                                **   came in the quiet is on the line at that look, whenever the UI looked,
                                                **   and taken at the turn after those words (hold's, 2026-12-14) */
    volatile unsigned char w_line;              /* The world's: at the turns pace, the line's keys (ui_keys, odd) as the
                                                **   world, held for them in a long task's turn, found the news before
                                                **   the line all posted (the denizens' turn done, its intents carried
                                                **   out, no job due, every event read by the UI: dq0w.c's turn_held).
                                                **   The UI draws a line's keys and its echo only then, or at the
                                                **   lockstep's quiet (ui_want, w_idle): after that news, however fast
                                                **   they came (Ti4, hold round 3, 2026-12-15) */
    volatile unsigned char w_fight;             /* The world's: its act.fight (fighting on, or an enemy that may engage
                                                **   it), as each pass of the turns' runner sees it: at the turns pace
                                                **   a turn of it held for a line's keys (turn_held's), as a long task's
                                                **   is, the UI's key gate's (main.c's kshut: the keys drawn at once in
                                                **   a short task, none held for them; hold round 3) */
    volatile unsigned char w_bseen;             /* The world's: a blow's seen marks as it begins (EF_A_SEEN, EF_D_SEEN:
                                                **   ef_seen's, the world's judgment where the blow is struck), set as
                                                **   it asks the blow (RS_ATTACK), the UI's fight_begin to read for the
                                                **   begun words' names (hold round 4, P3, 2026-12-15) */
    /* The save folder's region files' versions (world.h's struct vfh: DUNGEON.md's no fixed size), the world's, as it
    ** begins a game and as it keeps one (WQ_SAVE, the save's last step): every file stamped up to vsaved is the last
    ** save's, every one stamped past vbase (this session's floor, the stamps an earlier session may have given at
    ** most) this session's, any other a session's that ended without its save (a crash): never read.  A writer (the
    ** world, the denizens, the maker) stamps a file past vlo, up to vhi (the record store's: rp.h) */
    unsigned long   vsaved, vbase, vlo, vhi;
    unsigned char   small;                      /* dq0 -C (the tests'): the caches small, so a short game pages them */
    /* The character's long task (HOUSE.md's long tasks: anything it does that takes more than a round), the world's
    ** to keep for every actor alike, the character's here for the UI: its bar on the status line, its words; the
    ** player's stop and a soft interruption's answer the world's intents (I_STOP, I_GO_ON) */
    struct ltask {
        unsigned char kind;                     /* LT_*: none, a walk, a climb, a dig, a search, a wait, a battering,
                                                **   a fight */
        unsigned char asking;                   /* A soft interruption put to the player (E_TASK's TE_ASK*): 1 */
        unsigned    len, done;                  /* Its length and its part done, its own units (a walk's squares, a
                                                **   dig's half-feet, a climb's feet, a wait's tenths, a battering's
                                                **   blows; a fight's none, its blows struck so far); a timed one's
                                                **   (a wait, a sleep, a search, the timed work) in minutes if mins */
        unsigned char foe;                      /* A fight's target, the actor plus 1 (the status line's "Fighting
                                                **   the giant rat"; 0 none) */
        unsigned char what;                     /* What it's done to, for its words (the world's, as it's begun: a
                                                **   timed work's, a battering's): a portal's kind plus 1 (world.h's
                                                **   PK_*), and a battering's striker (SK_*) times 16, or SK_WITH (the
                                                **   thing named: the world's fstrike's kind); 0x80 | a thing's
                                                **   kind (the catalogue's); 0 none (a trap's, the place's) */
        unsigned char mins;                     /* 1: len and done in minutes (a long duration's: over 100
                                                **   minutes, as tenths won't go in 16 bits; the world's task_for) */
    }               pc_task;
    volatile unsigned pc_fuel;                  /* The character's light's minutes left (pc_lamp's: 0xFFFF, it never
                                                **   burns down; the world's as its lights burn, slice 4.1's), */
    char            pc_left[20];                /*   in words, for the status line ("torch 40m"; "" none, or one
                                                **   that never burns down: the world's, as the referee's are its) */
    /* The character's map making (slice 4.2's: DUNGEON.md, the map kept), the world's, as what it carries changes
    ** (s_light_now's): what it can draw with, and the map it carries (the senses draw on it, mapping as it goes; the
    ** maker shows its squares drawn) */
    unsigned char   pc_chart;                   /* CH_* */
    unsigned char   pc_chartk;                  /* (CH_PACKED's: the kind they're in) */
    unsigned        pc_map;                     /*   and its map's item's id (the first map it carries; 0 none), */
    signed char     pc_drawn;                   /*   and how true it's drawing it, mapping as it goes on paper: the
                                                **   referee's grade (rs.h's G_*: P_DRAW's, asked as it comes into a
                                                **   room or walks a way; the senses' for the chunks they draw) */
    unsigned char   gear;                       /* dq0 -K (the tests'): GE_OLD, the kit as it was before the outfits,
                                                **   and the denizens with none of theirs (the outfits drawn else:
                                                **   games/dq0/outfits.txt, the world's) */
    unsigned char   gwel[NACTORS];              /* Each actor's welcome to a gift, its mind's (one17c's: the gift's test
                                                **   the world's, every giver's): its kind's sway, its means' band, a
                                                **   beast, mindless, its hunger (GW_*): set as it's enlisted, its hunger
                                                **   as it changes (the minds') */
    unsigned char   agear[NACTORS];             /* Each actor's things as anyone sees them at a look (AG_*: the world's,
                                                **   as it tells the referee what it holds and wears; the senses' to
                                                **   copy with its body, the UI's look to word: "a bandit, armed and
                                                **   armoured", the user's three levels, 2026-10-27) */
    /* The sound and the air (slices 4.5 and 4.6: DUNGEON.md's perception as layers, the sound layer and the air):
    ** how loud the character is as it's busy (the world's, as it sets about a thing: its steps by its pace, its
    ** armour, its body's position and, moving quietly, its Stealth's grade; else a quiet thing's), the background
    ** where it stands that masks quieter sounds (the senses', as they work the sound layer out: its level and its
    ** kind), and the draught on its stratum (the senses': the way the air goes, from the stratum's way up towards its
    ** way down, and how strongly) */
    unsigned char   pc_noise;                   /* 0-9 (HOUSE.md's sound and stealth: its steps' loudness as the world
                                                **   reckoned it, a creep's, a crawl's, a hop's ...; 0xFF the senses' to
                                                **   reckon by its pace, pc_going, and its armour) */
    unsigned char   pc_mask;                    /* 0-9, */
    unsigned char   pc_bg;                      /*   BG_* */
    unsigned char   air_h;                      /* The heading the draught blows toward (H_*) */
    unsigned char   air_s;                      /*   and its strength: 0 still air ... 3 a strong draught */
    unsigned char   pc_clank;                   /* The character's metal armour worn, 1 (the world's: its steps a level
                                                **   the louder; weighed as what's worn changes) */
    unsigned char   pc_qp;                      /* Moving quietly (the world's, its Stealth: D15's): the position it was
                                                **   tested in (0xFF none yet), */
    signed char     pc_qg;                      /*   the grade, */
    unsigned        pc_qat;                     /*   when (tenths, sixteen bits) */
    unsigned char   pc_hw;                      /* (The words of it, E_BEAT WB_POSED's HW_*: the thing it's behind, its
                                                **   kind; who found it, who was spotted, the actor plus 1) */
    unsigned char   nolurk;                     /* (dq0 -I, the tests', the world's: no robber lies in wait, HOUSE.md's hiding
                                                **   oneself; only the soak and those with initiative: true play them) */
    unsigned char   hlook[NACTORS];             /* (Each actor's last look at the one hidden, the denizens': how near it
                                                **   was, 1 far ... 4 beside it; 0 none yet: a look nearer tested anew) */
    unsigned char   pc_auto;                    /* The auto-target range (the world's, WQ_SET's WS_AUTO, the player's
                                                **   "autotarget at medium range"): a missile weapon's bands, 1 short
                                                **   ... 4 extreme, 0 off; fighting on with missiles turns to a hostile
                                                **   within it (2026-10-30: dq0w.c's fight_on, wshoot.c's pc_shot) */
    /* (Hunger and thirst: the referee's own, every body's, step 12's: rf/want.c's want_pc, the UI bank's pcwant its
    ** copy) */
    /* The character's flame's news in the air (2026-10-31: HOUSE.md's bad air), the world's, told the referee once with
    ** the bodies' time (RS_TIME's x[21]: its words the character's).  The air every body breathes is its water's
    ** record's (the world bank's dwater, by who: step 12's, one21c's) */
    unsigned char   pc_flm;                     /* Its flame's news for the next ask (rs.h's FLM_*; what it's been exposed
                                                **   to, every body's, the world's daff: step 12's) */
    unsigned        dig_t[NACTORS];             /* Each actor's spell of digging begun then (the clock's low word: a
                                                **   tunneller's, I_KIT's KT_DIG, slice 4.11's: the world's; last, the
                                                **   rest where they were) */
    unsigned char   folk[NACTORS];              /* Each actor one of the speaking peoples (kinds.txt's nature f: dwarves,
                                                **   elves, men, kobolds, the gargun), said "they" ("their", "them"): 1;
                                                **   a beast, the dead, "it": 0 (the user's, 2026-11-17; the denizens', as
                                                **   it's made an actor; last, the rest where they were) */
    struct {                                    /* A look one way's rest (the user's, 2026-11-18: a look into ground not */
        unsigned char sn;                       /*   made yet tells what the made ground shows first, then the rest once */
        unsigned cx, cy;                        /*   the maker's made it): the chunk its eyes reached, not made (the */
        unsigned char st;                       /*   senses', WAY_SEEN's WM_REST), st 1; made ahead (the maker's, in the
                                                **   background as it makes the chunks ahead: WW_*), 2, the world to ask
                                                **   the rest (LK_REST, as nothing's in hand); 0 none */
    } way_want;
    /* Each actor's senses (the user's, 2026-11-17: the character and every denizen sense the world by the same rules and
    ** code; ONE-PATH.md's 2.2): one record an actor, the character's entry 0, an actor's its entry + 1, the senses' to
    ** keep (the character's as it looks, its summary's; a denizen's as its mind asks, its kind's), every task's to read
    ** (the maker's chooser, its reach; the minds) */
    struct asense {
        unsigned char sight;                    /* How far it sees what's lit, squares (0: it sees nothing: asleep, blind) */
        unsigned char dark;                     /*   and what isn't, its darkvision (squares) */
        unsigned char hear;                     /* Its hearing: a loudness's reach, half-squares a level (the character's
                                                **   its sheet's hearing and 3, the UI's and the sound's; a kind's its
                                                **   kinds.txt's) */
        unsigned char eyes;                     /* Its eyes' adapting to the dark (eyes.c's rate) */
        unsigned char nose;                     /* How far it smells in still air, squares */
        unsigned char light;                    /* Its carried light's reach, squares (0: none) */
        unsigned char flags;                    /* AS_* */
    } sens[1 + NACTORS];
    unsigned char dsense_whom;                  /* dsense's target: 0 the character; else an actor's entry + 1 (the
                                                **   senses' sense (looker, target): ONE-PATH.md's 2.2) */
    volatile unsigned char ui_enter;            /* The UI's: a count of the lines entered (and of a held line taken up
                                                **   again), each its own hold in the one give-way from its Enter, its
                                                **   seq not yet posted (gw.s's: gw2, 2026-11-19) */
    volatile unsigned char alight[1 + NACTORS]; /* Each body's lights, by who (alight[0] the character's, alight[k + 1]
                                                **   actor k's: the world's, as its things change: the one-path plan's
                                                **   lights, 2026-11-23; step 12's, one21b's): its carried light's reach,
                                                **   squares, the brightest lit thing it carries (AL_REACH; 0 none: the
                                                **   senses' lamp at its square, its sens light), | AL_KIT a light of its
                                                **   own it could light, | AL_NOFIRE none of them lit for want of a flame
                                                **   (its mind asks no more till its things change: a mind's asks, so
                                                **   never the character's, its mind the player's; its entry its reach
                                                **   alone) */
    unsigned char   scene;                      /* A test's scene posted (SCENE_AT's: the tests' harness writes it, its
                                                **   number here), */
    unsigned char   scene_w;                    /*   the world's part of it carried out (that number then), */
    unsigned char   scene_d;                    /*   and the minds' after it: the scene in place */
    unsigned char   sc_said;                    /* A test's start (dq0 -S FILE: SC_* each fact its file says), */
    unsigned char   sc_hour, sc_sky, sc_air, sc_well, sc_furn;   /*   each one's number (the UI's, as it makes the hub) */
    unsigned char   scene_m;                    /* A test's scene: the maker's part carried out, after the world's (the
                                                **   world's to set, a scene with none of the maker's) */
    struct dkey     dkey;                       /* The referee's keyed dice's keeping (struct dkey's) */
    struct rig      rig;                        /* A test's rigged dice (the referee's: struct rig's) */
    /* The lockstep turns pace (GAME-CRITIQUE.md's 6.4, the user's of 2026-11-17, lock1's): at the turns pace the UI
    ** takes a line (but one held for the character, as it's free) only as the world, the minds and the senses are
    ** idle, every intent it set going carried out and the denizens' turn done for that moment of the game, so the
    ** game a line finds is the same whatever the tasks' timing (dq0w.c's lockstep, jobs.s) */
    volatile unsigned char ui_want;             /* The UI's: bumped after each thing it sets going (a line taken, an
                                                **   intent in the ring) */
    volatile unsigned char w_idle;              /* The world's: ui_want as it read it, all of it done since (its
                                                **   lockstep's quiet): the UI's next line taken when they're equal */
    volatile unsigned char mk_nap;              /* The maker's: 1 as it sleeps out a long task at the real paces, the
                                                **   world's events not ringing it (hub.c's hub_event): no burst of
                                                **   rings let go as it wakes, some 30,000 cycles a fight round's in a
                                                **   line's first letter (lock2's F1, 2026-11-25).  At the real paces 0
                                                **   only as it sleeps with nothing to do, the events' first ring
                                                **   setting it again (hub_event's, the world's too: one14's) */
    unsigned char   dgo;                        /* The pace of the actor whose noticing the world asks, plus 1 (its gait
                                                **   as it steps: the referee's noticing by its going, every actor's, as
                                                **   the character's pc_going; 0 none: one13's) */
    /* Each actor's long task (the one-path plan's step 2, one long-task slot per actor, 2026-11-26: one-path.md's 3.3):
    ** the world's, begun as its deed begins and done by the world's turn loop at its end (wbody.c's den_tasks), not
    ** as its mind posts it again; broken off by a blow at it, a wound, or another intent of its mind's (the
    ** character's long task by a blow, a wound or its player's stop: ONE-PATH.md's B3).  Its mind leaves it be
    ** meanwhile (dq0d.c's).  The character's own slot is the world's act.work and pc_task (dq0w.c's) */
    struct dtask {
        unsigned char verb;                     /* Its deed: a door's timed work or battering, its PA_* + 1; a spell of
                                                **   digging, DT_DIG (wdig.c's: its mind's, posted again, its start
                                                **   dig_t, till one2's); 0 none */
        unsigned char at;                       /* Its way from the body (the low two bits), a battering's blows so far
                                                **   (DT_BLOWS), DT_MARKED a mark made; a dig's heading (the low three
                                                **   bits) and its tools (DG_*, times 8) */
        unsigned        end;                    /* When it's done (the clock's low word) */
    } dtask[NACTORS];
};
struct tplan {                                  /* A tender's wound bound (the UI bank's tplan): the referee's plan */
    unsigned char   pat;                        /*   its patient (RS_TREAT's other), | TP_TOLD a bleeder's still told, */
    unsigned char   b, c, x;                    /*   the wound, the treatment, where (RS_TREAT's), */
    unsigned        t;                          /*   its time (tenths) */
};
struct dkeep {                                  /* An actor's long task kept with the game (world.dat's, after the strata:
                                                **   wgame.c's; the UI bank's dkept as it's read back, till its actor comes
                                                **   again, wlimbs.c's den_enter): */
    unsigned        did;                        /*   its denizen's number (struct actor's did; 0 none), */
    struct dtask    t;                          /*   its task as it was, */
    struct tplan    p;                          /*   and a wound it was binding, its plan (DT_TEND's: the UI bank's
                                                **   tplan, Ti3; one21's, SAVE_FORMAT 49), */
    unsigned        pdid;                       /*   its patient by its denizen's number (0 the character) */
};
#define DT_BLOWS(a)     ((a) >> 2 & 15)
#define DT_MARKED       0x40
#define DT_STOPPED      0x80                    /* (A battering's striker too hurt to go on: its blows' E_STOPPED, kept) */
#define DT_DIG          0xFF                    /* (dtask's verb: a spell of digging, wdig.c's) */
#define DT_LID          0xFD                    /* (dtask's verb: a lock's timed work on a robbery's way, its at wbody.h's
                                                **   PR_PICKED or PR_FORCED, | PR_QUIET a robbery unawares's, its coins
                                                **   alone: its end the robbery again, wthings.c's rob_on; one7's) */
#define DIG_END         0xFE                    /* (I_KIT KT_DIG's x[0], the world's own: a spell's end, its slot's, wlimbs.c's) */
#define DT_LIGHT        0xFC                    /* (dtask's verb: a fire-maker's tries at a light, its at the kind of the
                                                **   thing its fire-maker came from (0 in hand before): its end a try's
                                                **   (wlink.c's den_light, I_LIGHT's end); one11's) */
#define DT_TEND         0xFA                    /* (dtask's verb: a wound bound, its plan the UI bank's tplan: its end
                                                **   the referee's roll (wfeed.c's tend, one18b's) */
#define DT_FILL         0xFB                    /* (dtask's verb: a light filled, its at the kind of the thing its fuel's
                                                **   vessel came from: its end the fuel moved (things.c's s_den_fill) */
enum { LO_OUT, LO_LIT, LO_FILL };               /* (I_LIGHT's a, an actor's: its lights put out; one lit; one filled) */
#define AL_REACH        0x1F
#define AL_NOFIRE       0x40
#define AL_KIT          0x80
#define DLIGHT          (HUB->alight + 1)       /* (alight's actors' entries: DLIGHT[k] actor k's, its address folded) */
enum { WW_NONE, WW_WANTED, WW_MADE };           /* (way_want's st) */
#define AS_LISTEN       0x01                    /* (sens' flags: listening as it goes, hearing 2 better: the character's
                                                **   WA_LISTEN, HOUSE.md's) */
#define AS_SET          0x80                    /*   the record kept (0: none yet) */
#define WANT_HUNGER(w)  ((w) & 0x0F)            /* (A want's levels: hunger's, and its thirst's: 0 none, 1 hungry or */
#define WANT_THIRST(w)  ((w) >> 4)              /*   thirsty, 2 very, 3 starving or parched, 4 dying of it; */
#define WANT_DEAD       5                       /*   WANT_DEAD dead of it) */
/* The character's want (slice 4.9: HOUSE.md's hunger and thirst, every ruleset's; WORLD-MODEL.md's B9, "The ruleset
** keeps every body's hunger and thirst, as it keeps its fatigue"): its referee's own (rf/want.c's want_pc, kept and
** saved by it with the character's file, as a creature's is with its sheet: step 12's), counted as the bodies' time
** goes (RS_TIME's, the world's: a minute at a time, faster at vigorous work) and set right as it eats and drinks
** (RS_TIME's: wfeed.c's), its levels' rising its news.  Told whoever asks in the reply (RS_TIME's and RS_LOAD_PC's
** x[8-13]), put where the others read it (the UI bank's pcwant and dmeal[0]) */
struct pwant {
    unsigned        hunger, thirst;             /* Minutes of want since it last ate its fill, drank its fill */
    unsigned char   levels;                     /*   their levels as last told (hunger's the low four bits, thirst's
                                                **   the high: WANT_*) */
    unsigned char   meals;                      /*   and the meals left of the day's ration it began on (0-2) */
};
#define WET_RUNS        0x80                    /* (dwater's wet: running water, a stream's) */
#define DWATER          (WREC->dwater + 1)      /* (dwater's actors' entries: DWATER[k] actor k's) */
enum { BG_NONE, BG_WATER, BG_WIND, BG_CROWD };  /* (The hub's pc_bg: water, wind in a shaft, a crowd about) */
#define AG_ARMED        0x01                    /* (An actor's agear: a weapon in hand or at its belt, */
#define AG_ARMOUR       0x02                    /*   armour worn, */
#define AG_MAIL         0x04                    /*   mail worn over its body: a byrnie, a hauberk, metal body armour,
                                                **   2026-10-29: "a dwarf in mail") */
#define AG_KNOWN        0x08                    /* (Its things set, the world's: from its entry (den_enter) till its gear
                                                **   is made (s_den_equip, at once for none), none; the minds read none of
                                                **   it, nor decide for it, till then: one3's, one2's race) */
#define AG_SHOOTS       0x10                    /* (A launcher among its things, and its missiles: its mind's to shoot,
                                                **   slice 4.7's; */
#define AG_NOSHOT       0x20                    /*   no shot to be had from where it stood, the world's: its mind's
                                                **   till the character moves; */
#define AG_PICK         0x40                    /*   a pick among its things: a miner's to dig rock with; */
#define AG_SPADE        0x80                    /*   a shovel, a spade or a mattock: earth and soil, slice 4.11's) */
#define GE_OLD          0x01
#define GE_DRY          0x02                    /* (dq0 -W, the tests': no water in the chunks, the maker's, slice 4.9's) */
#define GE_MIXED        0x04                    /* (dq0 -M, the tests': every built stratum mixed, part natural, the
                                                **   maker's, slice 4.10's) */
#define GE_UNFALLEN     0x08                    /* (dq0 -U, the tests': no rubble, the passages as they were made
                                                **   before slice 4.10, the maker's) */
#define GE_SLANT        0x10                    /* (dq0 -A, the tests': every built stratum's passages on the diagonal,
                                                **   the maker's, 2026-11-01: ways off the compass, step 3) */
#define GE_CAVERN       0x20                    /* (dq0 -V, the tests': a great cavern in every region of a natural
                                                **   stratum, its middle by the region's way between strata, the
                                                **   maker's, slice 4.10's: caves.c's) */
#define GE_RAMP         0x40                    /* (dq0 -P, the tests': every stairway down a long slope, any style's, every chunk a sloping way,
                                                **   the maker's, slice 4.10's: plan.c's links_down) */
#define GE_DIAMOND      0x80                    /* (dq0 -D, the tests': every built stratum's rooms at 45 degrees, the
                                                **   maker's, ways off the compass, step 3's rest: caves.c's diamonds) */
#define GE_FLAGS        "KWMUAVPD"             /* (dq0's flags for them, a bit each in order: main.c's) */
#define CH_DRAW         0x01                    /* (pc_chart's: the things to draw a map with to hand, the catalogue's
                                                **   by their keys: a sheet (paper, parchment) or its map, a pencil or
                                                **   charcoal or a quill and ink, and a hand free; HOUSE.md's the map
                                                **   kept) */
#define CH_PACKED       0x02                    /* (Or, not handy, in something: its kind pc_chartk, the UI's to tell
                                                **   once, mapping as it goes: HOUSE.md's handy tools, 2026-10-26) */
#define SN_SEEN         0x01                    /* (dsense's res: the character seen, */
#define SN_HEARD        0x02                    /*   heard, */
#define SN_SMELT        0x04                    /*   smelt: slice 4.1's, still air, within its nose's reach) */
#define SN_LOOK         0x08                    /* (Hidden: it would see it, but for that: its look's test the mind's) */

#define WA_TRAPS        0x01                    /* Searching as it goes: traps underfoot, hidden doors beside */
#define WA_LISTEN       0x02                    /* Listening as it goes */
#define WA_MAP          0x04                    /* Mapping as it goes (the map's side the orientation's: its
                                                **   materials to hand) */
#define GOING_DARK      0x80
#define GOING_BOLD      0x40                    /* (Not moving: its pace said outright in the dark, held to nothing
                                                **   there: the world's bold_, the referees' words of the pace) */
enum { POS_STANDING, POS_PRONE, POS_CROUCHED, POS_KNEELING, POS_SITTING };   /* A body's position (the hub's pc_pos,
                                                **   an actor's pos: the world's; the referee's to judge by, and to
                                                **   say it's fallen, rs.h's RS_ATTACK; crouched, kneeling and
                                                **   sitting the player's, slice 4.6's: a low walk crouched, up first
                                                **   from the others; kneeling and sitting, prone in a fight) */
#define POS_LOW(p)      ((p) == POS_PRONE || (p) >= POS_KNEELING)   /* (Prone in a fight: the house's) */
#define POS_HIDE        0x40                    /* (I_RISE's w1, | one of HD_*: hiding oneself, HOUSE.md's, not a position:
                                                **   every actor's by the one code) */
enum { HD_IN, HD_OUT, HD_SPOT, HD_FOUND };      /* (Hidden; out of hiding; it's spotted by the character; it finds the
                                                **   character hidden) */
#define HW_WORDS        0xC000                  /* (E_BEAT WB_POSED's w, its high two bits both: the words of hiding, HW_* times 256) */
enum { HW_BEHIND, HW_HEAP, HW_DOORWAY, HW_RUBBLE, HW_SHADOW, HW_OUT, HW_OPEN, HW_FOUND, HW_SPOT, HW_LEAP, HW_STRIKE, HW_ALREADY,
    HW_LIGHT, HW_SEEN, HW_BARE };               /* (The hub's pc_hw says of what: HW_BEHIND, HW_HEAP its kind; HW_FOUND, HW_SPOT, HW_LEAP,
                                                **   HW_SEEN the actor plus 1) */

enum { LK_LOOK, LK_DENS, LK_EYES, LK_WAY, LK_PEEK, LK_NEAR, LK_REST, LK_LIT, LK_LOW };  /* The look's kinds: a look about; the denizens seen
                                                **   looked at again; the eyes only, as time's gone (the lights seen far
                                                **   off: a wait's); a look one way (I_LOOK's: a look about, and twice as
                                                **   far in the quarter ahead; its own record, WAY_SEEN); the same
                                                **   through the closed door ahead's little window or spy-hole (I_LOOK's
                                                **   w2: dq0p's view.c, the user's, 2026-11-14); a look one way's near
                                                **   part, what's near told first (the user's, 2026-11-17: the senses'
                                                **   way.c's, from what the last look saw, its own record WAY_NEAR; the
                                                **   reply's ch LC_FAR, the far part to come as LK_WAY; else the whole
                                                **   look one way done as LK_WAY's, its last look not as it stands); a
                                                **   look one way's rest, the chunk its eyes reached made since (way_want's:
                                                **   the user's, 2026-11-18), the reply's ch LC_FAR if there's more to tell */
                                                /* (LK_LIT: square wx, wy of stratum wd lit, for every
                                                **   actor alike, the reply's ch 1: the world's unlit_at, ONE-PATH.md's 2.2;
                                                **   LK_LOW: a body there of position ch, in the character's sight, kept
                                                **   or cut by its darkvision's reach as the senses' list would (low_far,
                                                **   dens.c's), the reply's ch 1 kept: the world's beat_seen, hold round 4) */
#define LC_FAR          2                       /* (The look's reply's ch, LK_NEAR's: its near part told, the far's next;
                                                **   LK_REST's: its rest to tell) */
#define LC_WHOLE        4                       /* (LK_NEAR's: its last look not standing, the whole look one way done
                                                **   as LK_WAY's would, no far part to ask: a request the less) */
#define LC_BEGIN        8                       /* (LK_REST's, as its look goes on, at the turns pace: a way on told "so
                                                **   far" sees on now, the rest's lead-in the UI's to tell: dq0p.c's
                                                **   rest_seen, the UI's rest_begin; the reply's ch without it) */
#define LF_ARRIVE       0x40                    /* (The look's first: arrived, R_VISITED the senses') */

/* A thing the character carries (the UI bank's ix): its kind, what it's in (that one's entry plus 1; 0 none: held, worn,
** hung from the belt), its state (CX_*) */
#define NIX             40
struct cix {
    unsigned char   kind, up, flags;            /* (kind: its place in ixks, its kinds; 0xFF past them) */
    unsigned char   let;                        /* (Its letter: its place in the UI bank's low plus 1; 0 none) */
};
#define CX_HELD         0x01                    /* (In a hand) */
#define CX_WORN         0x02                    /* (Worn) */
#define CX_LIT          0x04                    /* (Lit) */
#define CX_SPENT        0x08                    /* (A light or a fuel burnt out, a light lit with none left too; not a
                                                **   container: the world's chooser's, its unlike's) */
#define CX_EMPTY        0x10                    /* (A container or a surface with nothing in it, a fuel empty) */
#define CX_SHUT         0x20                    /* (Closed: its shut's IS_CLOSED, whatever its kind) */
#define CX_BACK         0x40                    /* (A pack worn on the back: taken off to reach into) */
#define CX_FILLS        0x80                    /* (A container, a surface, a fuel: said full or empty) */
                                                /* (The state said of a thing carried, as the world's chooser has it, pick_'s
                                                **   and unlike's, 2026-11-07: lit, CX_LIT; unlit, a light not CX_LIT; new,
                                                **   neither CX_HELD nor CX_LIT; open, its kind CK_CLOSES, not CX_SHUT;
                                                **   shut, CX_SHUT; empty, CX_EMPTY; spent, CX_SPENT or CX_EMPTY; full,
                                                **   CX_FILLS, not CX_EMPTY) */
#define NIXK            24
struct cixk {                                   /* (The kinds of what it carries: each kind once, its flags, K_*, its name:
                                                **   the UI's first words read no catalogue, the user's D17) */
    unsigned char   kind, flags;
    char            name[14];
};
#define CK_CLOSES       0x02                    /* (In a cixk's flags, in K_BELT's place: the kind closes, its keeps'
                                                **   KF_CLOSES: "the open sack"; the UI reads no K_BELT) */
enum { AW_NONE, AW_LIT, AW_UNLIT, AW_SPENT, AW_EMPTY };   /* (A thing told apart from another of its kind at hand by its
                                                **   state: the world's apart, "the spent torch", the user's, 2026-11-06) */

/* The designators (the user's design, 2026-11-06: DECISIONS.md's designators): a letter for a thing carried or worn
** (lower case, the UI bank's low: the world's), a capital for a thing in sight (the UI bank's cap: the UI's), shown in
** brackets, "(a) a torch", "(C) a sack"; a letter typed where a thing's name goes names it (letters.c: the line's
** letters made the things' names before it's parsed, each one's id the world's to choose by).  A letter's text, by its
** place n: 0 ... 25 one letter, 26 ... 51 two, the first an a (or an A) */
#define NLET            52
#define LT_REC          0x8000                  /* (A low entry's: a thing with no id yet, by its record's number) */
struct ucap {
    unsigned        id;                         /* The thing's id (0: the capital free) */
    unsigned char   what;                       /* CW_*: a thing's; a denizen's (the plan's step 4: its id the
                                                **   denizen's, its did) */
    unsigned char   kind;                       /* Its kind (the catalogue's: a capital typed made its name) */
    unsigned        t;                          /* When it was last told or named (the clock's minutes: the longest
                                                **   ago given up first) */
};
enum { CW_NONE, CW_THING, CW_DEN };
#define CAP_DEN(r)      (0xFF00U | (r))         /* (A denizen's capital's id: its actor's record, struct sden's den; never
                                                **   a thing's, under 0x8000, nor a thing's record's, LT_REC's) */

/* The UI's bank's records (UI_BANK) */
struct uirec {
    char            map[MAP_H][MAP_W + 1];      /* The map's rows (the maker's, as the UI asks: mapq; maplay their
                                                **   squares' layers) */
    char            things_text[1024];          /* The things' words for the UI (what's carried: ireq's reply; said in pieces
                                                **   of lb's size, list_say's: a soldier's kit runs past 400, its list
                                                **   one a line with their letters past 700), and
                                                **   the UI's to the things (dq0 -k's: the things more) */
    unsigned        before[SEE_ITEMS + SEE_DENS];   /* What it saw as the command began (resolve.c's): the things' numbers,
                                                **   the denizens' first letters; a walk over for it tells only what's
                                                **   new (way.c's, 2026-11-02) */
    struct cmd      kept;                       /* A command whose thing was out of reach, kept while the character
                                                **   walks over to it (the UI's reach_go) */
    struct tread    tread;                      /* The traces read (I_TRACE's reply: the world's), */
    char            trtext[TR_TEXT];            /*   and its words, for the UI to say ("The floor here is flagged, grey
                                                **   with dust. ...") */
    unsigned char   maplay[MAP_H][MAP_W];       /* The map's squares' layers (ML_*: the maker's, with its rows: the UI
                                                **   colours them, slice 4.2's) */
    unsigned char   ixn;                        /* What the character carries, for the UI's first words (the world's as
                                                **   what it carries changes, the store's order: things.c's ix_make; the
                                                **   user's playtest, 2026-11-06), how many, */
    struct cix      ix[NIX];                    /*   and each, */
    unsigned char   ixk;                        /*   and their kinds, how many, */
    struct cixk     ixks[NIXK];                 /*   and each */
    unsigned        low[NLET];                  /* The letters of what the character carries (the user's designators,
                                                **   2026-11-06: "lower-case letters for items carried/worn"): each
                                                **   letter's thing, a, b ... z, then aa ... az (its id; its record's
                                                **   number | LT_REC while it has none; 0 the letter free), given as it
                                                **   first comes to the character, kept while it's carried, given back
                                                **   as it's taken up again; a new one, of a ... z the first free, else
                                                **   the one whose thing was let go of longest ago, then of aa ... az
                                                **   (the world's: things.c's ix_make);
                                                **   kept in the save (game.dat, the UI's) and in kit.dat (struct
                                                **   kitrec's let) */
    unsigned        lowt[NLET];                 /*   and when each one's thing was last carried (the clock's tenths
                                                **   over 1024: the world's, as it makes ix) */
    struct ucap     cap[NLET];                  /* The capitals of what the character's seen (the UI's: A ... Z, then
                                                **   AA ... AZ), given as each is first told, kept while it's
                                                **   remembered: given up only as a new one's wanted and none is free,
                                                **   the one told longest ago that isn't in sight; a thing put down its
                                                **   own again.  Kept in the save (game.dat's) */
    char            which_l[101];               /* A take asked which of (the world's IR_WHICH: the designators' step 5,
                                                **   the UI's): its line (dq0.h's INMAX), */
    char            which_o[16];                /*   its thing's word, */
    unsigned char   which_n;                    /*   how many it asked of, */
    char            which_w[4][24];             /*   and each one's words (the inventory's: "a torch (spent)"), its
                                                **   capital in the last byte */
    unsigned char   ixq[NIX];                   /* How many each of ix is (a lot's count, 250 at most; 1 a thing's): the
                                                **   UI's counted first words only when as many are carried (the user's,
                                                **   2026-11-18; the world's: things.c's ix_make) */
    struct ireq     wkept;                      /* The UI's request by the reach's steps, kept as it came (the world's:
                                                **   asked again by it as a step's done or its timed work's time is up,
                                                **   IO_ASKED; things.c's; the one-path plan's step 2, one2's) */
    unsigned char   ans[4];                     /* That answer, a command's first part's (a thing got out for its use, a
                                                **   thing to search got at): its result, x, craft (main.c's s_kept_end:
                                                **   the command carried out again with it, reach 12) */
    struct dkeep    dkept[NACTORS];             /* The actors' long tasks kept with a game carried on, each till its
                                                **   actor comes again (the world's: world.dat's, wgame.c's world_back;
                                                **   wlimbs.c's den_enter; one2's) */
    unsigned        echo_len;                   /* The lines entered at the turns pace, each told as it's taken (term.c's
                                                **   echo_owe, Ti4: its place in the story the game's, not the keys'):
                                                **   so many bytes of echo_q, */
    char            echo_q[ECHO_Q];             /*   each line's parts in the queue (a byte), then its words as typed,
                                                **   a 0 after them; the oldest first */
    char            snd_q[SNDQ][20];            /* The sounds kept for a real quiet at the real paces (main.c's snd_kept
                                                **   of them, the oldest first: each its event, then its way; heard_what's
                                                **   size), told in order as the quiet comes (s_noise_told's) */
    struct pcwant {                             /* The character's want as its referee last told it (struct pwant's but
                                                **   its meals, dmeal[0] after it: the reply's six bytes in one), put here
                                                **   from its replies by whoever asked (the world's RS_TIME, the UI's
                                                **   RS_LOAD_PC), as an actor's dwant is; read by the character's own
                                                **   readings, to the minute (the UI's "not hungry", its pints, the status
                                                **   line's words; the world's time sense), never written back: step 12's */
        unsigned    hunger, thirst;
        unsigned char levels;
    }               pcwant;
    unsigned char   dmeal[1 + NACTORS];         /* Each body's meals left of the rations it's begun (the character's [0],
                                                **   DMEAL[k] actor k's): a ration used up as it's begun, three meals (the
                                                **   referee's, kept with its sheet, one19's: put here from its replies, the
                                                **   world's RS_TIME, the minds' RS_NEW_ACTOR; the character's its want's) */
    struct dwant {                              /* Each actor's want as the ruleset keeps it (WORLD-MODEL.md's B9, one19's:
                                                **   the referee's, put here from its replies as dmeal is): the clock's high
                                                **   word (the minds' NOW_U) as its hunger was none, and its thirst: what
                                                **   the minds read of it (the character's its pcwant, to the minute) */
        unsigned char ate[NACTORS], drank[NACTORS];
    }               dwant;
    unsigned long   wdue;                       /* The referee's next watch, the bodies' time asked then with nothing
                                                **   bleeding (the world's, wtend.c's: here, the main RAM's room, one18's) */
    struct tplan    tplan[NACTORS + 1];         /* Each tender's wound bound (the character's [0], an actor's its entry
                                                **   plus 1): the referee's plan, kept for its end (the world's, waid.c's,
                                                **   one18b's); an actor's kept with the game (struct dkeep's, one21's) */
};
#define DMEAL           (UIREC->dmeal + 1)      /* (dmeal's actors' entries: DMEAL[k] actor k's, its address folded) */
typedef char pcwant_fits[sizeof (struct pcwant) + 1 == sizeof (struct pwant) ? 1 : -1];  /* (pcwant, dmeal[0]: a pwant) */
#define TP_TOLD         0x80
#define WN_STOW         0x80                    /* (which_n's: a stow's where, lower-case letters; */
#define WN_PLACE        0x20                    /* (choose.c's, of doors and openings: each which_w a few words, its
                                                **   square at 15, its way at 19; which.c's o_which_place, 2026-11-07) */
#define WN_SEEN         0x40                    /*   the resolver's, of things and denizens seen: each which_w its name,
                                                **   its square at 15, its way at 19, 1 at 20 a denizen's; caps.c's
                                                **   o_which_seen, 2026-11-07) */
#define WN_POCKET       0xFE                    /* (A stow's place's letter byte, which_w's last: the pack's side pocket,
                                                **   named, not lettered, the user's, 2026-11-17) */
enum { ML_NOW, ML_KEPT, ML_DRAWN, ML_PC, ML_COMPASS };   /* (A map's square: seen now; remembered; drawn on the map
                                                **   carried; the character; the compass) */

/* The world's bank's records (WORLD_BANK): the dungeon's (world.h) */
struct wrec {
    struct stratum  strata[MAXSTRATA];          /* The strata's records (each task keeps a copy: sync_strata) */
    struct cslot    cslot[NCSLOTS];             /* The chunks' cache's table */
    unsigned        stamp;
    unsigned char   inuse[NASK];                /* The slot each task that reads the chunks is reading (the maker
                                                **   never makes way for it) */
    struct cpage    cpage[NCPAGES];             /* The change records' pages (world.h's: the world's) */
    unsigned        cstamp;                     /*   their regions' clock, */
    unsigned        cgen;                       /*   and the game's generation (a region's file of another game's
                                                **   in the folder isn't read) */
    struct stratum  grown;                      /* A stratum's record as the maker's grown its plan (M_PLAN's: the
                                                **   world writes it into strata) */
    struct stock    stock[NCSLOTS];             /* Each slot's chunk's things, as the maker stocked it (items.h's: its
                                                **   slot CS_FRESH, the world puts them down) */
    struct cslot    ahead[NAHEAD];              /* The chunks the maker's made ahead, in its own banks (not the cache:
                                                **   none a reader's till one asks for it, 2026-11-18): each its used
                                                **   the maker's AH_ flags (0: none), its sn, cx, cy; stamp 0 */
    struct cslot    growing;                    /* The one it's growing ahead now (used 1), or none (0): with the
                                                **   cache's table, a chunk made, made ahead or being grown, read */
    unsigned char   pools[26];                  /* Lamp oil's pools on the floor (the world's: wpool.c's struct pool,
                                                **   three; the user's H15, 2026-11-21), then the things' numbers as an
                                                **   outfit's begun (its flasks filled after: H16's) */
    /* Each body's water, by who (the one-path rewrite's step 6, one13's: the step's water every actor's, part water's
    ** wade_t by who; step 12's, one21e's: dwater[0] the character's, DWATER[k] actor k's, the hub's pc_wet ... pc_swat
    ** gone).  Not kept with the game, as an actor's climb out of its pit isn't (bclimb): its body comes again from its
    ** record, its swim tested again; the character's neither (it never was: struct wsave) */
    struct dwater {
        unsigned char wet;                      /* The water's depth where it stands, feet (0: dry), | WET_RUNS */
        unsigned char swim;                     /* Swimming: its squares a minute (0: not swimming) */
        unsigned char under, breath;            /* Seconds under water, and the most it can hold its breath */
        unsigned      swat;                     /* When its swimming's next tested (tenths, sixteen bits) */
        unsigned char out;                      /* The depth it's out of, feet: its kind's wading's and one, the minds'
                                                **   as it's enlisted (kinds.txt's water); the character's SWIM_FT.
                                                **   Waist-deep three fifths of it, rounded up (WADE_LO: the
                                                **   character's WADE_FT): under it a wade, half again; to out, twice */
        unsigned char air;                      /* The air it breathes (the dead: where they stand, for their flames),
                                                **   as it last stepped (rs.h's AQ_*: its kind times 16, its strength; 0
                                                **   good): every body's, told the referee with the bodies' time
                                                **   (RS_TIME's x[20], an actor's its airs[], but the dead's), step 12's */
    } dwater[1 + NACTORS];
#define WADE_LO(out)    (((out) * 3 + 4) / 5)   /* (dwater's waist-deep, by its out: three fifths, rounded up) */
};

/* The world's part of the save (DUNGEON.md: the save; save version 8 on): world.dat in the save folder, the world's to
** write (WQ_SAVE) and read back (WQ_START, the hub's resume): this record, then its strata's records (struct wrec's
** strata) */
#define WSAVE_MAGIC     0x5744                  /* "DW" */
struct wsave {
    unsigned        magic;
    unsigned char   version;                    /* (2: the bearings, slice 4.2's; 4: the time believed, tb) */
    unsigned char   hid;                        /* Hidden (the character's body's state's hiding, ST_HID) */
    unsigned char   sn, face, pos;              /* The character's place (its stratum, its facing, its body's
                                                **   position), */
    unsigned        x, y;                       /*   its square, */
    unsigned char   gait, watch;                /*   its pace and watchfulness; */
    unsigned char   open, done;                 /* the theme's puzzle: the way out opened, its rules done (a bit
                                                **   each); */
    unsigned long   now;                        /* the clock; */
    unsigned char   skew, lost;                 /* the character's bearings (the hub's pc_skew, pc_lost: slice 4.2's); */
    unsigned char   ropes;                      /* the ropes in place (the hub's ropes); its hunger and thirst its
                                                **   referee's, kept with its file (step 12's); */
    struct tbelief  tb;                         /* the time of day it believes (the hub's tb: 2026-10-31) */
};

/* Who writes what (Phase 2: one authority on state).  Each region of the hub has an owner, the one task that writes
** it; another changes it by asking the owner (an intent, a request), never by writing it.  The test runner holds the
** game to it: every write to the hub's banks in a dq0 test, by the task that made it, checked against these lines
** (the table: the lines between "own:" and "own." below, read by the build, games/dq0/hubgen.js, which works out
** each region's bytes into obj/gen/dq0hub.json for tests/lib/hubown.js; sim/test.js, HUBOWN=1 for every violation and a
** summary).  A line, its words apart (a line in the table that isn't one stops the build):
**   own REGION OWNER [+TASK ...] [2.N:TASK,...] (words)
** REGION: hub.FIELD (bank 0's struct hub; FIELD as offsetof takes it, [*] each element), sight.FIELD, uirec.FIELD,
** wrec.FIELD (their banks' records), chunk.FIELD (each slot of the chunks' cache), item.FIELD (each item), and
** bank(B), bank(B,FROM,TO) (bank B's whole window, or its bytes from FROM up to TO), banks(B,N) (N banks from B):
** C's expressions, no spaces.  A line laid over those before it.  OWNER, TASK: ui world denizens referee sound maker
** senses, or each (element i of a [*] the task T_* i's), or none.  +TASK: one that writes it by design (a request's
** asker: the protocol's header and its request; a ring's reader: its own place; a chunk's reader: the cache's
** stamps).  2.N:TASK: one that writes it still, till Phase 2's move 2.N makes it the owner's alone: a write that
** isn't the owner's, a + task's or a known one fails the test, and the moves shrink the known ones to none.  The
** UI's hub_create (the hub's banks cleared, its header made) and a task's own task[] entry aren't counted.
** The moves (the plan's): 2.2 the maker made pure (done: M_WORK and the change records the world's, the plans'
** strata records the world's to write back, from the maker's wrec.grown); 2.3 the item store the world's (done: the
** items' banks, the catalogue, alight[0] and pc_lamp; a chunk's things the maker's list, wrec.stock, a body the
** denizens' intent); 2.4 bodies and blows (done: the actors' bodies the world's, the denizens their minds, saying
** what each means to do, their intents; den_seq, the blow posted, every blow struck, the denizens' events and the fights'
** words in DEN_BANK);
** 2.5 the senses for every actor, by layers, and their memory (done: the chunks' tiles' seen and visible marks and
** R_VISITED the senses', the world's changes to a square keeping them; the denizens seen the senses' to decide, in
** sight; each denizen's senses asked of them, dsense; DUNGEON.md's perception as layers); 2.6 game logic out of the UI
** (done: way_open, the theme's puzzle judged by the world, IO_PUZZLE; a thing walked over to and taken up, I_TAKE); 2.7
** the character's state home (done: gait, watch, the stance, what it strikes with, the UI's requests, WQ_SET, and the blow's
** intents; the body's position the world's, pc_pos and each actor's; the game begun, WQ_START: round, tpr, pace; a
** game carried on the world's to read back, its world.dat: now, the character's place, the strata's records; paused,
** WQ_SET; quit, I_QUIT).  The known ones are none: Phase 2's goal for the writer check.
**
**   own:
**   own bank(0) none                                        (The header's room: what no line below names)
**   own hub.magic ui
**   own hub.version ui
**   own hub.seg ui
**   own hub.sem ui
**   own hub.task[*] each                                       (Each task's own number, as it attaches)
**   own hub.beat[*] each
**   own hub.cq commands +ui                                    (The command parser's: the UI's request)
**   own hub.tick world                                         (The clock: the world's alone)
**   own hub.now world
**   own hub.round world                                        (The game begun: the UI's WQ_START)
**   own hub.tpr world
**   own hub.paused world                                       (The UI's pause and quit: its requests, WQ_SET, I_QUIT)
**   own hub.hold world
**   own hub.quit world
**   own hub.pace world
**   own hub.pc_lump ui                                         (dq0 -J, the tests's: the reach in one lump)
**   own hub.test_start ui                                      (The game's start: dq0's arguments)
**   own hub.resume ui
**   own hub.savedir ui
**   own hub.seed ui
**   own hub.dice ui
**   own hub.pcstatus referee                                   (The referee's words)
**   own hub.pc_lamp world
**   own hub.pc_fuel world                                      (Its light's minutes left: slice 4.1's)
**   own hub.pc_left world
**   own hub.pc_chartk world                                    (What the things to draw with are in)
**   own hub.pc_chart world                                     (Its map making, by what it carries: slice 4.2's)
**   own hub.pc_map world
**   own hub.pc_drawn world
**   own hub.pcsum referee
**   own hub.look senses +world                                 (The world's look asked)
**   own hub.mapq maker +ui
**   own hub.mreq[ASK_WORLD] maker +world
**   own hub.mreq[ASK_DENIZENS] maker +denizens
**   own hub.mreq[ASK_SENSES] maker +senses
**   own hub.mreq[ASK_UI] maker +ui
**   own hub.change_lock ui                                     (The change records' lock: made with the hub)
**   own hub.wreq world +ui                                     (The UI's requests of the world)
**   own hub.ireq world +ui                                     (The UI's requests of the things)
**   own hub.stock world +senses                                (The senses' request: a chunk's things put down)
**   own hub.pview world                                        (A portal looked at closely: the UI's wreq's)
**   own hub.dig_name world
**   own hub.dig_better world
**   own hub.dig_kind ui
**   own hub.dig_tool world
**   own hub.dig_wear world
**   own hub.dig_t world
**   own hub.dtask world                                        (Each actor's long task: the minds read it)
**   own hub.dgo world                                          (An actor's going, its noticing's: one13's)
**   own hub.iq_head ui                                         (The UI's intents: its ring)
**   own hub.iq ui
**   own hub.iq_tail world                                      (Its reader's place)
**   own hub.eq_head world                                      (The world's events)
**   own hub.eq world
**   own hub.slot[SLOT_WORLD] referee +world
**   own hub.slot[SLOT_UI] referee +ui +world +denizens         (The UI's, lent to those asking for it)
**   own hub.dslot referee +denizens
**   own hub.pc world                                           (The character's body, actor 0: the world's, its
**                                                                hiding its state's, ST_HID; a game carried on, its
**                                                                world.dat's; its pace the UI's request, WQ_SET)
**   own hub.actor[*] world                                     (A denizen's body: the world's)
**   own hub.actor[*].name denizens                             (Its mind, its record: the denizens')
**   own hub.actor[*].den denizens
**   own hub.actor[*].attitude denizens
**   own hub.actor[*].faction denizens
**   own hub.actor[*].foe denizens
**   own hub.actor[*].kind denizens
**   own hub.actor[*].remains denizens
**   own hub.actor[*].timid denizens
**   own hub.actor[*].did denizens                              (Its things', the outfits' gear: 2026-10-27)
**   own hub.actor[*].hx denizens
**   own hub.actor[*].hy denizens
**   own hub.actor[*].hsn denizens
**   own hub.actor[*].body denizens                             (Its kind's body: the words for its getting up, 26)
**   own hub.actor[*].heart denizens                            (Its morale: the field and its bonds, 27)
**   own hub.actor[*].lead denizens
**   own hub.actor[*].power denizens
**   own hub.actor[*].mood denizens
**   own hub.actor[*].serve denizens
**   own hub.actor[*].contact denizens
**   own hub.actor[*].bonds denizens                            (Its bonds as last reckoned, 28)
**   own hub.dsave denizens +ui
**   own hub.den_seq world
**   own hub.agear world                                        (Each actor's things at a look: 2026-10-27)
**   own hub.alight world                                       (Each body's lights: the one-path plan's, 2026-11-23)
**   own hub.pc_tx world
**   own hub.pc_ty world
**   own hub.dq_head world                                      (The denizens' events: the world's)
**   own hub.way_open world                                     (The puzzle's: the world's, by the theme's rules)
**   own hub.sway denizens +ui
**   own hub.rs_out world                                       (The tools a use got out, part reach_more's, hands_free's: 2026-11-03)
**   own hub.rs_home world
**   own hub.rs_place world
**   own hub.rs_nout world
**   own hub.ropes world
**   own hub.rope_in world
**   own hub.ldir world
**   own hub.rlo world
**   own hub.rhi world
**   own hub.watch world
**   own hub.pc_going world
**   own hub.pc_auto world
**   own hub.pc_skew world                                      (Its bearings: the world's, by the referee's tests)
**   own hub.pc_lost world
**   own hub.pc_sides world                                     (What a dark walk's felt either side, its beats' WB_SIDES)
**   own hub.tb world                                           (The time of day it believes: the world's, 2026-10-31)
**   own hub.di_head denizens                                   (The denizens' intents: their ring)
**   own hub.di denizens
**   own hub.di_tail world                                      (Its reader's place)
**   own hub.den_go world                                       (The denizens' turn: the turns pace's)
**   own hub.dsense senses +denizens                            (An actor's senses: the denizens' request)
**   own hub.ui_cmd ui                                          (A command in hand: the look and the minds give way)
**   own hub.ui_keys ui                                         (A line being typed: the world's long jobs hold back)
**   own hub.ui_kt ui                                           (Since when)
**   own hub.starting ui +world                                 (The game's start: the sound naps)
**   own hub.ui_giving ui                                       (A command being given: the turns pace waits)
**   own hub.ui_eq ui                                           (The events it's seen to: the turns pace waits)
**   own hub.ui_dq ui                                           (And the denizens')
**   own hub.w_hush world                                       (Ti4's hold: the news a long task's turn is held for,
**   own hub.ui_hush ui                                         (and the UI's quiet after it seen: hold's)
**   own hub.w_line world                                       (The news before a line all posted: its keys drawn)
**   own hub.w_fight world                                      (Its fight under way: a line's keys held for)
**   own hub.w_bseen world                                      (A blow's seen marks as it begins: fight_begin's)
**   own hub.vsaved world                                       (The region files' versions: the world's, as it
**   own hub.vbase world                                        (begins and keeps a game)
**   own hub.vlo world
**   own hub.vhi world
**   own hub.small ui                                           (dq0 -C)
**   own hub.gear ui                                            (dq0 -K)
**   own hub.pc_task world                                      (The character's long task: slice 4.0's)
**   own hub.pc_noise world                                     (How loud it is: slice 4.5's, the world's)
**   own hub.pc_mask senses                                     (The background where it is, the senses' sound
**   own hub.pc_bg senses                                       (layer's; the stratum's draught, the air's)
**   own hub.air_h senses
**   own hub.air_s senses
**   own hub.pc_clank world                                     (The character's armour, its creep's Stealth: the
**   own hub.pc_qp world                                        (world's, slice 4.6's)
**   own hub.pc_qg world
**   own hub.pc_hw world
**   own hub.nolurk world
**   own hub.hlook denizens +world                              (Its looks the minds', cleared as it hides)
**   own hub.pc_qat world
**   own hub.pc_flm world                                       (The character's flame's news in the air: 2026-10-31)
**   own hub.folk denizens                                      (Each actor a person, "they": 2026-11-17)
**   own hub.gwel denizens                                      (Each actor's welcome to a gift: one17c's)
**   own hub.way_want senses +maker +world                      (A look one way's rest: the user's, 2026-11-18)
**   own hub.sens senses                                        (Each actor's senses: one path, 2026-11-19)
**   own hub.dsense_whom denizens +world                        (A sense's target: the asker's)
**   own hub.ui_enter ui                                        (Each line's Enter: the give-way's, 2026-11-19)
**   own banks(1,PLAN_BANKS) maker                              (The plans: grown from the seed)
**   own banks(CACHE_BANK(0),CACHE_BANKS) none                  (The chunks' cache: its room past three chunks)
**   own chunk maker                                            (A chunk: made from the seed)
**   own chunk.tile maker +senses +world                        (Its squares: the senses' memory in them, seen and
**                                                                seen now, drawn; the world's changes, a square dug, a
**                                                                pit opened, store.c's change, the seen marks kept)
**   own chunk.kept maker +senses                               (The character's memory of it: the senses', as it
**                                                                looks about; the maker's, its seen maps')
**   own chunk.room[*].flags maker +senses +world               (A room's: R_VISITED, the senses' memory, come into;
**                                                                R_LIT, its sconce's light, the world's ROOM_LIT)
**   own chunk.portal maker +world                              (Made from the seed; worked by the world, each change
**   own chunk.trap maker +world                                (made in the chunk as it keeps its record: a state,
**   own chunk.elev maker +world                                (a harm, a square dug, an opening: dq0w/store.c)
**   own chunk.nopen maker +world
**   own chunk.open maker +world
**   own chunk.air maker +world                                 (Its bad air: AIR_STATE, store.c's, 2026-10-31)
**   own chunk.aat maker +world
**   own chunk.wet maker +world                                 (A well's water at its foot: WELL_WET, store.c's, 2026-11-06)
**   own chunk.wlev maker +world
**   own chunk.wany maker +world
**   own bank(CAT_BANK) world                                   (The catalogue: the world's)
**   own bank(KIND_BANK) world                                  (Its kinds: the world's, the theme's after them)
**   own banks(KIND_BANK+1,ITEM_BANKS) world                    (The items' places and states)
**   own bank(DEN_BANK) world                                   (The denizens' events)
**   own bank(DEN_BANK,SND_AT,FIGHT_AT) sound                   (The sounds: cleared as the hub's made)
**   own bank(DEN_BANK,FIGHT_AT,FIGHT_AT+NFIGHTS) world         (The fights' words)
**   own bank(DEN_BANK,TJ_AT,TJ_AT+1) world                     (The traces' journal: the passings, slice 4.1's)
**   own bank(DEN_BANK,KEPT_AT,KEPT_AT+1) denizens              (The places kept lit: cleared as the hub's made)
**   own bank(LOOK_BANK) senses
**   own bank(THEME_BANK) ui                                    (The theme, the shortcuts and the names given)
**   own bank(THEME_BANK,THEME_PLACE,ALIAS_AT) maker            (The pieces' places)
**   own bank(SIGHT_BANK) senses                                (What the character perceives, the denizens seen too;
**                                                                a look one way's own, WAY_SEEN)
**   own bank(UI_BANK) ui
**   own uirec.map maker +ui
**   own uirec.maplay maker +ui                                 (Its squares' layers: slice 4.2's)
**   own uirec.things_text world +ui
**   own uirec.ixn world                                        (What it carries: the UI's first words, 2026-11-06)
**   own uirec.ix world +ui                                     (Its letters swapped: "letter d as t", caps.c's)
**   own uirec.ixk world
**   own uirec.ixks world
**   own uirec.ixq world                                        (How many each is: counted first words, 2026-11-18)
**   own uirec.low world +ui                                    (The letters of what it carries: the save's, the UI's)
**   own uirec.lowt world +ui
**   own uirec.cap ui                                           (The capitals of what it's seen)
**   own uirec.tread world                                      (The traces read: I_TRACE's reply)
**   own uirec.trtext world                                     (Their words)
**   own uirec.wkept world                                      (The UI's request kept: things.c's, IO_ASKED)
**   own uirec.ans ui                                           (Its answer, a command's first part's: main.c's)
**   own uirec.dkept world                                      (The actors' long tasks kept with the game: wgame.c's)
**   own uirec.pcwant world +ui                                 (The character's want: the referee's, step 12's)
**   own uirec.dmeal world +denizens +referee +ui               (Each body's rations begun: the referee's, one19's)
**   own uirec.dwant world +denizens +referee                   (The actors' want: the referee's, one19's; its scene's)
**   own uirec.wdue world                                       (The referee's next watch: wtend.c's)
**   own uirec.tplan world                                      (Each tender's plan: wfeed.c's, one18b's)
**   own bank(WORLD_BANK) maker                                 (The cache's table)
**   own wrec.strata world                                    (The strata's records: the world's dungeon)
**   own wrec.grown maker                                       (A stratum's record as its plan's grown: M_PLAN's)
**   own wrec.stock maker                                       (A chunk's things: the maker's list, the world's)
**   own wrec.cpage world                                       (The change records' pages: the world's, store.c)
**   own wrec.cstamp world
**   own wrec.cgen world
**   own wrec.pools world                                       (Lamp oil's pools on the floor: wpool.c's, H15)
**   own wrec.dwater world +denizens                            (Each body's water: its out the minds', one13's)
**   own banks(CHANGE_BANK(0),CHANGE_BANKS) world
**   own bank(CMD_BANK) ui                                      (The commands text: the UI writes it, dq0c reads it)
**   own bank(CMD_BANK,HUB_WINDOW+CQ_CMD,HUB_WINDOW+CQ_CMD+CMD_SIZE) commands  (dq0c's reply: a line's command)
**   own wrec.cslot[*].used maker +world                        (A chunk stocked, CS_FRESH: the world's mark taken)
**   own wrec.cslot[*].stamp maker +world +denizens +senses +ui     (Each chunk's reader's stamp, as it finds it)
**   own wrec.stamp maker +world +denizens +senses +ui
**   own wrec.inuse[ASK_WORLD] world
**   own wrec.inuse[ASK_DENIZENS] denizens
**   own wrec.inuse[ASK_SENSES] senses
**   own wrec.inuse[ASK_UI] ui
**   own hub.scene none                                         (A test's scene: the harness's, no task's)
**   own hub.scene_w world                                      (Its parts carried out, each by its owner)
**   own hub.scene_d denizens +world                           (The world's, a scene with none of the minds')
**   own hub.sc_said ui                                         (A test's start: dq0 -S's)
**   own hub.sc_hour ui
**   own hub.sc_sky ui
**   own hub.sc_air ui
**   own hub.sc_well ui
**   own hub.sc_furn ui
**   own bank(CMD_BANK,HUB_WINDOW+SCENE_AT,HUB_WINDOW+SCENE_AT+SCENE_SIZE) none   (A scene's ops: the harness's)
**   own hub.scene_m maker +world                               (The maker's part, or the world's word it has none)
**   own hub.dkey referee                                       (The keyed dice's keeping: dice2)
**   own hub.rig referee                                        (A test's rigged dice: its scene's SCN_HUB, dice2)
**   own hub.ui_want ui                                         (The lockstep turns pace: what the UI's set going,
**   own hub.w_idle world                                       (all of it done, the world's: lock1's, 2026-11-24)
**   own hub.mk_nap maker +world                                (The maker out of the events' rings: lock2's F1; rung once, one14's)
**   own.
*/

/* ---- A test's scene (phase C's scene builder, scene1, 2026-11-24): what a test sets up, said to the game and done by
** each fact's owner to its own state, between its intents, so no copy of another task's writes it back (the tests'
** pokes it replaces lost their writes so: OPEN.md's G18 and X1).  The tests' harness (tests/lib/dq0.js's dq0Scene)
** writes the ops at SCENE_AT in CMD_BANK, then hub.scene, the scene's number; the world, at the top of its loop (no body
** of an intent's in hand), does its own (SO_HUB, SO_DUE, SO_EVENT) and asks the referee its (SO_RS: rs.h's RS_SCENE),
** then sets scene_w; the maker, at the top of its loop, its own (SO_MHUB: a chunk's own bytes, the cache's), and sets scene_m (the
** world sets it, a scene with none); then the minds theirs at the top of their loop (SO_DHUB, SO_REC, SO_INTENT), and
** set scene_d.  A
** line typed waits for that before it's posted to the parser (the UI's cq_post): the scene's in place as its command's
** carried out.  An op: its kind, its payload's length, the payload; SO_END after the last.  Each task's code for it is
** in a swapped part of its own (scene), swapped in only for a scene */
#define SCENE_AT        0x1800                  /* (In CMD_BANK, past the command's reply) */
#define SCENE_SIZE      0x0800
enum {
    SO_END,
    SO_HUB,                                     /* The world's: bank, offset (2), then the bytes (the hub's, those the
                                                **   table above gives the world to write) */
    SO_DHUB,                                    /* The minds': the same (an actor's mind's fields, the denizens') */
    SO_REC,                                     /* The minds': their records' bank (den.h's struct pop at $8000), the
                                                **   offset (2), then the bytes */
    SO_INTENT,                                  /* The minds': an intent posted as a mind would (struct msg's bytes) */
    SO_RS,                                      /* The world's to ask the referee: RS_SCENE's actor, a, b, c, w1 (2) and
                                                **   x[4-7] (4) */
    SO_DUE,                                     /* The world's: a job of its made due at once (DU_*) */
    SO_MHUB,                                    /* The maker's: as SO_HUB (a chunk's own, the maker's alone) */
    SO_WRAM,                                    /* The world's own main RAM: an address (2, the build's label's), the bytes */
    SO_DRAM,                                    /* The minds' own main RAM: the same */
    SO_EVENT                                    /* The world's: an event it posts as its own (struct msg's bytes) by
                                                **   hub_event, at the ring's head as it is then, the head moved on
                                                **   after the bytes: a reader sees it whole, whatever was posted since
                                                **   the scene was built (one15c's: a poke's head and its bytes two
                                                **   SO_HUB writes, the UI reading the slot between them) */
};
#define SCENE_LINE      0x80                    /* (hub.scene's: a line's Enter's scene, the line waiting for it; the
                                                **   rest its number) */
#define DU_BURN         1                       /* (SO_DUE's: the lights' minute, */
#define DU_TRACE        2                       /*   the traces' journal taken in, */
#define DU_HOLD         3                       /*   or the journal held, none of it to take in yet) */
#define SC_HOUR         0x01                    /* (sc_said's, a test's start: the hour the game begins (0x80 and more,
                                                **   no day), */
#define SC_SKY          0x02                    /*   the sky (0 none at all; else every room both, a shaft always), */
#define SC_AIR          0x04                    /*   the air (0 no bad air; KS, every chunk a pocket of kind K, rs.h's
                                                **   AQ_*, strength S), */
#define SC_WELL         0x08                    /*   a well's foot (0 a sump, 1 a cistern, 2 a sump with a way on, 3 a
                                                **   cistern with one), */
#define SC_FURN         0x10                    /*   the rooms' furniture (0 none placed)) */

#define HUB     ((struct hub*) HUB_WINDOW)
#define DSLOT   ((struct req*) HUB->dslot)
#define HUB_FREE        2048                    /* (Bank 0's room kept free, at least) */
typedef char hub_fits[sizeof (struct hub) + HUB_FREE <= 0x2000 ? 1 : -1];   /* (The header in bank 0) */
typedef char pc_body[sizeof (HUB->bodies) == sizeof (struct actor) * (1 + NACTORS) &&
                      offsetof (struct hub, actor) == offsetof (struct hub, bodies[1]) ? 1 : -1];   /* (The denizens'
                                                **   entries the bodies' from 1) */
/* (What the assembly reads of the hub, where it is, and the numbers the build's make.js files and the tests want:
** the build's, from these headers as cc65 lays them out, games/dq0/hubgen.js: obj/gen/dq0hub_*.inc, dq0hub.json) */
typedef char snd_fit[sizeof (struct sndhead) <= 48 && SND_QUEUE + 1024 + 128 + 512 <= 0x2000 ? 1 : -1];
typedef char recs_fit[sizeof (struct sight) <= 0x1000 && sizeof (struct uirec) <= 0x2000 &&
                      sizeof (struct wrec) <= 0x2000 ? 1 : -1];
typedef char snd_fits[(char*) (KEPT_AT + 1) - (char*) 0x8000 <= 0x2000 ? 1 : -1];   /* (DEN_BANK's: the places
                                                **   kept last) */

/* hub.c */
int __fastcall__ hub_create (unsigned char banks);      /* The UI's: the segment, its doorbells: 0, or -1 */
int __fastcall__ hub_attach (unsigned char seg, unsigned char me);    /* A child's: 0, or -1 */
void __fastcall__ hub_map (unsigned char bank);         /* The hub's bank at $8000 */
unsigned hub_here (void);                               /* Where the window is (for hub_back) */
void __fastcall__ hub_back (unsigned w);                /* The window put back where hub_here found it */
unsigned long hub_now (void);                           /* The clock, read whole */
void __fastcall__ hub_ring (unsigned char t);           /* Task t's doorbell rung */
unsigned char __fastcall__ hub_send (const struct msg* m);  /* An intent to the world (the UI's): 1 sent, 0 full */
unsigned char __fastcall__ hub_take (struct msg* m);    /* An intent (the world's): 1, or 0 none */
void __fastcall__ hub_event (const struct msg* m);      /* An event (the world's) */
unsigned char __fastcall__ hub_next (unsigned* place, struct msg* m);  /* The next event after place: 1, or 0 */
void __fastcall__ hub_devent (const struct msg* m);     /* A denizens' event (the denizens' task's) */
unsigned char __fastcall__ hub_dnext (unsigned* place, struct msg* m);  /* The next denizens' event: 1, or 0 */
int __fastcall__ hub_spawn (const char* path, unsigned char t, const char* more);   /* A task of the game's */
int __fastcall__ hub_run (const char* path, const char* args);  /* A program (its arguments each 0-ended, then an
                                                        **   empty one): its task, or -1 (hy_spawn without stdio) */
int __fastcall__ hub_join (unsigned char task);         /* A task waited for: its status, or -1 */
void __fastcall__ hub_post (void* q, unsigned char t);  /* A request (struct rqh first) posted to task t, rung */
unsigned char __fastcall__ hub_wait_t (void* q, unsigned char ticks);   /* Its reply waited for, ticks at most (0:
                                                        **   till it's there): 1 there, 0 not yet (or the game's end) */
#define hub_wait(q)     hub_wait_t ((q), 0)
#define hub_posted(q)   ((q)->state == REQ_POSTED)      /* (The owner's: a request there to answer) */
void __fastcall__ hub_reply (void* q);                  /* A request answered (the owner's): the asker rung */
void __fastcall__ hub_sleep (unsigned char ticks);      /* This task asleep on its doorbell, ticks at most */
void __fastcall__ hub_nap (unsigned char ticks);        /* (The UI's) The same, the rings that came with it taken */
void* __fastcall__ hub_call (void* q, unsigned char t);  /* hub_post, then hub_wait: the request (set REQ_FREE
                                                        **   when its reply's taken) */
#define hub_ask(s)      ((struct req*) hub_call (&HUB->slot[s], T_REFEREE))     /* (The referee asked, slot s) */

/* ---- The one give-way (modules/dq0lib's gw.s, its GW_HELD: ONE-PATH.md's 2.6, the sense audit's 3.5, 2026-11-19):
** a task's work held back while the UI's command is in hand or a line's being typed, at the real paces, on real ticks,
** one rule for every task (the world's denizens' intents and its long jobs, the minds, the senses' answers to them, the
** maker's making ahead); each task's own state a struct gw, a line's hold its own.  gw_held (s, flags): 1, held */
#define GW_CMD          100                     /* Real ticks a task waits for the UI's command in hand, each line's
                                                **   (its answer first; 50, 100 and 30 tenths before) */
#define GW_KEYS         600                     /* Real ticks it waits while a line's keys go on (three seconds) */
#define TURN_QUIET      8                       /* The turns pace's quiet (Ti4's), real ticks: from the UI's words' being
                                                **   out on the console to its look at the keys, a line begun in it taken
                                                **   at the turn after them (ui_hush's); a twenty-fifth of a second, 143,000
                                                **   cycles, a player's first key at the words.  At a real pace's long wait,
                                                **   the world's hold from the news it saw (dq0w.c's turn_held) */
#define GW_PACE         1                       /* (Its flags) the turns pace the hub's pace's (a long wait held as
                                                **   well), not tpr's 0 */
#define GW_NOKEYS       2                       /*   a command in hand alone, not a line's keys */
#define GW_LOOK         8                       /*   a look one way's rest awaited (way_want) in hand too */
#define GW_ALL          16                      /*   held while anything's in hand, no limit (the world's time
                                                **   believed: it runs at the next pass that's free) */
#define GW_REST         32                      /*   at the real paces (tpr), a look one way's rest awaited: held, no
                                                **   limit (speed7's den_held); alone, that test only */
#define GW_HELD_X       0x69                    /* (The library's entry: dq0lib.s's jump table) */
struct gw {
    unsigned char   st, sq, cm, ks;             /* (The hold: 0 none, 1 since t0, 2 run out; its line's seq, ui_cmd,
                                                **   ui_keys) */
    unsigned char   en;                         /* (Its line's ui_enter) */
    unsigned        t0;                         /* (Its start, the ticks') */
};
unsigned __fastcall__ lib_x (unsigned char e);  /* (dq0lib.inc's: the library's entry e, an XCALL) */
#define gw_held(s, f)   (*(void**) 2 = (s), *(unsigned char*) 4 = (f), (unsigned char) lib_x (GW_HELD_X))
                                                /* (Its arguments the call registers r0, r1: the hub's header in the
                                                **   window) */

#endif
