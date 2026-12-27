/*
** dq0d.c - Dingus Quest Zero's denizens (DENIZENS.md): a task of its own, started by the UI (dq0d SEG ROLE LIBDIR:
** the hub's segment, its role there, hub.h, and the game's lib folder).  As each stratum's plan is grown, it decides
** the stratum's populations: as the history left them, if the theme has inhabitants of its own (the save folder's
** theme file, its faction lines: pop.h), each faction's lairs as popgen gives them (bank/popgen, a bank program,
** bankprog.h's: their kinds and how many, its leader in its home); else the stand-in's, by the stratum's style
** and its depth, from the kinds the theme names (kinds.txt, the game's bestiary, made lib/dq0/dq0d.dat, read into a
** bank of its own as it starts): the lairs, where they lie in the plan, and the denizens of each, a record each from
** then on; so nothing is made up as the character turns a corner.  As the
** character comes near a lair (its chunk, or one beside it), its denizens are placed in it, each on a square of its
** own (the chunk made, the maker's, if it isn't yet); and those near the character are actors (the hub's: the world
** keeps the character out of their way, the senses see them), each deciding what it means to do by its kind and what
** it senses, saying so (its intents, the hub's di: the world moves their bodies, by the character's rules, and
** strikes their blows): to wander about its lair (a few squares, or a wide range), to keep to it, to watch the
** character, to keep its distance from it (a shy one), to come towards it (a bold one), to strike at it.  It senses
** through its own senses: it sees the character as far as its sight goes by the character's light (or its
** darkvision, with none), along a line clear of rock, walls and shut doors; it hears it moving, nearer.  At the turns
** pace it acts only in its turn (the hub's den_go: the world's, at each slice of the clock, hub.h's TURN_SLICE, and
** after the world's own work), and says when it's done (I_DONE), so they act through all the time what the
** character does takes, the same whatever the tasks' timing: those out of its sight and not sensing it coarsely, a
** few squares a while.  Those out but away from the character (not actors) move coarsely too, to squares about their
** lairs in chunks that are made (roam): their records are its own.  No two are on a square, nor any on the
** character's or where it's going.  Each has an attitude to the character, its faction's to begin with (its
** record's: the theme's, or the stand-in's, factions.txt's), moved by what happens and by the character's
** words (the UI's request, the hub's sway: the referee's test), and acts by it: the hostile come at the character, an
** ally follows it and takes its requests; factions hostile to one another keep off one another.  (Their own exploring
** comes later.)
**
** As it decides a stratum's populations it says which places are kept lit (DUNGEON.md: light kept): each lair of a
** kind that keeps lights (kinds.txt's f), its chunk and its keepers' range, in the hub's places kept (KEPT_AT), the
** stratum marked done there (the world waits for that before its first chunk's made, the maker stocks by it); and as
** a lair's last keeper dies, its keeping's gone (its torches burn down from then: the world's).
**
** Its records (the lairs, the denizens) are in a bank of its own, a record at a time copied out, a cache (move 2.8:
** no fixed count of them): each region's (the frame's, 256 squares each way: a lair's by its chunk's first square, a
** denizen's by its square, or, not placed yet, its lair's; no stratum's record wanted to find it) all in it or none, those round the character's always (one each way), the rest in
** the save folder (dnSXXYY.dat, a version each time it's written), read in as they're wanted, put out (the one least
** lately wanted: the record store's, ../dq0/rp.h, its table's too) as a record's wanted and there's none free; each denizen and each lair known
** by a number of its own, never another's (a name given, a denizen's lair), its record's place the cache's.  Kept
** with the game (dq0 -d: the UI asks, the hub's dsave), the save folder's dens.dat: the bank as it is, its regions'
** table in its head.
**
** Its code that's seldom called is in swapped parts (../dq0/swap.inc: run in the main RAM's top, a part at a time,
** copied there from the overlays' file's banks, LIBDIR/dq0d.ovl, as it's called; bank.s's stubs): part populations, the
** populations, the records paged; part sway, the character's ways with a denizen, and harmed; part placing, the placing; part
** 4, the records kept, the task's start (the kinds read in, popgen loaded),
** and what its actors seldom do (one made an actor or no longer one, killed, an ally come along, a cornered one's
** dart); part senses, the senses' own (a hunter's stalk, a scent followed, one drawn on); part morale, morale (HOUSE.md's: the
** field about an actor and its bonds to its leaders, reckoned as it engages and as one near it falls; its kin
** dismayed, a leader's loss known); part succession, succession, and the bonds aged by the clock (a dead leader's
** post taken by the most influential of those below it).
** The blows its actors strike and take are the world's, told as the denizens' events (E_FIGHT): it takes them to heart
** (fought: fleeing, dismay, harmed, a death recorded).
*/

#include <fcntl.h>
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <bankprog.h>
#include <dice.h>
#include <hydra.h>
#include "../dq0/hub.h"
#include "../dq0w/world.h"
#include "lore.h"
#include "pop.h"
#include "den.h"
#include "../dq0/rp.h"
#include "../dq0/lnzp.h"

#pragma static-locals (on)                      /* (Its locals static: quicker, and nothing here is reentered) */
#pragma local-strings (on)                      /* (A function's strings beside it: a swapped part's in it) */

/* ---- The swapped parts' stubs (bank.s's) */

void __fastcall__ populate (unsigned char n);   /* Part populations */
void __fastcall__ place (unsigned char i);
void __fastcall__ keep (unsigned char back);    /* Part records */
unsigned char __fastcall__ rec_new (unsigned char lair);
unsigned char __fastcall__ s_reg_need (unsigned char sn, unsigned char rx, unsigned char ry);   /* (Part populations's own calls) */
unsigned char __fastcall__ s_rec_new (unsigned char lair);
void dneed (void);
void __fastcall__ harmed (unsigned char k);     /* Part sway */
unsigned char __fastcall__ stalks (unsigned char k);
unsigned char __fastcall__ scent (unsigned char k);
unsigned char __fastcall__ draw_on (unsigned char k);
void sway (void);
int __fastcall__ start (char** argv);          /* Part start */
void __fastcall__ enlist (unsigned char i, unsigned char k);
void __fastcall__ retire (unsigned char k);
void __fastcall__ killed (unsigned char k);
unsigned char __fastcall__ along (unsigned char k);
unsigned char __fastcall__ dart (unsigned char k);    /* Part bodies_rare (its bodies, 2026-10-31; part records's room) */
unsigned char __fastcall__ hungry (unsigned char k);
unsigned char __fastcall__ home_room (unsigned char k, unsigned char sn, unsigned ox, unsigned oy);
void __fastcall__ rob_to (unsigned char k);
void met (void);
unsigned char __fastcall__ name_of (unsigned id);
void __fastcall__ kept_file (int fd, unsigned char back);
unsigned char depth (void);
unsigned char __fastcall__ rests (unsigned char k);
unsigned char __fastcall__ homes (unsigned char k);   /* Part bodies_rare (a robber's takings home, 2026-11-23) */
unsigned char __fastcall__ fends (unsigned char lim);
void __fastcall__ dismay (unsigned char k);    /* Part morale (morale) */
void __fastcall__ heart (unsigned char k);
unsigned char __fastcall__ foes (unsigned char k);   /* Part foes (one16's): its target an actor, at it; 0xFE none */
void __fastcall__ two (unsigned char k);        /* Part foes: a blow between two actors taken to heart */
void age (void);
void __fastcall__ succeed (unsigned char x);   /* Part succession */
unsigned char __fastcall__ ally (unsigned char k);   /* Part senses (slice 4.8's: an ally's turn, its errands) */
unsigned char __fastcall__ lit_want (unsigned char k, unsigned char al);   /* Part senses (a light of its own lit: one11's) */
void __fastcall__ aside (unsigned char k);
void __fastcall__ gift (unsigned char k);
void __fastcall__ regard (unsigned char f, unsigned char pts);
unsigned char __fastcall__ daily (unsigned char k);  /* Part day_kept (the day's, 2026-10-31) */
unsigned char __fastcall__ wander (unsigned char lim);
unsigned char __fastcall__ sched (unsigned char k, unsigned id);
void __fastcall__ coarse (unsigned char k, unsigned lim);   /* Part day_kept */
void rfound (void);                             /* Part body_found: a record's rounds finding a body (2026-11-02) */
void __fastcall__ told (unsigned char j);      /* Part morale's hook: a loss told (a body found, the day's) */
unsigned char __fastcall__ found (unsigned char k);
void hour (void);
unsigned char enlist_near (void);               /* Part enlist_near (the main RAM's room, 2026-10-31): 1, broken off */
unsigned char __fastcall__ plan (unsigned char k);   /* Part day's: an actor's day and its place (leisure's, 2026-10-31) */
void __fastcall__ roused (unsigned char k, unsigned char was);   /* Part day_kept's: a pastime let go */
unsigned char __fastcall__ hid_mind (unsigned char k);   /* Part hiding: hiding oneself (HM_*: HOUSE.md's) */
#define HM_LOOK         0x00                    /* (hid_mind's k |: senses', a look at the character hidden: is it sensed; */
#define HM_LURK         0x40                    /*   decide's, one hidden, what it does; */
#define HM_AMBUSH       0x80                    /*   one sensing the character, whether it lies in wait instead; */
#define HM_FILCH        0xC0                    /*   a foe beside the character at rest: a robber robs it as it lies) */
#define LURK_T          1200                    /* (Tenths: how long it lies in wait, two minutes) */
unsigned char __fastcall__ dig_way (unsigned char k);   /* Part tunnellers (the tunnellers', slice 4.11's) */
unsigned char __fastcall__ work_dig (unsigned char k);  /* Part tunnel_work (their work's digs, the builders', slice 4.11's rest) */
unsigned char nearby (void);                    /* Part lairs_near: the lairs near placed (the main RAM's room, 2026-11-01) */
unsigned char __fastcall__ door_way (unsigned char k);  /* Part doors: a door worked (Phase 3C's one path, 2026-11-02) */
unsigned char __fastcall__ take_way (unsigned char k);  /*   a thing taken up */
void __fastcall__ robs (unsigned char k);       /* Part bodies (its foe helpless: robbed, or left) */
unsigned char __fastcall__ shies (unsigned char k);
void __fastcall__ feel (unsigned char k);       /* Part bodies_rare (2026-11-02: the main RAM's room, the ways'; with hungry: no copies
                                                **   back and forth each decision, dq0dig's 6,700) */
unsigned char __fastcall__ way (unsigned char k);   /* Part ways: a way followed (2026-11-02) */
unsigned char __fastcall__ idle (unsigned char k);  /* Part idle: its idle choice (leash's round 2) */
unsigned char __fastcall__ wfind (unsigned char k);     /* Part way_find: a way found (2026-11-02) */
/* ---- Each denizen's mind, one record (GAME-CRITIQUE.md's E15, ONE-PATH.md's 2.6, 2026-11-19): who it is, what it
** knows, what it wants and what it's doing, an entry for each actor (its body the world's, the hub's
** actor; its sheet the referee's).  Laid out by field (md.lsx[k], not md[k].lsx): the 6502 indexes an array of bytes
** in one instruction, a record's field by a multiply, so each field's an array and the record is the struct whole.
** Made fresh as a denizen's enlisted into the entry (mind_fresh: every field, so none is a last actor's; then what
** s_enlist and enlist_near set).  Ready for what's to come: searching by each one's nature (the user's "searching
** is anyone's": its target, here), and talk that remembers (what it knows) */
struct mind {
    /* ---- Who it is (its record's, set as it's enlisted) */
    unsigned char akind[NACTORS];            /* Each actor's kind, and its lair's home */
    unsigned ahx[NACTORS], ahy[NACTORS];
    unsigned ahr[NACTORS];                   /* (A lair keeper's lair's room, its squares across (the low byte) and
                                                **   down: its record's, s_place's; 0 none.  apart.s's fromhome reads it:
                                                **   leash's round 2) */
    unsigned char awater[NACTORS];           /* (Each actor's, its kind's: enlist's; | WA_WINGS, a winged body's) */
    unsigned char akb[NACTORS];              /* (Each actor's faction's bit in a trap's knowers: world.h's TRAP_KB) */
    /* ---- What it knows (its senses' last, the character as it last sensed it) */
    unsigned char sgen[NACTORS], sres[NACTORS];  /* (Each actor's senses as they were last: of sense_gen, there) */
    unsigned sax[NACTORS], say[NACTORS];
    unsigned long alert[NACTORS];            /* (Each actor still and facing a noise it heard till then) */
    unsigned lsx[NACTORS], lsy[NACTORS];     /* (Where each last sensed the character: an ally follows it there) */
    unsigned char fooled[NACTORS];
    unsigned char seenfoe[NACTORS];          /* (Each one's seen the character with an enemy of its faction's) */
    unsigned char drawn[NACTORS];
    unsigned char intr[NACTORS];             /* (Each one's lair intruded on, not yet left: its attitude fallen) */
    unsigned char anear[NACTORS];            /* (Each one beside the character as it last acted: an ally comes
                                                **   along as the character goes up or down) */
    unsigned long sniffed[NACTORS];
    unsigned char shat[NACTORS];             /* (Where the character was as each last shot, or meant to: AG_NOSHOT's
                                                **   worth while it's there still, slice 4.7's) */
    /* ---- What it wants (an ally's request, its errand, a thing to loot) */
    unsigned char aorder[NACTORS];           /* (Each one's request, an ally's: its record's while it's an actor) */
    unsigned afetch[NACTORS];                /* (Each one's errand, slice 4.8's: the thing it's to fetch, its item, |
                                                **   FETCH_TRIED as it's taken up or tried, 0 none; where it lay; the
                                                **   squares it follows at, 0 beside the character) */
    unsigned afx[NACTORS], afy[NACTORS];
    unsigned char akeep[NACTORS];            /* (| AK_TAKE: one carrying a robbery's takings home, till it's there or
                                                **   gone from the character's reach, the user's C10, 2026-11-23; the
                                                **   rest an ally's errand's distance) */
    unsigned char aloot[NACTORS];            /* (Each one's next look for a thing it wants: the clock's, NOW_T) */
    /* ---- What it's doing (its way, its steps, its day, its tries) */
    unsigned char aroute[NACTORS];           /* (Each one's way, way's: 1 following one found; 0 none; else none
                                                **   looked for till the clock's NOW_T comes to it, WAY_HOLD: so a
                                                **   stuck one copies in no part each decision) */
    unsigned char lstep[NACTORS];            /* (The square of each actor's last step meant: decide's) */
    unsigned char steps[NACTORS];            /* (Each one's steps: a noise of its own every eighth) */
    unsigned char stalk[NACTORS];            /* (Each one stalking the character: its steps' loudness plus 1) */
    unsigned char stq[NACTORS], stn[NACTORS];   /* (Each one's square, its x and 16 times its y (a step's
                                                **   always another), and the TQ its stay there last journalled) */
    unsigned char fled[NACTORS];             /* (Each one fleeing the character: its turns of it left) */
    unsigned upto[NACTORS];                  /* (Each one up till then, woken or sensing the character: the clock's
                                                **   high bytes, 25.6 seconds each; part bodies's sleeper up meanwhile) */
    unsigned char aact[NACTORS];             /* (Each one's day's doing, SC_* (SC_LEISURE + its pastime), and
                                                **   where it does it, till aday: part day's plan, 2026-10-31) */
    unsigned atx[NACTORS], aty[NACTORS];
    unsigned drunk[NACTORS];                 /* (Each one's last cup, the clock's high bytes: AM_DRUNK a while
                                                **   after, DRUNK_T) */
    unsigned aday[NACTORS];                  /* (Each one's day not asked again till then, its time about: as
                                                **   upto, part day's) */
    unsigned char asrch[NACTORS];            /* (Each one's searched there, the character gone: a robber's, take_way's
                                                **   TW_SEARCH; 0 as it senses it again) */
    unsigned char slk[NACTORS];
    unsigned char atry[NACTORS];             /* (Each one's tries at a door: its way, the low two bits; the stage,
                                                **   times 4 (0 none, 1 its key tried, 2 forcing, 3 battering); how
                                                **   many, times 16) */
    unsigned char pway[NACTORS];            /* (Each one's room on its rounds, the next it walks to: its lair's
                                                **   chunk's rooms in turn) */
    unsigned char hsrc[NACTORS];             /* (The actor it last heard by the senses (0 none, 1 the character,
                                                **   another's entry + 2), and when (the
                                                **   clock's low 16 bits): its next noise within a second heard as that
                                                **   was, not asked again, a fellow's every step a storm of asks, gw2's) */
    unsigned hat[NACTORS];
    /* ---- Its target (2026-11-19) */
    unsigned char   target[NACTORS];            /* (Who it's after: 0 the character, k + 1 actor k; set as it's
                                                **   enlisted, the character, the minds' one target so far) */
    unsigned char   alit[NACTORS];              /* (Each one's next ask to light a light it carries, where it's dark to
                                                **   it: the clock's NOW_T; the one-path plan's lights, 2026-11-23) */
    unsigned char   aflight[NACTORS];           /* (Each one crossing a flight, its time on its ready the world's: not
                                                **   roused, its legs on the stairs; till it decides again) */
    unsigned char   areach[NACTORS];            /* (Each one's idle reach of home: its kind's range; a lair keeper's
                                                **   half its lair's room's length, the room its haunt (its record's,
                                                **   s_place's: part idle's); set as it's enlisted, leash's round 2) */
};
struct mind md;                                 /* (Not static: apart.s's leash, wayleash, homeref read ahx, ahy) */
typedef char leash_md[offsetof (struct mind, ahx) == 8 && offsetof (struct mind, ahy) == 24 &&
    offsetof (struct mind, ahr) == 40 && offsetof (struct mind, aloot) == 328 && offsetof (struct mind, aroute) == 336 ?
    1 : -1];                                    /* (apart.s's MD_AHX, MD_AHY, MD_AHR, MD_ALOOT, MD_AROUTE) */
#define AK_TAKE         0x80
#define WAY_HOLD(t)     ((unsigned char) (NOW_T + (t)) | 2)
unsigned wlim;                                  /* (step_for's lim, the walk's own, for way's: leash's, apart.s's, sets
                                                **   it) */
unsigned char wbias;                            /* (1: a lair keeper's leash its lair's room, as it idles or is drawn on
                                                **   (s_idle's, s_draw_on's): apart.s's fromhome, a square out of it past
                                                **   the walk's lim, wlim; leash's round 2) */
static unsigned char wayj = 0xFF;               /* (A shut door on its way: the way to it, the four's; door_way's) */
static unsigned char rb;                        /* (The ways' bank plus 1: 0 none yet, part ways's) */
#define NOW_T           (((unsigned char*) &now)[1])    /* (The clock's 25.6-second ticks, a byte: now >> 8's) */
static unsigned char door_by (void);            /* (Below) */
static unsigned char nonear;                    /* (None left near to place: nearby's, till the character moves) */
extern unsigned char ovbank[];                  /* (bank.s's: OVLS, the build's count of dq0d.cfg's) */
static unsigned char __fastcall__ wades (unsigned w, unsigned char sn, unsigned x, unsigned y);  /* (Below) */

/* ---- The kinds: the data file's (make.js's, from kinds.txt: the game's bestiary), in a bank of their own */

struct dkind {
    char            name[12];
    char            key[8];                     /* The referee's creature (its sheet, later: RS_NEW_ACTOR's key) */
    unsigned char   flags;                      /* K_* */
    unsigned char   styles;                     /* The strata's styles it lives in: a bit each (1 << ST_*) */
    unsigned char   deep0, deep1;               /* The strata it lives in, from the top down */
    unsigned char   nmin, nmax;                 /* How many in a lair */
    unsigned char   lairs;                      /* Lairs a stratum, at most */
    unsigned char   range;                      /* Squares from its lair it goes */
    unsigned char   sight, dark;                /* Squares it sees the character by its light, and with none */
    unsigned char   hear;                       /* Squares it hears it moving */
    unsigned char   step;                       /* Tenths of a second to walk a square */
    unsigned char   faction;                    /* Its faction (factions.txt's, by number: 1 the first) */
    unsigned char   mind;                       /* M_* */
    signed char     sway;                       /* Steps for (or against) swaying it, besides its attitude and mind */
    unsigned char   eyes;                       /* Its eyes' adapting to the dark: tenths to a 16th of a level (the
                                                **   senses', who keep them: DUNGEON.md's perception as layers) */
    unsigned char   form;                       /* Its size, its nature, the light it keeps to (lore.h's KF_*) */
    unsigned char   land, climate;              /* Its habitat (LA_*, CL_*: the history's, choosing a region's) */
    unsigned char   arms;                       /* How it fights (AR_*) */
};
#define K_SHY           0x01                    /* It keeps its distance from the character */
#define K_LAIR          0x02                    /* It keeps to its lair */
#define K_WAYS          0x04                    /* Its lairs are by the stratum's ways in and out */
#define K_BOLD          0x08                    /* It comes towards the character */
#define K_BONES         0x10                    /* It leaves its bones, dead (else its body) */
#define K_LIGHTS        0x20                    /* It keeps lights: a mind that uses fire, needing light (its lair's
                                                **   rooms kept lit: DUNGEON.md's light kept, slice 4.1) */
#define K_SWEEPS        0x40                    /* It keeps its lair's floors swept (no dust there, its traces
                                                **   scattered: DUNGEON.md's traces, slice 4.1) */
#define K_NOSE          0x80                    /* A hunter by smell (its nose keen, kinds.txt's 6 or more): hostile,
                                                **   it follows the character's scent where it can't sense it (scent) */
#define K_HELP(k)       ((k).styles >> 4)       /* Its way with a foe it's brought down (the character helpless:
                                                **   senseless, or in shock), by its nature (kinds.txt's ways k and r,
                                                **   make.js's, in its styles' high bits: the flags are full): */
#define H_KILLS         0x01                    /*   it finishes it (the referee's dispatch); */
#define H_ROBS          0x02                    /*   it robs it (I_ROB: the world's), and leaves it; neither, it only
                                                **   defended itself, and goes */
#define K_DIGS          0x40                    /* (Its styles' high bits too: it digs by nature, a burrower's claws, */
#define K_MINES         0x80                    /*   or with the tools it carries, a miner: kinds.txt's ways d and m,
                                                **   slice 4.11's tunnellers) */
enum { M_MINDLESS, M_BEAST, M_LOW, M_AVERAGE, M_CUNNING };   /* Its mind: nothing sways it; P_ANIMALS only; easily
                                                **   fooled, hard to reason with; neither; hard to fool */
#define KINDS           ((struct dkind*) 0x8000)
typedef char dkind_fits[sizeof (struct dkind) == 40 ? 1 : -1];     /* (make.js's records) */

/* The factions (factions.txt's: a stand-in theme's, after the kinds in the data file, the first none): each one's
** tongue, its attitude to the character as it first meets it, how it stands with each other one (AT_HOSTILE,
** AT_WARY, AT_INDIFFERENT, AT_FRIENDLY), copied out into the main RAM as it starts */
struct faction {
    char            name[12];
    char            tongue[9];                  /* ("": none; 8 letters, 2026-10-29: "sindarin") */
    unsigned char   att;                        /* AT_* */
    unsigned char   rel[NFACT];                 /* AT_*: each faction's, by number (a stand-in's: the first 7) */
    unsigned char   spare[2];
};
typedef char faction_fits[sizeof (struct faction) == 32 ? 1 : -1];
static unsigned char nfacts;
static char ftongue[NFACT][9];
static unsigned char fatt0[NFACT], frel[NFACT][NFACT];

/* ---- The records (den.h's): their head kept in the main RAM, the regions' table */
#define NOW_U           ((unsigned char) ((unsigned*) &now)[1])    /* (The want's clock: their bodies', below) */
static unsigned char wa, wd;                    /* (An actor's want as the ruleset keeps it (one19's: WORLD-MODEL.md's B9),
                                                **   read where the world puts it, WANT_GET's: the clock's high word as
                                                **   its hunger was none, and its thirst) */
#define WANT_GET(k)     (hub_map (UI_BANK), wa = UIREC->dwant.ate[k], wd = UIREC->dwant.drank[k], hub_map (0))
static struct gw gmind;                         /* (The minds' give-way, the library's: held's) */
#define DONE(n)         (hd.done[(n) >> 3] & 1 << ((n) & 7))

static unsigned char kb, pb;                    /* Its banks: the kinds', the records' */
static unsigned char knose[SND_KINDS];          /* Each kind's nose (kinds.txt's, dq0d.dat's end: the traces'), and the
                                                **   character's smell (its sweat's: the scent a hunter follows) */
static unsigned char pcsmell = 3;
static unsigned char nkinds;
static unsigned long tdens;                     /* The kinds that live in the game's theme's dungeon (theme.h's: a bit
                                                **   each, by kinds.txt's order): only those are populated */
static struct head hd;                          /* (The records' head, kept in the main RAM) */
static struct dkind K;                          /* (A kind, a lair, a denizen: copied out) */
static struct lair L;
static struct den D;
static unsigned char piece[256];                /* (The files' pieces, through the main RAM) */

/* Each copied out (or in) of its bank, the hub's header in the window after */
static void __fastcall__ kind_get (unsigned char k)
{
    hy_bank (kb);
    memcpy (&K, &KINDS[k < nkinds ? k : 0], sizeof K);
    hub_map (0);
}

static void __fastcall__ lair_get (unsigned char i)
{
    hy_bank (pb);
    memcpy (&L, &POP->lair[i], sizeof L);
    hub_map (0);
}

static void __fastcall__ lair_put (unsigned char i)
{
    hy_bank (pb);
    memcpy (&POP->lair[i], &L, sizeof L);
    hub_map (0);
}

static void __fastcall__ den_get (unsigned char i)
{
    hy_bank (pb);
    memcpy (&D, &POP->den[i], sizeof D);
    hub_map (0);
}

static void __fastcall__ den_put (unsigned char i)
{
    hy_bank (pb);
    memcpy (&POP->den[i], &D, sizeof D);
    hub_map (0);
}

/* A kind's belongings' ways (kinds.txt's keeps, standing and home: make.js's, after the factions in the kinds' bank,
** 2026-10-27), copied out (X) */
struct dkx {
    unsigned char   keeps;                      /* KP_*: what it doesn't carry, where */
    unsigned char   standing;                   /* 0-4: its means */
    unsigned char   home[3];                    /* Its home room's uses, the best liked first (world.h's U_*; 0xFF none) */
    unsigned char   body;                       /* Its body (hub.h's BD_*: how it gets up, and falls, worded) */
    unsigned char   rank;                       /* Its rank in its faction (RK_*: kinds.txt's, 2026-10-30) */
    unsigned char   water;                      /* Its way with water (WA_*: kinds.txt's, 2026-10-31) */
    unsigned char   day;                        /* Its day (DY_*: kinds.txt's, 2026-10-31: part day's), */
    unsigned char   work;                       /*   and the room it works in (world.h's U_*; 0xFF none) */
    unsigned char   past;                       /* Its pastimes at leisure (a bit each, level.h's PT_*: kinds.txt's,
                                                **   2026-10-31: 0 no leisure) */
};
enum { KP_BODY, KP_OPEN, KP_HIDDEN, KP_BOX, KP_TO_LEADER, KP_LEADER };
#define PY_LEAST(p)     ((p) & 7)               /* (A beast's prey, kinds.txt's, a byte a kind after the dkx records: the */
#define PY_MOST(p)      ((p) >> 3 & 7)          /*   least size, the most, folk among it; 0 none: the user's, 2026-12-04, */
#define PY_FOLK         0x40                    /*   one19b's) */
#define PC_FORM         (4 | NA_FOLK << 3)      /* (The character's form as prey: a man's size, folk) */
enum { DY_ALWAYS, DY_DAY, DY_NIGHT, DY_TWILIGHT, DY_WATCHES };   /* (Its day: never asleep, diurnal, nocturnal,
                                                **   crepuscular, keeping watches; kinds.txt's -dncw) */
enum { SC_ABOUT, SC_SLEEP, SC_MEAL, SC_WORK, SC_WATCH, SC_LEISURE };
#define SC_ATE          (SC_MEAL | 0x80)        /* (An actor's aact: at its meal, had, s_daily's) */   /* (SC_LEISURE + its pastime, PT_*) */   /* (What it does by its day now, sched's: about its
                                                **   range, asleep, at a meal, at work, on watch; DO_SLEEP on in order) */
enum { RK_FILE, RK_CAPTAIN, RK_LORD };          /* (The rank and file; a band's head; a chieftain or a spiritual
                                                **   leader: part morale's morale) */
static struct dkx X;
static void __fastcall__ kx_get (unsigned char k)
{
    hy_bank (kb);
    memcpy (&X, (struct dkx*) ((struct faction*) (KINDS + nkinds) + KINDS[0].styles) + (k < nkinds ? k : 0), sizeof X);
    hub_map (0);
}

/* The room of the chunk at ox, oy (stratum sn: a lair's, kind k's) its home's in: one of the uses its kind likes best
** (its home's, kinds.txt's: of the first of them the chunk has, one by the dice), else any; the chunk in the window */
#pragma code-name (push, "SW_bodies_CODE")      /* (Part bodies's since 2026-10-31: the main RAM's room) */
#pragma rodata-name (push, "SW_bodies_RODATA")
#pragma code-name (push, "SW_bodies_rare_CODE")
#pragma rodata-name (push, "SW_bodies_rare_RODATA")
unsigned char __fastcall__ s_home_room (unsigned char k, unsigned char sn, unsigned ox, unsigned oy)
{
    unsigned char u, r, n, j;

    kx_get (k);
    at (sn, ox, oy);
    for (u = 0; u < 3 && X.home[u] != 0xFF; ++u) {
        for (n = 0, r = 0; r < C->nrooms; ++r) {
            n += C->room[r].kind == X.home[u];
        }
        if (n) {
            for (j = random (n), r = 0; C->room[r].kind != X.home[u] || j--; ++r) {
            }
            return r;
        }
    }
    return random (C->nrooms);
}
#pragma code-name (pop)
#pragma rodata-name (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

#pragma code-name (push, "SW_records_CODE")
#pragma rodata-name (push, "SW_records_RODATA")

/* The kinds read in (dir/dq0d.dat): 0, or -1 (part records's: the start's) */
#pragma code-name (push, "SW_start_CODE")
#pragma rodata-name (push, "SW_start_RODATA")
static int __fastcall__ kinds_load (const char* dir)
{
    static char path[64];
    struct faction* f;
    int fd, n;

    strcpy (path, dir);
    strcat (path, "/dq0d.dat");
    if ((fd = open (path, O_RDONLY)) < 0) {
        return -1;
    }
    hy_bank (kb);                               /* (Read straight into its bank: the start's time, slice 4.4's) */
    n = read (fd, (void*) 0x8000, 0x2000);
    close (fd);
    hy_bank (kb);                               /* (The kinds' noses, the character's smell, at its end: make.js's, the
                                                **   traces' file not opened for them, the start's time, 2026-11-04) */
    memcpy (knose, (char*) 0x8000 + n - (SND_KINDS + 1), SND_KINDS);
    pcsmell = *((char*) 0x8000 + n - 1);
                                                /* (The first record's the counts; the factions after the kinds) */
    nkinds = KINDS[0].flags;
    nfacts = KINDS[0].styles < NFACT ? KINDS[0].styles : NFACT;
    for (n = 0; n < nfacts; ++n) {
        f = (struct faction*) (KINDS + nkinds) + n;
        memcpy (ftongue[n], f->tongue, sizeof ftongue[0]);
        fatt0[n] = n ? f->att : AT_INDIFFERENT;
        memcpy (frel[n], f->rel, NFACT);
    }
    hub_map (0);
    return 0;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

#pragma code-name (pop)
#pragma rodata-name (pop)

/* How factions f and g stand (AT_*: indifferent, either none) */
#define REL(f, g)       frel[(f) & (NFACT - 1)][(g) & (NFACT - 1)]

/* ---- The character, as the hub has it (each time round) */

unsigned long now;                              /* (Not static: apart.s's homeward reads its ticks, NOW_T) */
static unsigned pcx, pcy;
static unsigned char pcs, pclit, pcbusy, pcdead;
static unsigned char pcrest;                    /* (The character in a long wait or asleep, not asked of: the actors'
                                                **   idle ways the coarser, decide's and coarse's) */
static unsigned char pclie;                     /* (At rest: asleep, or a long wait off its feet (lying, sitting, kneeling),
                                                **   not asked of: robbers come for it, 2026-11-06) */
static unsigned char pchelp;                    /* (Helpless: in shock, or senseless as it lies, busy till it comes
                                                **   round; the referee's conditions) */
/* (Dead or asleep feigned, 2026-11-10: lying still where it lay down to it, in its wait, pretend's; begun as it's seen
** so, over as it isn't: then those fooled, by their Acting contest, part minds_swayed's crowd, take it for helpless, HOUSE.md's) */
static unsigned char pcfeign, fgon;
static unsigned fgx, fgy;
static unsigned char pcstay;                    /* (Its stay where it stands, since it came onto the square: its
                                                **   scent's points more, hub.h's TR_MORE of a passing each TQ) */
static unsigned char nowq, pcq;                 /* (The TQs gone by, the traces' clock: its low byte; and as the
                                                **   character came onto its square) */
static unsigned long nextq;                     /* (When the next TQ's gone by) */

unsigned __fastcall__ apart (int dx, int dy);  /* |dx| or |dy|, the more (apart.s: in assembly, asked of every
                                                **   square the minds weigh) */
unsigned __fastcall__ toward (int dx, int dy);  /* |dx| and |dy| together (apart.s's: the main RAM's room, leash's) */

/* ---- Populations: stratum n's decided as its plan is grown (its record and links whole: the hub's STRATUM (n),
** copied): for each kind that lives in its style at its depth, its lairs (by the stratum's ways, if it lairs there;
** else in a region of halls, a chunk of it), and the denizens in each, a record each */
#pragma code-name (push, "SW_populations_CODE")
#pragma rodata-name (push, "SW_populations_RODATA")

/* Stratum n's plan's region idx's kind: in its plan bank, or (a big plan: more regions than PLAN_MAX, the maker's
** paged to the save folder) in its file there, plSS0000.dat, its regions in order */
static unsigned char __fastcall__ plan_kind (unsigned char n, unsigned idx)
{
    static const char hex[] = "0123456789abcdef";
    struct stratum* s = &STRATUM (n);
    struct region r;
    char* p;
    int fd;

    r.kind = RG_ROCK;
    if ((unsigned) s->rw * s->rh <= PLAN_MAX) {
        hub_map (PLAN_BANK (n));
        r.kind = (PLAN_AT (n) + idx)->kind;
    } else {
        hub_map (0);
        strcpy ((char*) piece, HUB->savedir);
        p = (char*) piece + strlen ((char*) piece);
        *p++ = '/';
        *p++ = 'p';
        *p++ = 'l';
        if (n > 15) {
            *p++ = hex[n >> 4];
        }
        *p++ = hex[n & 15];
        strcpy (p, "0000.dat");
        if ((fd = open ((char*) piece, O_RDONLY)) >= 0) {
            lseek (fd, (long) idx * sizeof r, SEEK_SET);
            read (fd, &r, sizeof r);
            close (fd);
        }
    }
    hub_map (0);
    return r.kind;
}

/* A lair of stratum n's, of kind k (K its record, copied out), the j'th of its kind there, faction lf's: by the
** stratum's ways if its kind lairs there (the first ones: not the dungeon's way in, the top's first, where the
** character begins), else in a region of halls, a chunk of it; ln denizens of it (0: as many as its kind's group,
** drawn), and one of kind ll with them (its faction's leader, in its home: 0 none).  0 if no more of its kind can be
** had there (its ways all taken, but lspill puts it in the halls then; no room for its records), else 1 (made, or no
** halls found for it).  Its numbers the stratum's seed's, in turn */
static unsigned char lf, ln, ll, lspill;
#pragma bss-name (push, "SW_populations_RODATA")
static const struct link* lq;                   /* (Its own, wanted only as it runs) */
#pragma bss-name (pop)

static unsigned char __fastcall__ lair_add (unsigned char n, unsigned char k, unsigned char j)
{
    struct stratum* s = &STRATUM (n);
    struct keep* q;
    unsigned char i, rx = 0, ry = 0, t, u;
    unsigned w = (s->w + CW - 1) / CW, h = (s->h + CW - 1) / CW;

    memset (&L, 0, sizeof L);
    L.sn = n;
    L.kind = k;
    L.link = 0xFF;
    if ((K.flags & K_WAYS) && (u = j + (n == 0)) < s->nlinks && !((lq = &s->link[u])->dug & (LD_SKY | LD_WELL) & ~LD_DUG)) {   /* (No shaft open to the sky, nor a well's) */
        L.link = u;
        L.cx = (lq->x - s->x0) / CW;
        L.cy = (lq->y - s->y0) / CW;
    } else if ((K.flags & K_WAYS) && !lspill) {
        return 0;
    } else {
        for (t = 0; t < 8; ++t) {               /* (A region of halls, a chunk of it) */
            rx = random (s->rw);
            ry = random (s->rh);
            if (plan_kind (n, (unsigned) ry * s->rw + rx) == RG_HALLS) {
                break;
            }
        }
        hub_map (0);
        if (t == 8) {
            return 1;
        }
        L.cx = (unsigned) rx * RCH + random (RCH);
        L.cy = (unsigned) ry * RCH + random (RCH);
        L.cx = L.cx < w ? L.cx : w - 1;
        L.cy = L.cy < h ? L.cy : h - 1;
    }
    L.n = ln ? ln : K.nmin + random (K.nmax - K.nmin + 1);
    L.rx = (s->x0 + (L.cx << CW_BITS)) >> 8;
    L.ry = (s->y0 + (L.cy << CW_BITS)) >> 8;
    if (!s_reg_need (n, L.rx, L.ry) || (t = s_rec_new (1)) == 0xFF) {
        return 0;                               /* (Its region in the cache first: no room, no folder) */
    }
    L.id = ++hd.lids;
    memset (&D, 0, sizeof D);
    D.kind = k;
    D.fac = lf;
    D.lid = L.id;
    D.sn = D.lsn = n;
    D.lrx = L.rx;
    D.lry = L.ry;
    D.attitude = hd.fatt[lf & (NFACT - 1)];    /* (Its faction's, as the character stands with it) */
    D.contact = ll ? 200 : 64;                  /* (With its leader in its lair, often; else seldom: part morale's bonds) */
    rx = 8 + ((unsigned char) (L.id * 5 ^ L.id >> 1) & 127);  /* (The band's age, weeks: by its number, not the dice, so the
                                                **   populations' dice are as they were) */
    for (i = 0; i < L.n + (ll != 0) && (u = s_rec_new (0)) != 0xFF; ++i) {
        if (i == L.n) {
            D.kind = ll;                        /* (Its leader, the last) */
        }
        D.id = ++hd.ids;
        D.serve = rx - ((unsigned char) D.id & rx >> 3);   /* (Each its own, about the band's age) */
        D.ate = D.drank = NOW_U - ((unsigned char) D.id & 3);  /* (Fed lately, each its own while) */
        den_put (u);
    }
    L.n = i;
    if (ll) {
        L.flags |= L_LEADER | (lf & 7) << 4;
    }
    lair_put (t);
    if ((K.flags & K_LIGHTS) && i) {            /* (Its keepers' lights: the places kept, the hub's) */
        hub_map (DEN_BANK);
        if ((u = KEPT_AT->n) < NKEPT) {
            q = &KEPT_AT->at[u];
            q->sn = n;
            q->range = K.range;
            q->live = i;
            q->cx = L.cx;
            q->cy = L.cy;
            q->lid = L.id;
            KEPT_AT->n = u + 1;
        }
        hub_map (0);
    }
    return 1;
}

/* popgen (a bank program: pop.h), if the theme has inhabitants of its own: its entry for a stratum's lairs (0: none,
** the stand-in's), its arguments, the lairs it gives, the paths it's called by (bankprog.h keeps them) */
static struct bank_fn* pgs;
static struct pgarg pga;
static struct pglair pgl[POP_LAIRS];
static char pgexp[48], pgbp[48], pgthm[48];

void __fastcall__ s_populate (unsigned char n)
{
    static unsigned char ways[SND_KINDS];       /* (Each kind's lairs by the ways, so far) */
    struct stratum* s = &STRATUM (n);
    struct pglair* p;
    unsigned char k, j, m;

    rseed (s->seed ^ 0x44454E5AUL);
    if (pgs) {                                  /* (The theme's factions, as popgen places them) */
        pga.sn = n;
        pga.seed = (unsigned) s->seed;
        m = bank_call (pgs, unsigned char __fastcall__ (*) (struct pgarg*), &pga);
        memset (ways, 0, sizeof ways);
        for (j = 0, p = pgl; j < m && j < POP_LAIRS; ++j, ++p) {
            if (p->flags & PL_LEADER) {
                continue;                       /* (With its home, the lair before it) */
            }
            kind_get (k = p->kind);
            lf = p->fac;
            ln = p->n;
            ll = j + 1 < m && (p[1].flags & PL_LEADER) ? p[1].kind : 0;
            lspill = 1;
            if (!lair_add (n, k, ways[k & (SND_KINDS - 1)]++)) {
                break;
            }
        }
    } else {
        for (k = 1; k < nkinds; ++k) {          /* (The stand-in's: each kind that lives in its style at its depth) */
            kind_get (k);
            if (!(K.styles & (1 << s->style)) || n < K.deep0 || n > K.deep1 || !(tdens & 1UL << k)) {
                continue;
            }
            m = K.flags & K_WAYS ? K.lairs : random (K.lairs + 1);
            lf = K.faction;
            ln = ll = lspill = 0;
            for (j = 0; j < m && lair_add (n, k, j); ++j) {
            }
        }
    }
    hd.done[n >> 3] |= 1 << (n & 7);
    hub_map (DEN_BANK);                         /* (Its places kept whole: so said, the world's to go on) */
    KEPT_AT->done[n >> 3] |= 1 << (n & 7);
    hub_map (0);
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* The strata grown since the last look, populated (none while the world's asking the maker: a plan may be half
** copied into the world bank), whatever the pace (the world waits for them: KEPT_AT) */
/* The minds' dice (their decisions', every random () but a stratum's population's and a lair's placing): a stream of
** their own, from the game's seed, kept round populate's and place's own (each rseeds the generator by its stratum's
** numbers, a lair's).  Those come as the maker's chunks are made, in the background: with one stream, the minds'
** next numbers were the last placing's, so a game's fights at the turns pace went by how the tasks interleaved (dq0cmd's
** rats, with a byte more of code here, 2026-10-30) */
extern unsigned long xs_seed;                   /* (xorshift.s's state) */
static unsigned long minds;

/* The minds' keyed dice (phase C, dice2, 2026-11-24: mkey.s): each decision's dice a function of its key alone, so
** no other denizen's, and no roll elsewhere, moves them: the game's seed and its dice offset (mbase, as the minds
** begin), the denizen's number (the hub's actor's did; MK_* the minds' own work, no one's), the moment it decides at
** (its ready, not when the minds come to it).  The dice after it the generator's as before */
#define MK_MINDS        0xFFFF                  /* (The minds' own work at a moment: what they hear, the fights, the
                                                **   character's ways with one, the UI's) */
extern unsigned long mbase;
void __fastcall__ mkey (unsigned id, unsigned long t);

static void grow (void)
{
    static unsigned char ms[MAXSTRATA], ns[MAXSTRATA];
    const struct stratum* p;
    unsigned char k;

    hub_map (WORLD_BANK);                       /* (The hub's slots: each one's stratum, its own number; at once, as
                                                **   it's looked at every time round: walked, not indexed, no
                                                **   multiplying) */
    for (k = 0, p = WREC->strata; k < MAXSTRATA; ++k, ++p) {
        ms[k] = p->made;
        ns[k] = p->n;
    }
    hub_map (0);
    for (k = 0; k < MAXSTRATA; ++k) {
        if (ms[k] && !DONE (ns[k]) && !hub_posted (&HUB->mreq[ASK_WORLD])) {
            sync_strata ();
            minds = xs_seed;
            populate (ns[k]);                   /* (By the stratum's own numbers, the minds' kept: their dice, grow's) */
            xs_seed = minds;
        }
    }
}

/* ---- Placing: lair i's denizens put on squares of their own, as the character comes near it.  By its link: round
** the link's square (not on it: the character comes out there); else in a room of its chunk (or, a chunk with none,
** about its middle).  Its own numbers (the stratum's seed and the lair's), so it's the same whenever it's done */

static unsigned char __fastcall__ rec_on (unsigned char sn, unsigned x, unsigned y);
static unsigned char __fastcall__ taken (unsigned char me, unsigned x, unsigned y);

static unsigned char __fastcall__ open_sq (unsigned char* p)
{
    return p && (TILE (*p) == T_FLOOR || TILE (*p) == T_CORR || TILE (*p) == T_STEPS);
}

static struct msg im;                           /* (Its intents: below) */
static void __fastcall__ post (unsigned char kind, unsigned char who);
void scene (void);                              /* (Part scene's: a test's scene, the minds' part) */
static void trodden (void);
static void kitted (void);

#pragma code-name (push, "SW_placing_CODE")     /* (Part placing's since 2026-11-04: part populations's half that isn't populate's) */
#pragma rodata-name (push, "SW_placing_RODATA")

void __fastcall__ s_place (unsigned char i)
{
    struct stratum* s;
    struct room* q;
    unsigned x0, y0, x, y, ox, oy;
    unsigned char w = 7, h = 7, j, t, k, kd = 0, wk, kf = 0;

    lair_get (i);
    s = &STRATUM (L.sn);
    rseed (s->seed + (unsigned long) (L.id - 1) * 7919UL);     /* (By its number: wherever its record is) */
    ox = s->x0 + L.cx * CW;
    oy = s->y0 + L.cy * CW;
    if (L.link != 0xFF) {
        L.hx = s->link[L.link].x;
        L.hy = s->link[L.link].y;
        x0 = L.hx - 3;
        y0 = L.hy - 3;
    } else if (at (L.sn, ox, oy) && C->nrooms) {
        q = &C->room[home_room (L.kind, L.sn, ox, oy)];  /* (By its use, its kind's liking: 2026-10-27) */
        x0 = ox + q->x;
        y0 = oy + q->y;
        w = q->w;
        h = q->h;
        L.hx = x0 + w / 2;
        L.hy = y0 + h / 2;
    } else {
        x0 = ox + 8;
        y0 = oy + 8;
        w = h = 16;
        L.hx = ox + 16;
        L.hy = oy + 16;
    }
    kx_get (L.kind);
    wk = X.water;                               /* (Not put in water deeper than it wades: 2026-10-31) */
    for (j = 0, k = 0; j < L.n; ++j, ++k) {
        for (; k < hd.ndens && (den_get (k), D.lid != L.id || !D.kind); ++k) {
        }                                       /* (Its next denizen, in its records' order) */
        for (t = 0; t < 32; ++t) {
            x = x0 + random (w);
            y = y0 + random (h);
            if (open_sq (at (L.sn, x, y)) && wades (wk, L.sn, x, y) && (L.link == 0xFF || apart (x - L.hx, y - L.hy) > 1) &&
                apart (x - pcx, y - pcy) > 1 && !rec_on (L.sn, x, y) && !taken (0xFF, x, y)) {
                break;                          /* (Not on another's, nor on the way or the character's square or
                                                **   beside them: the character comes out there, not boxed in) */
            }
        }
        if (k == hd.ndens) {
            break;
        }
        den_get (k);
        kd = D.kind;
        kf = D.fac;
        D.hx = L.hx;                            /* (Its home, its record's own: its lair's may be out of the cache) */
        D.hy = L.hy;
        if (t < 32) {
            D.x = x;
            D.y = y;
            D.flags |= D_OUT;
            D.lrx = w;
            D.lry = h;                          /* (Its haunt, a lair keeper's: its lair's room, w by h squares about its
                                                **   home, the room's middle; the box round a link, 7 by 7; 16 by 16 about
                                                **   a chunk's middle.  Its region not wanted once placed: den_region's,
                                                **   its square's.  Leash's round 2, by WORLD-MODEL.md's P1: a lair
                                                **   keeper's haunt its lair) */
            D.face = random (4) * 2;
            D.ready = now + random (50);
        }
        den_put (k);
        I_KIT_DRAW (im) = (j && kd == L.kind ? 0 : KT_LAIR) | ((kind_get (kd), KF_NATURE (K.form)) >= NA_FOLK ? KT_ROLE : 0);   /* (Its
                                                **   lair's own with its first: its stores, its hoard; a beast's den's,
                                                **   the dead's lair's, 2026-10-29; folk's and the dead's roles; a
                                                **   theme's leader with its home its own too, its hoard, 2026-10-29) */
        if (I_KIT_DRAW (im) == KT_LAIR && (hub_map (0), HUB->gear & GE_OLD)) {
            I_KIT_DRAW (im) = 0;                /* (dq0 -K's, the tests': a beast's den none, as before, not even asked
                                                **   of the world) */
        }
        if (I_KIT_DRAW (im)) {                  /* (Its things made, the world's draw by its kind's role and its
                                                **   lair's, filed at its home, the outfits' gear) */
            I_KIT_FACTION (im) = K.faction;
            I_KIT_STANDING (im) = 0;
            I_KIT_DKIND (im) = kd;
            I_KIT_SN (im) = L.sn;
            I_KIT_X (im) = L.hx;
            I_KIT_Y (im) = L.hy;
            I_KIT_ID (im) = D.id;
            kitted ();
        }
        I_TROD_TKIND (im) = kd;                 /* (Its scent where it lives, at its lair's home: a passing, its comings
                                                **   and goings, and its stays, the most: the world's traces told) */
        I_TROD_SN (im) = L.sn;
        I_TROD_X (im) = L.hx;
        I_TROD_Y (im) = L.hy;
        I_TROD_HOW (im) = 0;
        I_TROD_STAY (im) = 255;
        trodden ();
    }
    if (kd && (kind_get (kd), KF_NATURE (K.form) == NA_FOLK) && kf) {
        I_KIT_DRAW (im) = KT_TRAPS;             /* (Folk's: the traps in its lair's chunk its faction's, known to it from
                                                **   now on, the world's own_traps; the user's, 2026-11-23: each faction
                                                **   knows its own traps; a beast's lair, the dead's, sets none: no
                                                **   one's) */
        I_KIT_FACTION (im) = kf;
        I_KIT_SN (im) = L.sn;
        I_KIT_X (im) = L.hx;
        I_KIT_Y (im) = L.hy;
        kitted ();
    }
    if (kd && (kind_get (kd), K.flags & K_SWEEPS)) {
        I_SWEPT_SN (im) = L.sn;                 /* (A kind that sweeps its floors: the lair's chunk kept swept, the
                                                **   world's traces told) */
        I_SWEPT_X (im) = L.hx;
        I_SWEPT_Y (im) = L.hy;
        post (I_SWEPT, 0);
    }
    L.flags |= L_PLACED;
    lair_put (i);
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* The lairs on the character's stratum whose chunks are its own or beside it, and made (the character's
** surroundings detailed: this task never makes a chunk to place a lair), placed: 1 if any was.  Part lairs_near (2026-11-01:
** the main RAM's room, the tunnellers'; alone, small: cheap to swap in, as it's called each time round after a move) */
#pragma code-name (push, "SW_lairs_near_CODE")
#pragma rodata-name (push, "SW_lairs_near_RODATA")

unsigned char s_nearby (void)
{
    struct stratum* s = &STRATUM (pcs);
    unsigned cx = (pcx - s->x0) / CW, cy = (pcy - s->y0) / CW;
    unsigned char i, n = 0;

    nonear = 1;
    for (i = 0; i < hd.nlairs; ++i) {
        lair_get (i);
        if (L.kind && L.sn == pcs && !(L.flags & L_PLACED) && L.cx + 1 - cx <= 2 && L.cy + 1 - cy <= 2 &&
            (nonear = 0, ck_made (L.sn, L.cx, L.cy))) {
            minds = xs_seed;
            place (i);                          /* (By the lair's own numbers, the minds' kept: their dice, grow's) */
            xs_seed = minds;
            n = 1;
        }
    }
    return n;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* ---- The actors: the denizens near the character, in the hub for the world and the senses */

#define ACT_R           24                      /* Squares from the character a denizen's an actor */
#define NEAR            16

struct actor a;                                 /* (Not static: apart.s's leash reads its square) */

/* ---- Their bodies (2026-10-31, every actor's: HOUSE.md's the denizens' bodies).  Water: each kind's way with it
** (kinds.txt's water, the dkx's: the deepest it wades, feet, WA_DEEP; and whether it swims deeper, or flies over), the
** water's depth on a square the chunk's (the maker's, world.h's: as the world's s_water_at has the character's): it
** goes into no water deeper than it wades unless it swims (its steps, its coarse moves, its placing, its roaming: so it
** goes round), its step in water the longer (a wade to half its depth half again, deeper twice; a swim twice).  Its
** want (hunger and thirst, those that eat: not the dead) the ruleset's while it's an actor (one19's: WORLD-MODEL.md's B9,
** its levels, the fatigue they bring, death of them the referee's), read where the world puts it (the UI bank's dwant:
** the clock's high word, NOW_U, 65536 tenths, near enough 1.8 hours, as its hunger and its thirst were none), its
** record's while it's away (ate, drank, the same: its fending's, no body in the world), given the referee as it's enlisted
** and back as it leaves; when to eat and drink, and how much, its mind's by it (Ac4) */
#define WA_DEEP         0x0F
#define WA_SWIMS        0x10
#define WA_FLIES        0x20
#define WA_WINGS        0x80                    /* (Not the kind's: a winged body's (hub.h's BD_WINGS), enlist's: over a
                                                **   floor's traps, the user's, 2026-11-23) */
#define WALKER(k)       (md.awater[k] | (unsigned) md.akb[k] << 8)   /* (Actor k's ways: wet_ok's w) */
#define W_HUNGRY        5                       /* (Its want as its mind reads it, in NOW_U's units: hungry about 9 hours */
#define W_VERY          13                      /*   on, very about a day; thirsty about 9 hours; a record's past W_MAX */
#define T_THIRSTY       5                       /*   held there: one unseen a long while has fended for itself, the */
#define W_MAX           200                     /*   house's) */
#define W_OUT           9                       /* (Folk past a sitting missed, some 16 hours: none at their larder nor
                                                **   on them, out for food: Ac4's Hungry, one19's) */
#define MEAL_U          4                       /* (A meal's measure, in NOW_U's units: eight hours of hunger off, the
                                                **   character's, WANT_MEAL's; a pint's six of thirst: one18's) */
#define PINT_U          3
#define FILL(k, how, w, n)  (I_EAT_THING (im) = 0, I_EAT_PINTS (im) = ((unsigned char) (w) + (n) - 1) / (n), act ((how), (k)))   /* (Actor k eats or drinks its fill (how I_EAT, I_DRINK; w its
                                                **   want, n its measure): its intent, the world's act (one18's), its
                                                **   want fed by it, the referee's (one19's); the world's to choose what from) */

static unsigned char __fastcall__ deep_at (unsigned char sn, unsigned x, unsigned y)
{
    return at (sn, x, y) && WET_BIT (C, cx_, cy_) ? depth () : 0;     /* (Dry, at once: the water's depth part bodies's) */
}

/* Whether one of water ways w may go onto square x, y of stratum sn (no deeper than it wades, or it swims, flies; not
** into its chunk's pocket of bad air, 2026-10-31: HOUSE.md's bad air, the maker's air_pocket: the denizens know where
** the air's bad, and keep out of it), its chunk looked at once; wet_ok, the square at () found (C, cx_, cy_: a way's
** search's, route's, as it reads the squares in: walk.h's, 2026-11-09) */
static unsigned char __fastcall__ wet_ok (unsigned w);
static unsigned char __fastcall__ wades (unsigned w, unsigned char sn, unsigned x, unsigned y)
{
    return !at (sn, x, y) || wet_ok (w);
}
unsigned char __fastcall__ known_trap (unsigned char kb);   /* (ktrap.s's) */
static unsigned char __fastcall__ wet_ok (unsigned w)  /* (w's high byte the walker's faction's knowers' bit: WALKER's) */
{
    signed char dx, dy;

    if (!(w & WA_WINGS) && known_trap (w >> 8)) {   /* (Nor a trap its faction knows of (its own, or one found by one
                                                **   of it; one in plain sight), underfoot: gone round, as the
                                                **   character's walk goes round one it knows of; a winged body over
                                                **   them all, the user's, 2026-11-23) */
        return 0;
    }
    if (C->air) {
        dx = cx_ - C->ax;
        dy = cy_ - C->ay;
        if (dx * dx + dy * dy <= C->ar * C->ar) {
            return 0;
        }
    }
    return (w & (WA_SWIMS | WA_FLIES)) || !WET_BIT (C, cx_, cy_) || depth () <= (w & WA_DEEP);
}
static unsigned char turns;                     /* The turns pace */
static unsigned char nnear;                     /* The denizens out near the character but not actors (more than
                                                **   there are entries for): their squares, each time round */
static unsigned nearx[NEAR], neary[NEAR];
static unsigned char sense_gen = 1;            /* (Bumped as the character changes: where it is, its light, busy) */
unsigned char __fastcall__ shoots (unsigned char k, unsigned char ag);   /* (Part sway's: slice 4.7's) */
static unsigned wt;                             /* (The wait an actor's decided on, tenths) */
static unsigned char dnow;                      /* (What it's decided on: roused's) */
static unsigned dsx, dsy;                       /* (The square a cornered one darts to) */

/* ---- The referee, asked in this task's own slot (DSLOT, in the hub's header): the request (rq, in the main RAM:
** its kind, who and whom here, the rest the caller's) copied in whole, posted, waited for (asleep on the doorbell),
** the reply copied out; the hub's header in the window after */
#define RQ_SIZE (offsetof (struct req, text) + DTEXT)  /* (Its text DTEXT long: no more) */
static unsigned char rqb[RQ_SIZE];
#define rq      (*(struct req*) rqb)

static void __fastcall__ ask (unsigned char kind, unsigned char actor, unsigned char other)
{
    rq.kind = kind;
    rq.actor = actor;
    rq.other = other;
    hub_map (0);
    memcpy (DSLOT, &rq, RQ_SIZE);
    hub_call (DSLOT, T_REFEREE);                /* (Posted once it's whole) */
    if (HUB->quit) {
        rq.result = 0xFF;                       /* (The game's ending: the referee may be gone) */
        memset (rq.x, 0, sizeof rq.x);
        return;
    }
    memcpy (&rq, DSLOT, RQ_SIZE);
    DSLOT->state = REQ_FREE;
}

/* ---- Its intents (hub.h's the denizens' intents: the minds', for their actors' bodies, which are the world's, as the
** character's is): each posted in the hub's di, a ring (written whole, then shown; a full one waited on), and those
** posted waited for (settle: the world rung, and ringing back as it's carried them out), each actor's entry the
** world's then; the hub's header in the window after.  A wait (I_WAIT) changes nothing another actor's decision
** reads, so it needn't be waited for: it goes with the next that is, or with the turn's end (I_DONE, which rings).
** The intent at hand im (its own fields the caller's) */
static struct msg im;
static unsigned char stirs;                     /* (An intent posted since the last settle that isn't a wait) */
static unsigned char rface = 0xFF;             /* (The way a roused one faces: 0xFF as it does) */
#define ROUSE_SET       0x8000                  /* (rouse's: free then, whenever it was) */

static void __fastcall__ post (unsigned char kind, unsigned char who)
{
    unsigned char h;

    im.kind = kind;
    im.who = who;
    while (hub_map (0), ((h = HUB->di_head) + 1) % DI_SIZE == HUB->di_tail && !HUB->quit) {
        hub_ring (T_WORLD);
        hub_sleep (1);
    }
    memcpy (&HUB->di[h], &im, sizeof im);
    HUB->di_head = (h + 1) % DI_SIZE;
    stirs |= kind != I_WAIT;
    if (kind == I_DONE) {
        hub_ring (T_WORLD);
    }
}

/* A passing posted (im's: I_TROD, the world's traces), not waited for: nothing an actor's decision reads */
static void trodden (void)
{
    unsigned char st = stirs;

    post (I_TROD, 0);
    stirs = st;
}

/* A denizen's things made (I_KIT, the world's: the outfits' gear), its fields the caller's: not a stir, as a passing
** isn't */
static void kitted (void)
{
    unsigned char st = stirs;

    post (I_KIT, 0);
    stirs = st;
}

static void settle (void)
{
    stirs = 0;
    if (hub_map (0), HUB->di_tail != HUB->di_head) {
        hub_ring (T_WORLD);
        while (hub_map (0), HUB->di_tail != HUB->di_head && !HUB->quit) {
            hub_sleep (1);
        }
    }
}

/* Actor k's (the copy a's) intent: what it's doing, and the way it faces, with it */
/* Where actor k (a robber, its kind's record K) takes what it robs (I_ROB's w1, w2, x[2], b): its faction's hoard, the
** home of a lair of its faction's leader (kinds.txt's keeps H; or a theme's home, its leader with it: L_LEADER,
** 2026-10-29, its theme's faction the robber's) placed on its stratum (RB_HOARD: the world puts the takings in the
** hoard there, b its kind's faction); else its own home, hidden there if its kind hides its things (RB_HIDE), else
** lying there (HOUSE.md's the robbers' takings, 2026-10-27); K its own again after */
#pragma code-name (push, "SW_bodies_CODE")      /* (Part bodies's since 2026-10-31: the main RAM's room) */
#pragma rodata-name (push, "SW_bodies_RODATA")
#pragma code-name (push, "SW_bodies_rare_CODE")
#pragma rodata-name (push, "SW_bodies_rare_RODATA")
void __fastcall__ s_rob_to (unsigned char k)
{
    unsigned char i, f = K.faction;

    I_ROB_PURSE (im) = 0;                       /* (One helpless: what it holds too; at rest, hid_mind's RB_PURSE after) */
    I_ROB_VICTIM (im) = 0;                      /* (The character; an actor its target, foes's after: one17's) */
    I_ROB_X (im) = md.ahx[k];
    I_ROB_Y (im) = md.ahy[k];
    I_ROB_FACTION (im) = f;
    kx_get (md.akind[k]);
    I_ROB_KEEP (im) = X.keeps == KP_HIDDEN ? RB_HIDE : 0;
    for (i = 0; i < hd.nlairs; ++i) {
        lair_get (i);
        if (L.kind && (L.flags & L_PLACED) && L.sn == a.sn && ((L.flags & L_LEADER) ?
            L_FAC (L.flags) == HUB->actor[k].faction :
            (kx_get (L.kind), X.keeps == KP_LEADER) && (kind_get (L.kind), K.faction == f))) {
            I_ROB_X (im) = L.hx;
            I_ROB_Y (im) = L.hy;
            I_ROB_KEEP (im) = RB_HOARD;
            break;
        }
    }
    kind_get (md.akind[k]);
}
#pragma code-name (pop)
#pragma rodata-name (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

static void __fastcall__ act (unsigned char kind, unsigned char k)
{
    I_DEN_DOING (im) = a.doing;
    I_DEN_FACE (im) = a.face;
    if (kind == I_STEP) {
        I_STEP_WHEN (im) = a.ready;             /* (A step's time, when it means it: taken no sooner, 2026-11-19; a step's
                                                **   alone, t another kind's thing, step or ready) */
    }
    post (kind, k + 1);
}

/* Actor k roused: free w tenths from now at the latest (| ROUSE_SET: then, whenever it was), facing rface; asleep,
** woken (up a while: upto, part day's) */
#define UP_T            24                      /* (Some ten minutes) */
static unsigned char unf[NFACT];                /* (Each faction's bodies not found yet, since the task began: the
                                                **   rounds look for them only while there are any, part day_kept's found) */
#define DRUNK_T         140                     /* (Some hour) */
static void __fastcall__ rouse (unsigned char k, unsigned w)
{
    md.upto[k] = (unsigned) (now >> 8) + UP_T;
    I_ROUSE_DOING (im) = 0xFF;
    I_ROUSE_FACE (im) = rface;
    rface = 0xFF;
    I_ROUSE_TENTHS (im) = w & ~ROUSE_SET;
    I_ROUSE_WHENEVER (im) = w >> 15;
    post (I_ROUSE, k + 1);
}

#define FETCH_TRIED     0x8000
#define DRAWN_N         8                       /* (A hostile one drawn on there, its decisions: drawn) */
unsigned refx, refy;                            /* (The square step_for's S_AWAY and S_TOWARD go by: the character's,
                                                **   a foe's, the one an ally follows to; not static: apart.s's
                                                **   wayleash, homeref) */

/* The name the character gave denizen number id (its entry in the head's names; id 0: a free one), or NNAMES */
#pragma code-name (push, "SW_bodies_CODE")      /* (Part bodies's since 2026-10-31: the main RAM's room) */
unsigned char __fastcall__ s_name_of (unsigned id)
{
    unsigned char n;

    for (n = 0; n < NNAMES && hd.names[n].id != id; ++n) {
    }
    return n;
}
#pragma code-name (pop)

/* Denizen D (its kind's record K) first met, as it's first made an actor: its personal things made (I_KIT's
** KT_PURSE, the world's draw: its purse, its trinkets, its valuables by its standing, the user's answer 6: made as it's
** first met, then kept), folk's only, if it has any standing (kinds.txt's) */
#pragma code-name (push, "SW_bodies_CODE")      /* (Part bodies's since 2026-10-31: the main RAM's room) */
#pragma rodata-name (push, "SW_bodies_RODATA")
void s_met (void)
{
    unsigned char k = D.kind, f = K.faction;

    if (KF_NATURE (K.form) != NA_FOLK || (kx_get (k), !X.standing)) {
        return;
    }
    I_KIT_DRAW (im) = KT_PURSE;
    I_KIT_FACTION (im) = f;
    I_KIT_STANDING (im) = X.standing;
    I_KIT_DKIND (im) = k;
    I_KIT_SN (im) = D.lsn;
    I_KIT_X (im) = D.hx;
    I_KIT_Y (im) = D.hy;
    I_KIT_ID (im) = D.id;
    kitted ();
}
#pragma code-name (pop)
#pragma rodata-name (pop)

#pragma code-name (push, "SW_records_CODE")
#pragma rodata-name (push, "SW_records_RODATA")

/* Actor k's place, time, attitude and request written back to its record */
static void __fastcall__ write_back (unsigned char k)
{
    hub_map (0);
    memcpy (&a, &HUB->actor[k], sizeof a);
    den_get (a.den);
    D.sn = a.sn;
    D.x = a.x;
    D.y = a.y;
    D.face = a.face;
    D.ready = a.ready;
    D.attitude = a.attitude;
    D.order = md.aorder[k];
    D.serve = a.serve;                          /* (Its bonds: part morale's) */
    D.contact = a.contact;
    WANT_GET (k);
    D.ate = wa;                                 /* (Its want, the ruleset's: its record's again, its fending's while it's
                                                **   away, one19's) */
    D.drank = wd;
}

/* Actor k no longer one (far from the character): its record its own again, its body gone from the world's keeping
** (I_LEAVE), the entry free */
void __fastcall__ s_retire (unsigned char k)
{
    write_back (k);
    if (md.akeep[k] & AK_TAKE) {                          /* (Its takings home as it goes: put by there, I_STASH, the user's
                                                **   C10, 2026-11-23) */
        kind_get (md.akind[k]);
        rob_to (k);
        I_STASH_DOING (im) = I_STASH_FACE (im) = 0xFF;
        post (I_STASH, k + 1);
    }
    D.flags &= ~D_ACTOR;
    if (D.attitude == AT_ALLIED && D.order == OR_WAIT) {
        D.ready = now + 36000;                  /* (An ally left waiting: it waits an hour, then goes its own way) */
    }
    den_put (a.den);
    I_LEAVE_DOING (im) = I_LEAVE_FACE (im) = 0xFF;
    post (I_LEAVE, k + 1);
    settle ();
    HUB->actor[k].name[0] = 0;
}

/* Denizen i made an actor, in free entry k (its time from now: the coarse moves have kept it while it wasn't one):
** its mind's fields written, its body given the world (I_ENTER: its place, its step, its time, bleeding or not); its
** sheet the referee's (RS_NEW_ACTOR, by its kind's key: made the first time, the same one after) */
static unsigned char esl;                       /* (Asleep by its day as it comes: enlist_near's, part day's) */
static void __fastcall__ fresh (unsigned char k);  /* (Part records's, after the arrays: below) */
void __fastcall__ s_enlist (unsigned char i, unsigned char k)
{
    struct rs_summary* s = (struct rs_summary*) RS_NEW_ACTOR_SUMMARY (rq);
    unsigned char j;

    k |= D.flags & D_MET ? 0 : 0x80;          /* (First met: its personal things, met's) */
    D.flags |= D_ACTOR | D_MET;
    den_put (i);
    kind_get (D.kind);
    if (k & 0x80) {
        k &= 0x7F;
        met ();
    }
    fresh (k);                                  /* (The whole entry's: nothing of its last one's, below) */
    for (j = 0; j < NACTORS; ++j) {
        if (md.target[j] == k + 1) {
            md.target[j] = 0;                   /* (No one's target the last one's: one16's) */
        }
    }
    md.akind[k] = D.kind;
    md.stn[k] = nowq;                              /* (Its stay from now, if it's the square the entry's last was on) */
    md.ahx[k] = D.hx;
    md.ahy[k] = D.hy;
    memset (&a, 0, sizeof a);
    a.den = i;
    a.sn = D.sn;
    a.face = D.face;
    a.x = D.x;
    a.y = D.y;
    a.ready = D.ready > now && D.ready < now + 6000 ? D.ready : now;   /* (As it was due; due long hence, asleep or
                                                **   at its meal, its day's, now) */
    a.step = K.step;
    a.attitude = D.attitude;
    a.faction = D.fac;
    a.did = KF_NATURE (K.form) >= NA_FOLK ? D.id : D.id | DID_BEAST;  /* (Its things': filed at its lair's home, the
                                                **   outfits' gear, folk's and the dead's, s_place's I_KIT; a beast's
                                                **   its own too, what it takes up, but no outfit: DID_BEAST) */
    a.hx = D.hx;
    a.hy = D.hy;
    a.hsn = D.lsn;
    md.aorder[k] = D.order >= OR_FETCH ? OR_FOLLOW : D.order;   /* (An errand isn't carried with it: a door's, its
                                                **   square not in its record, following again) */
    strcpy (rq.text, K.key);
    RS_NEW_ACTOR_RECORD (rq) = i;
    RS_NEW_ACTOR_RATE (rq) = D.ate;             /* (Its want, its record's (its fending's while it was away): the ruleset's */
    RS_NEW_ACTOR_RDRANK (rq) = D.drank;         /*   while it's an actor, its fatigue by it, the dead none; one19's) */
    RS_NEW_ACTOR_NONE (rq) = KF_NATURE (K.form) >= NA_DEAD;
    ask (RS_NEW_ACTOR, k + 1, 0);
    hub_map (UI_BANK);
    UIREC->dwant.ate[k] = RS_NEW_ACTOR_ATE (rq);     /* (The ruleset's want of it, and its meals left of a ration begun:
                                                **   where the minds and the world read them) */
    UIREC->dwant.drank[k] = RS_NEW_ACTOR_DRANK (rq);
    DMEAL[k] = RS_NEW_ACTOR_MEALS (rq);
    hub_map (0);
    a.lead = s->lead;                           /* (Its influence and might, the referee's; its bonds its record's: part
                                                **   6's morale) */
    a.power = s->power;
    a.serve = D.serve;
    a.contact = D.contact;
    I_ENTER_BODY (im) = ((s->cond & C_BLEEDING) != 0) | ((s->cond & C_POISONED) ? 2 : 0);    /* (Bleeding; a toxin in
                                                **   it, one15b's) */
    strcpy (a.name, (i = name_of (D.id)) < NNAMES ? hd.names[i].name : K.name);
    a.kind = D.kind;
    kx_get (D.kind);
    a.body = X.body;                            /* (The words for its getting up and falling: the UI's) */
    md.awater[k] = X.water | (X.body == BD_WINGS ? WA_WINGS : 0);
    md.akb[k] = TRAP_KB (D.fac);                /* (Its faction's traps it knows: the walks', wet_ok's, 2026-11-23) */
    a.remains = K.flags & K_BONES ? KI_BONES : KI_BODY;
    a.timid = (K.flags & K_SHY) | (K_HELP (K) & H_KILLS ? RS_KILLER : 0);   /* (K_SHY the referee's 1) */
    a.mood = K.flags & K_NOSE ? AM_STALKS : 0;  /* (A hunter by smell comes on stalking, at a walk: decide's stalk) */
    hub_map (0);
    memcpy (HUB->actor[k].name, a.name, sizeof a - offsetof (struct actor, name));
    HUB->folk[k] = KF_NATURE (K.form) == NA_FOLK;  /* (A person, "they"; a beast, the dead, "it": the words', 2026-11-17) */
    HUB->gwel[k] = (K.mind == M_MINDLESS ? GW_MINDLESS : K.sway < -4 ? 0 : K.sway > 2 ? 6 : K.sway + 4) |   /* (Its
                                                **   welcome to a gift, the world's to read: one17c's) */
        (K.mind == M_BEAST ? GW_BEAST : (X.standing < 5 ? X.standing : 4) << 3);   /* (Its hunger its first look's, s_hungry's) */
    I_ENTER_DOING (im) = s->cond & C_UNCONSCIOUS ? DO_DOWN : esl ? DO_SLEEP : 0;   /* (Left senseless, and senseless still: it lies
                                                **   there) */
    hub_map (WORLD_BANK);                       /* (The depth it's out of: the world's water rule, every actor's, one13's) */
    memset (&DWATER[k], 0, sizeof DWATER[k]);
    DWATER[k].out = (X.water & WA_DEEP) + 1;
    hub_map (0);
    I_ENTER_FACE (im) = a.face;
    I_ENTER_SN (im) = a.sn;
    I_ENTER_LEGS (im) = s->cond >> 12 & 7;      /* (Its legs, the referee's C_MOVE: slice 4.1b's) */
    I_ENTER_X (im) = a.x;
    I_ENTER_Y (im) = a.y;
    I_ENTER_STEP (im) = a.step;
    I_ENTER_READY (im) = a.ready;
    post (I_ENTER, k + 1);
    settle ();
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* The denizens out near the character made actors, as there are entries free; those left over noted (nearx ...) */
static unsigned char held (void);

#pragma code-name (push, "SW_enlist_near_CODE") /* (2026-10-31: the main RAM's room) */
#pragma rodata-name (push, "SW_enlist_near_RODATA")
/* (1: broken off, a command come in hand at the real paces as it went (held's): asked again from the start, those
** enlisted already actors now; part day's 3,500 bytes copied in for the next one's day, and the part back after it,
** were 53,000 cycles of the command's first letter's window, dq0pcfelled's "d", F1: even2's, 2026-11-25) */
unsigned char s_enlist_near (void)
{
    struct den* q = POP->den;
    unsigned char i, k = 0;

    nnear = 0;
    for (i = 0; i < hd.ndens; ++i, ++q) {
        hy_bank (pb);                           /* (Looked at in its bank; copied out only if it's near) */
        if ((q->flags & (D_OUT | D_ACTOR)) != D_OUT || q->sn != pcs || apart (q->x - pcx, q->y - pcy) > ACT_R + 16) {
            continue;
        }
        hub_map (0);
        while (k < NACTORS && HUB->actor[k].name[0]) {
            ++k;
        }
        den_get (i);
        if (k < NACTORS && apart (D.x - pcx, D.y - pcy) <= ACT_R) {
            kind_get (D.kind);
            if (held () && HUB->tpr) {
                return 1;                       /* (Its day not asked, part day's not copied in: the rest after
                                                **   the answer) */
            }
            esl = sched (D.kind, D.id) == SC_SLEEP;
            if (held () && HUB->tpr) {
                return 1;                       /* (Held as its day was asked, a line begun or a question put meanwhile
                                                **   (its day a million cycles and more, part day's copied in): not
                                                **   enlisted under its answer, the referee's sheet for it too, half a
                                                **   million more; asked again after it, its day the same.  dq0letwhich's
                                                **   "2", menacing, 91% as built at one lag: one4's, 2026-11-26) */
            }
            enlist (i, k);                      /* (Its mind made fresh whole as it begins: then, as it's come near) */
            md.areach[k] = K.range;             /* (Its idle reach: its kind's range; a lair keeper's half its lair's
                                                **   room's length, the room itself its haunt, ahr: part idle's, apart.s's
                                                **   fromhome.  Leash's round 2) */
            if (K.flags & K_LAIR) {
                md.areach[k] = (D.lrx > D.lry ? D.lrx : D.lry) >> 1;
                md.ahr[k] = *(unsigned*) &D.lrx;    /* (lrx, lry: den.h's) */
            }
            md.aday[k] = md.upto[k] = (unsigned) (now >> 8);   /* (Its day asked as it first decides: part day's; asleep by
                                                **   it, it comes asleep; no errand of its own, afetch and akeep fresh:
                                                **   an errand isn't carried with it) */
            md.aact[k] = SC_ABOUT;
        } else if (nnear < NEAR) {
            nearx[nnear] = D.x;
            neary[nnear++] = D.y;
        }
    }
    hub_map (0);
    return 0;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* Anyone but actor me on square x, y: the character (or where it's going), another actor, a denizen out near it (the
** hub's header in the window after) */
static unsigned char __fastcall__ taken (unsigned char me, unsigned x, unsigned y)
{
    struct actor* q = HUB->actor;
    unsigned char k;

    hub_map (0);
    if ((x == pcx && y == pcy) || (x == HUB->pc_tx && y == HUB->pc_ty)) {
        return 1;
    }
    for (k = 0; k < NACTORS; ++k, ++q) {
        if (k != me && q->name[0] && q->x == x && q->y == y) {
            return 1;
        }
    }
    for (k = 0; k < nnear; ++k) {
        if (nearx[k] == x && neary[k] == y) {
            return 1;
        }
    }
    return 0;
}

/* A sleeper's senses dulled (actor q, its kind's record K, copied: the book's, Skills 11's Awareness at half asleep;
** its eyes shut): its hearing halved, no sight (2026-10-31, part day's day); one at leisure, not paying attention (the
** book's half Awareness, Skills 19's Legerdemain), its sight and hearing halved, at its cups quartered (the house's:
** HOUSE.md's leisure) */
static void __fastcall__ doze (const struct actor* q)
{
    unsigned char d = q->doing;

    if (d == DO_SLEEP) {
        K.sight = K.dark = 0;
        K.hear >>= 1;
    } else if (d >= DO_LEISURE) {
        for (d = d == DO_LEISURE + PT_DRINK ? 2 : 1; d; --d) {
            K.sight >>= 1;
            K.dark >>= 1;
            K.hear >>= 1;
        }
    }
}

/* Its senses: whether actor k (the copy a, its kind K's) senses the character: the senses asked (the hub's dsense:
** DUNGEON.md's perception as layers, the senses answering for every actor): seen by the light layer and its eyes,
** heard, as they find it; and how far it may go with the answer standing (slk: a far one's, the coarse answer) */
static unsigned char loud;                      /* (A noise of the character's asked of: hear's) */
static unsigned char __fastcall__ senses (unsigned char k)
{
    hub_map (0);
    HUB->dsense.who = k;
    HUB->dsense.sight = K.sight;
    HUB->dsense.dark = K.dark;
    HUB->dsense.hear = K.hear;
    HUB->dsense.eyes = K.eyes;
    HUB->dsense.nose = (knose[md.akind[k] % SND_KINDS] + pcstay) / 3;  /* (Its smell's reach in still air: a third of
                                                **   its nose, squares, the character's stay a point or two more) */
    HUB->dsense.noise = loud;                   /* (0: the character as it is; a noise of its: heard, hear's) */
    hub_call (&HUB->dsense, T_SENSES);
    HUB->dsense.state = REQ_FREE;
    if (!loud) {
        md.slk[k] = HUB->dsense.slack;
        if (ST_HID (HUB->pc.state)) {
            return hid_mind (k);                /* (The character hidden: its look tested, part hiding's) */
        }
    }
    return (HUB->dsense.res & (SN_SEEN | SN_HEARD | SN_SMELT)) != 0;
}

/* A step for actor k (the copy): a way it can walk to a square no one's on, within lim squares of its home (or no
** further from it than it stands: leash's); how:
** S_ANY (the way it faces, or another), S_AWAY (only one that takes it further from refx, refy (the character, or a
** foe): the furthest; close by it, cornered, one no nearer: a way round it, out), S_TOWARD (only one that takes it
** nearer, by the squares across and down together, so a step that's no nearer as the crow flies still counts: the
** nearest).  Its direction (4 to 7: a diagonal way's, dir_x's), or 0xFF */
enum { S_ANY, S_AWAY, S_TOWARD };

/* A walk's leash, lim squares of actor k's home (the copy a's), never short of how far it stands from it: the leash
** bounds how far it goes out, never whether it can come home (OPEN.md's W11, decided by WORLD-MODEL.md's P1; leash's,
** 2026-12-14).  One past it (a flight's end, an ally let go far off, a walk to a thing it saw, one drawn out of its
** lair's room) steps nowhere further from home than it stands: nearer, or round it on its ring (round what's in its
** way), never further out; within it, lim as ever.  Coming home is never refused (round 2): a walk whose mark is home,
** or within its leash, follows its way wherever it goes, out round a bend too (wayleash's, way's); one past it with
** nothing else to do walks home (part idle's).  Every leash's test (may's, step_for's and the ways' by it, the coarse
** moves', a tunneller's dig) by this one measure, the squares apart (apart's).  Its home on another stratum: the strata
** share one frame (a link up under each link down, the world's s_grow_below), so the measure is from the square above
** or below it, as ever (short of P1, which has it go back across a flight: a follow-up).  apart.s's (the main RAM's
** room) */
unsigned __fastcall__ leash (unsigned char k, unsigned lim);
unsigned __fastcall__ wayleash (unsigned char k);   /* (way's: its mark home or within wlim, none; else leash's) */
unsigned __fastcall__ fromhome (unsigned char k, unsigned x, unsigned y);   /* (How far x, y is from its home: may's,
                                                **   leash's; wbias, a lair keeper's room's) */
void __fastcall__ homeref (unsigned char k);    /* (refx, refy: its home; part bodies_rare's) */
unsigned char __fastcall__ homeward (unsigned char k);   /* (refx, refy: its home; its high bit, its look for a thing it
                                                **   wants not due, take_way's aloot, nor its way held; part idle's) */

/* step_for's measure of square x, y from refx, refy (wmeas: 0 the squares apart; 1 the squares across and down
** together, S_TOWARD's; 2 both added, S_TOWARD's diagonal ways'): one copy of it, the main RAM's room for leash's */
static unsigned char wmeas;
static unsigned __fastcall__ gauge (unsigned x, unsigned y)
{
    static int dx, dy;

    dx = x - refx;
    dy = y - refy;
    x = wmeas != 1 ? apart (dx, dy) : 0;
    return wmeas ? x + toward (dx, dy) : x;
}

/* Actor a's diagonal d (4 to 7, dir_x's) worth slant's look (part enlist_near's): within its own chunk, one of its corners
** cut, read there (the cheap tests first, the caller's: its cost on the commands' path) */
static unsigned char __fastcall__ cut_by (unsigned char d)
{
    unsigned char* p = at (a.sn, a.x, a.y);

    return !(((unsigned char) (cx_ + dir_x[d]) | (unsigned char) (cy_ + dir_y[d])) & ~(CW - 1)) &&
        (TILE (p[dir_x[d]]) == T_CUT || TILE (dir_y[d] < 0 ? p[-CW] : p[CW]) == T_CUT);
}

/* The one test of actor k's (the copy a's) step d (0-7, dir_x's), the minds' (step_for's, the coarse moves', a way's
** followed; 2026-11-09: each had its own): the step itself by the world's rule (legal: step_ok's, a diagonal a
** diagonal way's, slant's: walk.h's rule, a step at a time), and the square it comes to x, y its own (may: within
** lim squares of its home by fromhome (its walk's leash, its callers' by leash: never short of where it stands; a lair
** keeper's, as it idles, its lair's room, wbias's), no one on it, no deeper water than it wades nor bad air, wades's) */
static unsigned char __fastcall__ legal (unsigned char d)
{
    return d < 4 ? step_ok (a.sn, a.x, a.y, d) : cut_by (d) && slant (a.sn, a.x, a.y, DH (d));
}
static unsigned char __fastcall__ may (unsigned char k, unsigned x, unsigned y, unsigned lim)
{
    return fromhome (k, x, y) <= lim && !taken (k, x, y) && wades (WALKER (k), a.sn, x, y);
}

#pragma static-locals (push, on)               /* (Its locals static: the main RAM's room, 2026-10-31) */
static unsigned char __fastcall__ step_for (unsigned char k, unsigned lim, unsigned char how)
{
    unsigned char d, j, best, s;
    unsigned nx, ny, f, bf;

    best = 0xFF;
    s = random (2) ? a.face >> 1 : random (4);
    lim = leash (k, lim);                       /* (Past its leash: no further out than it stands, leash's; wlim its
                                                **   own, for way's) */
    if (how == S_TOWARD && md.aroute[k] == 1 && (d = way (k)) != 0xFF) {
        return d;                               /* (On a way found: its field's step, part ways's; the dice as ever) */
    }
    wmeas = how == S_TOWARD;
    bf = gauge (a.x, a.y);

    for (j = 0; j < 8; ++j) {
        if (j == 4) {
            if (best != 0xFF) {
                break;                          /* (The diagonal ways only where the four give none: their cost) */
            }
            wmeas <<= 1;
            bf = gauge (a.x, a.y);              /* (S_TOWARD's: a diagonal nearer as the crow flies too, as near
                                                **   across and down: past a corner, round a door, a tunneller's way
                                                **   dug round it, slice 4.11's; the others' as they were) */
        }
        d = j < 4 ? (s + j) & 3 : j;            /* (The four, then the diagonal ways: slant's, within its own chunk,
                                                **   no other made for it) */
        nx = a.x + dir_x[d];
        ny = a.y + dir_y[d];
        f = gauge (nx, ny);                     /* (The walk's own test last: it's the dearest) */
        if ((how == S_AWAY && (f < bf || (f == bf && bf > 2))) || (how == S_TOWARD && f >= bf) ||
            !may (k, nx, ny, lim) || !legal (d)) {
            continue;
        }
        if (how == S_ANY) {
            return d;
        }
        bf = f;
        best = d;
    }
    return best == 0xFF && how == S_TOWARD && (md.aroute[k] < 2 || (signed char) (NOW_T - md.aroute[k]) >= 0) ? way (k | 0x80) :
        best;    /* (No step nearer: a way found round, part
                                                **   15's, 2026-11-02) */
}
#pragma static-locals (pop)

/* Actor a (the copy), out of the character's sight and not sensing it, moved coarsely (the turns pace's, catching
** up): a few squares' wander at a time, each a step of no time (I_STEP's STEP_COARSE: the world's), a while for them
** after (stopped as it comes into the character's sight).  Part day_kept's (2026-10-31: the main RAM's room) */
#pragma code-name (push, "SW_day_kept_CODE")
#pragma rodata-name (push, "SW_day_kept_RODATA")
void __fastcall__ s_coarse (unsigned char k, unsigned lim)
{
    unsigned char t, d;
    unsigned char* p;
    unsigned x, y;

    for (t = 0; t < 4; ++t) {
        d = random (4);
        if (!legal (d) && !legal (d += 4)) {
            continue;                           /* (The four's step closed: the diagonal way an eighth round from it, if
                                                **   one of its corners is cut, step_for's; the same dice, 2026-11-01) */
        }
        x = a.x + dir_x[d];
        y = a.y + dir_y[d];
        if (!may (k, x, y, leash (k, lim))) {
            continue;                           /* (Past its leash: no further out than it stands, each step's; a lair
                                                **   keeper's out of its lair's room, wbias's) */
        }
        a.x = x;
        a.y = y;
        I_STEP_WAY (im) = I_STEP_DEN_W1 (a.face = DH (d), 1, 0);
        I_STEP_SENSE (im) = I_STEP_DEN_W2 (1, 0);
        act (I_STEP, k);
        if ((p = at (a.sn, x, y)) != 0 && (*p & T_VIS)) {
            break;
        }
    }
    wt = pcrest ? 6000 + random (6000) : 60 + random (60);  /* (The character resting: a coarse move ten or twenty
                                                **   minutes apart, as those away from it move, roam's: the long
                                                **   durations' coarser ticks, 2026-10-28) */
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* Actor k's (the copy a's) idle choice, irng its reach (decide's: nothing else to do).  A lair keeper not out for food
** keeps to its lair's room (wbias, apart.s's fromhome: its leash's measure its room's while it idles; leash's round 2,
** by WORLD-MODEL.md's P1: a lair keeper's haunt its lair).  Past its leash (a lair keeper out of its room): home, by its
** way (a step at a time, seen or not: its greedy step nearer home, else its way's, round a bend too, way's), not round
** and round its ring (leash's round 2, P1: a creature away from its haunt makes its way back).  But as its look for a
** thing it wants comes due (take_way's aloot), while its way's held (none found lately: way's WAY_HOLD, five minutes),
** and with no step home to be had (its way blocked, a body in it, a door it can't get past, or none: walled off, its
** squares not made), an idler's choice, as within its leash: unseen at the turns pace, a coarse move; else its idle
** wander, the character not resting (no idle wandering in its sight then: the base's); then decide's take (a thing it
** saw walked to, idle) and door.  So what it saw it goes to first, and a stuck one decides as seldom as an idler and
** asks its way no more often than any walk.  Its step, 0xF8 (a door on its way home worked), 0xFE (coarse moves made),
** or 0xFF (none).  Part idle's (leash's round 2: the main RAM's room; small, cheap to swap in; homeward its own) */
static unsigned char irng;                      /* (Its idle reach: decide's, its wandering's) */
static unsigned char istep;                     /* (Its step: s_idle's, s_draw_on's) */
#pragma code-name (push, "SW_idle_CODE")
#pragma rodata-name (push, "SW_idle_RODATA")
unsigned char __fastcall__ s_idle (unsigned char k)
{
    wbias = (K.flags & K_LAIR) && irng == md.areach[k];   /* (Not out for food: hungry's reach twice its own) */
    if (leash (k, irng) <= irng || !(homeward (k) & 0x80) || (istep = step_for (k, 0xFFFF, S_TOWARD)) == 0xFF) {
                                                /* (Home: no lim, so wbias no matter, no square past it) */
        istep = 0xFE;                           /* (Unseen, unaware: a coarse move) */
        if (turns && !(*at (a.sn, a.x, a.y) & T_VIS)) {
            coarse (k, irng);
        } else {
            istep = !pcrest && (K.flags & K_LAIR ? !random (4) : random (3)) ? step_for (k, irng, S_ANY) : 0xFF;
        }
    }
    wbias = 0;
    return istep;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

#pragma code-name (push, "SW_bodies_CODE")      /* (Part bodies's since 2026-10-31: part records's room) */
#pragma rodata-name (push, "SW_bodies_RODATA")

/* Actor a (the copy), shy and cornered beside the character: it darts past it, to the square beyond (open, no one
** on it, no deeper water than it wades: dsx, dsy), a moment's dash; 1 if it can */
#pragma code-name (push, "SW_bodies_rare_CODE")
#pragma rodata-name (push, "SW_bodies_rare_RODATA")
unsigned char __fastcall__ s_dart (unsigned char k)
{
    dsx = pcx + (pcx - a.x);
    dsy = pcy + (pcy - a.y);
    return open_sq (at (a.sn, dsx, dsy)) && wades (WALKER (k), a.sn, dsx, dsy) && !taken (k, dsx, dsy);
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ---- A beast's prey (the user's, 2026-12-04: "Each beast kind lists what it preys on, by size: no bigger than itself,
** and folk only where its nature says so (a wolf pack yes, a rat no)"; WORLD-MODEL.md's B9, one19b's): kind kd's prey
** (kinds.txt's, make.js's byte a kind after the dkx records: PY_*; 0 none), and whether a body of form f (its size, its
** nature: lore.h's KF_*) is among it (a living one: the dead no meat) */
#pragma static-locals (push, off)               /* (On the C stack: the main RAM's none) */
static unsigned char __fastcall__ prey_of (unsigned char kd)
{
    unsigned char p;

    hy_bank (kb);
    p = ((unsigned char*) ((struct dkx*) ((struct faction*) (KINDS + nkinds) + KINDS[0].styles) + nkinds))[kd < nkinds ?
        kd : 0];
    hub_map (0);
    return p;
}

static unsigned char __fastcall__ preys (unsigned char p, unsigned char f)
{
    return p && KF_NATURE (f) < NA_DEAD && (KF_NATURE (f) != NA_FOLK || (p & PY_FOLK)) && KF_SIZE (f) >= PY_LEAST (p) &&
        KF_SIZE (f) <= PY_MOST (p);
}

/* Actor k (the copy a), a beast hungry, its prey p (prey_of's): the character its prey, sensed, and it not friendly to it,
** it hunts it (hostile, as ever: the minds' own fight with the character); else the nearest actor of its prey (by its
** kind's size and nature) of another faction, standing on its stratum within reach of its senses (six squares, the
** actors' fights', part foes's), its target, hunted (AM_HUNTS: its kill finished, a killer or not, part foes's; its kill
** a blow by strike's rules, P2) */
static void __fastcall__ hunt (unsigned char k, unsigned char p)
{
    struct actor* q;
    unsigned char j, b = 7, t = 0, f;

    if (md.sres[k] && a.attitude > AT_HOSTILE && a.attitude < AT_FRIENDLY && preys (p, PC_FORM)) {
        a.attitude = AT_HOSTILE;                /* (Hunting: the character its prey) */
        return;
    }
    if (md.target[k]) {
        return;
    }
    for (j = 0; j < NACTORS; ++j) {
        hub_map (0);
        q = &HUB->actor[j];
        if (j == k || q->state != 1 || q->sn != a.sn || q->faction == a.faction || (f = apart (q->x - a.x, q->y - a.y)) >=
            b) {
            continue;
        }
        f = q->kind;                            /* (Its kind's form: the kinds' bank in the window, the hub's not) */
        hy_bank (kb);
        f = KINDS[f < nkinds ? f : 0].form;
        hub_map (0);
        if (preys (p, f)) {
            b = apart (q->x - a.x, q->y - a.y);
            t = j + 1;
        }
    }
    if (t) {
        md.target[k] = t;
    }
}
#pragma static-locals (pop)

/* Actor k (the copy a, its kind K's) hungry or thirsty (its want the ruleset's, read: one19's, WANT_GET's): standing in
** water, it drinks its fill (its intent, I_DRINK: the world's act, one18's; its want fed by it, the referee's);
** folk eat and drink at their lair's larder and water at their meals (a slot in the day: part day_kept's s_daily, the
** world's act), and range twice as far past a sitting missed, out for food; a beast hungry ranges twice as far, and hunts
** its prey (hunt's: the character, or an actor), a kill's meat eaten where it lies (part doors's take_way, the world's).
** Its wandering's reach back */
unsigned char __fastcall__ s_hungry (unsigned char k)
{
    unsigned char r = md.areach[k], f = KF_NATURE (K.form) == NA_FOLK, u = NOW_U, wh;

    WANT_GET (k);                               /* (Its want the ruleset's, read: one19's; the dead's none) */
    wh = u - wa;
    if ((unsigned char) (u - wd) >= T_THIRSTY && deep_at (a.sn, a.x, a.y)) {
        FILL (k, I_DRINK, u - wd, PINT_U);   /* (Its fill where it stands: the world's act, one18's) */
    }
    if (wh >= (f ? W_OUT : W_HUNGRY)) {
        r <<= 1;                                /* (Out for food: folk past a sitting missed, a beast for prey) */
        if (!f && a.attitude < AT_ALLIED && (f = prey_of (a.kind)) != 0) {
            a.mood |= AM_HUNTS;                 /* (Hunting: its prey by its kind's list, meat where it lies, take_way's;
                                                **   its kill finished, s_foes's: one19b's) */
            hunt (k, f);
        }
    }
    hub_map (0);
    HUB->gwel[k] = (HUB->gwel[k] & ~GW_HUNGER) | (wh >= W_VERY ? GW_VERY : wh >= W_HUNGRY ? GW_HUNGRY : 0);   /* (Its hunger
                                                **   as it is now, its welcome to a gift's, the world's to read: one17c's) */
    return r;
}

/* Record D (its kind K's) hungry or thirsty as it goes about its lair, away from the character (roam's: lim its
** reach): thirsty, it drinks (its lair's water, or what it finds); hungry, folk eat at their larder, a beast ranges
** twice as far for prey, finding some now and then (by its number and the clock, not the dice); one unseen a long
** while has fended for itself (its want held at W_MAX).  Its reach back */
unsigned char __fastcall__ s_fends (unsigned char lim)
{
    unsigned char u = NOW_U;

    if ((unsigned char) (u - D.ate) > W_MAX) {
        D.ate = u - W_MAX;
    }
    if ((unsigned char) (u - D.drank) >= T_THIRSTY) {
        D.drank = u;
    }
    if ((unsigned char) (u - D.ate) >= W_HUNGRY) {
        if (KF_NATURE (K.form) == NA_FOLK || !((unsigned char) (D.id * 5 + u) & 7)) {
            D.ate = u;
        } else {
            lim <<= 1;
        }
    }
    return lim;
}

/* Actor k (the copy a) hurt, nothing after it (decide's): home to its lair (its home square), there to rest a minute at
** a time (wt).  The step, or 0xFE */
#pragma code-name (push, "SW_bodies_rare_CODE")
#pragma rodata-name (push, "SW_bodies_rare_RODATA")
unsigned char __fastcall__ s_rests (unsigned char k)
{
    unsigned char d = 0xFE;

    homeref (k);                                /* (Its home, how far it stands from it: apart.s's, the parts' room) */
    if (leash (k, 0) <= 1 || (d = step_for (k, 0xFFFF, S_TOWARD)) == 0xFF) {
        d = 0xFE;
        wt = 600;
    }
    return d;
}

/* Actor k (the copy a, its kind K) with a robbery's takings on its body (md.akeep's AK_TAKE: the user's C10, 2026-11-23, carried
** home, so one killed on the way gives them back): home to its lair (its home square, on its own stratum), there to put
** them by (I_STASH: its faction's hoard, hidden, or lying there, rob_to's; the world's).  The step, 0xFE there,
** or 0xFF: its way blocked (it flees a while first, FLEE_T, as a robber did, then home again), its home on another
** stratum (it goes about as it would, and puts them by as it's gone from the character's reach) */
unsigned char __fastcall__ s_homes (unsigned char k)
{
    unsigned char d;

    hub_map (0);
    if (HUB->dig_t[k] == TW_CAUGHT) {           /* (Caught at its filch, the world's: nothing taken, its foe awake beside
                                                **   it; no takings home, it stands to it, one17's) */
        HUB->dig_t[k] = 0;
        md.akeep[k] &= ~AK_TAKE;
        a.attitude = AT_HOSTILE;
        a.doing = DO_WATCH;
        return 0xFF;
    }
    homeref (k);                                /* (Its home, how far it stands from it: apart.s's, the parts' room) */
    if (a.sn != a.hsn) {
        return 0xFF;
    }
    if (leash (k, 0) > 1) {
        if ((d = step_for (k, 0xFFFF, S_TOWARD)) != 0xFF) {
            return d;
        }
        md.fled[k] = 24;                           /* (FLEE_T, below: its way home blocked (the character in it): off away a
                                                **   while first, as a robber went before, then home again) */
        return 0xFF;
    }
    s_rob_to (k);
    act (I_STASH, k);
    md.akeep[k] &= ~AK_TAKE;
    wt = 20;
    return 0xFE;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* The water's depth on the square at () found (C, cx_, cy_; under water: deep_at's), feet: a still pool's surface over
** its floor, or a stream's depth where it runs (the chunk's, the maker's: as the world's s_water_at has it) */
#pragma code-name (push, "SW_bodies_rare_CODE")
#pragma rodata-name (push, "SW_bodies_rare_RODATA")
unsigned char s_depth (void)
{
    unsigned char r, n;
    struct room* p;
    signed char l, e;

    for (r = 0, p = C->room, n = C->nrooms; r < n; ++r, ++p) {
        if (cx_ >= p->x && cx_ < p->x + p->w && cy_ >= p->y && cy_ < p->y + p->h) {
            break;
        }
    }
    if (r == n || TILE (C->tile[cy_][cx_]) == T_CORR) {
        r = NROOMS;                             /* (A passage's water: the world's room_of's) */
    }
    l = C->wlev[r];
    if (C->wruns & 1 << r) {
        return l;                               /* (Running: its depth wherever it runs) */
    }
    e = C->elev[cy_][cx_];
    return l > e ? l - e : 0;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ---- Its events (DENIZENS.md: events): what its actors do, the world's to tell as it does it (the hub's denizens'
** events: nobody waits for them, and each perceives them or not by its own senses); and the noises they hear, their
** own and the world's (the character's: digging), each by every actor within its kind's hearing times the noise's
** loudness over two (the character's by the senses' sound layer, slice 4.5's: round corners, muffled by a door, a
** wall, masked by the background where it is): it turns to face the noise, stands a while, and looks for the
** character again at once */

static unsigned wplace, dplace, fplace;         /* (Its places in the world's events, and in the denizens': the noises',
                                                **   the blows') */

static void hear (void)
{
    static struct msg m;
    static struct actor* q;
    static unsigned char k, src, sn, c;
    static unsigned wend, dend;

    hub_map (0);
    wend = HUB->eq_head;                        /* (The noises made by now: those after, the next time round; each
                                                **   another's heard by the senses, a round trip, the world on meanwhile,
                                                **   its noises after it never ending the loop: dq0letsight's inventory
                                                **   never answered at the turns pace, sense1's, 2026-11-19) */
    dend = HUB->dq_head;
    for (;;) {
        hub_map (0);
        if (wplace != wend && hub_next (&wplace, &m)) {           /* (The world's: a noise of the character's, on its stratum) */
            if (m.kind == E_NOWAY && E_NOWAY_WHY (m) == N_DEN) {
                aside (E_NOWAY_ACTOR (m));              /* (One in its way: aside, if it will: D10's.  Its
                                                **   actor 0 to 7, the unseen bit apart: no mask more) */
            }
            if (m.kind != E_NOISE) {
                continue;
            }
            src = 0;
            sn = pcs;
            loud = E_NOISE_LOUD (m);
        } else if (dplace != dend && hub_dnext (&dplace, &m)) {   /* (The denizens': an actor's, not heard by itself) */
            if (m.kind == E_FIGHT || m.kind == E_BEAT || !E_DEN_LOUD (m) || E_DEN_DE (m) >= DE_CLOSES) {   /* (E_DEN, or an
                                                **   act of the one set's, its den form, E_DEN's witness frame (its a
                                                **   under DE_CLOSES): the ring's rest.  A cry of pain, a disengage, a
                                                **   fight, an aim, an attitude: the character's to hear alone, as a
                                                **   blow is: hub.h's DE_CLOSES on) */
                continue;                       /* (A closing-in the character's words alone, the world's den_close:
                                                **   no sound of its own, its steps heard as they're taken) */
            }
            src = m.who;
            sn = E_DEN_SN (m);
            loud = E_DEN_LOUD (m);
        } else {
            break;
        }
        for (k = 0; k < NACTORS; ++k) {
            hub_map (0);
            q = &HUB->actor[k];
            if (!q->name[0] || k + 1 == src || q->sn != sn || (m.w1 == q->x && m.w2 == q->y) ||
                (unsigned char) (q->doing - DO_FIGHT) < 3 ||
                (q->doing == DO_SLEEP && src && HUB->actor[src - 1].faction == q->faction)) {
                continue;                       /* (Not those fighting, fleeing, or senseless: nothing turns them; a
                                                **   sleeper by its senses dulled, doze's, and not by its fellows'
                                                **   sounds, their steps, their words, their snores: the day's) */
            }
            kind_get (md.akind[k]);
            doze (q);
            if (apart (q->x - m.w1, q->y - m.w2) > (unsigned) K.hear * loud * 19 / 32) {
                continue;                       /* (Past the most it could carry, downwind in the strongest draught
                                                **   too (the senses' reach, loudness times hearing times (32 + 2 x
                                                **   air_s, 3 at most) / 32, twice the squares): no need to ask, the
                                                **   character's noise or another's, the one rule, the user's,
                                                **   2026-11-20) */
            }
            if (md.hsrc[k] == src + 1 && (unsigned) now - md.hat[k] < 10) {
                goto heard;                     /* (The same one heard within a second: heard again, its steps on;
                                                **   the character's or another's alike, the user's, 2026-11-20) */
            }
            hub_map (0);
            HUB->dsense_whom = src;             /* (Whoever's it is, the senses' one rule to say, loud as it is:
                                                **   the background, the way it goes; another's, along the straight
                                                **   line, the user's, 2026-11-17: ONE-PATH.md's 2.2; sense1's) */
            c = senses (k) & 1;
            hub_map (0);
            HUB->dsense_whom = 0;
            if (!c) {
                continue;
            }
            md.hsrc[k] = src + 1;
            md.hat[k] = (unsigned) now;
heard:
            hub_map (0);
            rface = bearing (m.w1 - q->x, m.w2 - q->y);
            md.alert[k] = now + 100;
            if (!src) {
                md.sgen[k] = 0;                    /* (It senses again: the character, if it's there to be sensed; not
                                                **   at another's noise, a fellow's every step: the senses' work
                                                **   for each, slice 4.5's, a rat's steps a storm of it) */
                if ((unsigned char) (E_NOISE_WHAT (m) - NZ_VOICE) < 2) {
                    md.lsx[k] = m.w1;              /* (Words, a yell, a knock: a foe comes to look, drawn on to it, */
                    md.lsy[k] = m.w2;              /*   2026-11-10; a key's click, a bar's: turned to, as work's) */
                    md.drawn[k] = DRAWN_N;
                }
            }
            rouse (k, 1);
        }
    }
    loud = 0;
    settle ();
}

/* ---- Fights (the referee's, RS_ATTACK: the ruleset's melee): the world's to strike, every blow.  A hostile actor
** beside the character, sensing it, strikes at it a round at a time (its intent, I_ATTACK: the referee's round), as
** the character strikes at one (the world's own, I_ATTACK: the world's ffoe); each blow told (E_FIGHT, in the
** denizens' events: its words in their ring, FIGHT_AT, the world's, for the UI; played, the sound task's) and what it
** left the body in kept (senseless, fleeing, holding back, bleeding, dead: its remains the world's to put down); and
** here taken to heart (fought): one broken flees a while (or a shy one shaken), and fights after only if it's
** pressed; its kin, as one falls, test their courage too (dismay); one the character struck at turns on it
** (harmed), unless it flees; one dead, its record so, out of the dungeon for good */

#define FLEE_T          24                      /* Turns a broken one flees for (a step each, or a moment) */

#pragma code-name (push, "SW_records_CODE")
#pragma rodata-name (push, "SW_records_RODATA")

/* Actor k dead (the hub's entry as it is: its body the world's, gone): its record so, the entry free; its lair's
** keeping one keeper the fewer (none left: gone, kept no longer, the world's to see to its torches) */
void __fastcall__ s_killed (unsigned char k)
{
    struct keep* q;
    unsigned char i;

    write_back (k);
    D.flags = (D.flags & ~(D_ACTOR | D_OUT)) | D_DEAD;
    den_put (a.den);
    HUB->actor[k].name[0] = 0;
    hub_map (DEN_BANK);
    for (i = KEPT_AT->n, q = KEPT_AT->at; i; --i, ++q) {
        if (q->lid == D.lid && q->live && !--q->live) {
            ++KEPT_AT->gen;
        }
    }
    hub_map (0);
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* The blows the world's struck since the last look (E_FIGHT, the denizens' events), taken to heart, in turn: 1 if
** there were any */
static struct msg fm;                           /* (The blow at hand: harmed reads it) */
#define m fm
static unsigned char fought (void)
{
    unsigned char k, f, att, n = 0, g;

    while (hub_dnext (&fplace, &m)) {
        if (m.kind != E_FIGHT) {
            continue;
        }
        n = 1;
        f = E_FIGHT_FF (m);
        att = E_FIGHT_DEF (m);                              /* (The one struck an actor: the character's blow, or a stray's
                                                **   between two actors, 2026-10-30; else the one striking) */
        k = ((att ? att : m.who) - 1) & 7;      /* (The actor in it: the character fights them one at a time) */
        if (E_FIGHT_OUT (m) != FO_BLED && (f & FF_FLEES)) {
            md.fled[k] = FLEE_T;                   /* (Broken: it flees, and won't seek the fight again; hurt by the
                                                **   world, a trap, a fall, its courage broken alike, its attitude
                                                **   to the character not, 2026-11-23) */
            if (E_FIGHT_OUT (m) != FO_HURT && (!att || !m.who)) {
                HUB->actor[k].attitude = AT_UNFRIENDLY;   /* (Not one broken by another actor: its attitude to the
                                                **   character none of it, one16's) */
            }
        }
        if ((g = f & (att ? FF_D_DEAD | FF_D_DOWN : FF_A_DEAD | FF_A_DOWN)) != 0) {
            dismay (k | g << 4);                /* (Its kin's courage, how it fell in the high bits: part morale's; bled to
                                                **   death too, a fall all the same) */
        }
        if (E_FIGHT_OUT (m) != FO_BLED && E_FIGHT_OUT (m) != O_LETGO && !m.who) {   /* (Not a hold let go: HOUSE.md's
                                                **   grappling, 2026-11-09) */
            harmed (k);                       /* (Its own, and their foes, think again of the character; its
                                                **   wound seen) */
        }
        if (f & (att ? FF_D_DEAD : FF_A_DEAD)) {
            killed (k);
            ++unf[HUB->actor[k].faction & (NFACT - 1)];   /* (A body of its faction's to be found: part day's rounds) */
        }
        if (att && m.who) {
            two (k);                            /* (A blow between two actors, one16's: part foes's) */
        }
    }
    return n;
}
#undef m

/* ---- Attitudes (DENIZENS.md): each denizen's to the character (hub.h's AT_*), its faction's to begin with, moved by
** what happens: its lair intruded on (a kind that keeps to it: the character beside its home), the character seen
** with an ally of a faction hostile to its own, harm done to it or its own (harmed), words (sway); and what it means
** to do by it.  A hostile one comes at the character (and fights it: the fights'); an unfriendly one keeps a few
** squares off, a bold one coming that near; a wary one watches (a shy one keeps its distance, as an indifferent one
** does); a friendly one doesn't shy from it; an ally follows it (by its own senses: to where it last sensed it),
** waits where it's asked, comes along up and down with it.  Denizens of factions hostile to one another keep off
** one another (the actor's foe: the fights' to fight, when they come) */

static int ddx, ddy;                            /* (The character from the actor deciding, and how far) */
static unsigned dist;

/* Whether feel has anything to do for actor k (the copy; its kind K): the main RAM's cheap test, so a watcher's decision
** copies in no part: come into or gone from its lair's bounds, or one that may see the character with an ally about */
static unsigned char __fastcall__ feels (unsigned char k)
{
    struct actor* q = HUB->actor;
    unsigned u;
    unsigned char j;

    hub_map (0);
    u = apart (pcx - md.ahx[k], pcy - md.ahy[k]);
    if ((K.flags & K_LAIR) && (u > 4) == md.intr[k]) {
        return 1;
    }
    if (!md.seenfoe[k] && a.attitude > AT_HOSTILE && a.attitude < AT_ALLIED) {
        for (j = NACTORS; j; --j, ++q) {
            if (q->attitude == AT_ALLIED) {
                return 1;
            }
        }
    }
    return 0;
}

/* Actor k's (the copy's) attitude moved by what it senses of the character (it senses it now).  Part bodies's (2026-11-02:
** the main RAM's room, the ways'; asked as feels has it) */
#pragma code-name (push, "SW_bodies_CODE")
#pragma rodata-name (push, "SW_bodies_RODATA")
/* Actor k (the copy), shy, the character too near (meets'): a step away; cornered beside it, past it (dart's square) */
unsigned char __fastcall__ s_shies (unsigned char k)
{
    unsigned char d;

    a.doing = DO_SHY;
    if ((d = step_for (k, 2 * K.range, S_AWAY)) == 0xFF && dist == 1 && dart (k)) {
        d = 0xFD;                               /* (Cornered: past the character) */
    }
    return d;
}

void __fastcall__ s_robs (unsigned char k)
{
    if (md.akeep[k] & AK_TAKE) {
        return;                                 /* (Its takings on it already: home with them first, homes') */
    }
    if (!(K_HELP (K) & H_ROBS) || dist <= 1) {
        a.attitude = AT_UNFRIENDLY;
        md.fled[k] = FLEE_T;
        if (K_HELP (K) & H_ROBS) {
            a.doing = DO_FLEE;                  /* (Off with what it takes, to its lair, on its body (the world's): home
                                                **   with it, not fleeing further, homes', the user's C10, 2026-11-23) */
            rob_to (k);
            act (I_ROB, k);
            md.akeep[k] |= AK_TAKE;
            md.fled[k] = 0;
        }
    }
}

#pragma code-name (push, "SW_bodies_rare_CODE")
#pragma rodata-name (push, "SW_bodies_rare_RODATA")
void __fastcall__ s_feel (unsigned char k)
{
    struct actor* q = HUB->actor;
    unsigned char j;

    if ((K.flags & K_LAIR) && apart (pcx - md.ahx[k], pcy - md.ahy[k]) <= 2) {
        if (!md.intr[k] && a.attitude > AT_HOSTILE && a.attitude < AT_FRIENDLY) {
            --a.attitude;                       /* (Its lair intruded on) */
        }
        md.intr[k] = 1;
    } else if (apart (pcx - md.ahx[k], pcy - md.ahy[k]) > 4) {
        md.intr[k] = 0;
    }
    hub_map (0);
    for (j = 0; j < NACTORS && !md.seenfoe[k] && a.attitude > AT_HOSTILE && a.attitude < AT_ALLIED; ++j, ++q) {
        if (j != k && q->name[0] && q->attitude == AT_ALLIED && q->sn == pcs && apart (q->x - pcx, q->y - pcy) <= 3 &&
            REL (a.faction, q->faction) == AT_HOSTILE) {
            md.seenfoe[k] = 1;                     /* (Seen with an enemy: once) */
            --a.attitude;
        }
    }
}
#pragma code-name (pop)
#pragma rodata-name (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

unsigned char __fastcall__ foes (unsigned char k);   /* (Part foes's, one16's: below; k | FOES_KEEP keep_off's) */
#define FOES_KEEP       0x80                    /* (foes's k: keep_off's, its doing foes's to set, as keep_off's) */
unsigned char __fastcall__ aim_of (unsigned char k);    /* (Part foes's, one16b's: below) */

/* Actor k (the copy) near an actor of a faction hostile to its own (its foe: the nearest, within 4 squares): faced by
** morale, or fighting an actor already, its target (foes's: a blow posted, 0xF9, or a step toward it); else kept off it, a
** step away while it's within 3.  The step, or 0xFF; with no target, its doing the watch's (sensing the character) or
** the roam's, but out of bad air (foes's: a beast fleeing it) */
static unsigned char __fastcall__ keep_off (unsigned char k)
{
    struct actor* q = HUB->actor;
    unsigned char j, d = 0xFF;
    unsigned f, best = 5;

    hub_map (0);
    a.foe = 0;
    for (j = 0; j < NACTORS; ++j, ++q) {
        if (j != k && q->name[0] && q->sn == a.sn && REL (a.faction, q->faction) == AT_HOSTILE &&
            (f = apart (q->x - a.x, q->y - a.y)) < best) {
            best = f;
            a.foe = j + 1;
            refx = q->x;
            refy = q->y;
        }
    }
    if ((md.target[k] || best <= 3 || (a.move & (BM_AIR | BM_WET))) && (d = foes (k | FOES_KEEP)) != 0xFE) {
                                                /* (Its target an actor: at it; out of bad air: part foes's, its doing
                                                **   too) */
    } else if (best <= 3 && (d = step_for (k, a.attitude == AT_ALLIED ? 0xFFFF : 2 * K.range, S_AWAY)) != 0xFF) {
        if (!md.target[k]) {
            a.doing = md.sres[k] ? DO_WATCH : DO_ROAM;
        }
    } else {
        d = 0xFF;
    }
    refx = pcx;
    refy = pcy;
    return d;
}

/* ---- Part foes (one16, 2026-12-01: the one-path rewrite's step 8, a target field for the minds): actor k's target
** another actor (md.target, k + 1 an actor; 0 none, the character the minds' own as ever), by its nature and its
** allegiance (the user's, 2026-11-17: "Allies fight beside the character and rival factions fight each other, by
** morale"; ONE-PATH.md's 2.3), but one hostile to the character sensing it, set on it first: one struck by another
** actor turns on it (fought's: not one of its own faction's, a stray from a fellow's shot); an ally takes the character's foe,
** the one it fights (its fight's target), else one fighting it beside it; an actor of a faction hostile to its own near
** (keep_off's a.foe, within 3) faced by morale, its heart for it (its field and bonds as last reckoned: more than even),
** its courage tested as it first faces it as it is facing the character
** (heart's MR_FACED: broken, or shaken and shy, it flees; else it comes on).  Its target alive, standing on its stratum
** within reach of its senses (6 squares), not helpless unless it's a killer (K_HELP's H_KILLS, the minds' rule for the
** character too): beside it, its blow (I_ATTACK at it: 0xF9, posted); else a step toward it (none, 0xFF).  0xFE none:
** kept off as before */
#pragma code-name (push, "SW_foes_CODE")
#pragma rodata-name (push, "SW_foes_RODATA")
/* ---- Short of air (the user's, 2026-12-07: WORLD-MODEL.md's Ac4, "A body under water makes for the surface once half
** its breath is held, folk and beasts alike (a swimming kind's nature apart); a body in bad air leaves it by its nature,
** and is exposed while it's there"): actor k (the copy a), its body's marks the world's (BM_WET, BM_AIR: in water, in bad
** air as it last stepped; its water's record the world bank's DWATER).  Under water, half its breath held or more, not a
** swimming kind (its own swim its nature's, its minute's test the world's): it makes for the surface, its swim tested now
** (I_TREAD, the character's tread: the world's swim_still), 0xF8.  In its chunk's pocket of bad air (the maker's, the
** world's: its reach of its middle): a step out of it, to a square it can walk to further from the middle than its own
** (the minds' walks keep out of a pocket altogether, wet_ok's: the way out the one way in), the furthest, or out of it;
** none, 0xFF.  The dead neither (the user's Ac4, "The dead don't breathe: ... they neither leave bad air nor make for
** the surface", 2026-12-08: the world marks them in neither, its breathes (); nor their minds, by their nature).
** Part foes's, keep_off's foes asked first (the main RAM's room: nothing new in decide ()) */
#pragma static-locals (push, off)               /* (On the C stack: the main RAM's none) */
static unsigned __fastcall__ in_air (unsigned x, unsigned y)
{
    int dx, dy;
    unsigned r;

    if (!at (a.sn, x, y) || !C->air) {
        return 0;
    }
    dx = cx_ - C->ax;
    dy = cy_ - C->ay;
    r = C->ar * C->ar + 1;
    return (unsigned) (dx * dx + dy * dy) < r ? r - (dx * dx + dy * dy) : 0;   /* (Within it: the deeper, the more) */
}

static unsigned char __fastcall__ air_out (unsigned char k)
{
    unsigned char d, best = 0xFF, u, b;
    unsigned x, y, f, bf, w = WALKER (k);

    if (KF_NATURE (K.form) >= NA_DEAD) {
        return 0xFF;
    }
    if (a.move & BM_WET) {
        hub_map (WORLD_BANK);
        u = DWATER[k].under;
        b = DWATER[k].breath;
        hub_map (0);
        if (u && u != 0xFF && u >= b >> 1 && !(w & WA_SWIMS)) {
            act (I_TREAD, k);
            return 0xF8;
        }
    }
    if (!(a.move & BM_AIR) || !(bf = in_air (a.x, a.y))) {
        return 0xFF;
    }
    for (d = 0; d < 8; ++d) {
        x = a.x + dir_x[d];
        y = a.y + dir_y[d];
        if ((f = in_air (x, y)) < bf && at (a.sn, x, y) && ((w & WA_WINGS) || !known_trap (w >> 8)) &&
            ((w & (WA_SWIMS | WA_FLIES)) || !WET_BIT (C, cx_, cy_) || depth () <= (w & WA_DEEP)) && !taken (k, x, y) &&
            legal (d)) {
            bf = f;                             /* (Its water, a trap its faction knows: wet_ok's, the pocket apart) */
            best = d;
        }
    }
    return best;
}
#pragma static-locals (pop)

unsigned char __fastcall__ s_foes (unsigned char k)
{
    struct actor* q = HUB->actor;
    unsigned char t, j, d, o = k & FOES_KEEP;
    int dx, dy;

    k &= ~FOES_KEEP;
    t = md.target[k];
    if (a.move & (BM_AIR | BM_WET)) {           /* (Short of air: out of it first, step 12's; else on as ever, if there's
                                                **   a target or a foe within 3, keep_off's) */
        if ((d = air_out (k)) != 0xFF) {
            goto kept;
        }
        if (!t && (!a.foe || apart (refx - a.x, refy - a.y) > 3)) {
            return 0xFE;
        }
    }
    hub_map (0);
    if (a.attitude == AT_HOSTILE && md.sres[k] && !pcdead) {
        a.mood &= ~AM_FOE;                      /* (Set on the character, sensing it: its foe the character first, as
                                                **   ever (meets', the fights'); another actor's its own after) */
        return 0xFE;
    }
    if (!t && a.attitude == AT_ALLIED && HUB->pc_task.kind == LT_FIGHT) {
        t = HUB->pc_task.foe;                   /* (The character's foe, the one it fights) */
        for (j = 0; !t && j < NACTORS; ++j, ++q) {
            if (q->name[0] && q->state == 1 && q->doing == DO_FIGHT && q->attitude == AT_HOSTILE && q->sn == pcs &&
                apart (q->x - pcx, q->y - pcy) <= 1) {
                t = j + 1;                      /* (One fighting it beside it) */
            }
        }
    }
    if (!t && a.foe && !md.fled[k] && a.heart > 0) {
        heart (k);                              /* (By morale: its heart for it, the field about it and its bonds as last
                                                **   reckoned (one's own the stronger), else kept off it as before; its
                                                **   courage as it first faces it, MR_FACED, part morale's) */
        if (md.fled[k]) {
            return 0xFE;
        }
        t = a.foe;
    }
    if (!t || t == k + 1) {
        a.mood &= ~AM_FOE;
        return 0xFE;
    }
    hub_map (0);
    q = &HUB->actor[(t - 1) & 7];
    dx = q->x - a.x;
    dy = q->y - a.y;
    if (q->name[0] && q->state == 1 && q->sn == a.sn && apart (dx, dy) <= 1 && q->doing == DO_DOWN &&
        (K_HELP (K) & H_ROBS) && !(md.akeep[k] & AK_TAKE) && HUB->folk[(t - 1) & 7]) {
        rob_to (k);                             /* (Its target helpless beside it, folk (one with things to take: a beast
                                                **   carries none), a robber: robbed, as the character helpless is (robs'),
                                                **   and off home with it; the world's to judge, one17's) */
        I_ROB_VICTIM (im) = t;
        act (I_ROB, k);
        md.akeep[k] |= AK_TAKE;
        md.target[k] = 0;
        a.doing = DO_FLEE;
        a.mood &= ~AM_FOE;
        d = 0xF9;
        goto kept;
    }
    if (!q->name[0] || q->state != 1 || q->sn != a.sn || apart (dx, dy) > 6 ||
        (q->doing == DO_DOWN && !(K_HELP (K) & H_KILLS) && !(a.mood & AM_HUNTS))) {
        md.target[k] = 0;                       /* (Gone, dead, away, or helpless and it no killer: let be; a hungry
                                                **   beast hunting finishes it all the same, AM_HUNTS: a kill, part
                                                **   bodies's, one19b's) */
        a.mood &= ~AM_FOE;
        return 0xFE;
    }
    md.target[k] = t;
    a.mood |= AM_FOE;                           /* (Its target an actor: the look's "fighting.", not "fighting you") */
    a.face = bearing (dx, dy);
    if (apart (dx, dy) <= 1) {
        a.doing = DO_FIGHT;
        I_ATTACK_FOE (im) = t;
        I_ATTACK_AIM (im) = aim_of (k);
        act (I_ATTACK, k);
        return 0xF9;
    }
    j = (unsigned char) (q->x + 7 * q->y);    /* (Further off, a shot at it if it has one to be had, as at the character
                                                **   (shoots's: its launcher or a thing to throw, AG_SHOOTS; none from here,
                                                **   the world's AG_NOSHOT, till its mark moves): one17's, any actor's mark) */
    d = HUB->agear[k];
    if (md.shat[k] != j) {
        d &= ~AG_NOSHOT;
    }
    if ((d & (AG_SHOOTS | AG_NOSHOT)) == AG_SHOOTS) {
        md.shat[k] = j;
        a.doing = DO_FIGHT;
        I_ATTACK_FOE (im) = t;
        I_ATTACK_AIM (im) = Z_MID | AIM_SHOT;
        act (I_ATTACK, k);
        return 0xF9;
    }
    a.doing = DO_COMING;
    dx = refx;
    dy = refy;
    refx = q->x;
    refy = q->y;
    d = step_for (k, 2 * K.range + 8, S_TOWARD);
    refx = dx;
    refy = dy;
    return d;
kept:                                           /* (Out of bad air, or robbed: asked by keep_off, no target, its doing
                                                **   the watch's (sensing the character) or the roam's, keep_off's as
                                                **   ever; a beast's step out of bad air fleeing it, hurried (the world's,
                                                **   wbody.c's), folk walking out of it: the user's Ac4, "A beast leaves
                                                **   bad air as it flees a foe, hurried; folk walk out of it", 2026-12-08) */
    if (o && !md.target[k]) {
        a.doing = md.sres[k] ? DO_WATCH : DO_ROAM;
    }
    if (d < 8 && KF_NATURE (K.form) < NA_FOLK) {
        a.doing = DO_FLEE;
    }
    return d;
}

/* Actor k's (the copy a, its kind K) way to come at a foe beside it (the user's, 2026-12-01: "A creature grapples by its
** nature: kinds that seize (the bestiary's constrictors and grapplers, folk fighting unarmed or bent on taking one alive)
** try a hold instead of a blow; the rest never grapple"): one that crushes (kinds.txt's arms crush), and folk with no
** weapon (its things its own, known, none in hand nor at its belt: AG_ARMED; nor a pick, a mattock or a spade, its
** strikers as the referee has them, a miner's pick swung, not let go for a hold: AG_PICK, AG_SPADE, one16c's; none let fall in its reach to take up first;
** with none of their own, dq0 -K's, the bestiary's arms its), seize it (AIM_GRAPPLE GM_SEIZE: the world's a hold,
** a pin, a choke, as its hold stands); the rest a blow at its middle */
unsigned char __fastcall__ s_aim_of (unsigned char k)
{
    hub_map (0);
    return (K.arms & AR_CRUSH) || (HUB->folk[k] && !(HUB->gear & GE_OLD) && (HUB->agear[k] & (AG_KNOWN | AG_ARMED | AG_PICK | AG_SPADE)) == AG_KNOWN &&
        !HUB->actor[k].arm) ?
        AIM_GRAPPLE | GM_SEIZE : Z_MID;
}

/* A blow between two actors taken to heart (fought's, the blow fm): the one struck (k, not fleeing, standing) turns on its
** attacker (its target); the attacker's own outcome, its flight, its fall, its death */
void __fastcall__ s_two (unsigned char k)
{
    unsigned char f = E_FIGHT_FF (fm), g;

    if ((unsigned char) (fm.x[1] - FO_BLEEDS) <= FO_GIFT - FO_BLEEDS) {
        gift (k | 0x80);                        /* (A gift from another actor, or its own meal or drink, or its bleeding
                                                **   still: no blow, part gifts's, one17c's, one18's, one18b's) */
        return;
    }

    if (!md.fled[k] && !(f & (FF_D_DEAD | FF_D_DOWN)) && HUB->actor[k].faction != HUB->actor[(fm.who - 1) & 7].faction) {
        md.target[k] = fm.who;                  /* (Not one of its own's: a stray's from a fellow's shot no cause) */
        rouse (k, 0);
    }
    k = (fm.who - 1) & 7;
    if (E_FIGHT_WORDS (fm) & EF_A_FLEES) {
        md.fled[k] = FLEE_T;
    }
    if ((g = f & (FF_A_DEAD | FF_A_DOWN)) != 0) {
        dismay (k | g << 4);
    }
    if (f & FF_A_DEAD) {
        killed (k);
        ++unf[HUB->actor[k].faction & (NFACT - 1)];
    }
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* What actor k (the copy) does as it senses the character, by its attitude and its kind.  The step, 0xFD (darting
** past it: dart's square), or 0xFF (none) */
static unsigned char __fastcall__ meets (unsigned char k, unsigned char was)
{
    unsigned char d = 0xFF, t = a.attitude;

    a.face = bearing (ddx, ddy);
    a.doing = DO_WATCH;
    if (t == AT_HOSTILE || ((K.flags & K_BOLD) && t <= AT_INDIFFERENT)) {
        if (dist > (t == AT_HOSTILE ? 1 : 3) &&
            (d = step_for (k, 2 * K.range + (t == AT_HOSTILE ? 8 : 0), S_TOWARD)) != 0xFF) {
            a.doing = DO_COMING;                /* (At it, or to threaten it) */
        }
    } else if ((K.flags & K_SHY) && t <= AT_INDIFFERENT && dist < (was == DO_SHY ? 7 : 5)) {
        d = shies (k);                          /* (Part bodies's, 2026-11-02: the main RAM's room) */
    } else if (t == AT_UNFRIENDLY && dist < 3) {
        a.doing = DO_SHY;                       /* (A few squares off, threatening) */
        d = step_for (k, 2 * K.range, S_AWAY);
    }
    return d;
}

/* The way actor k (the copy a, its kind K's) follows the character's scent where it doesn't sense it (a hunter by
** smell, K_NOSE: DUNGEON.md's traces): the character's trail, the world's journal of its passings (the hub's traces'
** journal, TJ_AT: its last NTRAIL squares), the freshest square of it beside the actor (or under it) its nose can
** still smell (hub.h's SCENT_LIFE, of the character's smell, by its nose: a hound's days, a rat's most of a day), and
** on along it to the next: the step toward that (step_for's); or, an older trail, the world's to find (STEP_SCENT:
** the traces' store, which keeps it all, each square's scent the longer for its passings and the character's stays
** there: hub.h's TR_MORE), 0xFB, at once if the last one led it on, else once each ten seconds (sniffed: till then);
** 0xFF, neither (part senses's, the main RAM's room: slice 4.5's) */
#pragma code-name (push, "SW_senses_CODE")
#pragma rodata-name (push, "SW_senses_RODATA")
unsigned char __fastcall__ s_scent (unsigned char k)
{
    struct tstep* e;
    unsigned n, i;
    unsigned long life;
    unsigned char d = 0xFF;

    life = (unsigned long) SCENT_LIFE (pcsmell, knose[md.akind[k] % SND_KINDS]) * TQ;
    hub_map (DEN_BANK);
    n = TJ_AT->pn;
    for (i = 0; i < NTRAIL && i < n; ++i) {     /* (The newest first) */
        e = &TJ_AT->p[(n - 1 - i) % NTRAIL];
        if (now - e->t > life) {
            break;
        }
        if (e->sn == a.sn && apart (e->x - a.x, e->y - a.y) <= 1) {
            if (i) {
                e = &TJ_AT->p[(n - i) % NTRAIL];   /* (The next it went to) */
                refx = e->x;
                refy = e->y;
                d = step_for (k, 2 * K.range + 8, S_TOWARD);
                refx = pcx;
                refy = pcy;
            }
            break;
        }
    }
    hub_map (0);
    if (d == 0xFF && (now >= md.sniffed[k] || (HUB->actor[k].doing == DO_COMING && !md.sres[k]))) {
        md.sniffed[k] = now + 100;
        d = 0xFB;                               /* (The store sniffed: an older trail, if there's one) */
    }
    return d;
}

/* Actor k (the copy a, its kind's K) to light a light of its own (al its lights, the world's alight): one that wants light
** (kinds.txt's l, folk that carry their own), a light of its own unlit and a flame to be had, awake and on its feet, not
** asked these 25 seconds: its I_LIGHT posted, if its square is dark to it (I_LIGHT_DARK, its condition: what it
** perceives as the deed's done, its senses' light where it stands; the world refused where it wasn't lit before, a rule
** the character hasn't: one11's), its deed: 1.  The world lights it by the character's rules, its tries its long task
** (wlink.c's) */
unsigned char __fastcall__ s_lit_want (unsigned char k, unsigned char al)
{
    if ((al & (AL_KIT | AL_REACH | AL_NOFIRE)) != AL_KIT || KF_LIGHT (K.form) != LI_LIGHT || a.doing == DO_SLEEP ||
        a.doing == DO_DOWN || a.pos == POS_PRONE || (signed char) (NOW_T - md.alit[k]) < 0) {
        return 0;
    }
    md.alit[k] = NOW_T + 1;
    I_LIGHT_DOING (im) = I_LIGHT_FACE (im) = 0xFF;
    I_LIGHT_LIT (im) = LO_LIT;
    I_LIGHT_DARK (im) = 1;                      /* (Only if it's dark to it) */
    I_LIGHT_END (im) = 0;
    post (I_LIGHT, k + 1);
    return 1;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* Actor k's stay where it stands (the copy a): a passing for each TQ on its square, journalled as each goes by (the
** world's traces, I_TROD's TS_STAY: its scent the stronger there, hub.h's TR_MORE), not waited for */
static void __fastcall__ stayed (unsigned char k)
{
    unsigned char q, c;

    q = (unsigned char) a.x + ((unsigned char) a.y << 4);
    if (md.stq[k] != q) {
        md.stq[k] = q;                             /* (Come onto it: its stay begun) */
        md.stn[k] = nowq;
    } else if ((c = nowq - md.stn[k]) != 0) {
        md.stn[k] = nowq;
        I_TROD_TKIND (im) = md.akind[k];
        I_TROD_SN (im) = a.sn;
        I_TROD_X (im) = a.x;
        I_TROD_Y (im) = a.y;
        I_TROD_HOW (im) = TS_STAY;
        I_TROD_STAY (im) = c;
        trodden ();
    }
}

/* Whether actor k shoots at the character it senses further off than beside it (slice 4.7's): a launcher of its own
** and its missiles (the world's agear, AG_SHOOTS) and a shot to be had (AG_NOSHOT, the world's: none from where it
** stands, but the character's moved since it last shot or meant to, shat's); 1, facing it, the world's to say if it
** can.  Part sway's (the main RAM's room) */
#pragma code-name (push, "SW_sway_CODE")
#pragma rodata-name (push, "SW_sway_RODATA")
unsigned char __fastcall__ s_shoots (unsigned char k, unsigned char ag)
{
    unsigned char h = (unsigned char) (pcx + 7 * pcy);

    if (md.shat[k] != h) {
        ag &= ~AG_NOSHOT;
    }
    if ((ag & (AG_SHOOTS | AG_NOSHOT)) != AG_SHOOTS) {
        return 0;
    }
    md.shat[k] = h;
    a.face = bearing (ddx, ddy);
    return 1;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* What actor k means to do, by its kind, its attitude and what it senses, said (its intent: the world does it, by the
** character's rules, or strikes its blow) and waited for, and the blows struck taken to heart (fought): kept off a
** foe; an ally's way; as it senses the character, meets's (a foe beside it: a blow); a noise heard, still a while;
** else it wanders about its lair (or keeps to it).  1 if all it said was a wait, not waited for (a.ready the time it
** will be free, as the world will have it) */
static unsigned char __fastcall__ decide (unsigned char k)
{
    unsigned char d = 0xFF, was, foe, ag, w, of, al;

    __asm__ ("jsr %w", HY_PREEMPT_ON);           /* (tend's, held looked at as it began) */
    kind_get (md.akind[k]);
    memcpy (&a, &HUB->actor[k], sizeof a);
    of = a.face;
    ag = HUB->agear[k];                         /* (Its things, the world's: a launcher, a shot, slice 4.7's) */
    al = DLIGHT[k];                             /* (Its lights, the world's: the one-path plan's, 2026-11-23) */
    md.aflight[k] = 0;                          /* (Across, if it was crossing a flight) */
    stayed (k);
    wt = 0;
    wayj = 0xFF;
    refx = pcx;
    refy = pcy;
    was = a.doing;
    ddx = pcx - a.x;
    ddy = pcy - a.y;
    dist = apart (ddx, ddy);
    a.doing = DO_ROAM;
    doze (&HUB->actor[k]);                      /* (Asleep, or at leisure: its senses dulled, part day's day's) */
    if (md.sgen[k] != sense_gen || apart (a.x - md.sax[k], a.y - md.say[k]) > md.slk[k]) {
        md.sgen[k] = sense_gen;                    /* (Sensed again only as the character has changed, or it's gone
                                                **   further than the senses' answer stands for) */
        md.sax[k] = a.x;
        md.say[k] = a.y;
        md.sres[k] = senses (k);
    }
    foe = !pcdead && (a.attitude == AT_HOSTILE || (a.attitude == AT_UNFRIENDLY && dist <= 1));
    if (md.sres[k]) {
        md.lsx[k] = pcx;
        md.lsy[k] = pcy;
        md.asrch[k] = 0;
        md.drawn[k] = DRAWN_N;
        md.upto[k] = (unsigned) (now >> 8) + UP_T; /* (Up: not back to sleep a while, part day's) */
        if (feels (k)) {
            feel (k);
        }
    }
    md.anear[k] = a.sn == pcs && dist <= 3;
    irng = md.areach[k];                        /* (Its wandering's reach: a lair keeper's its lair's room) */
    WANT_GET (k);
    if ((unsigned char) (NOW_U - wa) >= W_HUNGRY || (unsigned char) (NOW_U - wd) >= T_THIRSTY) {
        irng = hungry (k);                      /* (Its want, those that eat: hungry or thirsty, part bodies's, its eating,
                                                **   drinking, hunting, ranging further) */
    }
    if (foe && (pchelp || (pcfeign && md.fooled[k])) && !(K_HELP (K) & H_KILLS)) {   /* (Fooled: as helpless, 2026-11-10) */
        foe = 0;                                /* (Its foe down, helpless: by its nature (the user's, 2026-10-21), a
                                                **   killer strikes on (the referee finishes one senseless); a robber
                                                **   comes up to it and robs it, then goes; one that only defended
                                                **   itself goes, unfriendly after: kinds.txt's ways) */
        if (md.sres[k] && !md.fled[k]) {
            robs (k);                           /* (Part bodies's, 2026-11-02: the main RAM's room) */
        }
    }
    if (a.state > 1) {
        d = hid_mind (k | HM_LURK);             /* (Hidden: still, or a blow from hiding, or out: part hiding's) */
    } else if (md.fled[k]) {
        --md.fled[k];
        a.doing = DO_FLEE;                      /* (Fleeing: away; cornered beside the character, it fights, unless
                                                **   it's helpless) */
        if ((d = step_for (k, 4 * K.range + 8, S_AWAY)) == 0xFF && dist == 1 && md.sres[k] && !pcdead && !pchelp) {
            d = 0xFC;
        }
    } else if ((md.akeep[k] & AK_TAKE) && (d = homes (k)) != 0xFF) {
                                                /* (Its takings home first: part bodies_rare's, 2026-11-23) */
    } else if (md.sres[k] && foe && dist == 1) {
        a.face = bearing (ddx, ddy);            /* (A foe beside it: it strikes; the character at rest, unnoticed, a
                                                **   robber robs it as it lies: part hiding's) */
        d = pclie ? hid_mind (k | HM_FILCH) : 0xFC;
    } else if (md.sres[k] && foe && (ag & AG_SHOOTS) && a.sn == pcs && shoots (k, ag)) {
        d = 0xFA;                               /* (A foe it senses further off, a shot: part sway's, slice 4.7's; asked
                                                **   only of one with a launcher, the part's copy the dearer) */
    } else if ((d = keep_off (k)) != 0xFF) {
                                                /* (Its doing keep_off's: watching, at its target, out of bad air) */
    } else if (md.sres[k] && DO_UNAWARE (was) && (K_HELP (K) & H_ROBS) && hid_mind (k | HM_AMBUSH)) {
        d = 0xFE;                               /* (A robber that's heard it coming lies in wait: part hiding's) */
        wt = 10;
    } else if (a.attitude == AT_ALLIED) {
        d = ally (k);
    } else if (md.sres[k]) {
        d = meets (k, was);
    } else if (foe && was != DO_SLEEP && (K.flags & K_NOSE) && (d = scent (k)) != 0xFF) {
        a.doing = DO_COMING;                    /* (Its nose to the character's trail: after it, the way the scent
                                                **   goes; the world's, an older trail: DO_ROAM, if there's none) */
    } else if (foe && !(K.flags & K_SHY) && md.drawn[k] && ((d = draw_on (k)) != 0xFF ||
        (door_by () && (d = door_way (k | 0x80)) != 0xFF) || ((K.styles & (K_DIGS | K_MINES)) &&
        (d = dig_way (k)) != 0xFF))) {          /* (A shut door the way nearer: worked, part doors's, Phase 3C's) */
        a.doing = DO_COMING;                    /* (No way nearer: a tunneller digs one, part tunnellers's, slice 4.11's) */                    /* (Drawn on to where it last sensed the character, heard it, a while:
                                                **   slice 4.5's, HOUSE.md's: part senses's) */
    } else if ((a.mood & AM_HURT) && a.attitude < AT_ALLIED && !foe) {
        d = rests (k);                          /* (Hurt, and nothing after it: home to its lair, to rest: part bodies's) */
    } else if (md.alert[k] > now) {
        d = 0xFE;                               /* (A noise heard: still, facing the way it came, a while) */
        wt = 10 + random (20);
    } else if ((md.aact[k] || (int) (md.aday[k] - (unsigned) (now >> 8)) <= 0) && (d = daily (k)) != 0xFF) {
                                                /* (Its day's: to bed and asleep, at a meal, at work, on watch: part
                                                **   8's, 2026-10-31) */
    } else {
        d = idle (k);                           /* (Nothing else to do: past its leash, home by its way; unseen, a
                                                **   coarse move; else its idle wander: part idle's) */
    }
    if ((d < 8 || d == 0xFB || d >= 0xFE) && (al & (AL_KIT | AL_REACH | AL_NOFIRE)) == AL_KIT && lit_want (k, al)) {
        d = 0xF8;                               /* (A light of its own lit where it finds it dark: its deed (part
                                                **   senses's), its tries the world's long task, nothing else meant
                                                **   meanwhile (a step would break it off); not in a fight, nor with
                                                **   another deed posted already: a door's, a dig's) */
        wt = 0;
    } else {
    if ((signed char) (NOW_T - md.aloot[k]) >= 0 && (w = take_way (d == 0xFF ? k | 0x80 : k)) != 0xFF) {
        d = w;                                  /* (A thing it wants lying in its reach taken up, the world's, as it
                                                **   goes on with what it decided; idle, to one it saw: part doors's,
                                                **   Phase 3C's; looked for once in four 25-second ticks at most) */
    }
    if ((d == 0xFF || d < 8) && door_by () && (w = door_way (d == 0xFF ? k | 0x80 : k)) != 0xFF) {
        d = w;                                  /* (A door beside it worked: opened toward its foe, shut against it,
                                                **   one left open shut on its rounds: part doors's, Phase 3C's) */
    }
    }
    if (d == 0xFF && foe && md.sres[k] && (K.styles & (K_DIGS | K_MINES))) {
        d = dig_way (k);                        /* (A tunneller kept from the character it senses by rock, a wall,
                                                **   rubble: it digs its way through, part tunnellers's, slice 4.11's; drawn
                                                **   on, part senses's draw_on asks too.  Beside it, it struck, above: no
                                                **   dig) */
    }
    if (d == 0xFF) {                            /* (Watching: a while, unless it changes; fleeing, a moment; the
                                                **   character resting, thirty times the while, a watcher's or an idler's:
                                                **   roused all the same as it changes, tend's) */
        wt = a.doing == DO_FLEE ? 10 + random (20) : a.doing ? 60 + random (60) : 10 + random (40);
        if (pcrest && a.doing != DO_FLEE) {
            wt *= 30;                           /* (A watcher's three to six minutes, an idler's one or two) */
        }
    }
    if (d < 8) {
        a.face = md.sres[k] && a.doing != DO_FLEE && dist ? bearing (ddx, ddy) : DH (d);   /* (Its face its mind's,
                                                **   gw2's, 2026-11-19: the senses see only before its eyes, as the
                                                **   character's look does.  A step: its way; sensing the character, not
                                                **   fleeing, its eyes on it, coming on or keeping its distance) */
    } else if (md.sres[k] && dist && d != 0xFB) {
        a.face = bearing (ddx, ddy);            /* (The character sensed, heard or smelt, not seen behind it: turned
                                                **   to it) */
    } else if (!md.sres[k] && d == 0xFF && md.alert[k] <= now && a.doing != DO_SLEEP && a.doing != DO_DOWN &&
        !(((unsigned char) (now >> 4) + k) % 3)) {
        a.face = a.face + 3 & 7;                /* (Nothing sensed, idle: a glance about now and then, by the clock, not
                                                **   the minds' dice: every roll after it the same) */
    }
    if (a.face != of) {
        md.sgen[k] = 0;                         /* (Turned: sensed again, the way it faces now) */
    }
    hub_map (0);
    HUB->actor[k].attitude = a.attitude;        /* (Its mind's own, as it decides) */
    HUB->actor[k].foe = md.target[k] ? md.target[k] : a.foe;   /* (Its foe the world's to know, its zone's: the actor it's
                                                **   fighting, else a rival faction's met: one16b's) */
    if (!foe || a.doing != DO_COMING || !((K.flags & K_NOSE) || (pclie && K.mind))) {
        md.stalk[k] = 0;                           /* (A hunter coming at the character stalks it: its Stealth tested as
                                                **   it begins, D15's, every actor's; its grade the steps' loudness,
                                                **   no noise of its own: HOUSE.md's sound and stealth; and any with a
                                                **   mind coming at it as it rests or sleeps, 2026-11-06) */
    } else if (!md.stalk[k]) {
        md.stalk[k] = stalks (k);
    }
    if (was >= DO_LEISURE) {
        dnow = d;
        roused (k, was);                        /* (Its pastime let go if it rises to act, told: part day_kept's) */
    }
    if (d < 8 || d == 0xFB) {                   /* (A step, now and then a noise of its own; its kind with no
                                                **   darkvision, feeling its way in the dark: the world's, STEP_FEELS;
                                                **   the way the scent goes, the world's to find; hurried or at a walk,
                                                **   by what it's doing and its heart, the world's: wbody.c's) */
        w = (unsigned char) a.x + ((unsigned char) a.y << 4);
        if (pcrest && md.lstep[k] == w) {
            wt = 300;                           /* (A step meant from this square last time too, the world refusing it (a
                                                **   hunter stuck on a scent, asking again each second at 440,000 cycles
                                                **   a time); the character resting: thirty times the while, as a
                                                **   watcher's: such a one kept an eight-hour rest to ten seconds a slice,
                                                **   seed 136's soak) */
        }
        md.lstep[k] = w;
        I_STEP_WAY (im) = d == 0xFB ? I_STEP_DEN_W1 (0, 0, 1) : I_STEP_DEN_W1 (DH (d), 0, 0);
        I_STEP_SENSE (im) = K.dark ? I_STEP_DEN_W2 (1, 0) : I_STEP_DEN_W2 (1, 1);
        if (d == 0xFB) {
            I_STEP_NOSE (im) = knose[md.akind[k] % SND_KINDS];
        }                                       /* (Into water: its time the world's, every actor's, one13's) */
        I_STEP_HEARD (im) = ++md.steps[k] & 7 || md.stalk[k] ? DE_MOVED : DE_NOISE;
        I_STEP_LOUD (im) = md.stalk[k] ? md.stalk[k] - 1 : md.steps[k] & 7 ? 1 : 3;
        act (I_STEP, k);
    } else if (d == 0xFD) {                     /* (A dash past the character, louder) */
        I_GOTO_X (im) = dsx;
        I_GOTO_Y (im) = dsy;
        I_GOTO_HEARD (im) = DE_MOVED;
        I_GOTO_LOUD (im) = 2;
        act (I_GOTO, k);
    } else if (d == 0xFA || d == 0xFC) {        /* (A round's blow, or a shot: outnumbering it, later) */
        w = md.fled[k];                            /* (Fleeing and cornered: at bay, it fights, its courage not asked again) */
        if (was != DO_FIGHT && !w) {
            heart (k);                          /* (Its heart as it engages: the field about it, its bonds; a beast's a
                                                **   foe's might and its fellows' falls; part morale's.  Its courage tested on
                                                **   it, the user's, 2026-11-03: broken, no blow) */
        }
        if (w || !md.fled[k]) {
            a.doing = DO_FIGHT;
            a.mood &= ~AM_FOE;
            I_ATTACK_FOE (im) = 0;
            I_ATTACK_AIM (im) = d == 0xFA ? Z_MID | AIM_SHOT : aim_of (k);   /* (A blow, or a hold: part foes's) */
            act (I_ATTACK, k);
        }
    } else if (a.doing != DO_SLEEP && a.doing != DO_DOWN && HUB->actor[k].pos == POS_PRONE) {
        I_RISE_POS (im) = POS_STANDING;         /* (Lying, and up to something else that isn't a step nor a blow (they
                                                **   get it up as theirs): up first, the world's Rise, 2026-11-02) */
        act (I_RISE, k);
    }
    if (pcrest && d == 0xFE && wt < 300) {
        wt = 300;                               /* (Still, the character resting: thirty times the while at the least, as
                                                **   a watcher's: lying in wait, or alert to a noise, a second at a time,
                                                **   kept an eight-hour rest to ten seconds a slice, 4.9G cycles of it:
                                                **   seed 326's "hang" in the fight soak) */
    }
    if (!wt && !stirs) {
        wt = 10;                                /* (Nothing said, and no wait: a moment, never decided again at once, no time
                                                **   gone: a broken one's no blow, above; 2026-11-04) */
    }
    if (wt) {
        I_WAIT_TENTHS (im) = wt;
        act (I_WAIT, k);
    }
    if (!stirs) {
        a.ready += wt;
        return 1;
    }
    settle ();
    fought ();
    return 0;
}

/* A door beside actor a (the copy), the four ways, in its own chunk (one across a chunk's edge not looked for: the
** cheap test, the main RAM's): 1, its part to be asked (door_way's) */
static unsigned char door_by (void)
{
    unsigned char* p = at (a.sn, a.x, a.y) - CW;    /* (The row above: the four ways by positive offsets) */

    return (unsigned char) (cx_ - 1) < CW - 2 && (unsigned char) (cy_ - 1) < CW - 2 && (TILE (p[0]) == T_DOOR ||
        TILE (p[CW - 1]) == T_DOOR || TILE (p[CW + 1]) == T_DOOR || TILE (p[2 * CW]) == T_DOOR);
}

/* ---- Doors (Phase 3C's one path, 2026-11-02: DUNGEON.md's one path for every actor; DENIZENS.md's doors; HOUSE.md's
** denizens and doors, for review): actor k (the copy a, its kind's K) works a door beside it by the character's rules,
** its intent the character's own (I_PORTAL: the door's square, PA_*; the world's wport.c carries it out by the
** character's parts).  Coming at its foe (or following the character, an ally), no step nearer but through a shut
** door: it opens it; barred on its side, it lifts the bar first; locked, it tries its key (the world's: one of its
** lair's keys, if it has it); hostile, still shut, it forces it (two tries, ten seconds each) and then batters it (a
** dozen blows), then gives it up; one with no hands (a beast) can't open one, but a large hostile one batters it
** (the house's).  Fleeing, shy, or watching the character, an open door between them (the character beyond it,
** sensed, no one in the doorway): it shuts it (fleeing, slammed).  On its rounds (on watch), a door the character has
** handled (PP_KNOWN) left open: it shuts it, and stands alert a while.  Each actor's tries at a door kept in atry (its
** way, the stage, the count); a door's lock or bar it can't get past turns it round, its steps' own way (greedy, as
** yet).  k's high bit: no step was found.  0xF8 (the intent posted), or 0xFF.  Part doors's */
#pragma code-name (push, "SW_doors_CODE")
#pragma rodata-name (push, "SW_doors_RODATA")
#pragma static-locals (push, off)               /* (On the C stack: the main RAM's none) */
unsigned char __fastcall__ s_door_way (unsigned char k)
{
    unsigned char j, st, n, what, mode, none = k & 0x80, s, pc;
    unsigned x, y, bx, by;
    unsigned char* p;
    struct portal* q;
    int dx, dy;

    k &= 7;
    mode = a.doing == DO_FLEE || a.doing == DO_SHY ? 2 : a.attitude == AT_HOSTILE ? (md.sres[k] || md.drawn[k] ? 1 : 0) :
        a.doing == DO_FOLLOW || a.doing == DO_COMING ? 1 : a.doing == DO_WATCH ? 2 : a.doing == DO_GUARD ? 3 : 0;
    if (wayj < 4 && mode != 2) {
        mode = 1;                               /* (A shut door on its way, way's: through it, 2026-11-02) */
    }
    if (!mode || (mode == 1 && !none) || (mode != 1 && a.body != BD_TWO) || (mode == 2 && !md.sres[k])) {
        return 0xFF;
    }
    for (j = 0; j < 4; ++j) {
        x = a.x + dir_x[j];
        y = a.y + dir_y[j];
        if (!(p = at (a.sn, x, y)) || TILE (*p) != T_DOOR || !(q = portal_at (cx_, cy_)) ||
            (q->kind != PK_DOOR && q->kind != PK_PORTCULLIS) || (q->state & (PS_HIDDEN | PS_WRECKED))) {
            continue;
        }
        s = q->state;
        pc = q->kind == PK_PORTCULLIS;          /* (A portcullis, 2026-11-02: raised, heaved, its bars bent, let fall) */
        bx = x + dir_x[j];
        by = y + dir_y[j];
        what = 0xFF;
        if (mode == 1) {                        /* (Toward its foe, or the one it follows: shut, the way nearer) */
            if (s & PS_OPEN) {
                if ((md.atry[k] & 3) == j) {
                    md.atry[k] = j;             /* (Open now: its tries at it begun again) */
                }
                continue;
            }
            if (toward (bx - refx, by - refy) >= toward (a.x - refx, a.y - refy)) {
                continue;
            }
            st = md.atry[k];
            if ((st & 3) != j) {
                st = j;                         /* (Another door: begun again) */
            }
            n = st >> 4;
            st = st >> 2 & 3;
            I_PORTAL_STEP (im) = 0;             /* (A timed work posted once, a try: its end the world's, the hub's
                                                **   dtask; a begun and a done posted before, the one-path plan's step 2,
                                                **   2026-11-26) */
            if (pc) {                           /* (Down: raised by its winch on its side, else heaved up from the
                                                **   far side, two tries; then, hostile, its bars bent, two tries; then
                                                **   given up, round as its steps can) */
                if (a.body != BD_TWO || st > 2) {
                    return 0xFF;
                }
                if (st < 2 && n >= 2) {
                    st = 2;
                    n = 0;
                }
                if (st == 2 && (n >= 2 || a.attitude != AT_HOSTILE)) {
                    return 0xFF;
                }
                what = st == 2 ? PA_BEND : PA_RAISE;
                ++n;
            } else if (a.body != BD_TWO) {             /* (No hands: a large hostile beast batters it, the house's) */
                if (a.attitude != AT_HOSTILE || KF_SIZE (K.form) < 5) {
                    return 0xFF;
                }
                if (st != 3) {
                    st = 3;
                    n = 0;
                }
            } else if ((s & PS_BARRED) && q->bar == ((j + 2) & 3)) {
                what = PA_LIFT;                 /* (Its bar on its side: lifted out first) */
            } else if (!(s & (PS_LOCKED | PS_BARRED)) && (st || n < 2)) {
                what = PA_OPEN;                 /* (Twice: one that won't open, neither locked nor barred (a heavy
                                                **   thing against it, wdrag.c's braced: PO_BLOCKED), forced as a locked
                                                **   one is, hostile; else given up, round: held there for ever before,
                                                **   the act audit's B8, 2026-11-21) */
                n = st ? 1 : n + 1;
                st = 0;
            } else if (!st && (s & PS_LOCKED)) {
                what = PA_UNLOCK;               /* (Its key, if it has one, else its lockpicks, picked once: the world's,
                                                **   every actor's one unlock, the one-path plan's step 3, 2026-11-27; a
                                                **   robber's kind's PA_PICK after it before, its picking's one try) */
                st = 1;
            } else if (a.attitude != AT_HOSTILE) {
                return 0xFF;                    /* (Locked or barred against it: no further, round, as it can) */
            }
            if (what == 0xFF && st < 2) {
                st = 2;
                n = 0;
            }
            if (what == 0xFF && st == 2) {      /* (Forced: its strain, its test at its end, twice at most) */
                if (n < 2) {
                    what = PA_FORCE;
                    ++n;
                } else {
                    st = 3;
                    n = 0;
                }
            }
            if (what == 0xFF) {                 /* (Battered: the world's long task, a blow at a time till the
                                                **   character's own rules give it up (wblow.c's: a dozen, four that make
                                                **   no mark); its blows counted by its mind before, the one-path plan's
                                                **   step 2, 2026-11-26.  Then given up, round) */
                if (n) {
                    return 0xFF;
                }
                what = PA_BREAK;
                ++n;
            }
            md.atry[k] = j | st << 2 | n << 4;
            if (md.drawn[k] && md.drawn[k] < DRAWN_N) {
                ++md.drawn[k];                     /* (Drawn on still: working its way through spends none of it, as
                                                **   digging doesn't, 2026-11-02) */
            }
        } else {                                /* (Shut against the character: it's beyond the door, sensed; or one
                                                **   left open, the character's handling, found on its rounds) */
            if (!(s & PS_OPEN) || (pc && (mode != 2 || q->bar != ((j + 2) & 3))) ||
                (mode != 2 && !(q->parts & PP_KNOWN)) || taken (k, x, y)) {
                continue;                       /* (A portcullis let fall only from its winch's side, against the
                                                **   character.  The door's read before taken (), which leaves the
                                                **   hub's header in the window: its bar read after it was the hub's
                                                **   bytes, not the chunk's, an outcome the layout's: one21c's) */
            }
            if (mode == 2) {
                dx = pcx - x;
                dy = pcy - y;
                if (dx * dir_x[j] + dy * dir_y[j] <= 0 || apart (dx, dy) > 8) {
                    continue;                   /* (The character on its own side, or far: left open) */
                }
            } else {
                md.alert[k] = now + 600;           /* (Alert a while: still, looking about, a minute) */
            }
            what = pc ? PA_LOWER : a.doing == DO_FLEE ? PA_SLAM : PA_CLOSE;   /* (Fleeing: slammed, the
                                                **   character's own "slam the door", 2026-11-21) */
            I_PORTAL_STEP (im) = 0;
        }
        I_PORTAL_ACT (im) = what;
        I_PORTAL_WHICH (im) = PW_DOOR;
        I_PORTAL_X (im) = x;
        I_PORTAL_Y (im) = y;
        a.face = DH (j);
        act (I_PORTAL, k);
        if ((what == PA_CLOSE || what == PA_SLAM) && a.body == BD_TWO) {
                   /* (Shut against the character: braced, a heavy thing beside it dragged
                                                **   against it, if there's one (the world's, wdrag.c's brace), the
                                                **   user's, 2026-11-23) */
            I_DRAG_THING (im) = 0;
            I_DRAG_PULL (im) = 1;
            act (I_DRAG, k);
        }
        return 0xF8;
    }
    return 0xFF;
}

/* Actor k (the copy a, its kind's K) taking up a thing it wants, by the character's take (the world's take rule:
** wtake.c's), its intent the character's own (I_TAKE: a its wants, TW_*; the world takes the first lying in its reach,
** if there's one, and nothing else changes: the actor goes on with what it decided, its doing and its face kept): a
** weapon, a folk denizen with none (its agear's AG_ARMED); food, hungry; coins and jewels, a robber (kinds.txt's ways r).
** None in its reach, the world tells it the nearest it sees within four squares (the hub's dig_t, TW_SEEN | its
** offsets from the square it asked from, kept in afx, afy, an ally's errand's, so the square is the thing's own
** wherever it's gone since): idle (k's high bit: no step decided), it steps toward that square, and asks
** again beside it (the world's take: taken if it's still there and sensed).  It asks again too where it can't get
** nearer (no step nearer: a wall, a body), and where it's walked off since (a fight, a flight, its rounds) further than
** its sight's four squares from it: what it knows is what it sensed (the user's, 2026-11-17), so it goes back for one
** it saw near, and looks again from where it stands for one further off.  Its walk there not on its home's leash (a
** creature goes a few squares past its haunt for a thing it wants and sees: WORLD-MODEL.md's P1, aim's second round;
** kept near by those four squares alone).  What it senses alone,
** the world's: seen by light or by its darkvision (I_TAKE's b, its kind's), a line clear between, or underfoot; what's
** hidden found only by its own search (TW_SEARCH: a robber, or one hostile hunting it, come to where it last sensed the
** character, the character gone, searches there once, a minute's, the character's own search, wsearch.c's; the user's,
** 2026-11-17, 2026-11-21).  Not an ally (its errands its own, their square afx, afy: what it saw before it was won
** over forgotten at its first look as one, a take of nothing, and as an errand's given, order's: never read from an
** errand's square; nor a hunter, s_hungry's AM_HUNTS its decision's own, never an ally's), nor a tunneller at its
** digging (dig_t its spell's); a
** flight crossed, the world forgets it (wflight.c's: a square of the stratum left).  Its step, or 0xFF */
typedef char afy_follows[offsetof (struct mind, afy) == offsetof (struct mind, afx) + sizeof md.afx ? 1 : -1];
unsigned char __fastcall__ s_take_way (unsigned char k)
{
    unsigned char want = 0, d, idle = k & 0x80;
    unsigned w, x, y;
#define q ((struct actor*) x)                   /* (x's room: no local more, a runtime part less in the main RAM) */

    k &= 7;
    md.aloot[k] = NOW_T + 4;                       /* (Looked for again in a hundred seconds) */
    if (a.doing == DO_DIG || a.doing == DO_FIGHT) {
        return 0xFF;
    }
    hub_map (0);
    if (a.mood & AM_HUNTS) {                    /* (A beast hungry, one with prey, s_hungry's: meat lying, a kill's or any
                                                **   carcass's, eaten where it lies (the world's take: the nearest it sees
                                                **   told it, it goes to it), rotten or not ("A beast eats it all the
                                                **   same", the user's, 2026-12-04: B9, one19b's); nothing else taken up.
                                                **   Never an ally's: s_hungry sets it on the copy as it decides, not
                                                **   for one allied, and the hub's mood never has it, so a hunt's over as
                                                **   it's won over, by any way (aim's second round) */
        WANT_GET (k);
        if ((unsigned char) (NOW_U - wa) >= W_HUNGRY) {
            md.aloot[k] = NOW_T + 40;              /* (Looked for once in some seventeen minutes; one seen, on to it) */
            want = TW_FOOD;
            if ((w = HUB->dig_t[k]) == TW_ATE) {
                want = 0;
            }
            goto seen;
        }
        a.mood &= ~AM_HUNTS;                    /* (Fed: its hunt over) */
    }
    w = HUB->dig_t[k];
    if (a.attitude == AT_ALLIED || a.body != BD_TWO || KF_NATURE (K.form) != NA_FOLK) {
        md.aloot[k] = NOW_T + 120;                 /* (Not folk, or an ally: none, asked again */
        if (w >> 8 == TW_SEEN >> 8) {           /*   in an hour: a beast takes nothing up) */
            goto tell;                          /* (A thing it saw before, an ally's before it was won over, a beast's
                                                **   as it hunted: forgotten, a take of nothing, the world's (its dig_t
                                                **   cleared, as after a meal); afx, afy an ally's errand's, kept) */
        }
        return 0xFF;
    }
    if (!(HUB->agear[k] & AG_ARMED)) {
        want = TW_ARMS;
    }
    WANT_GET (k);
    if ((unsigned char) (NOW_U - wa) >= W_HUNGRY) {
        want |= TW_FOOD;
    }
    if (K_HELP (K) & H_ROBS) {
        want |= TW_LOOT;
    }
    if (w == TW_ATE) {                          /* (It's eaten what it held: fed by the world's act, the referee's) */
        want = 0;
        goto seen;
    }
    if (md.fled[k]) {                              /* (Broken, in flight: what it holds that's no weapon nor light let fall, by
                                                **   the character's let fall: 2026-11-04, the house's) */
        I_DROP_DOING (im) = I_DROP_FACE (im) = 0xFF;
        post (I_DROP, k + 1);
        return 0xFF;
    }
    I_DON_DOING (im) = I_DON_FACE (im) = 0xFF;  /* (A thing it wanted taken up (the world's TW_GOT): seen to, the world's
                                                **   to choose (t 0), nothing done if there's nothing: the armour it
                                                **   carries that's better than it wears worn; a robber's loot held put
                                                **   away; the user's, 2026-11-23) */
    I_DON_THING (im) = 0;
    if (w == TW_GOT) {
        post (I_DON, k + 1);
        if (want & TW_LOOT) {
            post (I_STOW, k + 1);
        }
    }
    if (!(HUB->agear[k] & AG_MAIL) && a.doing < DO_DOWN) {
        want |= TW_ARMOUR;                      /* (Armour better than it wears, lying about, one in no mail, about and
                                                **   not at its day's doings: the world's to judge) */
    }
    for (d = 0; d < NACTORS; ++d) {             /* (A fellow of its faction beside it in need: food (hungry, it not), a
                                                **   weapon (none), a light (none of its own, a kind that keeps lights):
                                                **   a spare of its own handed over, if it has one, the world's) */
        x = (unsigned) &HUB->actor[d];
        if (d == k || !q->state || !(HUB->agear[d] & AG_KNOWN) || q->faction != a.faction || q->sn != a.sn ||
            apart (q->x - a.x, q->y - a.y) > 1) {   /* (Its fellow's things not yet made: none read, AG_KNOWN) */
            continue;
        }
        WANT_GET (d);
        y = (unsigned char) (NOW_U - wa) >= W_HUNGRY && !(want & TW_FOOD) ? 0 : !HUB->folk[d] || a.doing >= DO_DOWN ? 0xFF :
            !(HUB->agear[d] & AG_ARMED) ? PN_ARMS : (K.flags & K_LIGHTS) && !(DLIGHT[d] & (AL_REACH | AL_KIT)) ?
            PN_LIGHT : 0xFF;
        if (y != 0xFF) {
            I_PASS_FELLOW (im) = d + 1;
            I_PASS_NEED (im) = y;
            post (I_PASS, k + 1);
            md.aloot[k] = NOW_T + 40;              /* (A fellow's need seen to (or no spare to give it): not asked again
                                                **   for some seventeen minutes, food too (one18's: a hungry fellow's
                                                **   asked every hundred seconds before, folk hungrier between their
                                                **   meals now, dq0mine's six hours 199 handings of nothing) */
            break;
        }
    }
    if (((want & TW_LOOT) || a.attitude == AT_HOSTILE) && !md.asrch[k] && !md.sres[k] && (md.lsx[k] | md.lsy[k]) &&
        apart (a.x - md.lsx[k], a.y - md.lsy[k]) <= 1) {
        md.asrch[k] = 1;                           /* (A robber, or one hostile hunting it, come to where it last sensed the
                                                **   character, the character gone: it searches there, its own (the
                                                **   user's, 2026-11-17: what's hidden found only so; searching is
                                                **   anyone's, by its nature: tailing the character, the one-path plan's
                                                **   stage 2, 2026-11-21), once till it senses it again; the world's, a
                                                **   minute, the character's own search: its hidden doors, traps,
                                                **   things, and one hiding there) */
        want |= TW_SEARCH;
        idle = 0;                               /* (Its search asked for, no walk to a thing seen) */
        goto seen;
    }
    if (!want) {
        return 0xFF;
    }
seen:
    x = (unsigned) &md.afx[k];                  /* (Every ask's way: its square kept there) */
    if (idle && w >> 8 == TW_SEEN >> 8) {       /* (One seen out of its reach, the world's: to its square, its offsets
                                                **   from where it asked, afx, afy, wherever it's gone since) */
        refx = *(unsigned*) x + (w & 15) - 8;
        refy = ((unsigned*) x)[NACTORS] + (w >> 4 & 15) - 8;   /* (afy's) */
        d = 0xFF;
        if (apart (refx - a.x, refy - a.y) - 2 < 3) {   /* (Beside it: asked again, taken; walked off since further than
                                                **   its sight's four squares: asked again, what it sees from here) */
            d = step_for (k, 0xFFFF, S_TOWARD);   /* (No leash: a few squares past its haunt for a thing it sees,
                                                **   WORLD-MODEL.md's P1, aim's second round; a fight's walk's
                                                **   2 * K.range + 8 before) */
            a.doing = DO_ROAM;
        }
        refx = pcx;
        refy = pcy;
        if (d != 0xFF) {
            md.aloot[k] = NOW_T;                   /* (On to it as it decides next) */
            return d;
        }                                       /* (No step nearer, a wall or a body: asked again from where it stands,
                                                **   tried again at its next look if it's told it still) */
    }
#undef q
    *(unsigned*) x = I_TAKE_X (im) = a.x;       /* (The square it asks from, afx and afy: what it's told it sees, by */
    ((unsigned*) x)[NACTORS] = I_TAKE_Y (im) = a.y;   /*   its offsets, is gone to from here; not an ally's, its
                                                **   errand's square these) */
tell:                                           /* (A take of nothing's: its square no matter, the world's take from
                                                **   where it stands) */
    I_TAKE_WANT (im) = want;
    I_TAKE_DARK (im) = K.dark;                  /* (What it sees by in the dark, its kind's: the world's to know what it
                                                **   sees, 2026-11-17) */
    I_TAKE_THING (im) = 0;
    I_TAKE_DOING (im) = I_TAKE_FACE (im) = 0xFF;   /* (Its doing and its face as they are) */
    post (I_TAKE, k + 1);
    return 0xFF;
}
#pragma static-locals (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

static unsigned rhx, rhy, tx, ty;               /* (Part day's room_at's: the home whose chunk it looks in, the square
                                                **   found; part tunnellers's dig at work, its face's stand) */
static unsigned char dsn;
#define SPELL           6000                    /* (Tenths: a spell of digging, ten minutes, the world's) */

/* ---- The minds' other reasons to dig, and the builders (slice 4.11's rest, 2026-11-02: DENIZENS.md's tunnellers and
** builders; HOUSE.md's tunnellers and builders, for review): a digger at its work (part day's sched, SC_WORK, by the
** clock: never polled) works on its lair's own ways, within its home's chunk (made: part day's target asks).  A miner
** (K_MINES), its faction's builder, first puts up again a door broken down there; then walls up a way dug into a room
** there by others (way_in below); then, a pick among its things (an actor's the world's agear; a record's, its kind's
** miners' if they work, the house's), digs its faction's mine: from its lair's home straight across to the vein of its
** region (rock.h's rock_vein: a seam of ore or quartz, its middle on the home's row within its home's chunk), then along
** it, north or south by its lair's number, its middle followed row by row (a diagonal where it slants a square, across
** where it slants more), MINE_LEN squares at most, the open ones and doorways on it walked through.  A burrower
** (K_DIGS) its lair's burrow: from its home one of the four ways by its lair's number, BURROW squares, as far as its
** claws bite (rubble, earth, soil: no rock, the user's, 2026-11-03, as coming at prey).  Nothing of it
** kept: the way is worked out again from the dungeon as it is each time it's asked, its face the first square that's a
** wall, the rock or rubble, its stand the square before it; none where it comes to anything else (water, a pit, a
** portcullis let down, the chunk's edge) or runs out.  k: the actor, NACTORS a record (D, its kind's K); | 0x40, the
** face alone: its stand in tx, ty, its heading; | 0x80, the work posted there (I_KIT's KT_DIG, a spell of digging, or
** KT_BUILD, w1 w2 its face: an actor's by its own test, the world's wdig.c; a record's coarse, untested), an actor
** stepped toward its stand first (a shut door on the way opened, part doors's), else 0xF9; a record beside a stand that's
** another's 0xF8; 0xFF none.  Part tunnel_work's: its statics in the part, not the main RAM's (read again from its image as a
** call of another part comes back: none used after it) */
#define MINE_LEN        64                      /* (Squares a mine goes, its way across and along, at most) */
#define BURROW          8                       /* (Squares a burrow goes from its home) */
#pragma code-name (push, "SW_tunnel_work_CODE")
#pragma rodata-name (push, "SW_tunnel_work_RODATA")
#pragma data-name (push, "SW_tunnel_work_RODATA")         /* (rock.h's statics in the part, used only within a call) */
#pragma bss-name (push, "SW_tunnel_work_RODATA")
#define ROCK_VEIN
#define ROCK_LEAN
#include "../dq0/rock.h"

static unsigned wox, woy, why;                  /* (Its home's chunk's first square, its home's row) */
static unsigned char wvein, wvx, waw;           /* (A vein through the chunk: its middle on the home's row, its width) */
static signed char wvw;
static struct change wc;

/* A way dug into a room of its home's chunk by others: a square a dig made a passage (a change record of its region,
** the character's or a tunneller's: T_CORR is only ever made so) that's still one, a room's floor beside it, the
** character not on it, and not of its own mine (the home's row, or within the vein): its heading, wc the square, tx, ty the floor beside
** it; 0xFF none.  Found again as it's asked: nothing kept but the records, read as they stand */
static unsigned char __fastcall__ way_in (unsigned char sn)
{
    struct cpage* q;
    struct stratum* r = &STRATUM (sn);
    unsigned char p, i, n, h, rrx, rry;

    rrx = (wox - r->x0) >> 8;
    rry = (woy - r->y0) >> 8;
    for (p = 0; p < NCPAGES; ++p) {
        hub_map (WORLD_BANK);
        q = &WREC->cpage[p];
        if (!q->used || q->sn != sn || q->rx != rrx || q->ry != rry) {
            continue;
        }
        for (n = q->n, i = 0; i < n; ++i) {
            hub_map (CHANGE_BANK (p));
            memcpy (&wc, CHANGE_AT (p) + i, sizeof wc);
            if (wc.link != 0xFF || wc.tile != T_CORR || wc.x - wox >= CW || wc.y - woy >= CW ||
                (wvein && (wc.y == why || (unsigned) (wc.x - wox - wvx - wvw * (int) (wc.y - why) + waw) <= 2 * waw)) ||
                TILE (*at (sn, wc.x, wc.y)) != T_CORR || (sn == pcs && wc.x == pcx && wc.y == pcy)) {
                continue;
            }
            for (h = 0; h < 8; h += 2) {
                tx = wc.x - head_x[h];
                ty = wc.y - head_y[h];
                if (tx - wox < CW && ty - woy < CW && TILE (*at (sn, tx, ty)) == T_FLOOR) {
                    return h;
                }
            }
        }
    }
    return 0xFF;
}

unsigned char __fastcall__ s_work_dig (unsigned char k)
{
    unsigned char i, sn, g, t, n, h, x, y, nx, ny, nvx;
    signed char vs, dx, dy;
    unsigned sd;
    unsigned char* p;
    struct portal* q;
    struct room* rm;
    struct stratum* r;

    i = k & 0x3F;
    if (i < NACTORS) {
        den_get (a.den);                        /* (Its record: its lair's number, its kind) */
        sn = a.sn;
        wox = md.ahx[i];
        why = md.ahy[i];
    } else {
        sn = D.sn;
        wox = D.hx;
        why = D.hy;
    }
    kx_get (D.kind);                            /* (The hub's header in the window after) */
    sd = (unsigned) HUB->seed;
    if (i < NACTORS && !(HUB->agear[i] & AG_KNOWN)) {
        return 0xFF;                            /* (Its things not yet made: none read, AG_KNOWN) */
    }
    t = i < NACTORS ? HUB->agear[i] : X.work != 0xFF ? AG_PICK : 0;   /* (Away from the character, a miner that
                                                **   works digs as its kind's miners are outfitted: the house's) */
    if (sn != D.lsn) {
        return 0xFF;
    }
    r = &STRATUM (sn);
    x = (wox - r->x0) & (CW - 1);               /* (Its home in its chunk, the chunk's first square) */
    y = (why - r->y0) & (CW - 1);
    wox -= x;
    woy = why - y;
    g = K.styles & K_MINES && (t & AG_PICK) ? DG_PICK : K.styles & K_DIGS ? DG_CLAWS : 0;
    wvein = 0;
    if (K.styles & K_MINES) {
        if (rock_vein (sd, wox + x, woy + y) != RK_NONE && (unsigned) (rk_vx - wox) < CW) {
            wvein = 1;
            wvx = rk_vx - wox;
            wvw = rk_vw;
            waw = wvw < 0 ? -wvw : wvw;
        }
        at (sn, wox, woy);                      /* (A door broken down in its home's chunk put up again first) */
        for (n = C->nportals, q = C->portal; n; --n, ++q) {
            if (q->kind == PK_DOOR && (q->state & PS_WRECKED)) {
                nx = q->x;
                ny = q->y;
                for (h = 0; h < 8; h += 2) {    /* (Its stand: a square beside it, the four) */
                    x = nx - head_x[h];
                    y = ny - head_y[h];
                    if (!((x | y) & ~(CW - 1)) && open_sq (at (sn, wox + x, woy + y))) {
                        t = KT_BUILD;
                        goto stand;
                    }
                }
                return 0xFF;
            }
        }
        if ((h = way_in (sn)) != 0xFF) {        /* (Then a way dug in by others walled up) */
            x = tx - wox;
            y = ty - woy;
            t = KT_BUILD;
            goto stand;
        }
    }
    h = (D.lid & 3) << 1;                       /* (A burrow: one of the four, by its lair's number) */
    vs = D.lid & 1 ? 1 : -1;
    dy = 0;
    if (!g || (g == DG_PICK && !wvein)) {
        return 0xFF;                            /* (No vein through its home's chunk on its row: its workshop) */
    }
    for (n = g == DG_PICK ? MINE_LEN : BURROW; n; --n) {
        if (g == DG_PICK) {                     /* (Across to the vein, then along it, its middle row by row) */
            dy = 0;
            nvx = vs > 0 ? wvx + wvw : wvx - wvw;
            if ((unsigned char) (wvx - x + waw) > 2 * waw) {
                dx = (signed char) (wvx - x) > 0 ? 1 : -1;
            } else if ((unsigned char) (nvx - x + 1) <= 2) {
                dx = nvx - x;
                dy = vs;
            } else {
                dx = (signed char) (nvx - x) > 0 ? 1 : -1;
            }
            h = bearing (dx, dy);
        }
        nx = x + head_x[h];
        ny = y + head_y[h];
        if ((nx | ny) & ~(CW - 1)) {
            break;                              /* (Never out of its home's chunk) */
        }
        p = at (sn, wox + nx, woy + ny);
        if (open_sq (p) || (TILE (*p) == T_DOOR && (!(q = portal_at (cx_, cy_)) || q->kind == PK_DOOR ||
            (q->state & PS_OPEN)))) {
            x = nx;                             /* (Dug already, or open, or a doorway (a door, or a portcullis
                                                **   raised): on along it) */
            y = ny;
            if (dy) {
                wvx = nvx;
            }
            continue;
        }
        if ((t = TILE (*p)) != T_WALL && t != T_ROCK && t != T_RUBBLE) {
            break;
        }
        if (g == DG_CLAWS && t != T_RUBBLE) {   /* (Claws: earth or soil: a room's wall by its own stuff, the room
                                                **   it's standing in, as the world's) */
            g = NROOMS;
            if (t == T_WALL) {
                for (t = 0, rm = C->room; t < C->nrooms; ++t, ++rm) {
                    if ((unsigned char) (x - rm->x) < rm->w && (unsigned char) (y - rm->y) < rm->h) {
                        g = t;
                    }
                }
            }
            t = C->mat[0][(unsigned char) (g + g + g) + MP_WALL];
            g = DG_CLAWS;
            if (t != MAT_EARTH && t != MAT_SOIL) {
                break;
            }
        }
        t = KT_DIG;
stand:
        tx = wox + x;
        ty = woy + y;
        if (!(k & 0x80)) {
            return h;
        }
        I_KIT_DRAW (im) = t;
        I_KIT_HEAD (im) = h;
        I_KIT_X (im) = tx + head_x[h];          /* (Its face: the square dug, the door put up, the way walled up) */
        I_KIT_Y (im) = ty + head_y[h];
        if (i < NACTORS) {
            if (a.x != tx || a.y != ty) {       /* (To its stand first) */
                refx = tx;
                refy = ty;
                h = step_for (i, 2 * K.range + 8, S_TOWARD);
                if (h == 0xFF && door_by ()) {
                    a.doing = DO_COMING;        /* (A shut door the way to it: opened, the doors' own, part doors's) */
                    if ((h = door_way (i | 0x80)) == 0xFF) {
                        a.doing = SC_WORK + DO_SLEEP - SC_SLEEP;
                    }
                }
                refx = pcx;
                refy = pcy;
                if (h == 0xFF) {
                    wt = 600 + random (600);    /* (No way nearer, its stand another's: it waits a minute or two,
                                                **   at its work) */
                    h = 0xFE;
                }
                return h;
            }
            a.face = h;
            if (t == KT_DIG) {
                a.doing = DO_DIG;
            }
            I_KIT_WITH (im) = g;
            act (I_KIT, i);
            return 0xF9;
        }
        if (D.x != tx || D.y != ty) {
            return 0xF8;                        /* (Beside it, its stand another's: due again a spell on) */
        }
        I_KIT_TOOLS (im) = g;                   /* (A record's spell, coarse: the world's, untested) */
        I_KIT_SN (im) = sn;
        kitted ();
        return 0xF9;
    }
    return 0xFF;
}
#pragma bss-name (pop)
#pragma data-name (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

/* ---- Tunnellers (slice 4.11, 2026-11-01: DENIZENS.md's tunnellers and builders; HOUSE.md's, for review): actor k (the
** copy a, its kind K's), hostile, kept by rock, a wall or rubble from the character it senses beyond it, or from where it
** last sensed it (refx, refy: no step nearer), digs its way there if its kind digs: a burrower by its claws (K_DIGS),
** a miner by a pick or a shovel it carries (K_MINES: the world's agear, AG_PICK, AG_SPADE).  The square beside it
** that brings it nearest (the four first, a diagonal only where it's nearer still: the diagonal ways' rules, its corners
** the world's to cut), within its reach of its home; the one it's digging kept while it's as near.  Posted (I_KIT's
** KT_DIG: a spell at a time, by the character's rules, the world's: dq0w/wdig.c, which judges what it's into): 0xF9;
** 0xFF, none.  Part tunnellers's */
#pragma code-name (push, "SW_tunnellers_CODE")
#pragma rodata-name (push, "SW_tunnellers_RODATA")
#pragma bss-name (push, "SW_tunnellers_RODATA") /* (Its locals in the part: the main RAM's room, 2026-11-02) */
/* Whether a burrower's claws bite tile t just looked at (C the chunk's): the stuff of a chunk's rock, or of a room's wall (a
** wall's room the first in the chunk with one of earth: the maker's walls are stone or masonry today): earth or soil,
** no rock of any kind (rubble is its caller's) */
static unsigned char __fastcall__ s_claws_bite (unsigned char t)
{
    unsigned char r, m;

    if (t == T_WALL) {
        for (r = 0; r < C->nrooms; ++r) {
            m = C->mat[0][(unsigned char) (r + r + r) + MP_WALL];
            if (m == MAT_EARTH || m == MAT_SOIL) {
                return 1;
            }
        }
        return 0;
    }
    m = C->mat[0][NROOMS * 3 + MP_WALL];
    return m == MAT_EARTH || m == MAT_SOIL;
}

/* The tile a digger takes square p (just looked at, C its chunk's) for: a hidden door the wall it seems (the
** character's, HOUSE.md's digging: found as its facing comes off, the world's dig_spell; the one-path plan's digging,
** 2026-11-23) */
static unsigned char __fastcall__ dug_as (const unsigned char* p)
{
    const struct portal* q;
    unsigned char t = TILE (*p);

    return t == T_DOOR && (q = portal_at (cx_, cy_)) != 0 && (q->state & PS_HIDDEN) ? T_WALL : t;
}

unsigned char __fastcall__ s_dig_way (unsigned char k)
{
    unsigned char j, best = 0xFF, g, t, h;
    unsigned nx, ny, f, bf, b0, r;
    unsigned char* p;

    hub_map (0);
    r = leash (k, 2 * K.range + 8);             /* (Its reach of home, a fight's: past it, no further out than it
                                                **   stands, leash's) */
    t = HUB->agear[k];
    g = (K.styles & K_DIGS ? DG_CLAWS : 0) | (K.styles & K_MINES ? (t & AG_PICK ? DG_PICK : 0) |
        (t & AG_SPADE ? DG_SPADE : 0) : 0);
    h = HUB->actor[k].doing == DO_DIG ? HUB->actor[k].face : 0xFF;   /* (The way it's digging, if it is) */
    bf = b0 = toward (a.x - refx, a.y - refy) + apart (a.x - refx, a.y - refy);   /* (Nearer by the squares across
                                                **   and down, or as near so and nearer as the crow flies: a diagonal
                                                **   round a shut door) */
    for (j = 0; g && j < 4; ++j) {
        if (toward (a.x + dir_x[j] - refx, a.y + dir_y[j] - refy) + apart (a.x + dir_x[j] - refx, a.y + dir_y[j] - refy) <
            b0 && step_ok (a.sn, a.x, a.y, j)) {
            return 0xFF;                        /* (A way nearer it could walk but for one on it: no dig, it waits) */
        }
    }
    for (j = 0; g && j < 8; ++j) {
        nx = a.x + dir_x[j];
        ny = a.y + dir_y[j];
        if ((f = toward (nx - refx, ny - refy) + apart (nx - refx, ny - refy)) >= (DH (j) == h ? b0 : bf) || apart (nx - md.ahx[k], ny - md.ahy[k]) >
            r || !(p = at (a.sn, nx, ny)) ||
            ((t = dug_as (p)) != T_WALL && t != T_ROCK && t != T_RUBBLE) || (t != T_RUBBLE && g == DG_CLAWS &&
            !s_claws_bite (t))) {
            continue;                           /* (No nearer, too far from home, not a thing it digs: claws alone
                                                **   rubble, earth and soil, the one rule at work and coming at prey,
                                                **   the user's, 2026-11-03) */
        }
        bf = f;
        best = j;
        if (DH (j) == h) {
            break;                              /* (The way it's digging: on with it, while it's nearer) */
        }
    }
    hub_map (0);
    if (best == 0xFF) {
        return 0xFF;
    }
    if (md.drawn[k] && md.drawn[k] < DRAWN_N) {
        ++md.drawn[k];                             /* (Drawn on still: digging spends none of it) */
    }
    a.face = DH (best);
    a.doing = DO_DIG;
    I_KIT_DRAW (im) = KT_DIG;
    I_KIT_HEAD (im) = a.face;
    I_KIT_WITH (im) = g;
    act (I_KIT, k);
    return 0xF9;
}
#pragma bss-name (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

/* ---- Ways (2026-11-02: DENIZENS.md's way-finding; HOUSE.md's ways found, for review): an actor's way to a place its
** steps can't reach greedily (round a corner, out of a dead end, through a door, along a patrol's rounds, back to the
** character an ally lost): found once, a field over the squares about it and its mark (RW_W each way, in the chunks
** made: never one made for it), each square's step toward the mark (a search outward from the mark: the world's own
** way-finder, walk.h's, by the rule its steps go by, 2026-11-09: the four ways and the diagonal ways past their
** corners, a rise or a fall a step can take; a shut door a way for hands, not a beast's; no water deeper than it
** wades, nor bad air, wades's), kept in a bank of the ways' own (NFIELDS fields), shared by every actor bound for the
** same mark (the character: within four squares of it) whose rules are the same (its water's, its hands: WKEY) and
** followed a step at a time (way's: step_for's, so every S_TOWARD of the minds goes by it, the other
** agents' too).  A mark beyond the field's reach: the edge of it nearest the mark, a way on found from there.  A shut
** door on the way worked by door_way (wayj).  None to be had (walled off, or its squares not made): tried again ten
** seconds on, the greedy step meanwhile, and a tunneller's dig after (dig_way's) */
#define RW_W            32                      /* A field's squares, each way (2.4M to 4.2M cycles a field found; 48: 6.4M) */
#define RW_N            (RW_W * RW_W)
#define NFIELDS         4
#define RQ_N            512                     /* The search's ring (two of its fronts at most: 4 * RW_W each) */
struct rfield {
    unsigned char   sn, used;                   /* (Its stratum; used: a stamp, 0 none) */
    unsigned        who;                        /* (The rules it was found by: WKEY's) */
    unsigned        tx, ty;                     /* Its mark */
    unsigned        ox, oy;                     /* Its northwest square */
};
struct ract {
    unsigned        did;                        /* (The actor it was for: its denizen's number) */
    unsigned char   f;                          /* Its field, or 0xFF */
    unsigned        next;                       /* (When it may have another found: the clock's low word) */
};
struct rhead {
    struct rfield   f[NFIELDS];
    struct ract     act[NACTORS];
    unsigned char   stamp;
};
#define RHEAD           ((struct rhead*) 0x8000)
#define RBASE           0x8080                  /* (The fields after the head) */
#define RCELL(f)        ((unsigned char*) RBASE + (f) * RW_N)  /* A square's cell, walk.h's: the way it was come
                                                **   into from the mark (0-7, dir_x's: its step toward the mark the
                                                **   opposite, ^ 2; 8 the mark) | its steps, its corner; unreached,
                                                **   RC_SOLID (walk.h's WC_NEW) and more */
#define RELEV           ((signed char*) RBASE + NFIELDS * RW_N)    /* (The search's: each square's floor) */
#define RQUEUE          ((unsigned*) (RBASE + (NFIELDS + 1) * RW_N))
#define RC_SOLID        0x80                    /* (walk.h's WC_NEW: no step from it) */
#define WKEY(k)         (WALKER (k) | (a.body == BD_TWO ? 0x40 : 0))  /* (Actor k's rules (the copy a's): its water's,
                                                **   its wings, its hands (walk.h's WK_HANDS); its faction's traps known,
                                                **   the high byte: its fields its own, 2026-11-23) */
typedef char rhead_fits[sizeof (struct rhead) <= RBASE - 0x8000 && RBASE - 0x8000 + (NFIELDS + 1) * RW_N + 2 * RQ_N <= 0x2000 ?
    1 : -1];

/* Actor k's (the copy a's) step on its way to refx, refy (step_for's: wlim its walk's leash; S_TOWARD's): its own
** field's, if it's for that mark and reaches it; else (part way_find's wfind) another's that does, or (k's high bit: no
** greedy step nearer) one found, if it may have one now.  The step (0-7), 0xF8 (a shut door on it worked: door_way's
** I_PORTAL), or 0xFF (none: the greedy step's) */
#pragma code-name (push, "SW_ways_CODE")
#pragma rodata-name (push, "SW_ways_RODATA")
unsigned char __fastcall__ s_way (unsigned char k)
{
    struct rfield* r;
    unsigned char c = RC_SOLID, d, f;
    unsigned x, y;
    unsigned char* p;

    d = k;
    k &= 7;
    md.aroute[k] = WAY_HOLD (1);                   /* (There, or on the field's edge: asked again in half a minute) */
    if (apart (a.x - refx, a.y - refy) <= 1) {
        return 0xFF;                            /* (There) */
    }
    if (rb) {
        hy_bank (rb - 1);
        if ((f = RHEAD->act[k].f) < NFIELDS && RHEAD->act[k].did == a.did) {
            r = &RHEAD->f[f];
            x = a.x - r->ox;
            y = a.y - r->oy;
            if (r->sn == a.sn && apart (r->tx - refx, r->ty - refy) <= (refx == pcx && refy == pcy ? 4 : 0) && x < RW_W &&
                y < RW_W && r->who == WKEY (k)) {
                c = RCELL (f)[y * RW_W + x];    /* (Its own: the step there) */
            }
        }
        hub_map (0);
    }
    if ((c & RC_SOLID) && (c = wfind (d)) & RC_SOLID) {
        md.aroute[k] = d & 0x80 ? WAY_HOLD (12) : 0;   /* (None reaches it: five minutes; only its mark changed: at
                                                **   need, now) */
        return 0xFF;
    }
    if ((d = c & 0x0F) > 7) {
        return 0xFF;                            /* (At the mark, or the field's edge toward it: a new one from there) */
    }
    d ^= 2;                                     /* (The way it was come into from the mark: back, toward it) */
    md.aroute[k] = 1;
    x = a.x + dir_x[d];
    y = a.y + dir_y[d];
    if (!may (k, x, y, wayleash (k))) {
        return 0xFF;                            /* (Its mark home, or within its walk's leash (wlim, step_for's): its
                                                **   way followed wherever it goes, out round a bend too (the leash
                                                **   bounds how far it goes out, never whether it can come home:
                                                **   WORLD-MODEL.md's P1, OPEN.md's W11, leash's round 2); else past
                                                **   its leash, no step further out than it stands, as its greedy
                                                **   steps) */
    }
    if (legal (d)) {
        return d;
    }
    if (d < 4 && (p = at (a.sn, x, y)) != 0 && TILE (*p) == T_DOOR) {
        wayj = d;                               /* (A shut door on its way: worked, toward the square past it) */
        x = refx;
        y = refy;
        refx = a.x + 2 * dir_x[d];
        refy = a.y + 2 * dir_y[d];
        d = door_way (k | 0x80);
        refx = x;
        refy = y;
        if (d == 0xF8) {
            return d;
        }
        md.aroute[k] = WAY_HOLD (12);              /* (A door it can't get past: given up, five minutes; its steps' own
                                                **   way meanwhile, a day's or a tunneller's) */
    }
    return 0xFF;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* Part way_find's: a field found for actor k (the copy a) to refx, refy on its stratum (route), and wfind, the way's square
** where it stands (way's: its own field no longer for its mark) */
#pragma code-name (push, "SW_way_find_CODE")
#pragma rodata-name (push, "SW_way_find_RODATA")
#pragma bss-name (push, "SW_way_find_RODATA")   /* (A row of it read in: the part's own, while it runs) */
static unsigned char rrow[RW_W], rdoor[RW_W];
static signed char rerow[RW_W];
#pragma bss-name (pop)
static unsigned char __fastcall__ route (unsigned char k);

/* Actor k's square's step toward refx, refy (k's high bit: one may be found): a field for that mark that reaches it
** (its own, another's), else one found (route's: if it may have one now, ten seconds after the last); the field's
** square (RCELL's), RC_SOLID none */
unsigned char __fastcall__ s_wfind (unsigned char k)
{
    struct rfield* r;
    unsigned char mk = k & 0x80, f, c = RC_SOLID;
    unsigned x, y;
    int b;

    k &= 7;
    if (!rb) {
        if (!mk || (b = hy_banks_alloc (1)) < 0) {
            return RC_SOLID;
        }
        rb = b + 1;
        hy_bank (b);
        memset (RHEAD, 0, sizeof (struct rhead));
    }
    hy_bank (rb - 1);
    if (RHEAD->act[k].did != a.did) {
        RHEAD->act[k].did = a.did;              /* (A new actor in its place: no way of its yet) */
        RHEAD->act[k].f = 0xFF;
        RHEAD->act[k].next = (unsigned) now;
    }
    for (f = 0, r = RHEAD->f; f < NFIELDS; ++f, ++r) {
        x = a.x - r->ox;
        y = a.y - r->oy;
        if (r->used && r->sn == a.sn && apart (r->tx - refx, r->ty - refy) <= (refx == pcx && refy == pcy ? 4 : 0) &&
            x < RW_W && y < RW_W && r->who == WKEY (k) &&
            !((c = RCELL (f)[y * RW_W + x]) & RC_SOLID)) {
            RHEAD->act[k].f = f;                /* (A field for that mark that reaches it) */
            hub_map (0);
            return c;
        }
    }
    c = RC_SOLID;
    if (mk && (int) (RHEAD->act[k].next - (unsigned) now) <= 0) {
        RHEAD->act[k].next = (unsigned) now + 100;  /* (Another in ten seconds at most) */
        f = route (k);
        hy_bank (rb - 1);
        r = &RHEAD->f[f];
        c = RCELL (f)[(a.y - r->oy) * RW_W + (a.x - r->ox)];
        if (c & RC_SOLID) {
            RHEAD->act[k].next = (unsigned) now + 3000;    /* (None reaches it: not looked for again for five
                                                **   minutes, the long tasks' turns its cost else) */
        }
    }
    hub_map (0);
    return c;
}
/* A field's first square, one way: the actor's and the mark's between them, near enough; else the actor near its edge */
static unsigned __fastcall__ rorg (unsigned ax, unsigned tx)
{
    int d = (int) (tx - ax);

    return d >= -(RW_W - 2) && d <= RW_W - 2 ? ax + d / 2 - (RW_W / 2 - 1) : d > 0 ? ax - 1 : ax - (RW_W - 2);
}

/* (The one way-finder, walk.h's, the game's library's: in the ways' bank, the field's cells, RELEV the floors, RQUEUE
** its queue) */
#include "../dq0w/walk.h"
typedef char rq_fits[RQ_N == WK_RN ? 1 : -1];

static unsigned char __fastcall__ route (unsigned char k)
{
    static struct stratum* s;
    static struct rfield* r;
    static unsigned char* p;
    static struct portal* o;
    static unsigned char f, i, j, t, d, mk;
    static unsigned w;
    static unsigned ox, oy, x, y, v;
    static int tx, ty;

    s = &STRATUM (a.sn);
    w = WALKER (k);
    wk_rules = WKEY (k) & WK_HANDS;             /* (A shut door a way for hands, not a beast's) */
    hy_bank (rb - 1);
    for (f = 0, j = 1; j < NFIELDS; ++j) {     /* (The oldest, its stamp the lowest, not its own) */
        if (RHEAD->act[k].f == f || (RHEAD->act[k].f != j && RHEAD->f[j].used < RHEAD->f[f].used)) {
            f = j;
        }
    }
    if (!++RHEAD->stamp) {
        RHEAD->stamp = 1;
        for (j = 0; j < NFIELDS; ++j) {
            RHEAD->f[j].used = 0;
        }
    }
    r = &RHEAD->f[f];
    r->used = 0;                                /* (Unused till it's made) */
    for (j = 0; j < NACTORS; ++j) {
        if (RHEAD->act[j].f == f) {
            RHEAD->act[j].f = 0xFF;
        }
    }
    ox = rorg (a.x, refx);
    oy = rorg (a.y, refy);
    for (j = 0; j < RW_W; ++j) {                /* (Its squares read in, a row at a time: the chunk's bank, then the
                                                **   ways'), each by the rule, the actor's (walk.h's wk_row; no
                                                **   water deeper than it wades, nor bad air: wades's) */
        y = oy + j;
        mk = 0;
        for (i = 0; i < RW_W; ++i) {
            x = ox + i;
            t = T_ROCK;                         /* (Past the stratum, or a chunk not made: none, as rock) */
            d = WD_NONE;
            rerow[i] = 0;
            if (x - s->x0 < s->w && y - s->y0 < s->h) {
                if (!i || !((x - s->x0) & (CW - 1))) {
                    mk = ck_made (a.sn, (x - s->x0) >> CW_BITS, (y - s->y0) >> CW_BITS);
                }
                if (mk && (p = at (a.sn, x, y)) != 0) {
                    rerow[i] = C->elev[cy_][cx_];
                    t = *p;
                    if (TILE (t) == T_DOOR) {
                        o = portal_at (cx_, cy_);
                        d = WD_PORTAL (o);
                    }
                    if (T_PASS (t) && !wet_ok (w)) {
                        d |= WD_NO;
                    }
                }
            }
            rrow[i] = t;
            rdoor[i] = d;
        }
        wk_row (rrow, rdoor, RW_W);
        hy_bank (rb - 1);
        memcpy (RCELL (f) + (j << CW_BITS), rrow, RW_W);
        memcpy (RELEV + (j << CW_BITS), rerow, RW_W);
    }
    wk_cl = RCELL (f);
    wk_el = RELEV;
    wk_ring = RQUEUE;
    wk_reach = 0;
    wk_qh = wk_qt = 0;                          /* (The mark, or the edges nearest it, first) */
    tx = (int) (refx - ox);
    ty = (int) (refy - oy);
    if ((unsigned) tx < RW_W && (unsigned) ty < RW_W) {
        wk_seed ((unsigned) ty << CW_BITS | tx);
    } else {
        for (v = 0; v < RW_N; ++v) {            /* (The edges toward a mark beyond the field) */
            if ((wk_cl[v] & (WC_NEW | WC_OPEN)) == (WC_NEW | WC_OPEN) &&
                ((unsigned) tx < RW_W || (v & (RW_W - 1)) == (tx < 0 ? 0 : RW_W - 1)) &&
                ((unsigned) ty < RW_W || (v >> CW_BITS) == (ty < 0 ? 0 : RW_W - 1))) {
                wk_seed (v);
            }
        }
    }
    wk_x0 = wk_y0 = 0;
    wk_w = wk_h = RW_W;
    wk_stop = (a.y - oy) << CW_BITS | (a.x - ox);
    wk_search ();                               /* (Stopped as it comes to the actor) */
    r->sn = a.sn;
    r->who = WKEY (k);
    r->tx = refx;
    r->ty = refy;
    r->ox = ox;
    r->oy = oy;
    r->used = RHEAD->stamp;
    RHEAD->act[k].f = f;
    hub_map (0);
    return f;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* The minds held for the UI at the real paces: the library's one give-way (gw.s's GW_HELD, hub.h's GW_CMD real
** ticks for a command in hand, GW_KEYS while a line's keys go on, each line's own; 2026-11-19: the minds' own copy
** before, its command's hold 30 tenths of the game's clock).  1, held.  Asked by main each time round and by tend
** between its actors, the line looked at each time */
extern unsigned char sw_busy;                   /* (<> 0: a request waits on the minds, or a scene, or the hub not yet
                                                **   attached, the start's copies: swap.inc's sw_slice) */
static unsigned char held (void)
{
    hub_map (0);
    return (HUB->scene != HUB->scene_d && (HUB->tpr || (HUB->scene & SCENE_LINE) || HUB->scene_w == HUB->scene)) ||
        gw_held (&gmind, 0);                    /* (A test's scene to put in place: its pass broken off, round to it at
                                                **   the top: part scene's.  At the turns pace one no line waits for only
                                                **   once the world's put its part, between the turns, dq0w.c's SC_DUE:
                                                **   not a turn broken off undecided where its words fell, lock3's) */
}

/* ---- The denizens away from the character (out, but not actors): moved coarsely, a while at a time, each to a
** square of its range about its lair (in a chunk that's made: never made for them), so the dungeon goes on where
** the character isn't */

#define ROAM_T          300                     /* Tenths between their moves, at least (and as much again) */

/* A record (out, not an actor) on square x, y of stratum sn */
static unsigned char __fastcall__ rec_on (unsigned char sn, unsigned x, unsigned y)
{
    struct den* q = POP->den;
    unsigned char i, f = 0;

    hy_bank (pb);
    for (i = 0; i < hd.ndens; ++i, ++q) {
        if ((q->flags & (D_OUT | D_ACTOR)) == D_OUT && q->x == x && q->y == y && q->sn == sn) {
            f = 1;
            break;
        }
    }
    hub_map (0);
    return f;
}

/* Those due moved: 1 if any was */
static unsigned long roam_at;                   /* (The soonest one's due) */
#define NOW_HI          (((unsigned*) &now)[1]) /* (The clock's high word: 65536 tenths, near enough two hours) */
#define DAY_HI          13                      /* (A day of them, near enough) */
static unsigned aged;                           /* (The bonds aged to then, the high word: part morale's age) */

static unsigned char roam (void)
{
    struct den* q = POP->den;
    unsigned char i, lim, n = 0;

    if (now < roam_at) {
        return 0;
    }
    if (NOW_HI - aged >= DAY_HI) {
        age ();                                 /* (The bonds aged by the clock, a day at a time: part succession's) */
    }
    roam_at = now + ROAM_T;
    for (i = 0; i < hd.ndens; ++i, ++q) {
        hy_bank (pb);
        if ((q->flags & (D_OUT | D_ACTOR)) != D_OUT) {
            continue;
        }
        if (q->ready > now) {
            if (q->ready < roam_at) {
                roam_at = q->ready;
            }
            continue;
        }
        if (held ()) {
            roam_at = now;                      /* (The UI's command in hand: the rest after its answer, as tend's
                                                **   actors; their days are part day's) */
            break;
        }
        den_get (i);
        kind_get (D.kind);
        if (D.attitude == AT_ALLIED && D.order == OR_WAIT) {
            D.order = OR_NONE;                  /* (Left waiting an hour: it goes its own way, an ally no more) */
            D.attitude = AT_FRIENDLY;
        }
        lim = D.sn == D.lsn ? (K.flags & K_LAIR ? D.lrx : K.range) : 0;    /* (Come along with the character off its
                                                **   lair's stratum: it stays where it is.  A lair keeper's its lair's
                                                **   room's width: its room, wander's) */
        if ((unsigned char) (NOW_U - D.ate) >= W_HUNGRY || (unsigned char) (NOW_U - D.drank) >= T_THIRSTY) {
            lim = fends (lim);                  /* (Its want, as it goes about its lair: part bodies's) */
        }
        n |= wander (lim);                      /* (By its day: part day's, 2026-10-31) */
        if (D.ready < roam_at) {
            roam_at = D.ready;
        }
        den_put (i);
    }
    hub_map (0);
    return n;
}

#pragma code-name (push, "SW_records_CODE")
#pragma rodata-name (push, "SW_records_RODATA")

/* Ally k come along with the character, up or down: on a square beside it, open, no one's on it (its intent,
** I_CLIMB: the world puts it there).  1 if it is */
unsigned char __fastcall__ s_along (unsigned char k)
{
    unsigned char h;
    unsigned x, y;

    for (h = 0; h < 8; ++h) {
        x = pcx + head_x[h];
        y = pcy + head_y[h];
        if (open_sq (at (pcs, x, y)) && !taken (k, x, y)) {
            I_CLIMB_DOING (im) = I_CLIMB_FACE (im) = 0xFF;
            I_CLIMB_SN (im) = pcs;
            I_CLIMB_X (im) = x;
            I_CLIMB_Y (im) = y;
            post (I_CLIMB, k + 1);
            settle ();
            md.sgen[k] = 0;
            md.aflight[k] = 1;                  /* (Its crossing's time its own: not roused from it) */
            return HUB->actor[k].sn == pcs;
        }
    }
    hub_map (0);
    return 0;
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* Each actor tended: those far from the character retired, those free to act deciding (at the turns pace, each
** caught up with the clock: its intents carried out, the world waiting for them); the denizens near it placed (for a
** while after it moves: the chunks round it made as it looks about) and enlisted; those away from it moved,
** coarsely.  Nothing, if nothing's changed (the clock, the character, a blow) */
static unsigned char struck;                    /* (Blows taken to heart since: fought's) */

static unsigned char owe;                       /* (The denizens near owed their enlisting: tend's) */
static unsigned char lrs = 0xFF;                /* (The region the character's in, as the cache last had those round
                                                **   it) */
static unsigned lrx, lry;
static void tend (void)
{
    static unsigned lx, ly;
    static unsigned long lnow;
    static unsigned char ls = 0xFF, fresh, lgen, lrest;
    struct actor* q;
    unsigned long r;
    unsigned char k, n, again = struck, woke = lgen != sense_gen, up = lrest > pcrest;

    lgen = sense_gen;
    lrest = pcrest;                             /* (up: the character's rest over, the idle roused too: their waits a
                                                **   rest's long ones) */
    struck = 0;
    if (pcx != lx || pcy != ly || pcs != ls) {
        lx = pcx;
        ly = pcy;
        ls = pcs;
        again = 1;
        fresh = 10;
        nonear = 0;
    }
    if (fresh && !nonear && !held ()) {
        --fresh;
        again |= nearby ();                     /* (Part lairs_near's: not while the UI's command is in hand at the real
                                                **   paces; none left near to place, not asked again till the
                                                **   character moves: no swap, the commands' answers' time, 2026-11-01) */
    }
    if (!again && !woke && now == lnow) {
        return;
    }
    if (now != lnow) {
        again |= roam ();
    }
    lnow = now;
    for (k = 0, q = HUB->actor; k < NACTORS; ++k, ++q) {
        if (held ()) {
            break;                              /* (The UI's command come in meanwhile, as they decide, though not
                                                **   seen yet, or a line typed again: the rest decide next time round,
                                                **   its answer first) */
        }
        if (!q->name[0] || HUB->dtask[k].verb || !(HUB->agear[k] & AG_KNOWN)) {
            continue;                           /* (At a long task, the world's: left be till it's done or broken off,
                                                **   the hub's dtask, the one-path plan's step 2, 2026-11-26; its things
                                                **   not yet made, the world's den_enter: none decided on them, one3's) */
        }
        if (woke && (q->doing || up) && q->doing < DO_FIGHT && q->ready > now + 10 && !md.aflight[k]) {
            mkey (q->did, now);
            rouse (k, 1 + random (10));         /* (The character's changed: a watcher sees to it soon; not one
                                                **   fighting, fleeing or senseless: its own time) */
            settle ();
        }
        if (q->sn != pcs && md.anear[k] && ((q->attitude == AT_ALLIED && md.aorder[k] != OR_WAIT) ||
            (q->attitude == AT_HOSTILE && (q->doing == DO_COMING || q->doing == DO_FIGHT))) && !along (k) && fresh) {
            continue;                           /* (An ally beside the character as it went up or down: with it, as
                                                **   soon as there's a square beside it; a foe after it, or fighting
                                                **   it: after it (its mind's, the one-path plan's links, 2026-11-23),
                                                **   up or down the flight by the character's own rule, the world's) */
        }
        if (q->sn != pcs || apart (q->x - pcx, q->y - pcy) > ACT_R + 8) {
            retire (k);
            again = 1;
            continue;
        }
        for (n = 0, r = q->ready; r <= now && q->name[0] && n < 64; ++n) {
            mkey (q->did, r);                   /* (Its dice its own, by the moment it decides at) */
            __asm__ ("jsr %w", HY_PREEMPT_OFF);   /* (The look for a line and the decision begun one step: a key
                                                **   come between them, the UI run on it, let one decide by under
                                                **   the line's keys, dq0hold's, cmd2's, 2026-11-26; decide lets go) */
            if (held ()) {
                __asm__ ("jsr %w", HY_PREEMPT_ON);
                break;
            }
            if (decide (k) && (r = a.ready) > now) {
                break;                          /* (A wait only, the world's to carry out with the rest) */
            }
            settle ();                          /* (Its record the world's, as it is now) */
            r = q->ready;                       /* (Late, it decides again, at every pace: caught up in full, the user's,
                                                **   2026-11-19; one decision a pass at the real paces before, the world's
                                                **   CATCHUP a few seconds at most) */
        }
    }
    if (again) {
        if (pcs != lrs || (pcx - STRATUM (pcs).x0) >> 8 != lrx || (pcy - STRATUM (pcs).y0) >> 8 != lry) {
            lrs = pcs;                          /* (Come into a region: those round it wanted, in the cache, the
                                                **   actors far from it retired first) */
            lrx = (pcx - STRATUM (pcs).x0) >> 8;
            lry = (pcy - STRATUM (pcs).y0) >> 8;
            dneed ();
        }
        owe = 1;
    }
    if (owe && !held ()) {
        owe = 0;                                /* (The denizens near made actors: not while the UI's command is in hand
                                                **   at the real paces, part enlist_near's swap off its answer's path) */
        owe = enlist_near ();                   /* (Broken off by a command come in hand: owed still) */
    }
}

/* ---- The character's ways with a denizen (the UI's request, the hub's sway: hub.h): the one meant found among those
** it sees (or that are near), by a word of its name or its kind's; and words to sway it (the referee's test, in the
** UI's slot, lent while the UI waits), a request to an ally, a name given, a look at how it seems, a blow (harmed) */

static struct sway sw;

#pragma code-name (push, "SW_sway_CODE")
#pragma rodata-name (push, "SW_sway_RODATA")

#pragma code-name (push, "SW_senses_CODE")
#pragma rodata-name (push, "SW_senses_RODATA")

/* A hunter's stalk begun (decide's, slices 4.5 and 4.6: HOUSE.md's sound, the air and moving quietly): its Stealth
** tested (the referee's, by its sheet, in the denizens' slot), its steps' loudness plus 1 by the grade: a success 0,
** a marginal failure 1, a critical one 2 */
unsigned char __fastcall__ s_stalks (unsigned char k)
{
    RS_TEST_PURPOSE (rq) = P_STEALTH;
    RS_TEST_STEPS (rq) = 0;
    ask (RS_TEST, k + 1, 0);
    return (signed char) RS_TEST_GRADE (rq) > 0 ? 1 : RS_TEST_GRADE (rq) == G_FAIL ? 2 : 3;
}

/* ---- Hiding oneself (A12, 2026-11-04: HOUSE.md's hiding oneself; the book's Stealth, Skills 9), a look at one hidden
** by every actor's one test, part hiding's.  A test of the hider's Stealth (the referee's, on the minds' own dice, a
** creature's by its sheet) at its cover's steps and how near the looker is; a success
** hides it; a critical failure's found; a marginal failure tests the looker's Awareness (the book's) */
#pragma code-name (push, "SW_hiding_CODE")
#pragma rodata-name (push, "SW_hiding_RODATA")
#pragma static-locals (push, off)

static unsigned char __fastcall__ h_found (unsigned char hider, unsigned char looker, unsigned char hid, unsigned char lv)
{
    RS_TEST_PURPOSE (rq) = P_STEALTH;
    RS_TEST_HOW (rq) = 0;
    RS_TEST_STEPS (rq) = (signed char) (hid - 1 + 4 - 2 * lv);    /* (Its cover's steps; far off 2 easier, near 2 harder, beside it 4) */
    ask (RS_TEST, hider, RS_ASKER);             /* (Each look its own die) */
    if (RS_TEST_GRADE (rq) != G_FAIL) {
        return RS_TEST_GRADE (rq) == G_BADLY;
    }
    RS_TEST_PURPOSE (rq) = P_NOTICE_SIGHT;
    RS_TEST_STEPS (rq) = 0;
    ask (RS_TEST, looker, looker ? RS_ASKER : 0);
    return G_OK (RS_TEST_GRADE (rq));
}

/* How near: 4 beside it, 3 within three squares, 2 within seven, 1 further */
static unsigned char __fastcall__ h_near (unsigned d)
{
    return d <= 1 ? 4 : d <= 3 ? 3 : d <= 7 ? 2 : 1;
}

unsigned char __fastcall__ s_hid_mind (unsigned char k)
{
    unsigned char op = k & 0xC0, res, lv, g;
    unsigned char* p;

    k &= 7;
    hub_map (0);
    if (op == HM_LOOK) {                        /* (The senses' answer in hand, the character hidden: sensed, or not) */
        res = HUB->dsense.res;
        if (a.attitude == AT_ALLIED) {
            return (res & (SN_LOOK | SN_SEEN | SN_HEARD | SN_SMELT)) != 0;      /* (An ally knows where it is) */
        }
        if (!(res & SN_LOOK)) {
            HUB->hlook[k] = 0;                  /* (Out of its sight: a fresh look, next) */
        } else if ((lv = h_near (dist)) > HUB->hlook[k]) {
            HUB->hlook[k] = lv;                 /* (Once each nearer: not every step of its) */
            g = ST_HID (HUB->pc.state) + (DO_UNAWARE (HUB->actor[k].doing) ? 2 : 0);    /* (About its business, 2 easier) */
            if (h_found (0, k + 1, g, lv)) {
                I_RISE_POS (im) = POS_HIDE | HD_FOUND;
                act (I_RISE, k);
                return 1;
            }
            hub_map (0);
        }
        if (res & SN_HEARD) {                   /* (Heard: drawn to the place; not found) */
            md.lsx[k] = pcx;
            md.lsy[k] = pcy;
            md.drawn[k] = DRAWN_N;
        }
        return (res & SN_SMELT) != 0;           /* (A nose isn't fooled) */
    }
    if (op == HM_FILCH) {                       /* (A foe beside the character at rest, unnoticed (a rest's or a sleep's,
                                                **   not asked): a robber robs it as it lies, its coins (2026-11-06, the
                                                **   user's: robbers come and rob a resting character), and off it goes,
                                                **   as a robber goes from one helpless (robs'); any other strikes.  Its
                                                **   try judged by the world (one17's: the robber's Legerdemain against
                                                **   the character's hearing, the world's for every robber); caught at it,
                                                **   the world's TW_CAUGHT, homes') */
        if (!(K_HELP (K) & H_ROBS)) {
            return 0xFC;
        }
        rob_to (k);
        hub_map (0);
        I_ROB_PURSE (im) = RB_PURSE;
        a.doing = DO_FLEE;                      /* (Off with what it takes, to its lair: robs', homes') */
        a.attitude = AT_UNFRIENDLY;
        md.akeep[k] |= AK_TAKE;
        act (I_ROB, k);
        return 0xFF;
    }
    if (op == HM_AMBUSH) {                      /* (A robber, just come to sense it, no eye on it: under cover, or in the
                                                **   dark, lies in wait, unseen; the world's to say if it can; not for one
                                                **   at rest, which won't come by: it comes on, 2026-11-06) */
        if (HUB->nolurk || pclie || a.attitude != AT_HOSTILE || dist < 3 || (HUB->agear[k] & AG_SHOOTS) ||
            !(p = at (a.sn, a.x, a.y)) || (*p & T_VIS)) {
            return 0;
        }
        hub_map (0);
        I_RISE_POS (im) = POS_HIDE | HD_IN;
        a.doing = DO_WATCH;                     /* (Tried once: no cover, it comes on as it would) */
        md.alert[k] = 0;                           /* (Its two minutes from its first turn hidden) */
        act (I_RISE, k);
        return 1;
    }
    /* Hidden: it strikes one beside it; gives it up after a while, or as it's no foe, or seen to, or the character
    ** lies down to rest (it won't come by: it comes on); the character's look at it the same test as anyone's, as the
    ** character sees its square */
    if (!md.alert[k]) {
        md.alert[k] = now + LURK_T;
    }
    if (a.attitude != AT_HOSTILE || now > md.alert[k] || pcdead || pclie) {
        md.alert[k] = 0;
        I_RISE_POS (im) = POS_HIDE | HD_OUT;
        a.doing = DO_WATCH;                     /* (Out, it knows the character's there: it comes on, not lying in wait
                                                **   again at once, two minutes a time for hours, 2026-11-06) */
        act (I_RISE, k);
        return 0xFF;
    }
    if (md.sres[k] && dist == 1) {
        a.face = bearing (ddx, ddy);
        return 0xFC;                            /* (A blow from hiding: the world's, the book's Ignore) */
    }
    p = at (a.sn, a.x, a.y);
    if (p && (*p & T_VIS)) {
        hub_map (0);
        if ((lv = h_near (dist)) > HUB->hlook[k]) {
            HUB->hlook[k] = lv;
            if (h_found (k + 1, 0, ST_HID (a.state), lv)) {
                I_RISE_POS (im) = POS_HIDE | HD_SPOT;
                act (I_RISE, k);
                return 0xFF;
            }
        }
    } else {
        hub_map (0);
        HUB->hlook[k] = 0;
    }
    wt = 10;
    return 0xFE;
}
#pragma static-locals (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

/* Actor k (the copy a), hostile, drawn on to where it last sensed the character (decide's: heard it, seen it, smelt
** it, and lost it), a while (DRAWN_N decisions): its step that way, or 0xFF (there, or no way nearer).  A lair keeper
** keeps to its lair's room (wbias: not far from its lair; leash's round 2) */
unsigned char __fastcall__ s_draw_on (unsigned char k)
{
    --md.drawn[k];
    refx = md.lsx[k];
    refy = md.lsy[k];
    if (!md.asrch[k] && apart (a.x - refx, a.y - refy) <= 1) {
        md.aloot[k] = NOW_T;                       /* (There, the character gone: it searches as it decides, take_way's
                                                **   TW_SEARCH, 2026-11-17: a robber's then, anyone's hunting it now,
                                                **   2026-11-21; folk, with hands, take_way's) */
    }
    istep = step_for (k, (wbias = K.flags & K_LAIR) ? md.areach[k] : 2 * K.range + 8, S_TOWARD);
    wbias = 0;
    return istep;
}


/* ---- An ally's errands and the character's gifts (slice 4.8, 2026-10-30: DENIZENS.md's fetching and influence;
** HOUSE.md's fetching, gifts and reputation): part senses's */

/* An ally's (actor k's, the copy's) turn: waiting where it was asked; fetching a thing (OR_FETCH: walked to where it
** lay, taken up there, the world's I_FETCH; brought back to where it last sensed the character, handed over
** beside it, I_GIVE: the world's to tell how it went, E_TASK TE_FETCHED; none to be had, or no way nearer, tried
** from where it is: the world's to refuse; then following again); else following the character, to where it last
** sensed it, till it's within the distance it's told (keep: beside it, unless "follow me at 3 squares").  The step,
** or 0xFE (its wait, wt) */
static const unsigned char or_pa[] = { PA_OPEN, PA_CLOSE, PA_UNLOCK, PA_LOCK, PA_BAR, PA_LIFT, PA_FORCE, PA_PICK };
                                                /* (A door's errand's act, by its order: OR_OPEN ...) */
unsigned char __fastcall__ s_ally (unsigned char k)
{
    unsigned char d = 0xFE, n = 1 + (md.akeep[k] & ~AK_TAKE), w = 0;
    unsigned x = md.lsx[k], y = md.lsy[k], i = md.afetch[k] & ~FETCH_TRIED;

    if (HUB->pc_task.kind == LT_FIGHT && md.aorder[k] != OR_WAIT && (w = foes (k)) != 0xFE) {
        return w;                               /* (Beside the character in its fight: its foe the ally's, part foes's,
                                                **   one16's; the user's, 2026-11-17, "Allies fight beside the character") */
    }
    w = 0;
    if (md.sres[k]) {
        a.face = bearing (ddx, ddy);
    }
    if ((HUB->pcsum.cond & C_BLEEDING) && HUB->folk[k] && pcs == a.sn && apart (pcx - a.x, pcy - a.y) <= 1 &&
        HUB->dtask[k].verb != DT_TEND) {
        /* (The character bleeding beside it: an ally binds it, its act (I_TEND
                                                **   at the character, the world's: waid.c's), and waits its minute;
                                                **   Ac4's Tending, the user's, 2026-12-03: one19's) */
        I_TEND_PATIENT (im) = 0;
        I_TEND_TN (im) = 0;
        act (I_TEND, k);
        wt = 600;
        return 0xFE;
    }
    if (md.aorder[k] == OR_WAIT) {
        a.doing = DO_WAIT;
        wt = 20 + random (20);
        return d;
    }
    a.doing = DO_FOLLOW;
    if (md.aorder[k] >= OR_OPEN) {                 /* (A door's errand, 2026-11-02: walked to beside it, the four ways,
                                                **   then its work, the character's code for every actor: the world's
                                                **   I_PORTAL, wport.c's; following again) */
        x = md.afx[k];
        y = md.afy[k];
        if ((a.x > x ? a.x - x : x - a.x) + (a.y > y ? a.y - y : y - a.y) != 1) {
            refx = x;
            refy = y;
            d = step_for (k, 0xFFFF, S_TOWARD);
            refx = pcx;
            refy = pcy;
            if (d < 4) {
                return d;
            }
            md.aorder[k] = OR_FOLLOW;              /* (No way to it: given up) */
            return 0xFE;
        }
        w = or_pa[md.aorder[k] - OR_OPEN];         /* (Its act, the character's own: the one-path plan's stage 2,
                                                **   closures, 2026-11-21) */
        I_PORTAL_ACT (im) = w;
        I_PORTAL_WHICH (im) = PW_DOOR;
        I_PORTAL_X (im) = x;
        I_PORTAL_Y (im) = y;
        I_PORTAL_STEP (im) = 0;
        a.face = bearing (x - a.x, y - a.y);
        act (I_PORTAL, k);
        wt = 5;
        md.aorder[k] = OR_FOLLOW;               /* (Timed work (a portcullis raised, 2026-11-17: DECISIONS.md's "Opening
                                                **   a portcullis", its question 1; a door forced, a lock picked, a
                                                **   window's pane worked out, its bars bent, 2026-11-21) the world's
                                                **   long task, done at its end, the hub's dtask, as the character's is: its
                                                **   mind leaves it be meanwhile, then it follows again (posted again,
                                                **   done, before: the one-path plan's step 2, 2026-11-26)) */
        return 0xFE;
    }
    if (md.aorder[k] == OR_FETCH) {
        n = 1;
        hub_map (ITEM_BANK (i));
        w = md.afetch[k] & FETCH_TRIED && ITEM_AT (i)->where == IW_DEN;   /* (Taken up: its own, the item store's) */
        hub_map (0);
        if (w) {                                /* (Brought back: handed over beside the character) */
            if (a.sn == pcs && dist <= 1) {
                I_GIVE_TO (im) = 0;                      /* (To the character: no test, one17c's) */
                I_GIVE_THING (im) = i;
                I_GIVE_COUNT (im) = I_GIVE_KEPT (im) = 0;   /* (Whole, into its hand first) */
                act (I_GIVE, k);
                md.afetch[k] = 0;
                md.aorder[k] = OR_FOLLOW;
                wt = 5;
                return d;
            }
        } else if (!i || (md.afetch[k] & FETCH_TRIED)) {
            md.afetch[k] = 0;                      /* (Not taken up: gone, too heavy, its hands full, out of its reach,
                                                **   the world's to tell; following again) */
            md.aorder[k] = OR_FOLLOW;
        } else {
            x = md.afx[k];
            y = md.afy[k];
            if (apart (a.x - x, a.y - y) > 1) {
                refx = x;
                refy = y;
                d = step_for (k, 0xFFFF, S_TOWARD);
                refx = pcx;
                refy = pcy;
            }
            if (d >= 4) {                       /* (Beside it, or no way nearer: taken up, or tried) */
                I_FETCH_X (im) = x;
                I_FETCH_Y (im) = y;
                I_FETCH_THING (im) = i;
                act (I_FETCH, k);
                md.afetch[k] |= FETCH_TRIED;
                wt = 5;
                return 0xFE;
            }
            return d;
        }
    }
    d = 0xFE;
    if ((x || y) && apart (a.x - x, a.y - y) > n) {
        refx = x;
        refy = y;
        d = step_for (k, 0xFFFF, S_TOWARD);
        refx = pcx;
        refy = pcy;
    }
    if (d >= 4) {
        if (w && a.sn == pcs && (*at (a.sn, a.x, a.y) & T_VIS)) {
            /* (The thing brought back, no way nearer, in the character's sight: thrown
                                                **   over, by the character's throw: the world's, 2026-11-04, the house's) */
            I_THROW_THING (im) = i;
            I_THROW_X (im) = pcx;                 /* (At the character's square, its mind's mark: the world's throw at a
                                                **   square, every actor's, one17's) */
            I_THROW_Y (im) = pcy;
            I_THROW_HOW (im) = 0;
            act (I_THROW, k);
            md.afetch[k] = 0;
            md.aorder[k] = OR_FOLLOW;
        }
        wt = 5 + random (10);
        d = 0xFE;
    }
    return d;
}

/* Actor k in the character's way (the world's E_NOWAY, N_DEN: its walk stopped short of it), friendly or an ally,
** perceiving it trying to pass (D10): it moves aside at once, a square off the way the character comes (open, no one
** on it: not straight on along it), if it can and it's willing (not one told to wait: it may be guarding; not one
** fighting, fleeing or senseless; none to be had, cornered: it stays) */
void __fastcall__ s_aside (unsigned char k)
{
    struct actor* q = &HUB->actor[k];
    unsigned char d, j;
    signed char sx, sy;

    hub_map (0);
    if (!q->name[0] || q->attitude < AT_FRIENDLY || md.aorder[k] == OR_WAIT || q->doing >= DO_FIGHT || q->sn != pcs) {
        return;
    }
    memcpy (&a, q, sizeof a);
    kind_get (md.akind[k]);
    sx = a.x > pcx ? 1 : a.x < pcx ? -1 : 0;
    sy = a.y > pcy ? 1 : a.y < pcy ? -1 : 0;
    for (j = random (4), d = 0; d < 4; ++d, j = (j + 1) & 3) {
        if ((dir_x[j] == sx && dir_y[j] == sy) || taken (k, a.x + dir_x[j], a.y + dir_y[j]) ||
            !step_ok (a.sn, a.x, a.y, j)) {
            continue;
        }
        rouse (k, ROUSE_SET);                   /* (At once, whatever it was about) */
        I_STEP_WAY (im) = I_STEP_DEN_W1 (H_OF (j), 0, 0);
        I_STEP_SENSE (im) = K.dark ? I_STEP_DEN_W2 (1, 0) : I_STEP_DEN_W2 (1, 1);
        I_STEP_HEARD (im) = DE_MOVED;
        I_STEP_LOUD (im) = 1;
        a.face = H_OF (j);
        a.doing = DO_FOLLOW;
        act (I_STEP, k);
        settle ();
        return;
    }
}

/* Faction f's regard for the character raised by a deed it knows of (slice 4.8's reputation: a gift taken by one of
** its own, a foe of its harmed before its eyes), pts points: each DEED_STEP of them a step of its attitude (its
** newcomers', and those of it in the cache not met yet: as they first meet the character), to friendly at most */
#define DEED_STEP       4
void __fastcall__ s_regard (unsigned char f, unsigned char pts)
{
    struct den* r = POP->den;
    unsigned char j;

    f &= NFACT - 1;
    if (!f || (hd.deeds[f] += pts) < DEED_STEP) {
        return;
    }
    hd.deeds[f] = 0;
    if (hd.fatt[f] >= AT_FRIENDLY) {
        return;
    }
    ++hd.fatt[f];
    for (j = 0; j < hd.ndens; ++j, ++r) {
        hy_bank (pb);
        if (r->kind && !(r->flags & (D_ACTOR | D_MET)) && r->fac == f && r->attitude < AT_FRIENDLY) {
            ++r->attitude;
        }
    }
    hub_map (0);
}

/* A gift taken to heart by actor k (k | 0x80: the world's event, the gift's test the world's since one17c's, wfetch.c's
** gift, every giver's: the receiver's welcome its mind's, the hub's gwel); else the market and entertaining
** with actor k (sw's: the UI's sway) */
#pragma code-name (push, "SW_gifts_CODE")       /* (Part gifts's since 2026-11-02: part senses's room, the market's beside it;
                                                **   a part of its own, seldom called) */
#pragma rodata-name (push, "SW_gifts_RODATA")
#pragma static-locals (push, off)               /* (On the C stack: the main RAM's none) */

/* Actor k a leader of its people (kinds.txt's rank: an elder, a king, a captain, a warden): it knows common too, so each
** people has someone to talk to (the house's, the user's, 2026-11-03).  The hub's header in the window after */
static unsigned char __fastcall__ leads (unsigned char k);

/* The referee's test of the character's words with actor k, purpose p (b its own: entertaining's, P_APPRAISE's past
** the crafts, the performing skill), at steps st, in its tongue (t 1: none wanted): the grade, or 0x7F (no tongue in
** common: SR_TONGUE) */
static signed char __fastcall__ words_test (unsigned char k, unsigned char p, unsigned char b, signed char st,
    unsigned char t)
{
    struct req* r;
    signed char g;
    unsigned char f;

    hub_map (0);
    f = HUB->actor[k].faction & (NFACT - 1);
    r = DSLOT;
    r->text[0] = 0;
    if (!t) {
        if (!ftongue[f][0]) {
            return 0x7F;
        }
        strcpy (r->text, leads (k) ? "common" : ftongue[f]);
    }
    r->kind = RS_TEST;
    r->actor = 0;
    RS_TEST_PURPOSE (*r) = p;
    RS_TEST_HOW (*r) = b;
    RS_TEST_STEPS (*r) = st;
    r = hub_call (r, T_REFEREE);
    g = RS_TEST_CANT (*r) == 2 ? 0x7F : RS_TEST_GRADE (*r);
    r->state = REQ_FREE;
    return g;
}

/* ---- The market and entertaining (2026-11-02: DENIZENS.md's trading and entertaining; HOUSE.md's the market, for
** review): actor k (the copy's, its kind's K; sw the UI's request, the goods found, the coins each side has) */

/* Entertained (SW_ENTERTAIN: sung to, played or danced for, sw.order the skill said, PF_*): within earshot, by the
** referee's performing skill (P_APPRAISE's past the crafts, NAP + the skill: the best of them unsaid), no tongue wanted,
** at steps by its attitude and its kind's sway; a critical success two steps, a success one, a critical failure a step
** back, as far as friendly (a song doesn't win an ally); a minute's work */
static void __fastcall__ entertain (unsigned char k)
{
    signed char g;
    unsigned char t = sw.was;

    if (t >= AT_FRIENDLY) {
        sw.result = SR_AS_FAR;
        return;
    }
    g = sw.grade = words_test (k, P_APPRAISE, NAP + sw.order, (signed char) t - 3 + K.sway, 1);
    sw.t = 600;
    t = g == G_WELL ? t + 2 : g == G_PASS ? t + 1 : g == G_BADLY && t ? t - 1 : t;
    hub_map (0);
    HUB->actor[k].attitude = sw.now = t < AT_FRIENDLY ? t : AT_FRIENDLY;
}

/* A trade (SW_BUY, SW_SELL, SW_PRICE, SW_OFFER, SW_HAGGLE: sw.order 1, the character's thing sold): with one of its
** mind (folk: not a beast, not the mindless), friendly or better to the character (the user's, 2026-11-03: "Friendly
** folk only": indifferent ones refuse); its price from the goods' worth (sw.ix, farthings, its condition's: the UI's),
** by its attitude: it sells at the whole of it friendly, three quarters to an ally; it buys at a half, three fifths
** (the book's: a seller "lucky to receive half"); haggled, the book's Rhetoric in its tongue, at steps by its attitude, its kind's sway and its
** mind (the cunning the harder), the price a quarter better at a critical success, a tenth at a success, as asked at a
** failure, a critical failure an offence (a step back, no deal); never bought under, nor sold over, two thirds of its
** worth (the user's, 2026-11-03: buying never below selling, whatever the critical); rounded to the penny (buying up,
** selling down), under a penny in farthings, a farthing at least (the user's: SW_FARTHINGS on sw.ix the reply's).  A
** price asked within earshot; the deal within reach, the money there (the payer's pennies; a price in farthings its
** farthings, a character with none a whole penny, the trader none then no deal), then its intents, the character's own
** way with things for every actor (the world's wfetch.c: the payer's coins or the goods sold taken, I_RECEIVE, kept; its
** own handed over, I_GIVE) */
static unsigned __fastcall__ pct (unsigned v, unsigned char q)   /* (v's q in a hundred, sixteen bits: no long
                                                **   arithmetic, the main RAM's room) */
{
    return v < 500 ? v * q / 100 : v / 100 * q;
}

static void __fastcall__ trade (unsigned char k)
{
    unsigned char t = sw.was, h = sw.kind, sell = sw.order & 1, q;
    signed char g;
    unsigned p, n, w = sw.ix, c;

    if (K.mind == M_BEAST) {
        sw.result = SR_BEAST;
        return;
    }
    if (t < AT_FRIENDLY) {
        sw.result = SR_WONT;
        return;
    }
    if (!sw.item) {
        sw.result = SR_NO_GOODS;
        return;
    }
    p = pct (sw.ix, sell ? (t == AT_FRIENDLY ? 50 : 60) : (t == AT_FRIENDLY ? 100 : 75));   /* (Farthings) */
    sw.t = 20;
    if (h == SW_HAGGLE) {
        g = sw.grade = words_test (k, P_PERSUADE, 0, (signed char) t - 3 + K.sway + (K.mind == M_CUNNING ? -1 :
            K.mind == M_LOW ? 1 : 0), 0);
        if (g == 0x7F) {
            sw.result = SR_TONGUE;
            sw.grade = 0;
            return;
        }
        sw.t = 300;
        if (g == G_BADLY) {
            sw.result = SR_SPURNED;
            hub_map (0);
            HUB->actor[k].attitude = sw.now = t - 1;
            return;
        }
        q = g == G_WELL ? 25 : g == G_PASS ? 10 : 0;
        p = pct (p, sell ? 100 + q : 100 - q);
    }
    q = 66 + !sell;                             /* (No pump: bought at two thirds or more, sold at two thirds or less) */
    n = pct (w, q);
    p = sell ? (p > n ? n : p) : (p < n ? n : p);
    p = p ? p : 1;                              /* (A farthing at least) */
    n = p < 4 ? p : sell ? p >> 2 : (p + 3) >> 2;
    c = p < 4;                                  /* (Under a penny: in farthings) */
    if (c && !sell && !SW_NFCOIN (&sw)) {
        c = 0;                                  /* (A character with no farthings: a whole penny, no change given) */
        n = 1;
    }
    sw.ix = c ? n | SW_FARTHINGS : n;
    if (h == SW_PRICE || h == SW_OFFER) {
        return;
    }
    if (dist > 1) {
        sw.result = SR_FAR;
        return;
    }
    if (sell ? (c ? SW_NFITS (&sw) : SW_NITS (&sw)) < n : (c ? SW_NFCOIN (&sw) : SW_NCOIN (&sw)) < n) {
        sw.result = sell ? SR_BROKE : SR_POOR;
        return;
    }
    I_RECEIVE_THING (im) = sell ? sw.item : c ? SW_FCOIN (&sw) : SW_COIN (&sw);   /* (The payer's coins, or the goods sold: taken, kept) */
    I_RECEIVE_COUNT (im) = sell ? sw.iy >> 8 : n;
    I_RECEIVE_KEPT (im) = 1;
    I_RECEIVE_DOING (im) = I_RECEIVE_FACE (im) = 0xFF;
    post (I_RECEIVE, k + 1);
    I_GIVE_TO (im) = 0;                      /* (Its own handed over: the goods bought, or its coins; to the character: no test, one17c's) */
    I_GIVE_THING (im) = sell ? (c ? SW_FITS (&sw) : SW_ITS (&sw)) : sw.item;
    I_GIVE_COUNT (im) = sell ? n : sw.iy >> 8;
    I_GIVE_KEPT (im) = 1;
    I_GIVE_DOING (im) = I_GIVE_FACE (im) = 0xFF;
    post (I_GIVE, k + 1);
    settle ();
}

static unsigned char __fastcall__ leads (unsigned char k)
{
    kx_get (md.akind[k]);
    kind_get (md.akind[k]);
    return X.rank != RK_FILE || (K.key[0] == 's' && K.key[4] == 'w');   /* (A warden: sindwar, its kind) */
}

void __fastcall__ s_gift (unsigned char k)
{
    struct actor* q;
    signed char g;
    unsigned char t, m;

    if (k & 0x80) {                           /* (A gift taken or spurned, the world's (E_FIGHT FO_GIFT, fm: the minds'
                                                **   fought), every giver's, one17c's: food eaten, it's fed; the
                                                **   character's, its attitude moved by the giver's grade, a critical
                                                **   success two steps, a success one, as far as friendly (a gift
                                                **   doesn't make an ally), a critical failure an insult, a step back;
                                                **   taken, its faction's regard the more by its band (reputation); its
                                                **   attitude shown as it moves, seen (DE_SEEM0 + it: "The bandit seems
                                                **   friendly now.", robbed_by's way).  Another actor's gift: its attitude
                                                **   to the character none of it */
        k &= 7;
        hub_map (0);
        q = &HUB->actor[k];
        if (fm.x[1] == FO_BLEEDS) {             /* (Bleeding still, a minute gone, the world's: folk bind it, their act
                                                **   (I_TEND at themselves: heal.c's binding with no act before, a
                                                **   folk creature's nature, Ac4, one18b's), not fighting, fleeing or
                                                **   senseless, nor once at it, its long task) */
            struct actor* p;                    /* (The tender: the block's, so the function's own locals stay five
                                                **   bytes: the runtime's decsp7 kept out of the main RAM, one19b's) */

            if (q->doing == DO_FIGHT || q->doing == DO_FLEE) {
                return;                         /* (Not while it fights or flees) */
            }
            for (t = 0xFF, m = 0; m <= NACTORS; ++m) {   /* (Itself first, as able; else a fellow beside it, folk, not
                                                **   fighting: "Folk bind a fellow's bleeding as their own when beside
                                                **   it and not fighting", Ac4's Tending, the user's, 2026-12-03,
                                                **   one19's; beasts tend none) */
                t = m ? m - 1 : k;
                p = &HUB->actor[t];
                if (HUB->folk[t] && p->state && p->doing != DO_FIGHT && p->doing != DO_FLEE && p->doing != DO_DOWN &&
                    HUB->dtask[t].verb != DT_TEND && (t == k || (p->faction == q->faction && p->sn == q->sn &&
                    apart (p->x - q->x, p->y - q->y) <= 1))) {
                    break;
                }
            }
            if (m <= NACTORS) {
                I_DEN_DOING (im) = p->doing;
                I_DEN_FACE (im) = p->face;
                I_TEND_PATIENT (im) = k + 1;
                I_TEND_TN (im) = 0;
                post (I_TEND, t + 1);
            }
            return;
        }
        g = E_FIGHT_GIFT_GRADE (fm);            /* (Food taken: eaten, its want fed by the world's act, the ruleset's,
                                                **   one19's) */
        if (fm.who) {
            return;
        }
        hub_map (0);
        q = &HUB->actor[k];
        t = q->attitude;
        if (g == G_BADLY) {
            m = t > AT_HOSTILE ? t - 1 : t;
        } else {
            m = g == G_WELL ? 2 : g == G_PASS ? 1 : 0;
            m = t >= AT_FRIENDLY ? t : t + m < AT_FRIENDLY ? t + m : AT_FRIENDLY;
            if ((g = (signed char) E_FIGHT_GIFT_BAND (fm)) >= 2) {
                regard (q->faction, g - 1);     /* (Part senses's, its stub: part lairs_near's since 2026-11-02) */
                hub_map (0);
            }
        }
        if (m != t) {
            q->attitude = m;
            I_GOTO_DOING (im) = I_GOTO_FACE (im) = 0xFF;
            I_GOTO_X (im) = q->x;
            I_GOTO_Y (im) = q->y;
            I_GOTO_HEARD (im) = DE_SEEM0 + m;
            I_GOTO_LOUD (im) = 1;
            post (I_GOTO, k + 1);
        }
        return;
    }
    if (K.mind == M_MINDLESS) {
        sw.result = SR_MINDLESS;
        return;
    }
    if (sw.beast) {                             /* (The market, entertaining: within earshot, 2026-11-02) */
        sw.result = SR_BEAST;
    } else if (dist > 12) {
        sw.result = SR_FAR;
    } else if (sw.kind == SW_ENTERTAIN) {
        entertain (k);
    } else {
        trade (k);
    }
}
#pragma static-locals (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)


#pragma code-name (pop)
#pragma rodata-name (pop)

/* Whether name n (an actor's, or a kind's) is meant by w (the parser's word, in lower case): the start of one of its
** words ("rat", "giant", "grub") */
#pragma bss-name (push, "SW_sway_RODATA")       /* (Its buffer the part's own: the main RAM's room, 2026-11-02) */
static unsigned char __fastcall__ called (const char* n, const char* w)
{
    static char b[12];
    unsigned char i, m = strlen (w);

    for (i = 0; i < sizeof b - 1 && n[i]; ++i) {
        b[i] = n[i] >= 'A' && n[i] <= 'Z' ? n[i] + 'a' - 'A' : n[i];
    }
    b[i] = 0;
    for (i = 0; b[i]; ++i) {
        if ((!i || b[i - 1] == ' ') && !strncmp (b + i, w, m)) {
            return 1;
        }
    }
    return 0;
}
#pragma bss-name (pop)

/* The actor meant by w ("": any): the nearest of them the character perceives, the senses' record's (what the UI names
** it by: only seen names used, a social verb's hearer perceived, WORLD-MODEL.md's S1), or an ally of its own in
** earshot (twelve squares, as an order to every ally reaches: one it named, known by its name); on a square it saw or within
** four of it, seen or not, till fix3, 2026-11-25: "You look for the rat." then "The giant rat seems wary of you
** already", dq0cover's); its distance in dist.  The actor, or 0xFF */
static unsigned char __fastcall__ meant (const char* w)
{
    struct actor* q;
    unsigned char k, j, d, best = 0xFF;
    unsigned f;

    dist = 0xFFFF;
    for (k = 0; k < NACTORS; ++k) {
        hub_map (0);
        q = &HUB->actor[k];
        if (!q->name[0] || q->sn != pcs || (f = apart (q->x - pcx, q->y - pcy)) >= dist ||
            (*w && !called (q->name, w) && (kind_get (md.akind[k]), !called (K.name, w)))) {
            continue;
        }
        hub_map (0);
        d = q->den;
        if (q->attitude == AT_ALLIED && f <= 12) {
            j = 1;                              /* (An ally of its own in earshot, known by its name, as every
                                                **   ally's asked in earshot is, s_sway's) */
        } else {
            hub_map (SIGHT_BANK);
            for (j = SIGHT->ndens; j && SIGHT->den[j - 1].den != d; --j) {
            }
        }
        if (j) {
            dist = f;
            best = k;
        }
    }
    hub_map (0);
    return best;
}

/* Actor k harmed by the character (a blow: the fights', and the stand-in's): it's hostile, an ally no more; its own
** turn against it, its lair's two steps, the rest of its faction one (and the faction's newcomers); those of factions
** hostile to its own that sense it think the better of it, a step (to friendly at most) */
void __fastcall__ minded (unsigned char k);    /* (Part minds_swayed's, below) */
void __fastcall__ s_harmed (unsigned char k)
{
    struct actor* q = HUB->actor;
    struct den* r = POP->den;
    unsigned char j, f, n, wit = 0;
    unsigned l;

    hub_map (0);
    if (fm.x[1] == FO_GIFT) {
        gift (k | 0x80);                        /* (A gift taken or spurned: part gifts's, one17c's) */
        return;
    }
    if (fm.x[1] == FO_CAUGHT) {
        minded (k | 0x80);                      /* (Caught robbing it, by the character: part minds_swayed's robbed_by,
                                                **   one17b's) */
        return;
    }
    if ((fm.x[1] == O_HIT || fm.x[1] == O_BOTH_HIT) && !(fm.x[2] & FF_STOPPED)) {
        q[k].mood |= AM_HURT;                   /* (Wounded, as its fellows see it: part morale's field) */
    }
    f = q[k].faction;
    den_get (q[k].den);
    l = D.lid;
    for (j = 0; j < NACTORS; ++j, ++q) {
        if (!q->name[0]) {
            continue;
        }
        if (j == k) {
            q->attitude = q->doing == DO_FLEE ? AT_UNFRIENDLY : AT_HOSTILE;    /* (Fled from it: it won't seek it) */
        } else if (q->faction == f) {
            den_get (q->den);
            n = D.lid == l ? 2 : 1;
            q->attitude = q->attitude > n ? q->attitude - n : AT_HOSTILE;
        } else if (REL (f, q->faction) == AT_HOSTILE && md.sres[j] && q->attitude < AT_FRIENDLY) {
            ++q->attitude;
            wit |= 1 << (q->faction & (NFACT - 1));   /* (Its faction's regard the more: reputation, slice 4.8's) */
        } else {
            continue;
        }
        if (q->attitude < AT_ALLIED) {
            md.aorder[j] = OR_NONE;
        }
        if ((unsigned char) (q->doing - DO_FIGHT) >= 3 && q->ready > now) {
            rouse (j, 0);                       /* (At once: not one fighting, its own time; not put off; asleep,
                                                **   woken) */
        }
        md.sgen[j] = 0;
    }
    settle ();
    for (j = 0; j < hd.ndens; ++j, ++r) {
        hy_bank (pb);
        if (r->kind && !(r->flags & D_ACTOR) && r->fac == f) {
            n = r->lid == l ? 2 : 1;
            r->attitude = r->attitude > n ? r->attitude - n : AT_HOSTILE;
            if (r->attitude < AT_ALLIED) {
                r->order = OR_NONE;
            }
        }
    }
    hub_map (0);
    if (hd.fatt[f & (NFACT - 1)] > AT_HOSTILE) {
        --hd.fatt[f & (NFACT - 1)];
    }
    for (j = 1; j < NFACT; ++j) {
        if (wit & 1 << j) {
            regard (j, 1);                      /* (A foe of its harmed before its eyes) */
        }
    }
}

static unsigned char __fastcall__ leads2 (unsigned char k)
{
    kx_get (md.akind[k]);
    kind_get (md.akind[k]);
    return X.rank != RK_FILE || (K.key[0] == 's' && K.key[4] == 'w');   /* (A warden: sindwar, its kind) */
}

/* Words to sway actor k (sw's how): by its mind (nothing sways the mindless; an animal only by P_ANIMALS, within
** reach), in its faction's tongue (but a threat), a test of the referee's (P_PERSUADE, P_DECEIVE, P_INTIMIDATE,
** P_ANIMALS) at steps by its attitude, its kind and its mind; the attitude moved by the grade, as far as that way of
** swaying goes (a critical success two steps, a success one, a critical failure a step back: a lie found out two, a
** threat laughed at hostile) */
static const signed char att_steps[AT_ALLIED + 1] = { -3, -2, -1, 0, 1, 2 };
static const unsigned char cap[SW_TAUNT + 1] = {
    0, AT_FRIENDLY, AT_ALLIED, AT_FRIENDLY, AT_WARY, AT_INDIFFERENT, AT_ALLIED,
    0, 0                                        /* (SW_WAKE, SW_TAUNT: not influence's, part minds_swayed's provoke: a sleeper
                                                **   woken, no test; one goaded only down, to hostile, 2026-11-10) */
};

static void __fastcall__ influence (unsigned char k)
{
    struct req* r;
    signed char m, st;
    unsigned char t = sw.was, h = sw.kind, p;

    if (K.mind == M_MINDLESS) {
        sw.result = SR_MINDLESS;
        return;
    }
    if (sw.beast && h <= SW_DECEIVE) {
        sw.result = SR_BEAST;
        return;
    }
    if (dist > (sw.beast ? 8 : 12)) {
        sw.result = SR_FAR;
        return;
    }
    if (t >= cap[h]) {
        sw.result = SR_AS_FAR;
        return;
    }
    st = att_steps[t] + K.sway;
    p = sw.beast ? P_ANIMALS : h == SW_THREATEN ? P_INTIMIDATE : h == SW_DECEIVE ? P_DECEIVE : P_PERSUADE;
    if (h == SW_DECEIVE) {
        st += K.mind == M_LOW ? 2 : K.mind == M_CUNNING ? -2 : 0;
    } else if (!sw.beast && h != SW_THREATEN && K.mind == M_LOW) {
        --st;                                   /* (Hard to reason with) */
    }
    hub_map (0);
    r = DSLOT;                                  /* (This task's own slot: DTEXT of text, a tongue's name) */
    r->text[0] = 0;
    if (!sw.beast && h != SW_THREATEN) {        /* (Words: in its tongue, if it has one) */
        if (!ftongue[HUB->actor[k].faction & (NFACT - 1)][0]) {
            sw.result = SR_TONGUE;
            return;
        }
        strcpy (r->text, leads2 (k) ? "common" : ftongue[HUB->actor[k].faction & (NFACT - 1)]);
    }
    r->kind = RS_TEST;
    r->actor = 0;
    RS_TEST_PURPOSE (*r) = p;
    RS_TEST_HOW (*r) = 0;
    RS_TEST_STEPS (*r) = st;
    r = hub_call (r, T_REFEREE);
    sw.grade = RS_TEST_GRADE (*r);
    p = RS_TEST_CANT (*r);
    r->state = REQ_FREE;
    if (p == 2) {
        sw.result = SR_TONGUE;                  /* (Not one the character speaks) */
        sw.grade = 0;
        return;
    }
    sw.t = h == SW_THREATEN ? 50 : 100;
    m = sw.grade == G_WELL ? 2 : sw.grade == G_PASS ? 1 : sw.grade != G_BADLY ? 0 : h == SW_DECEIVE ? -2 :
        h == SW_THREATEN ? -AT_ALLIED : -1;
    m += t;
    t = m < 0 ? AT_HOSTILE : m > cap[h] ? cap[h] : m;
    hub_map (0);
    HUB->actor[k].attitude = sw.now = t;
    if (t == AT_ALLIED) {
        md.aorder[k] = OR_FOLLOW;                  /* (Won over: it comes with the character) */
    }
}

/* A request to ally k (sw's order): follow (at a distance, if it's told: ix), wait, go its own way (an ally no more),
** fetch a thing (the UI's, its item and where it lay: slice 4.8's) */
static void __fastcall__ order (unsigned char k)
{
    struct actor* q;

    hub_map (0);
    q = &HUB->actor[k];
    if (q->attitude != AT_ALLIED) {
        sw.result = SR_NOT_ALLY;
        return;
    }
    if (!sw.order || (sw.order == OR_FETCH && !sw.item) || (sw.order >= OR_OPEN && (!sw.ix || q->body != BD_TWO))) {
        sw.result = SR_CANT;
        return;
    }
    sw.t = 20;
    if (sw.order == OR_FOLLOW) {
        md.akeep[k] = (md.akeep[k] & AK_TAKE) | (sw.ix < 8 ? sw.ix : 8);       /* (Its distance, if it's told one: slice 4.8's) */
    } else if (sw.order >= OR_FETCH) {
        md.afetch[k] = sw.item;                    /* (A thing to fetch: the UI's, where it lay; a door's errand, its */
        md.afx[k] = sw.ix;                         /*   square: 2026-11-02) */
        md.afy[k] = sw.iy;
        I_TAKE_WANT (im) = 0;                      /* (What it saw lying before forgotten, a take of nothing, the world's:
                                                **   its dig_t cleared, its offsets from a square of its own take's in
                                                **   afx, afy, its errand's now; however it's let go after, never read
                                                **   from its errand's square: take_way's, aim's second round) */
        I_TAKE_THING (im) = 0;
        I_TAKE_DOING (im) = I_TAKE_FACE (im) = 0xFF;
        post (I_TAKE, k + 1);
    }
    if (sw.order == OR_HOME) {
        q->attitude = sw.now = AT_FRIENDLY;
        md.aorder[k] = OR_NONE;
    } else {
        md.aorder[k] = sw.order;
    }
}

void __fastcall__ give_name (unsigned char k);  /* (Part minds_swayed's, below: s_sway's, part sway's room, 2026-11-23) */
void __fastcall__ minded (unsigned char k);    /* (Part minds_swayed's, below: woken, goaded; to all in earshot) */

/* The UI's request answered */
void s_sway (void)
{
    struct actor* q;
    unsigned char k, n = 0;

    hub_map (0);
    memcpy (&sw, &HUB->sway, sizeof sw);
    if (sw.kind >= SW_BUY || (sw.actor & SWA_MEANT)) {
        n = sw.actor & ~SWA_MEANT;              /* (The market's: its actor found, plus 1, 2026-11-02; or the one a
                                                **   capital named, the user's designators, 2026-11-06: "talk to B") */
    }
    sw.result = SR_OK;
    sw.grade = 0;
    sw.t = 0;
    sw.name[0] = 0;
    sw.beast = 0;
    sw.actor = 0;
    if (sw.kind == SW_ORDER && !sw.word[0]) {   /* (To every ally in earshot) */
        for (k = 0; k < NACTORS; ++k) {
            hub_map (0);
            q = &HUB->actor[k];
            if (q->name[0] && q->attitude == AT_ALLIED && q->sn == pcs && apart (q->x - pcx, q->y - pcy) <= 12 &&
                q->doing != DO_DOWN && (!n || sw.order < OR_FETCH)) {   /* (A thing fetched, a door seen to, by one: the first) */          /* (Not one lying senseless: it hears nothing) */
                strcpy (sw.name, ++n == 1 ? q->name : "");
                order (k);
                rouse (k, 1 | ROUSE_SET);
            }
        }
        sw.result = n ? sw.result : SR_NONE;
    } else if (sw.order & SWO_ALL) {
        minded (NACTORS);                       /* (To all in earshot: a speech, a pretence: part minds_swayed's crowd, 2026-11-10) */
    } else if ((k = n ? n - 1 : meant (sw.word)) == 0xFF) {   /* (The market's: the one the goods were found on) */
        sw.result = SR_NONE;
    } else {
        q = &HUB->actor[k];
        if (n) {
            dist = apart (q->x - pcx, q->y - pcy);
        }
        strcpy (sw.name, q->name);
        sw.was = sw.now = q->attitude;
        kind_get (md.akind[k]);
        sw.beast = K.mind == M_BEAST;
        sw.actor = k + 1;
        if (sw.kind != SW_LOOK && ST_HID (HUB->pc.state)) {
            I_RISE_POS (im) = POS_HIDE | HD_FOUND;   /* (Words to one: it knows where it is, HOUSE.md's hiding oneself) */
            I_RISE_DOING (im) = q->doing;
            I_RISE_FACE (im) = q->face;
            post (I_RISE, k + 1);
        }
        switch (q->doing == DO_DOWN && sw.kind ? 0xFF : sw.kind) {
        case 0xFF:
            sw.result = SR_DOWN;                /* (Senseless: it hears nothing, it takes no request, till it comes
                                                **   round, 2026-10-29) */
        case SW_LOOK:
            break;
        case SW_NAME:
            give_name (k);
            break;
        case SW_ORDER:
            order (k);
            break;
        case SW_WAKE:                           /* (A sleeper woken, one goaded: part minds_swayed's provoke, */
        case SW_TAUNT:                          /*   2026-11-10) */
            minded (k);
            break;
        default:
            if (sw.kind >= SW_BUY) {
                gift (k);                       /* (The market, entertaining: part gifts's, 2026-11-02) */
            } else {
                influence (k);
            }
            break;
        }
        rouse (k, 1 | ROUSE_SET);               /* (It sees to what's changed at once) */
        md.sgen[k] = 0;
    }
    settle ();
    memcpy (&HUB->sway, &sw, sizeof sw);       /* (The reply whole, then the state that shows it) */
    hub_reply (&HUB->sway);
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ---- The minds, the verbs plan's batch B3 (2026-11-10, DECISIONS.md's "Words said, a knock, the minds swayed"):
** s_sway's, part minds_swayed's (its own: part sway's room, part gifts's swap area full) */
#pragma code-name (push, "SW_minds_swayed_CODE")
#pragma rodata-name (push, "SW_minds_swayed_RODATA")
#pragma static-locals (push, off)               /* (On the C stack: the main RAM's none) */

/* A test of the character's in the denizens' slot (purpose p, steps st), its words in tongue tg ("": none wanted): the
** grade, or 0x7F (a tongue it doesn't speak) */
static signed char __fastcall__ said_test (unsigned char p, signed char st, const char* tg)
{
    struct req* r;
    signed char g;

    hub_map (0);
    r = DSLOT;
    strcpy (r->text, tg);
    r->kind = RS_TEST;
    r->actor = 0;
    RS_TEST_PURPOSE (*r) = p;
    RS_TEST_HOW (*r) = 0;
    RS_TEST_STEPS (*r) = st;
    r = hub_call (r, T_REFEREE);
    g = RS_TEST_CANT (*r) == 2 ? 0x7F : RS_TEST_GRADE (*r);
    r->state = REQ_FREE;
    return g;
}

/* The tongue actor k is spoken to in: common to a leader of its people (kinds.txt's rank, a warden: part gifts's leads),
** else its faction's ("" none) */
static const char* __fastcall__ tongue_of (unsigned char k)
{
    unsigned char f;

    hub_map (0);
    f = HUB->actor[k].faction & (NFACT - 1);
    kx_get (md.akind[k]);
    kind_get (md.akind[k]);
    return X.rank != RK_FILE || (K.key[0] == 's' && K.key[4] == 'w') ? "common" : ftongue[f];
}

/* A sleeper woken (SW_WAKE: one beside it, the UI's walk over first): shaken awake, up and watching, turned to the
** character, its mind after it as its attitude has it (a foe beside it strikes; drawn on to it); not asleep, SR_CANT.
** One goaded (SW_TAUNT: within earshot, as words are): the book's Rhetoric (a beast's Animalcraft), no tongue wanted
** (jeers carry), at steps the easier the less it likes the character (hostile already, as far as that goes), by its kind's
** sway and its mind (the low the easier, the cunning the harder); a success makes it hostile, an ally no more, drawn on
** to the character from its post; a failure leaves it as it was.  Its kind in K (s_sway's) */
static void __fastcall__ provoke (unsigned char k)
{
    struct actor* q;

    hub_map (0);
    q = &HUB->actor[k];
    if (sw.kind == SW_WAKE) {
        if (q->doing != DO_SLEEP) {
            sw.result = SR_CANT;
            return;
        }
        if (dist > 1) {
            sw.result = SR_FAR;
            return;
        }
        I_ROUSE_DOING (im) = DO_WATCH;          /* (Awake: s_sway's rouse after, up a while) */
        I_ROUSE_FACE (im) = bearing (pcx - q->x, pcy - q->y);
        I_ROUSE_TENTHS (im) = 1;
        I_ROUSE_WHENEVER (im) = 1;
        post (I_ROUSE, k + 1);
        sw.t = 20;
    } else {
        if (K.mind == M_MINDLESS) {
            sw.result = SR_MINDLESS;
            return;
        }
        if (dist > (sw.beast ? 8 : 12)) {
            sw.result = SR_FAR;
            return;
        }
        if (sw.was == AT_HOSTILE) {
            sw.result = SR_AS_FAR;
            return;
        }
        sw.grade = said_test (sw.beast ? P_ANIMALS : P_PERSUADE, (signed char) (AT_INDIFFERENT - sw.was) + K.sway +
            (K.mind == M_LOW) - (K.mind == M_CUNNING), "");
        sw.t = 50;
        if (!G_OK (sw.grade)) {
            return;
        }
        hub_map (0);
        HUB->actor[k].attitude = sw.now = AT_HOSTILE;
        md.aorder[k] = OR_NONE;
    }
    md.lsx[k] = pcx;                               /* (Drawn on to the character: woken by it, goaded) */
    md.lsy[k] = pcy;
    md.drawn[k] = DRAWN_N;
}

/* Whether actor k hears the character's words to all (sw's: a speech, minded, awake, its faction a tongue; a pretence,
** a foe awake that senses it), within earshot (twelve squares, as words): how far, or 0xFF.  Its kind in K */
static unsigned char __fastcall__ hearer (unsigned char k)
{
    struct actor* q;
    unsigned d;

    hub_map (0);
    q = &HUB->actor[k];
    if (!q->name[0] || q->sn != pcs || q->doing == DO_DOWN || q->doing == DO_SLEEP ||
        (d = apart (q->x - pcx, q->y - pcy)) > 12) {
        return 0xFF;
    }
    kind_get (md.akind[k]);
    if (sw.kind == SW_DECEIVE) {
        if (q->attitude > AT_UNFRIENDLY) {
            return 0xFF;
        }
        doze (q);
        return senses (k) ? d : 0xFF;
    }
    return K.mind < M_LOW || !ftongue[q->faction & (NFACT - 1)][0] ? 0xFF : d;
}

/* To all in earshot (sw.order SWO_ALL), the nearest named in the reply: a speech (SW_PERSUADE, orate): one test of the
** book's Oratory in the nearest one's tongue, its grade each listener's who speaks that tongue as a persuasion's (a
** critical success two steps, a success one, a critical failure a step back), as far as friendly (a speech wins no
** ally); its tongue not the character's, SR_TONGUE; half a minute.  Dead or asleep feigned (SW_DECEIVE, pretend): an
** Acting test against each foe awake that senses the character (the cunning two steps the harder, the low one the
** easier, the mindless two), each fooled taking it for helpless while it lies still in its wait where it lay down
** (pcfeign, decide's: HOUSE.md's helpless rule).  The reply's ix those swayed or fooled, iy those it reached */
static void crowd (void)
{
    struct actor* q;
    unsigned char k, j = 0xFF, d, t = 0xFF, orate = sw.kind == SW_PERSUADE;
    signed char g = 0;

    sw.ix = sw.iy = 0;
    sw.word2[0] = 0;
    if (!orate) {
        memset (md.fooled, 0, sizeof md.fooled);
        fgx = pcx;
        fgy = pcy;
        fgon = 0;
    }
    for (k = 0; k < NACTORS; ++k) {
        if ((d = hearer (k)) < t) {
            t = d;
            j = k;
        }
    }
    if (j == 0xFF) {
        sw.result = SR_NONE;
        return;
    }
    hub_map (0);
    strcpy (sw.name, HUB->actor[j].name);
    sw.was = sw.now = HUB->actor[j].attitude;
    if (orate) {
        strcpy (sw.word2, tongue_of (j));
        g = sw.grade = said_test (P_ORATE, 0, sw.word2);
        if (g == 0x7F) {
            sw.result = SR_TONGUE;
            sw.grade = 0;
            return;
        }
        sw.t = 300;
    }
    for (k = 0; k < NACTORS; ++k) {
        if (hearer (k) == 0xFF) {
            continue;
        }
        if (!orate) {
            ++sw.iy;
            if ((md.fooled[k] = G_OK (said_test (P_ACT, K.mind == M_CUNNING ? -2 : K.mind == M_LOW ? 1 :
                K.mind == M_MINDLESS ? 2 : 0, ""))) != 0 && !sw.ix++) {
                hub_map (0);
                strcpy (sw.name, HUB->actor[k].name);   /* (The first fooled named) */
            }
            continue;
        }
        if (strcmp (tongue_of (k), sw.word2)) {
            continue;                           /* (Not its tongue: the words not understood) */
        }
        ++sw.iy;
        hub_map (0);
        q = &HUB->actor[k];
        t = q->attitude;
        d = g == G_WELL ? t + 2 : g == G_PASS ? t + 1 : g == G_BADLY && t ? t - 1 : t;
        if (d > AT_FRIENDLY) {
            d = t > AT_FRIENDLY ? t : AT_FRIENDLY;
        }
        if (d != t) {
            ++sw.ix;
            q->attitude = d;
            if (k == j) {
                sw.now = d;
            }
            rouse (k, 1 | ROUSE_SET);
            md.sgen[k] = 0;
        }
    }
}

/* A name given actor k (sw's word2, capitalised): a friend's or an ally's, kept in the head's names (s_sway's, part sway's
** till 2026-11-23: its room, the character's robbery's) */
void __fastcall__ s_give_name (unsigned char k)
{
    struct actor* q = &HUB->actor[k];
    unsigned char n;

    if (sw.was < AT_FRIENDLY || !sw.word2[0]) {
        sw.result = sw.word2[0] ? SR_NOT_ALLY : SR_CANT;
        return;
    }
    den_get (q->den);
    if ((n = name_of (D.id)) == NNAMES && (n = name_of (0)) == NNAMES) {
        sw.result = SR_CANT;                    /* (Names enough given) */
        return;
    }
    sw.word2[sizeof hd.names[0].name - 1] = 0;
    if (sw.word2[0] >= 'a' && sw.word2[0] <= 'z') {
        sw.word2[0] += 'A' - 'a';
    }
    hd.names[n].id = D.id;
    strcpy (hd.names[n].name, sw.word2);
    hub_map (0);
    strcpy (q->name, sw.word2);
}

/* Actor k caught robbing it, by the character (the world's: wfight.c's s_den_rob, one17b's; the user's, 2026-11-23, its
** mind's to decide): its attitude moved against it by its own nature, not always to hostile: a shy kind's a step (it
** keeps off), a bold one's or a killer's to hostile (it comes at it), any other's two steps, a mindless one's not at all;
** an ally's requests gone, one no more; drawn on to it, roused; its attitude shown, seen (DE_SEEM0 + it: "The bandit
** seems hostile now.") */
static void __fastcall__ robbed_by (unsigned char k)
{
    struct actor* q = &HUB->actor[k];
    unsigned char j;

    hub_map (0);
    kind_get (md.akind[k]);
    if (K.mind != M_MINDLESS) {
        j = K.flags & K_SHY ? 1 : (K.flags & K_BOLD) || (K_HELP (K) & H_KILLS) ? AT_ALLIED : 2;
        q->attitude = q->attitude > j ? q->attitude - j : AT_HOSTILE;
    }
    if (q->attitude < AT_ALLIED) {
        md.aorder[k] = OR_NONE;
    }
    md.lsx[k] = pcx;
    md.lsy[k] = pcy;
    md.drawn[k] = DRAWN_N;
    md.sgen[k] = 0;
    I_GOTO_DOING (im) = I_GOTO_FACE (im) = 0xFF;
    I_GOTO_X (im) = q->x;
    I_GOTO_Y (im) = q->y;
    I_GOTO_HEARD (im) = DE_SEEM0 + q->attitude;
    I_GOTO_LOUD (im) = 1;
    post (I_GOTO, k + 1);
    rouse (k, 0);
}

/* s_sway's: actor k woken or goaded (SW_WAKE, SW_TAUNT); NACTORS, words to all in earshot (sw.order SWO_ALL); k | 0x80, it
** caught the character robbing it (the minds' fought, s_harmed's).  (The
** character's robbery the world's since one17b's: its intent, wfight.c's s_den_rob; caught, taken to heart, s_harmed's) */
void __fastcall__ s_minded (unsigned char k)
{
    if (k == NACTORS) {
        crowd ();
    } else if (k & 0x80) {
        robbed_by (k & 7);
    } else {
        provoke (k);
    }
}
#pragma static-locals (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

/* The swapped parts' images read into banks of its own (dir/dq0d.ovl: dq0d.cfg's OV1 ... OV7, as make.js packs
** them, ../dq0/ovlpack.js: each bank packed, read and unpacked in place by the unpack library, the linker's fill ($FF)
** put back after its bytes), all of it the game's library's (modules/dq0lib, ../dq0/dq0lib.inc: 2026-11-09): 0, or
** not 0; and a number's digits, its NUM (the task's arguments) */
unsigned char __fastcall__ ovl_load (const char* dir);
unsigned char __fastcall__ num (const char* s);

#pragma code-name (push, "SW_records_CODE")
#pragma rodata-name (push, "SW_records_RODATA")

/* The task begun (argv: its hub, the world's task, its library's directory, dir; main's, the main RAM's room, 2026-11-06),
** its banks had, the hub attached: the kinds read in (dir's), the theme's denizens, the records new or the game's kept
** ones read back: 0, or -1 */
#pragma code-name (push, "SW_start_CODE")
#pragma rodata-name (push, "SW_start_RODATA")

int __fastcall__ s_start (char** argv)
{
    struct bank_fn* h;
    unsigned char f, k;
    int fd;
    const char* dir = argv[3];

    if ((fd = hy_banks_alloc (2)) < 0 || hub_attach (num (argv[1]), num (argv[2]))) {
        return -1;
    }
    kb = fd;
    pb = fd + 1;
    rseed (HUB->seed ^ 0x2B7E1516UL ^ (unsigned long) HUB->dice << 16);          /* (The minds' dice, their own: grow's) */
    mbase = xs_seed;                            /* (Their keys' base: mkey's) */
    if (kinds_load (dir)) {
        return -1;
    }
    hub_map (0);
    if (HUB->savedir[0] && strlen (HUB->savedir) + sizeof THEME_FILE < sizeof pgthm && strlen (dir) + 12 < sizeof pgbp &&
        (fd = open (strcat (strcat (strcpy (pgthm, HUB->savedir), "/"), THEME_FILE), O_RDONLY)) >= 0) {
        close (fd);                             /* (A theme file: its inhabitants, if it has any, popgen's) */
        pga.lib = dir;
        pga.theme = pgthm;
        pga.att = piece;                        /* (Its factions' attitudes, relations, first kinds: through the
                                                **   files' pieces, taken only if there are any) */
        pga.rel = piece + POP_NFACT;
        pga.first = piece + POP_NFACT * (POP_NFACT + 1);
        pga.lair = pgl;
        if (bank_setup (strcat (strcpy (pgexp, dir), "/dq0d.exp"), 0x60, 16) ||
            (h = bank_fn (strcat (strcpy (pgbp, dir), "/popgen.bp"), "pg_load")) == 0 ||
            !bank_call (h, unsigned char __fastcall__ (*) (struct pgarg*), &pga) ||
            (pgs = bank_fn (pgbp, "pg_stratum")) == 0) {
            bank_flush ();                      /* (None: its bank given back, the stand-in's populations) */
        } else {
            memcpy (fatt0, piece, NFACT);
            memcpy (frel, piece + POP_NFACT, NFACT * NFACT);
            for (f = 1; f < NFACT; ++f) {       /* (Each its first kind's stand-in faction's tongue, from its record:
                                                **   the history's factions past a stand-in's 7 too, 2026-10-29) */
                kind_get (piece[POP_NFACT * (POP_NFACT + 1) + f]);
                hy_bank (kb);
                k = K.faction < KINDS[0].styles ? K.faction : 0;
                memcpy (ftongue[f], ((struct faction*) (KINDS + nkinds) + k)->tongue, sizeof ftongue[0]);
                hub_map (0);
            }
        }
    }
    hub_map (THEME_BANK);                       /* (The theme's denizens: which of the kinds) */
    tdens = THEME->dens;
    chunks_init (ASK_DENIZENS);
    hy_bank (pb);
    memset (POP, 0, 0x2000);
    hub_map (0);
    memcpy (hd.fatt, fatt0, sizeof hd.fatt);    /* (A new game's: the factions as the character first meets them) */
    hd.magic = DN_MAGIC;
    if (HUB->resume) {
        keep (1);
    }
    return 0;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

#pragma code-name (pop)
#pragma rodata-name (pop)

int main (int argc, char* argv[])
{
    static unsigned lpx, lpy;
    static unsigned char lpl, lpn, ln;
    static unsigned long done_at;
    static unsigned char gone, g, act;
    unsigned char* p;

    if (argc < 4 || ovl_load (argv[3]) || start (argv)) {   /* (Its banks, the hub, the kinds: part start's) */
        return 1;
    }
    wplace = HUB->eq_head;                      /* (Its events from now on) */
    dplace = fplace = HUB->dq_head;
    while (hub_map (0), !HUB->quit) {
        while (hy_sem_try (HUB->sem[T_DENIZENS]) == 0) {
        }
        if (HUB->scene_m != HUB->scene_d) {
            scene ();                           /* (A test's scene, the minds' part after the world's, no actor's
                                                **   copy in hand: part scene's) */
        }
        settle ();                              /* (Its intents the world's, as it goes on) */
        sw_busy = hub_posted (&HUB->sway) | hub_posted (&HUB->dsave) | (HUB->scene != HUB->scene_d);   /* (Something
                                                **   waits on the minds: a copy of theirs doesn't wait for the UI's
                                                **   line, swap.inc's sw_slice; rt1's) */
        ++HUB->beat[T_DENIZENS];                /* (Round to its loop's top, settled: the world's lockstep's quiet waits
                                                **   on that, not on its growing a stratum below; lock2's, D17's) */
        if (hub_posted (&HUB->dsave)) {         /* (The UI's asked for a save) */
            keep (0);
            hub_reply (&HUB->dsave);
        }
        turns = !HUB->tpr;
        g = HUB->den_go;
        act = !turns || g != gone;              /* (At the turns pace, only in its turn: the world's word, den_go) */
        if (held ()) {
            act = 0;                            /* (The UI's first: held's) */
        }
        if (act || hub_posted (&HUB->sway)) {
            now = hub_now ();
            mkey (MK_MINDS, now);               /* (The minds' own dice at this moment, and the UI's ways with one) */
            pcx = HUB->pc.x;
            pcy = HUB->pc.y;
            if (pcs != HUB->pc.sn) {
                pcs = HUB->pc.sn;
                sync_strata ();                 /* (Its stratum's record in its slot: the world may have made way for
                                                **   it there) */
                hub_map (0);
            }
            pcbusy = HUB->pc.ready > now;       /* (Busy: not pc_noise + 1, 0 as it's 0xFF, the senses' to reckon by
                                                **   its pace, slice 4.5's fault: a busy character taken for idle,
                                                **   one senseless not helpless, struck on, never robbed) */
            pcrest = pcbusy && (HUB->pc_task.kind == LT_WAIT || HUB->pc_task.kind == LT_SLEEP) && !HUB->pc_task.asking;
            pclie = pcrest && (HUB->pc_task.kind == LT_SLEEP || (HUB->pc.pos & ~POS_CROUCHED));
            pcdead = (HUB->pcsum.cond & C_DEAD) != 0;
            pchelp = (HUB->pcsum.cond & C_STUNNED) || ((HUB->pcsum.cond & C_UNCONSCIOUS) && (pcbusy || HUB->pc.doing)) ||
                (pcbusy && HUB->pc.doing);        /* (Or knocked out by no wound, the world's alone: a gas's, one15's) */
                                                /* (Senseless, as the world has it (DO_DOWN) though its busy time's only
                                                **   its next shock roll's, a round on: felled1, 2026-11-21) */
            if ((pcfeign = pcx == fgx && pcy == fgy && HUB->pc.pos == POS_PRONE && HUB->pc_task.kind == LT_WAIT) != 0) {
                fgon = 1;                       /* (Feigning, seen so: its pretence over as it isn't, 2026-11-10) */
            } else if (fgon || pcx != fgx || pcy != fgy) {
                fgx = fgon = 0;
            }
            if (!(pclit = HUB->alight[0] != 0) && DONE (pcs) && (p = at (pcs, pcx, pcy)) != 0) {
                pclit = (*p & T_VIS) != 0;      /* (Lit where it stands: a room's light, a lamp put down) */
            }
            hub_map (0);
        }
        if (act) {
            if (now >= nextq) {                 /* (The traces' clock: a TQ gone by; a long wait's coarse turn's,
                                                **   ten minutes, each of them) */
                nowq += 1 + ((unsigned) now - (unsigned) nextq) / TQ;   /* (Sixteen bits: a turn ten minutes on
                                                **   at most) */
                nextq = now + TQ;
            }
            if (pcx != lpx || pcy != lpy) {
                pcq = nowq;                     /* (Come onto a square: its stay there begun) */
                pcstay = 0;
            } else if (pcstay < 2) {
                pcstay = TR_MORE ((unsigned char) (nowq - pcq + 1));
            }
        }
        ln = pclit | pcstay << 1 | (HUB->pc_going != 0) << 3 | (HUB->pc_task.kind == LT_SLEEP) << 4 |
            ((HUB->pc.state + 0x1E) & 0x20);    /* (Hidden: its state's ST_HID not 0, the state 3 to 17, | 0x20) */
        if (act && (pcx != lpx || pcy != lpy || ln != lpl ||
            (HUB->pc_going && HUB->pc_noise != lpn))) {   /* (Moving or not, and how loud: what the senses hear of
                                                **   it, asleep the quieter, slice 4.5's; not its being busy, a turn's, a word's: its
                                                **   senses' answer the same, the senses not asked again) */
            lpx = pcx;                          /* (The character changed: each actor senses it again; its stay's
                                                **   scent too) */
            lpy = pcy;
            lpl = ln;
            lpn = HUB->pc_noise;
            if (!++sense_gen) {
                sense_gen = 1;
            }
        }
        if (hub_posted (&HUB->sway)) {          /* (The UI's: the character's way with a denizen) */
            sway ();
        }
        grow ();                                /* (In its turn or not: the world waits for a new stratum's) */
        if (act) {
            struck |= fought ();                /* (The character's blows: the slice's first, the world's) */
            if (DONE (pcs)) {
                hear ();
                tend ();
            }
            if (turns || now - done_at >= 50) {
                gone = g;                       /* (Its turn done, its intents in: the turns pace goes on; at the
                                                **   others, now and then, the world's bleeding seen to) */
                done_at = now;
                I_DONE_TURN (im) = g;
                I_DONE_NOW (im) = now;
                post (I_DONE, 0);
            }
        }
        hub_map (0);
        ++HUB->beat[T_DENIZENS];
        hub_sleep (HUB->tpr && HUB->ui_cmd ? 40 : 10);  /* (Asleep on the doorbell: a request, an event, the clock
                                                **   moved on at the turns pace, wakes it at once; a command's answer in
                                                **   hand at the real paces, four times as long, the answer's tasks the
                                                **   CPU, its minds held meanwhile anyway: 2026-11-18) */
    }
    return 0;
}

/* ==== The records paged (see its head), what every call wants: part populations's, with populate that calls them most (part
** 3's till 2026-11-04, the swap study's: parts populations and placing and records put each other out, a third of this task's copies, a
** tenth of part placing's bytes run); a region not in the table, and one put out to make room, part regions's */
#pragma code-name (push, "SW_populations_CODE")
#pragma rodata-name (push, "SW_populations_RODATA")

unsigned char rsn, rrx, rry;                    /* (A region: found, written, read) */
static unsigned char ksn, krx, kry;             /* (The region at hand: not put out to make room for its own) */
char vpth[56];

/* Region rsn, rrx, rry's entry in the table, or 0xFF (a free one, rfree: 0xFF none: the record store's) */
#pragma data-name (push, "SW_populations_RODATA")
static struct rpt drt = { RP_FIND, NDREG, sizeof hd.reg[0], 0x07, hd.reg, 3 /* (its stamp) */ };
#pragma data-name (pop)
unsigned char rfree;
unsigned char s_reg_find (void)
{
    unsigned char f;

    hub_map (0);
    drt.nf = HUB->small ? 2 : NDREG;            /* (dq0 -C: two, the tests' put out soon) */
    drt.k[0] = rsn + 1;
    drt.k[1] = rrx;
    drt.k[2] = rry;
    f = rp_x (&drt);
    rfree = drt.free;
    return f;
}

unsigned char reg_find (void);                  /* (Its stub: part populations's) */
unsigned char make_room (void);                 /* (Part regions's) */
unsigned char __fastcall__ reg_load (unsigned char sn, unsigned char rx, unsigned char ry);

/* A free record's place (lair 1: a lair's, else a denizen's), the first: its place (the records used up to it), or
** 0xFF (none to be made: no folder) */
unsigned char __fastcall__ s_rec_new (unsigned char lair)
{
    unsigned char i, n = lair ? NLAIRS : NDENS;

    do {
        for (i = 0; i < n; ++i) {
            hy_bank (pb);
            if (!(lair ? POP->lair[i].kind : POP->den[i].kind)) {
                hub_map (0);
                if (lair && i >= hd.nlairs) {
                    hd.nlairs = i + 1;
                } else if (!lair && i >= hd.ndens) {
                    hd.ndens = i + 1;
                }
                return i;
            }
        }
        hub_map (0);
    } while (make_room ());
    return 0xFF;
}

/* Region sn, rx, ry wanted: in the cache (its file's records read in, if it has one, and it's not in the cache yet;
** an entry for it in the table, one put out for it if it must: part regions's), its stamp the newest: 1, or 0 (no room) */
unsigned char __fastcall__ s_reg_need (unsigned char sn, unsigned char rx, unsigned char ry)
{
    unsigned char k;

    rsn = sn;
    rrx = rx;
    rry = ry;
    if ((k = s_reg_find ()) != 0xFF) {
        hd.reg[k].stamp = ++hd.rstamp;
        return 1;
    }
    return reg_load (sn, rx, ry);
}

/* The regions round the character's (one each way, on its stratum) wanted, as it comes into one */
void s_dneed (void)
{
    unsigned char x, y, cx = pcx >> 8, cy = pcy >> 8, r;

    hub_map (0);
    r = !HUB->small;                            /* (dq0 -C: its own region alone) */
    for (y = cy >= r ? cy - r : 0; y <= cy + r && y >= cy - r; ++y) {
        for (x = cx >= r ? cx - r : 0; x <= cx + r && x >= cx - r; ++x) {
            s_reg_need (pcs, x, y);
        }
    }
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part regions: a region not in the table, read in; one put out to make room (part placing's till 2026-11-04) */
#pragma code-name (push, "SW_regions_CODE")
#pragma rodata-name (push, "SW_regions_RODATA")

#pragma bss-name (push, "BSS")
static struct rpk dn_kind;                      /* (Its versions counted: the main RAM's) */
#pragma bss-name (pop)
#pragma bss-name (push, "SW_regions_RODATA")    /* (rp.inc's block, the part's own) */
#define RP_STATIC       static
#define RP_KIND         dn_kind
#include "../dq0/rp.inc"
#pragma bss-name (pop)

/* The region of the denizen in D (its square's; not placed, its lair's) into rsn, rrx, rry */
static void den_region (void)
{
    if (D.flags & (D_OUT | D_ACTOR | D_DEAD)) {
        rsn = D.sn;
        rrx = D.x >> 8;
        rry = D.y >> 8;
    } else {
        rsn = D.lsn;
        rrx = D.lrx;
        rry = D.lry;
    }
}

/* The table's entry for region rsn ... made (its stamp the newest) */
static void __fastcall__ reg_add (unsigned char k)
{
    hd.reg[k].sn = rsn + 1;
    hd.reg[k].rx = rrx;
    hd.reg[k].ry = rry;
    hd.reg[k].stamp = ++hd.rstamp;
}

/* Region k of the table put out: its lairs and its denizens written (dnSXXYY.dat, a new version: each record after its
** tag, 0 a lair's, 1 a denizen's), their places freed, its entry too: 1, or 0 (no folder) */
static unsigned char __fastcall__ reg_out (unsigned char k)
{
    static unsigned char tag;
    unsigned char sn = hd.reg[k].sn - 1, rx = hd.reg[k].rx, ry = hd.reg[k].ry, i;
    unsigned n = 0;
    int fd;

    for (i = 0; i < hd.ndens; ++i) {
        den_get (i);
        den_region ();
        if ((D.flags & D_ACTOR) && rsn == sn && rrx == rx && rry == ry) {
            return 0;                           /* (An actor's: kept) */
        }
    }
    if (!rp_name (vpth, "dn", sn, rx, ry) || (fd = rp_make (vpth, 2)) < 0) {
        return 0;
    }
    for (i = 0, tag = 0; i < hd.nlairs; ++i) {
        lair_get (i);
        if (L.kind && L.sn == sn && L.rx == rx && L.ry == ry) {
            write (fd, &tag, 1);
            write (fd, &L, sizeof L);
            ++n;
            L.kind = 0;
            lair_put (i);
        }
    }
    for (i = 0, tag = 1; i < hd.ndens; ++i) {
        den_get (i);
        den_region ();
        if (D.kind && rsn == sn && rrx == rx && rry == ry) {
            write (fd, &tag, 1);
            write (fd, &D, sizeof D);
            ++n;
            D.kind = 0;
            den_put (i);
        }
    }
    rp_done (fd, n);
    hd.reg[k].sn = 0;
    return 1;
}

/* The table's entry least lately wanted that isn't round the character's region (one each way, on its stratum) nor
** the region at hand, put out: 1, or 0 */
/* (make_room's: the lair and the denizen at hand kept, the records put out read through L and D) */
static struct lair sl;
static struct den sd;
#pragma data-name (push, "SW_regions_RODATA")
static struct rpt dro = { RP_OLDEST, NDREG, sizeof hd.reg[0], 0x07, hd.reg, 3 /* (its stamp) */, RTF_HAND, 0, { 0 }, 0, 0, 0, 0, 0, 1, 2 };   /* (The table: the one made way for) */
#pragma data-name (pop)
unsigned char s_make_room (void)
{
    unsigned char b;

    hub_map (0);
    dro.r = !HUB->small;                        /* (Those one each way kept; dq0 -C, its own alone: the record
                                                **   store's) */
    dro.vsn = pcs + 1;
    dro.vx = pcx >> 8;
    dro.vy = pcy >> 8;
    dro.k[0] = ksn + 1;
    dro.k[1] = krx;
    dro.k[2] = kry;
    if ((b = rp_x (&dro)) == 0xFF) {
        return 0;
    }
    memcpy (&sl, &L, sizeof L);
    memcpy (&sd, &D, sizeof D);
    b = reg_out (b);
    memcpy (&L, &sl, sizeof L);
    memcpy (&D, &sd, sizeof D);
    return b;
}

unsigned char __fastcall__ s_reg_load (unsigned char sn, unsigned char rx, unsigned char ry)
{
    static unsigned char tag;
    unsigned char k, i;
    int fd;

    ksn = sn;
    krx = rx;
    kry = ry;
    if (rfree == 0xFF && (!s_make_room () || (rsn = sn, rrx = rx, rry = ry, reg_find (), rfree == 0xFF))) {
        return 0;
    }
    k = rfree;
    rsn = sn;
    rrx = rx;
    rry = ry;
    reg_add (k);
    if (rp_name (vpth, "dn", sn, rx, ry) && (fd = rp_open (vpth, 2)) >= 0) {
        while (read (fd, &tag, 1) == 1) {
            if (tag) {
                if (read (fd, &D, sizeof D) != sizeof D || (i = rec_new (0)) == 0xFF) {
                    break;
                }
                D.flags &= ~D_ACTOR;
                den_put (i);
            } else {
                if (read (fd, &L, sizeof L) != sizeof L || (i = rec_new (1)) == 0xFF) {
                    break;
                }
                lair_put (i);
            }
        }
        close (fd);
    }
    hub_map (0);
    return 1;
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part records: the regions round the character wanted, and the records kept */
#pragma code-name (push, "SW_records_CODE")
#pragma rodata-name (push, "SW_records_RODATA")

/* (Part placing's, a copy of its own) */
/* The region of the denizen in D (its square's; not placed, its lair's) into rsn, rrx, rry */
static void den_region4 (void)
{
    if (D.flags & (D_OUT | D_ACTOR | D_DEAD)) {
        rsn = D.sn;
        rrx = D.x >> 8;
        rry = D.y >> 8;
    } else {
        rsn = D.lsn;
        rrx = D.lrx;
        rry = D.lry;
    }
}

/* (Part bodies's since 2026-10-31: part records's room, then the main RAM's) The places kept lit (the hub's KEPT_AT) written to the
** save's dens.dat, after the records' bank (fd), a piece at a time through the main RAM; or read back (back: nothing
** there, none) */
#pragma code-name (push, "SW_bodies_CODE")
#pragma code-name (push, "SW_bodies_rare_CODE")
#pragma rodata-name (push, "SW_bodies_rare_RODATA")
void __fastcall__ s_kept_file (int fd, unsigned char back)
{
    unsigned off, n;

    for (off = 0; off < sizeof (struct kept); off += n) {
        n = sizeof (struct kept) - off < sizeof piece ? sizeof (struct kept) - off : sizeof piece;
        if (back && read (fd, piece, n) != n) {
            memset (piece, 0, n);
        }
        hub_map (DEN_BANK);
        if (back) {
            memcpy ((char*) KEPT_AT + off, piece, n);
        } else {
            memcpy (piece, (char*) KEPT_AT + off, n);
            write (fd, piece, n);
        }
    }
    hub_map (0);
}
#pragma code-name (pop)
#pragma rodata-name (pop)
#pragma code-name (pop)

/* ---- The records kept (back: read again), the save folder's dens.dat: the bank a piece at a time, through the
** main RAM (the actors' places written back first; read back, none an actor yet; none read but this version's); and
** after it the places kept lit (the hub's KEPT_AT) */
void __fastcall__ s_keep (unsigned char back)
{
    unsigned off;
    unsigned char k;
    int fd;

    hub_map (0);
    if (!HUB->savedir[0]) {
        return;
    }
    strcpy (vpth, HUB->savedir);
    strcat (vpth, "/dens.dat");
    if ((fd = back ? open (vpth, O_RDONLY) : open (vpth, O_WRONLY | O_CREAT | O_TRUNC, 0644)) < 0) {
        return;
    }
    if (!back) {
        for (k = 0; k < NACTORS; ++k) {
            hub_map (0);
            if (HUB->actor[k].name[0]) {
                write_back (k);
                den_put (a.den);
            }
        }
        hy_bank (pb);
        memcpy (POP, &hd, sizeof hd);
    } else if (read (fd, piece, 2) != 2 || *(unsigned*) piece != DN_MAGIC) {
        close (fd);
        return;
    } else {
        lseek (fd, 0, SEEK_SET);
    }
    for (off = 0; off < 0x2000; off += sizeof piece) {
        if (back) {
            if (read (fd, piece, sizeof piece) != sizeof piece) {
                memset (piece, 0, sizeof piece);
            }
            hy_bank (pb);
            memcpy ((char*) 0x8000 + off, piece, sizeof piece);
        } else {
            hy_bank (pb);
            memcpy (piece, (char*) 0x8000 + off, sizeof piece);
            write (fd, piece, sizeof piece);
        }
    }
    kept_file (fd, back);
    close (fd);
    if (back) {
        hy_bank (pb);
        memcpy (&hd, POP, sizeof hd);
        for (k = 0; k < hd.ndens; ++k) {
            den_get (k);
            D.flags &= ~D_ACTOR;
            den_put (k);
        }
    }
    hub_map (0);
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part morale: morale (HOUSE.md's morale, for review; DECISIONS.md's the user's of 2026-10-29: "any intelligent
** creature should modify the morale field around itself").  Each intelligent actor (a mind low, average or cunning:
** no beast, nothing mindless) sways the courage of those about it by its influence: its rank in its faction (kinds.txt's:
** the rank and file, a captain, a lord or a spiritual leader) and its influence skill (the referee's summary's lead:
** Oratory or Rhetoric), for its friends (its kind, its faction) and against its foes (a faction hostile to theirs: and
** any foe mightier than one, by its power, its fearsomeness), less with distance, by how it's doing (wounded, half;
** berserk, twice; fleeing, a friend's turned against them; fallen, gone; a foe's either, none); the character too, by
** its own (its allies its friends, those hostile to it its foes).  A friend's counts the more as one has been long with its
** band (its time served and its contact: the bonds about it).  And bonds upward: each subordinate's to its leaders
** (its band's head in its lair, its faction's above that, wherever they are), by the leader's rank, the time they've
** had together (the leader's own a new leader's less) and how much they're together (contact: a band living with its
** leader every day, others each time they're near; aged by the clock).  All of it is reckoned only as a test is made
** (or may be: an actor's heart, as it engages, and as one near it falls), never kept up as things go: the field and
** the bonds held to the book's band (twenty points either way), the situation besides (a friend fallen about it, the
** book's bad situation; none left standing, desperate).  A fall (dismay): each of the fallen's kin that knows of it
** (hears the fight's din: its hearing, a fight as loud as the world's blows; not one senseless) tests at once (not one
** fleeing already), the fallen's influence gone, its bond to it gone if it was its leader (dead: known lost from then,
** its record's D_LOST; one that doesn't know of it keeps its bond, the fall unfelt till it's known: told, the hook). */
#pragma code-name (push, "SW_morale_CODE")
#pragma rodata-name (push, "SW_morale_RODATA")
#pragma bss-name (push, "SW_morale_RODATA")     /* (Its locals the part's own: the main RAM's room) */
#pragma register-vars (push, on)                /* (Its records' pointers in the zero page) */

#define FIELD_R         8                       /* Squares an actor's influence reaches (all of it beside one, half at
                                                **   five, falling off with distance: falloff) */
#define FALL_LOUD       5                       /* A fall's din (the world's blows', wfight.c's LOUD_FIGHT) */
#define WEEK_HI         92                      /* A week, the clock's high words (65536 tenths each) */
#define FULL_WEEKS      128                     /* The weeks together that make a bond's time whole (some two and a
                                                **   half years: the bonds' scale, 0-128) */
#define CONTACT_UP      16                      /* A bond's contact the more each time an actor's near its leader */
#define FIELD_MAX       20                      /* The field and the bonds held to the book's band (points) */
#define SEEN_SLAIN      10                      /* A friend seen to fall: the book's bad situation (points), */
#define DESPERATE       20                      /*   none of its friends left standing about it, desperate */
#define RALLY_LOUD      6                       /* A successor's rallying shout (a fight's din is 5) */

static const unsigned char rankw[3] = { 2, 5, 10 };    /* A rank's weight (points): the rank and file, a captain, a lord
                                                **   or a spiritual leader (its influence, a sixteenth of its skill
                                                **   more; and its bonds' whole) */
static const unsigned char falloff[FIELD_R + 1] = { 255, 255, 205, 171, 146, 128, 114, 102, 93 };   /* (An
                                                **   influence's 256ths at each distance: four over the squares and
                                                **   three) */
static unsigned tb;                             /* (times') */
static unsigned char krank[SND_KINDS];          /* (Each kind's rank: ranks') */
static unsigned weeks;                          /* (The game's weeks gone) */
static unsigned char l1, l2;                    /* (A record's leaders, chain's: its band's head, its faction's above it;
                                                **   0xFF none) */
static struct actor tp, tq;                     /* (The one reckoned for, and another about it: copied out) */
static unsigned char gi;                        /* (The actor grab copies) */
static unsigned char rj, rfallen, rgone;        /* (reckon's: the one reckoned for, the one fallen, the bond gone) */
static unsigned char js, jc, jq;                /* (Its time served and its contact, 0-128 each, and its band's
                                                **   familiar: their mean) */
static unsigned char fw, fd;                    /* (An influence's weight, points, and its distance) */
static int rf;                                  /* (The field as it's reckoned) */
static signed char mf, mb;                      /* (The last reckoning's field and bonds, points) */
static unsigned char nfr, ndown;                /* (And its friends standing about it, and down) */

/* Each kind's rank, and the weeks gone (each entry's first: the part's data are its own while it's in) */
static void ranks (void)
{
    static unsigned char k;

    for (k = 0; k < nkinds && k < SND_KINDS; ++k) {
        kx_get (k);
        krank[k] = X.rank;
    }
    weeks = NOW_HI / WEEK_HI;
}

/* a times tb (16 bits: no library multiplying for the main RAM to keep) */
static unsigned __fastcall__ times (unsigned char a)
{
    static unsigned r, s;

    for (r = 0, s = a; tb; tb >>= 1, s <<= 1) {
        if (tb & 1) {
            r += s;
        }
    }
    return r;
}

/* A bond's time (0-128): w weeks served as the game began, the game's weeks since on them, FULL_WEEKS at most */
static unsigned char __fastcall__ tpart (unsigned char w)
{
    static unsigned t;

    t = w + weeks;
    return t >= FULL_WEEKS ? FULL_WEEKS : t;
}

/* Actor gi copied out (into t), the hub's header in the window */
static void __fastcall__ grab (struct actor* t)
{
    hub_map (0);
    memcpy (t, &HUB->actor[gi], sizeof *t);
}

/* Record q's rank: its kind's, or a successor's post's if it's known (see) */
static unsigned char __fastcall__ rank_of (const struct den* q, unsigned char see)
{
    return see && D_RANK (q->flags) > krank[q->kind & (SND_KINDS - 1)] ? D_RANK (q->flags) : krank[q->kind & (SND_KINDS - 1)];
}

/* Record d's rank, its post's (the field's: an actor seen at its post) */
static unsigned char __fastcall__ rrank (unsigned char d)
{
    hy_bank (pb);
    d = rank_of (&POP->den[d], 1);
    hub_map (0);
    return d;
}

/* A successor's tenure (0-128): the weeks since it took its post (its serve the week it did) */
static unsigned char __fastcall__ tenure (unsigned char w)
{
    w = (unsigned char) weeks - w;
    return w > FULL_WEEKS ? FULL_WEEKS : w;
}

/* Record d's leaders (l1, l2): the nearest rank above its own in its lair (its band's head), and its faction's highest
** above that (wherever it is); a dead one counted while it doesn't know of a loss (D_LOST), a successor at
** its post only once it does; D its record's after, the hub's header in the window */
static void __fastcall__ chain (unsigned char d)
{
    register struct den* q = POP->den;
    static unsigned char i, b1, b2, r, r0, dead;

    den_get (d);
    b2 = r0 = rank_of (&D, 1);
    b1 = 0xFF;
    dead = D.flags & D_LOST ? D_DEAD : 0;       /* (Dead and known: no leader; and its successor known) */
    l1 = l2 = 0xFF;
    hy_bank (pb);
    for (i = 0; i < hd.ndens; ++i, ++q) {
        if (q->kind && q->fac == D.fac && i != d && !(q->flags & dead) && (r = rank_of (q, dead)) > r0) {
            if (q->lid == D.lid && r < b1) {
                b1 = r;                         /* (Its band's head: the nearest rank above it in its lair) */
                l1 = i;
            }
            if (r > b2) {
                b2 = r;                         /* (Its faction's: the highest above it, anywhere) */
                l2 = i;
            }
        }
    }
    hub_map (0);
    if (l1 != 0xFF && b2 <= b1) {
        l2 = 0xFF;                              /* (Not above its band's head) */
    }
}

/* The bond (points) to leader record l (0xFF none, or rgone: 0) of the one reckoned for (js, jc): the leader's rank's
** weight by the time they've had together (the lesser of its service and the leader's own: a successor's, since it
** took its post, but to its own band's) and how much they're together; D the one reckoned for's record */
static unsigned char __fastcall__ bond (unsigned char l)
{
    register struct den* q;
    static unsigned char t;

    if (l == 0xFF || l == rgone) {
        return 0;
    }
    hy_bank (pb);
    q = &POP->den[l];
    t = q->flags & D_PROM ? (q->lid == D.lid ? FULL_WEEKS : tenure (q->serve)) : tpart (q->serve);   /* (A successor's:
                                                **   a new leader's, but to its own band, what they had with it) */
    fw = rankw[rank_of (q, 1)];
    hub_map (0);
    tb = (t < js ? t : js) + jc;
    return times (fw) >> 8;
}

/* A friend's influence fw (points) at fd, for the one reckoned for (turned: against it), its band's familiar the more */
static void __fastcall__ by (unsigned char turned)
{
    tb = 128 + jq;
    fw = times (fw) >> 8;
    tb = falloff[fd];
    fw = times (fw) >> 8;
    rf += turned ? -fw : fw;
}

/* A foe's weight (points) against the one reckoned for: its influence fw, and an eighth of its might (power pw) over
** the other's; wounded, half */
static void __fastcall__ against (unsigned char pw)
{
    fw += pw > tp.power ? (unsigned char) (pw - tp.power) >> 3 : 0;
    tb = falloff[fd];
    fw = times (fw) >> 8;
    rf -= fw;
}

/* Actor rj's heart (points): the field about it and its bonds, held to the book's band, the situation besides (a friend
** fallen: rfallen the actor fallen, 0xFF none, or one lying senseless); rgone a leader's record whose bond's taken away
** (0xFF none).  mf, mb, nfr after; K its kind's, the hub's header in the window */
static signed char reckon (void)
{
    static unsigned char smart, nl, b;

    gi = rj;
    grab (&tp);
    js = tpart (tp.serve);
    jc = tp.contact >> 1;
    jq = (js + jc) >> 1;                        /* (Its bonds about it: how familiar its band is) */
    kind_get (md.akind[rj]);
    l1 = l2 = 0xFF;
    if ((smart = K.mind >= M_LOW) != 0) {
        chain (tp.den);
        if (D.flags & D_PROM) {
            js = FULL_WEEKS;                    /* (A successor: its own service whole, the house's; its serve its post's
                                                **   week, its tenure) */
        }
    }
    rf = nfr = ndown = nl = 0;
    for (gi = 0; gi < NACTORS; ++gi) {
        grab (&tq);
        if (gi == rj || !tq.name[0] || tq.sn != tp.sn || (fd = apart (tq.x - tp.x, tq.y - tp.y)) > FIELD_R) {
            continue;
        }
        kind_get (md.akind[gi]);
        fw = smart && K.mind >= M_LOW ? rankw[rrank (tq.den)] + (tq.lead >> 4) : 0;   /* (A mind
                                                **   sways a mind: a beast feels only a foe's might, and its fellows'
                                                **   falls) */
        if (tq.mood & AM_BERSERK) {
            fw <<= 1;                           /* (Berserk, twice; wounded, half) */
        }
        if (tq.mood & AM_HURT) {
            fw >>= 1;
        }
        b = gi == rfallen || tq.doing == DO_DOWN ? 2 : tq.doing == DO_FLEE || md.fled[gi];   /* (Fallen, 2; fleeing) */
        if (tq.faction == tp.faction || (md.akind[gi] == md.akind[rj] && REL (tp.faction, tq.faction) != AT_HOSTILE)) {
            if (b == 2) {
                ++ndown;                        /* (A friend fallen: its influence gone, the book's bad situation) */
            } else {
                by (b);                         /* (A friend: fleeing, its influence turned) */
                if (!b) {
                    ++nfr;
                    nl |= tq.den == l1 || tq.den == l2;
                }
            }
        } else if (!b && REL (tp.faction, tq.faction) == AT_HOSTILE) {
            against (tq.power);
        }
    }
    hub_map (0);
    if (!pcdead && pcs == tp.sn && (fd = apart (pcx - tp.x, pcy - tp.y)) <= FIELD_R) {
        fw = smart ? rankw[RK_FILE] + (HUB->pcsum.lead >> 4) : 0;   /* (The character's: the rank and file's, its own
                                                **   skill) */
        if (tp.attitude == AT_ALLIED) {
            by (0);
        } else if (tp.attitude <= AT_UNFRIENDLY && !pchelp) {
            against (HUB->pcsum.power);
        }
    }
    b = 0;
    if (smart) {
        if (nl && tp.contact < 255 - CONTACT_UP) {
            HUB->actor[rj].contact = tp.contact + CONTACT_UP;  /* (With its leader again: the bond the stronger) */
        }
        b = bond (l1) + bond (l2);
    }
    rf = rf < -FIELD_MAX ? -FIELD_MAX : rf > FIELD_MAX ? FIELD_MAX : rf;
    mf = rf;
    mb = b;
    HUB->actor[rj].bonds = b;                   /* (Its bonds as last reckoned: the hub's, to see) */
    rf += b;
    rf = rf < -FIELD_MAX ? -FIELD_MAX : rf > FIELD_MAX ? FIELD_MAX : rf;
    if (ndown) {
        rf -= nfr ? SEEN_SLAIN : DESPERATE;     /* (A friend fallen: the book's bad situation; none left standing about
                                                **   it, desperate: beyond the field's band) */
    }
    kind_get (md.akind[rj]);
    return tp.mood & AM_STEADY ? FIELD_MAX : rf;   /* (Steady: whole) */
}

/* Every actor's heart anew (rfallen the one fallen: 0xFF none) */
static void hearts (void)
{
    rgone = 0xFF;
    for (rj = 0; rj < NACTORS; ++rj) {
        if (rj != rfallen && (hub_map (0), HUB->actor[rj].name[0])) {
            HUB->actor[rj].heart = reckon () / 5;
        }
    }
}

/* Actor rj's courage tested (RS_MORALE, in the task's own slot): its heart (rfallen, rgone: reckon's), why (MR_*): broken
** (or shaken, a shy kind), it flees; berserk, so its fellows see it */
static void __fastcall__ courage (unsigned char why)
{
    HUB->actor[rj].heart = RS_MORALE_STEPS (rq) = reckon () / 5;
    if (tp.mood & AM_STEADY) {
        return;                                 /* (Steady: untested) */
    }
    RS_MORALE_WHY (rq) = why;
    RS_MORALE_FIELD (rq) = mf;
    RS_MORALE_BONDS (rq) = mb;
    RS_MORALE_FALLEN (rq) = rgone != 0xFF ? rgone : rfallen;
    RS_MORALE_LEADERS (rq) = RS_MORALE_W2 (l1, l2);
    ask (RS_MORALE, rj + 1, 0);
    if (RS_MORALE_STATE (rq) == M_BROKEN || (RS_MORALE_STATE (rq) == M_CAUTIOUS && (K.flags & K_SHY))) {
        md.fled[rj] = FLEE_T;                      /* (Its doing and its attitude its next turn's: fleeing) */
    } else if (RS_MORALE_STATE (rq) == M_BERSERK) {
        HUB->actor[rj].mood |= AM_BERSERK;
    }
}

/* Actor k fallen (its high bits how, FF_* << 4: dead, else senseless): each of its kin among the actors (its kind, its
** faction) that knows of it (hears the fight's din: within its hearing of a fight's loudness, as it hears another's
** noise; its sight never reaches further; not one senseless) tests its courage (not one fleeing already): its friend's
** fall the book's bad situation (desperate, none left standing about it), the fallen's influence gone; its leader's
** (its band's head, its faction's), its bond to it gone (dead: known lost from then, and its successor known).  Dead,
** its post taken (succeed).  Then every actor's heart anew.  K its own after */
void __fastcall__ s_dismay (unsigned char k)
{
    static unsigned char j, dead, why;
    static struct actor f;

    dead = k & (FF_A_DEAD | FF_D_DEAD) << 4;   /* (Dead, else senseless) */
    rfallen = gi = k & 7;
    ranks ();
    grab (&f);
    for (j = 0; j < NACTORS; ++j) {
        gi = j;
        grab (&tp);
        if (j == rfallen || !tp.name[0] || (md.akind[j] != md.akind[rfallen] && tp.faction != f.faction) || tp.sn != f.sn ||
            tp.doing == DO_DOWN || (kind_get (md.akind[j]), apart (tp.x - f.x, tp.y - f.y) > (unsigned) K.hear * FALL_LOUD / 2)) {
            continue;                           /* (Unheard, or senseless: unfelt, its bond to it holding, till it's
                                                **   known) */
        }
        why = MR_FELL;
        if (K.mind >= M_LOW) {
            chain (tp.den);
            if (f.den == l1 || f.den == l2) {
                why = MR_LEADER;
                if (dead) {
                    D.flags |= D_LOST;          /* (Known lost: no bond to it from now) */
                    den_put (tp.den);
                }
            }
        }
        if (!md.fled[j]) {
            rj = j;                             /* (Fleeing already: it knows, and flees on) */
            rgone = f.den;
            courage (why);
        }
    }
    if (dead) {
        den_get (f.den);
        D.flags |= D_DEAD;                      /* (Dead now, for its successors and the hearts: killed's after) */
        den_put (f.den);
        succeed (f.den);                        /* (Its post taken, if it held one: the new leader's from now) */
    }
    hearts ();
    kind_get (md.akind[rfallen]);
}


/* Actor k's heart as it engages (decide's: the field about it and its bonds, its steps the world's blow carries to the
** referee, its courage tested with them as it's wounded, and now, as it first faces the character, the user's, 2026-11-03:
** a weak band can break before a blow; none of it for the mindless); K its own after */
void __fastcall__ s_heart (unsigned char k)
{
    if (K.mind == M_MINDLESS || (K.mind < M_LOW && (HUB->pc_lump & PL_NOFACE))) {
        return;
    }
    rj = k;
    rfallen = rgone = 0xFF;
    ranks ();
    if (HUB->pc_lump & PL_NOFACE) {             /* (dq0 -I's, the tests': their heart, no test) */
        HUB->actor[k].heart = reckon () / 5;
        return;
    }
    courage (MR_FACED);
}

/* Record l (0xFF none) if it's dead, else 0xFF */
static unsigned char __fastcall__ dead_of (unsigned char l)
{
    if (l != 0xFF) {
        hy_bank (pb);
        l = POP->den[l].flags & D_DEAD ? l : 0xFF;
        hub_map (0);
    }
    return l;
}

/* The hook for a loss told (a runner's word, a survivor's, to come: through a stub, SWFN told, 6): actor j learns of
** its leaders' deaths it didn't know of: known lost from then (D_LOST), its courage tested at once (MR_TOLD), its
** bond to the first of them gone.  K its own after */
void __fastcall__ s_told (unsigned char j)
{
    static unsigned char d;

    rj = j;
    rfallen = 0xFF;
    ranks ();
    hub_map (0);
    chain (d = HUB->actor[j].den);
    if ((rgone = dead_of (l1)) == 0xFF) {
        rgone = dead_of (l2);
    }
    if (rgone != 0xFF) {
        D.flags |= D_LOST;
        den_put (d);
        courage (MR_TOLD);
    }
    kind_get (md.akind[j]);
}


#pragma register-vars (pop)
#pragma bss-name (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part succession again: the bonds aged (part morale's room, 2026-10-30; not part senses, the hunters' own, copied in at every scent) */
#pragma code-name (push, "SW_succession_CODE")
#pragma rodata-name (push, "SW_succession_RODATA")
#pragma bss-name (push, "SW_succession_RODATA")
#pragma register-vars (push, on)

/* The bonds aged by the clock (roam's, a day or more gone since they last were): each record not an actor (an
** actor's its own while it is, each time it's near its leader), living with its leader (a lair with its faction's
** leader in it: L_LEADER) its contact whole (with it every day); else the less, an eighth a day (eight days at most) */
void s_age (void)
{
    register struct den* q;
    static unsigned lids[8];
    static unsigned char i, j, m, dn;

    if (!aged) {
        aged = NOW_HI;                          /* (The first time: from now) */
        return;
    }
    for (dn = 0; NOW_HI - aged >= DAY_HI; ++dn) {
        aged += DAY_HI;
    }
    dn = dn > 8 ? 8 : dn;
    for (i = m = 0; i < hd.nlairs; ++i) {
        lair_get (i);
        if (L.kind && (L.flags & L_LEADER) && m < 8) {
            lids[m++] = L.id;
        }
    }
    hy_bank (pb);
    for (i = 0, q = POP->den; i < hd.ndens; ++i, ++q) {
        if (q->kind && !(q->flags & (D_DEAD | D_ACTOR))) {
            for (j = 0; j < m && lids[j] != q->lid; ++j) {
            }
            if (j < m) {
                q->contact = 255;               /* (With its leader every day: as much as can be) */
            } else {
                for (j = dn; j; --j) {
                    q->contact -= q->contact >> 3;
                }
            }
        }
    }
    hub_map (0);
}

#pragma register-vars (pop)
#pragma bss-name (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part succession: succession (the user's, 2026-10-30: part morale's room) */
#pragma code-name (push, "SW_succession_CODE")
#pragma rodata-name (push, "SW_succession_RODATA")
#pragma bss-name (push, "SW_succession_RODATA")

/* A leader dead (record x, its rank above the rank and file): its post taken by the most influential of those
** directly below it (the user's, 2026-10-30): of its faction's next rank down if it was the faction's highest (none
** left as high: the faction's leader), else of its own lair's (its band's head); the next rank down from that if none's
** left; minds only.  Influence its rank's weight and a sixteenth of its skill (an actor's, the referee's; a record not
** met, none), ties by its might (an actor's power and its arms and armour; a record not met, none), then by the
** dice.  The successor takes the post (its rank, D_RANK: its weight) and its tenure begins (D_PROM: a new leader's
** bonds, but to its own band); an actor at its post rallies its fellows, told (I_GOTO where it stands: DE_RALLY, a
** shout, the UI's words).  The post a successor left (a captain's made king) is filled the same way, from its own
** band, and so on down the chain.  Those who know of the death know of the successors; those who don't, not till
** they're told.  Part succession's (part morale's room): its kinds' ranks its own */
void __fastcall__ s_succeed (unsigned char x)
{
    static const unsigned char rankw7[3] = { 2, 5, 10 };   /* (Part morale's rankw) */
    static unsigned char i, r, n, ob, lev, llev, fac, top, best, ba, k, key, bkey, mt, bmt, ties, pass, kmind[SND_KINDS], kr[SND_KINDS];
    static unsigned lid;

    for (i = 0; i < nkinds && i < SND_KINDS; ++i) {
        kind_get (i);
        kmind[i] = K.mind >= M_LOW;
        kx_get (i);
        kr[i] = X.rank;
    }
    den_get (x);
    r = (D_RANK (D.flags) > kr[D.kind & (SND_KINDS - 1)] ? D_RANK (D.flags) : kr[D.kind & (SND_KINDS - 1)]);
    fac = D.fac;
    top = 1;
next:                                           /* (Post r, left by x: its faction's leader's if top, else its band's head's) */
    lid = D.lid;
    lev = llev = best = ba = 0xFF;
    for (pass = 0; r && pass < 2; ++pass) {     /* (Pass 0: its faction's highest still?  The ranks below it, its
                                                **   faction's and its lair's.  Pass 1: the best of those directly
                                                **   below it) */
        for (i = 0; i < hd.ndens; ++i) {
            den_get (i);
            if (!D.kind || i == x || D.fac != fac || (D.flags & D_DEAD) || !kmind[D.kind & (SND_KINDS - 1)]) {
                continue;
            }
            n = (D_RANK (D.flags) > kr[D.kind & (SND_KINDS - 1)] ? D_RANK (D.flags) : kr[D.kind & (SND_KINDS - 1)]);
            if (!pass) {
                if (n >= r) {
                    top = 0;
                } else {
                    lev = lev == 0xFF || n > lev ? n : lev;
                    llev = D.lid == lid && (llev == 0xFF || n > llev) ? n : llev;
                }
                continue;
            }
            if (n != lev || (!top && D.lid != lid)) {
                continue;
            }
            key = rankw7[n] + 64;               /* (Fit to take it now: not fleeing, nor senseless) */
            mt = 0;
            for (k = 0; k < NACTORS; ++k) {
                if (HUB->actor[k].name[0] && HUB->actor[k].den == i) {
                    key += (HUB->actor[k].lead >> 4) - ((unsigned char) (HUB->actor[k].doing - DO_FLEE) < 2 || md.fled[k] ? 64 : 0);   /* (Met:
                                                **   its own, the referee's; one broken or senseless only if none's
                                                **   fit) */
                    mt = HUB->actor[k].power + (HUB->agear[k] & AG_KNOWN ? (HUB->agear[k] & (AG_ARMED | AG_ARMOUR |
                        AG_MAIL)) * 2 : 0);     /* (Its things as made: none read before, AG_KNOWN) */
                    break;
                }
            }
            if (best == 0xFF || key > bkey || (key == bkey && mt > bmt)) {
                best = i;
                ba = k;
                bkey = key;
                bmt = mt;
                ties = 1;
            } else if (key == bkey && mt == bmt && !random (++ties)) {
                best = i;                       /* (Alike: the dice) */
                ba = k;
            }
        }
        lev = top ? lev : llev;
    }
    if (best == 0xFF) {
        return;
    }
    den_get (best);
    ob = D_RANK (D.flags) > kr[D.kind & (SND_KINDS - 1)] ? D_RANK (D.flags) : kr[D.kind & (SND_KINDS - 1)];
    D.flags = (D.flags & 0x9F) | r << 5 | D_PROM;
    D.serve = (unsigned char) (NOW_HI / WEEK_HI);            /* (Its tenure from now) */
    den_put (best);
    if (ba < NACTORS) {
        HUB->actor[ba].mood |= AM_LEADS;        /* (At its post, as its fellows see it) */
        HUB->actor[ba].serve = (unsigned char) (NOW_HI / WEEK_HI);   /* (Its record's, the hub's the truth while it's an
                                                **   actor) */
    }
    if (ba < NACTORS && HUB->actor[ba].doing < DO_FLEE) {
        I_GOTO_DOING (im) = I_GOTO_FACE (im) = 0xFF;   /* (At its post: it rallies its fellows, a shout where it stands) */
        I_GOTO_X (im) = HUB->actor[ba].x;
        I_GOTO_Y (im) = HUB->actor[ba].y;
        I_GOTO_HEARD (im) = DE_RALLY;
        I_GOTO_LOUD (im) = RALLY_LOUD;
        post (I_GOTO, ba + 1);
    }
    if (ob) {
        x = best;                               /* (The post it left, a band's head's, filled the same way, and on down
                                                **   the chain) */
        r = ob;
        top = 0;
        den_get (x);
        goto next;
    }
}

#pragma bss-name (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part day: the day (DENIZENS.md's daily life, 2026-10-31; HOUSE.md's, for review): what each denizen does by the
** game's clock and its kind's day (kinds.txt's day and work: a diurnal one asleep at night, a nocturnal one by day, a
** crepuscular one at midday and midnight; a lair that keeps watches by thirds, each third on watch four hours,
** asleep four, about four, by turns, so a third's always on watch, walking its rounds, relieved by the next as the
** watch changes; a meal as it wakes, and another halfway through a long day; at work in its work's room, if its
** lair's chunk has one).  Decided lazily, by the clock, never polled: a record away from the character as it's due
** (roam's: a sleeper's due as it wakes, a meal's as it ends, so none's looked at meanwhile), an actor as it decides
** (decide's, as it's free and about nothing else); one made an actor asleep comes asleep (s_enlist's).  The day's
** hour the clock's and the hour the game began at (hour0: the house's, the character goes down at dusk; a test's
** scene's hour (dq0 -S, the hub's sc_hour): 0x80 and more, no day, every one about as ever).  And the actors' coarse moves and a cornered
** one's dart (the main RAM's room) */

#define DAY_START       18                      /* The hour the game begins (the house's: at dusk) */
static unsigned char hour0, hset;              /* (hset: hour0 had, as the first's asked: the environment's) */
static unsigned smins;                          /* (sched's: the minutes till what it does changes) */
static unsigned long snow;                      /* (sched's: the clock it last reckoned the day's minute at, m0, and
                                                **   the day's number, dday) */
static unsigned m0, dday;

/* Entry k made fresh for the denizen enlisted into it (s_enlist's, as it begins, part records's; GAME-CRITIQUE.md's 3.5 and
** E15, 2026-11-19): every field of its mind (struct mind's, MIND_FIELDS: a field left out of it, and the build stops),
** so nothing's its last actor's; then s_enlist and enlist_near set what's its record's and its enlisting's.  Its
** target the character; its next look for a thing to loot as it first decides.  Before, a list of the arrays made fresh, the rest each set by hand */
#define MIND_FIELDS(X)  X (akind) X (ahx) X (ahy) X (awater) X (akb) X (sgen) X (sres) X (sax) X (say) \
                        X (alert) X (lsx) X (lsy) X (fooled) X (seenfoe) X (drawn) X (intr) X (anear) X (sniffed) \
                        X (shat) X (aorder) X (afetch) X (afx) X (afy) X (akeep) X (aloot) X (aroute) X (lstep) \
                        X (steps) X (stalk) X (stq) X (stn) X (fled) X (upto) X (aact) X (atx) X (aty) X (drunk) \
                        X (aday) X (asrch) X (slk) X (atry) X (pway) X (target) X (hsrc) X (hat) X (alit) X (aflight) \
                        X (areach) X (ahr)
#define MF(f)           { offsetof (struct mind, f), sizeof md.f[0] },
#define MS(f)           + sizeof md.f[0]
typedef char mind_all[sizeof (struct mind) == NACTORS * (0 MIND_FIELDS (MS)) ? 1 : -1];
#pragma code-name (push, "SW_records_CODE")
#pragma rodata-name (push, "SW_records_RODATA")
static const struct { unsigned off; unsigned char n; } mfield[] = { MIND_FIELDS (MF) };
#pragma static-locals (push, on)
static void __fastcall__ fresh (unsigned char k)
{
    unsigned char i;

    for (i = 0; i < sizeof mfield / sizeof mfield[0]; ++i) {
        memset ((char*) &md + mfield[i].off + k * mfield[i].n, 0, mfield[i].n);
    }
    md.aloot[k] = NOW_T;
}
#pragma static-locals (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

#define TALK_LOUD       3                       /* (Those on watch talking as they go: heard as a squeak is) */
#define SNORE_LOUD      2
#define ALARM_LOUD      6                       /* (A body found: the alarm's shout, as loud as a rally) */
static unsigned char __fastcall__ pastime (unsigned id);   /* (Below) */
#define SOCIAL          0x3E                    /* (The pastimes a lair's at leisure share: dice to drink, PT_SOCIAL's) */

#pragma code-name (push, "SW_day_CODE")
#pragma rodata-name (push, "SW_day_RODATA")

static const unsigned cyc[3][3] = {             /* (A day's period, its waking and its waking hours, minutes from
                                                **   midnight: diurnal, nocturnal, crepuscular) */
    { 1440, 360, 960 }, { 1440, 960, 960 }, { 720, 240, 360 }
};

/* What a denizen of kind k (its ways X, copied out; K its kind's record, the caller's), number id, does now by its day
** (SC_*), smins the minutes till it changes: each a little later than its fellows (its number's, up to half an hour), the same whenever it's asked */
unsigned char __fastcall__ s_sched (unsigned char k, unsigned id)
{
    const unsigned* c;
    unsigned m, t, p;

    kx_get (k);
    if (!hset) {
        hour ();                                /* (The hour the game began, its first: part day_kept's) */
    }
    if (hour0 & 0x80) {
        return SC_ABOUT;                        /* (No day: a test's scene, every one about as ever) */
    }
    if (now != snow) {                          /* (The day's minute, once a moment: the records due together) */
        snow = now;
        m0 = (unsigned) ((snow = now / 600 + hour0 * 60) % 1440);
        dday = (unsigned) (snow / 1440);
        snow = now;
    }
    m = (m0 + 1440 - (id * 13 & 31)) % 1440;
    smins = 240;
    if (X.day == DY_ALWAYS) {
        goto busy;                              /* (Its work, or about: below; leash's round 2, part day's room) */
    }
    if (X.day == DY_WATCHES) {                  /* (Its third: id's, on watch the watches of its own, 0-4 and 12-16
                                                **   o'clock the first's, asleep the next, about the next) */
        t = (m + 1440 - 240 * (id % 3)) % 1440;
        p = t >= 720;                           /* (Its day's second turn of its watches) */
        t %= 720;
        if (p && t >= 120 && t < 180 && KF_NATURE (K.form) == NA_FOLK) {
            smins = 180 - t;                    /* (A watch-keeper's third sitting, at its larder: its second watch's
                                                **   middle hour, so three meals a day as other folk's, as evenly as its
                                                **   watches allow (its meal as it wakes twice a day, and this, six hours
                                                **   after the one and before the other): Ac4's Hungry, one19b's) */
            return SC_MEAL;
        }
        if (t < 480) {
            smins = (p && t < 120 ? 120 : 240) - t % 240;   /* (Its watch till that sitting) */
            return t < 240 ? SC_WATCH : SC_SLEEP;
        }
        t -= 480;
        p = 240;
    } else {
        c = cyc[X.day - DY_DAY];
        t = (m + 1440 - c[1]) % c[0];
        if (t >= (p = c[2])) {
            smins = c[0] - t;
            return SC_SLEEP;
        }
    }
    if (t < 60 && KF_NATURE (K.form) == NA_FOLK) {   /* (Its meal as it wakes, an hour; and halfway through a long
                                                **   day: folk's, at their larder; a beast's its prey, its want's) */
        smins = 60 - t;
        return SC_MEAL;
    }
    m = p - (X.past ? 180 : 0);                 /* (Its supper's end: m no longer wanted) */
    if (p >= 720 && KF_NATURE (K.form) == NA_FOLK && t >= m - 60 && t < m) {
        smins = m - t;                          /* (Its supper, its leisure's first hour or its day's last: three meals
                                                **   a day, folk's, at their larder (Ac4's Hungry, the user's, 2026-12-03:
                                                **   one19's)) */
        return SC_MEAL;
    }
    if (X.past && (p == 240 ? t < 180 : t >= p - 240)) {   /* (Its leisure: a watch-keeper's two hours after its free
                                                **   watch's meal; a long day's last four hours; HOUSE.md's) */
        smins = (p == 240 ? 180 : p) - t;
        return SC_LEISURE + pastime (id);
    }
    if (p >= 720) {
        if (t - p / 2 < 60 && KF_NATURE (K.form) == NA_FOLK) {
            smins = p / 2 + 60 - t;
            return SC_MEAL;
        }
        if (t < p / 2) {
            p /= 2;
        } else if (X.past) {
            p -= 240;
        }
    }
    smins = p - t;
busy:
    return X.work != 0xFF || ((K.styles & (K_DIGS | K_MINES)) && (id & 1)) ? SC_WORK : SC_ABOUT;
}

/* The pastime of denizen D (number id; its kind's ways X) at its leisure today: one of its kind's (X.past), by its
** number and the day's; a social one (dice to drink) its lair's, the same for all of it, by its lair's number and the
** day's, so they're at it together.  Not the dice */
static unsigned char nb;                        /* (nth's: the pastimes, a bit each, and which of them) */
static unsigned ni;
static unsigned char nth (void)
{
    unsigned char p, n, m;

    for (n = 0, m = 1; m; m <<= 1) {
        n += (nb & m) != 0;
    }
    for (ni %= n, p = 0, m = 1; !(nb & m) || ni--; ++p, m <<= 1) {
    }
    return p;
}

static unsigned char __fastcall__ pastime (unsigned id)
{
    unsigned char p;

    nb = X.past;
    ni = id + dday;
    if (PT_SOCIAL (p = nth ())) {
        nb &= SOCIAL;
        ni = D.lid + dday;
        p = nth ();
    }
    return p;
}

/* A room of the chunk home (rhx, rhy, on stratum dsn) is in: of use u, else (u 0xFF) its j'th, round; its square v (a
** denizen's number's: each its own place in it; 0xFF its middle) in tx, ty.  0 if there's none, or the chunk isn't
** made (never made for it) */
static unsigned char __fastcall__ room_at (unsigned char u, unsigned char j, unsigned char v)
{
    struct stratum* s = &STRATUM (dsn);
    struct room* r;
    unsigned ox = rhx - s->x0, oy = rhy - s->y0;
    unsigned char n;

    if (!ck_made (dsn, ox >> CW_BITS, oy >> CW_BITS)) {
        return 0;
    }
    ox = rhx - (ox & (CW - 1));
    oy = rhy - (oy & (CW - 1));
    at (dsn, ox, oy);
    if ((n = C->nrooms) != 0 && u != 0xFF) {
        for (j = 0; j < n && C->room[j].kind != u; ++j) {
        }
        n = j < n ? n : 0;
    }
    if (n) {
        r = &C->room[j % n];
        tx = ox + r->x + (v == 0xFF ? r->w / 2 : v % r->w);
        ty = oy + r->y + (v == 0xFF ? r->h / 2 : (v >> 3) % r->h);
    }
    hub_map (0);
    return n != 0;
}

/* Where denizen D (number v; its home rhx, rhy on dsn; its kind's ways X) does s, its day's (SC_*): tx, ty: its work's
** room; on its rounds, its j'th; at a social pastime, a room its lair's at leisure gather in (its chunk's hall,
** guardroom, barracks or quarters, the first it has; else its home); else its home.  0 if there's no such room (work,
** rounds: about instead) */
static const unsigned char gather[4] = { U_HALL, U_GUARDROOM, U_BARRACKS, U_QUARTERS };
static unsigned char __fastcall__ target (unsigned char s, unsigned char j, unsigned char v)
{
    tx = rhx;
    ty = rhy;
    if (s == SC_WORK) {                         /* (A digger's work its lair's dig, if it has one to go on with: its
                                                **   face's, part tunnellers's, j the actor or NACTORS, a record, its home's
                                                **   chunk made; else its work's room) */
        if (K.styles & (K_DIGS | K_MINES)) {
            hy_bank (pb);
            s = POP->nowork[D.lid & 31];
            hub_map (0);
            if (s != (unsigned char) (NOW_U + 1) && ck_at (dsn, rhx, rhy)) {
                if (work_dig (0x40 | j) != 0xFF) {
                    return 1;
                }
                hy_bank (pb);
                POP->nowork[D.lid & 31] = NOW_U + 1;
                hub_map (0);
            }
        }
        return X.work != 0xFF && room_at (X.work, 0, v);
    }
    if (s == SC_WATCH) {
        return room_at (0xFF, j, 0xFF);
    }
    if (s > SC_LEISURE + PT_READ && s < SC_LEISURE + PT_MEND) {
        for (j = 0; j < 4 && !room_at (gather[j], 0, v); ++j) {
        }
    }
    return 1;
}

/* Actor k (the copy a; D its record) on its lair's stratum: its day's doing (aact: SC_*) and its place (atx, aty), till
** what it does changes (aday), its rounds' room by its pway; else about.  Part day_kept's daily asks it (as its day changes,
** and at each room of its rounds) */
unsigned char __fastcall__ s_plan (unsigned char k)
{
    unsigned char s = SC_ABOUT;

    md.aday[k] = (unsigned) (now >> 8) + 4;        /* (About a while: its day asked again) */
    if ((unsigned) (md.aday[k] - md.drunk[k]) > DRUNK_T + 4) {
        HUB->actor[k].mood &= ~AM_DRUNK;        /* (Its drink worn off, an hour after its last cup) */
    }
    if (a.sn == D.lsn) {
        s = s_sched (md.akind[k], D.id);
        dsn = a.sn;
        rhx = md.ahx[k];
        rhy = md.ahy[k];
        if (!s || target (s, s == SC_WORK ? k : md.pway[k], D.id)) {
            md.aday[k] += (unsigned) ((unsigned long) smins * 600 >> 8) - 4;
        } else {
            s = SC_ABOUT;
        }
    }
    md.atx[k] = tx;
    md.aty[k] = ty;
    return md.aact[k] = s;
}

/* Record D, folk, sits down to a meal, its day's, away from the character (as it begins it: once a meal): fed, its
** want's (the record's ate, now; no body to act, its larder's the world's: an actor's meal its act, s_daily's) */
static void meal (void)
{
    D.ate = NOW_U;
}

/* The hour the game began at (hour0), as the day's first asked (sched's): a test's scene's (dq0 -S, the hub's sc_hour),
** else by the game's seed (the user's, 2026-11-03: "vary by game"), dq0 -E's dusk, the tests'.  Part placing's (part day's room,
** and 10's) */
#pragma code-name (push, "SW_placing_CODE")
#pragma rodata-name (push, "SW_placing_RODATA")
void s_hour (void)
{
    hset = 1;
    hour0 = HUB->sc_said & SC_HOUR ? HUB->sc_hour : HUB->pc_lump & PL_DUSK ? DAY_START : (unsigned) HUB->seed % 24;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part scene: a test's scene, the minds' part of it (../dq0/hub.h's scene: phase C's scene builder, scene1,
** 2026-11-24), after the world's and the maker's (scene_m), at the top of the main loop (no actor's copy in hand): the hub's bytes that
** are the minds' (SO_DHUB: an actor's mind's fields), their own records' (SO_REC: den.h's struct pop, in pb), an intent
** posted as a mind would (SO_INTENT); then scene_d, the scene in place */
#pragma code-name (push, "SW_scene_CODE")
#pragma rodata-name (push, "SW_scene_RODATA")
#pragma bss-name (push, "SW_scene_RODATA")
void s_scene (void)
{
    static unsigned at;
    static unsigned char s, k, n;
    static unsigned char b[80];                 /* (An op's payload, copied out of CMD_BANK) */

    hub_map (0);
    s = HUB->scene_m;
    for (at = SCENE_AT; at < SCENE_AT + SCENE_SIZE - 2; at += 2 + n) {
        hub_map (CMD_BANK);
        k = HUB_WINDOW[at];
        n = HUB_WINDOW[at + 1];
        if (k == SO_END || n > sizeof b) {
            break;
        }
        memcpy (b, HUB_WINDOW + at + 2, n);
        if (k == SO_DHUB) {                     /* (Its bank, its offset, the bytes) */
            hub_map (b[0]);
            memcpy (HUB_WINDOW + (b[1] | b[2] << 8), b + 3, n - 3);
        } else if (k == SO_REC) {               /* (The records' offset, the bytes) */
            hy_bank (pb);
            memcpy ((char*) 0x8000 + (b[0] | b[1] << 8), b + 2, n - 2);
        } else if (k == SO_INTENT) {
            memcpy (&im, b, sizeof im);
            post (im.kind, im.who);
        } else if (k == SO_DRAM) {              /* (Its own main RAM: the address, the bytes) */
            memcpy ((char*) (b[0] | b[1] << 8), b + 2, n - 2);
        }
    }
    hub_map (0);
    HUB->scene_d = s;
}
#pragma bss-name (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

/* Actor k (the copy a) on its rounds, come to a room of them: a body of its own faction's lying near (a record dead,
** on its stratum, within 4 squares), not found before (its record's D_MET, every dead one's as it was an actor,
** cleared), found: 1, the alarm raised (the caller's shout).  Its faction's attitude to the character a step worse
** (the house's: the intruder suspected), and each of its faction's actors' too, each woken, alerted (facing the
** shout, sensing again: a while still); a leader's body, each told of its leaders' deaths (part morale's hook, told: known
** lost, its courage tested).  K its own after.  Part day_kept's (asked only while its faction has a body not found: unf) */
#pragma code-name (push, "SW_day_kept_CODE")
#pragma rodata-name (push, "SW_day_kept_RODATA")
#pragma code-name (push, "SW_body_found_CODE")
#pragma rodata-name (push, "SW_body_found_RODATA")
unsigned char __fastcall__ s_found (unsigned char k)
{
    struct den* r = POP->den;
    struct actor* q;
    unsigned char i, f = a.faction & (NFACT - 1), lead;

    for (i = 0; i < hd.ndens; ++i, ++r) {
        hy_bank (pb);
        if ((r->flags & (D_DEAD | D_MET)) == (D_DEAD | D_MET) && r->fac == a.faction && r->sn == a.sn &&
            apart (r->x - a.x, r->y - a.y) <= 4) {
            r->flags &= ~D_MET;
            --unf[f];
            lead = D_RANK (r->flags) || (kx_get (r->kind), X.rank);
            if (hd.fatt[f] > AT_HOSTILE) {
                --hd.fatt[f];
            }
            for (i = 0, q = HUB->actor; i < NACTORS; ++i, ++q) {
                hub_map (0);
                if (q->name[0] && q->faction == a.faction && (unsigned char) (q->doing - DO_FIGHT) >= 3) {
                    if (q->attitude > AT_HOSTILE && q->attitude < AT_ALLIED) {
                        --q->attitude;
                    }
                    md.alert[i] = now + 100;
                    md.sgen[i] = 0;
                    if (i != k) {
                        rface = bearing (a.x - q->x, a.y - q->y);
                        rouse (i, 1);
                    }
                    if (lead) {
                        told (i);
                    }
                }
            }
            a.attitude = HUB->actor[k].attitude;
            settle ();
            kind_get (md.akind[k]);
            return 1;
        }
    }
    hub_map (0);
    return 0;
}
#pragma code-name (pop)
#pragma rodata-name (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

/* A record's rounds (2026-11-02: DENIZENS.md's daily life, HOUSE.md's a body found, for review): record D (out, not an
** actor, on watch, come to its rounds' place: wander's) finding a body of its faction's (dead, not found yet: D_MET,
** as an actor's rounds find one) within 4 squares on its stratum.  Found: its faction's attitude to the character a
** step worse (the intruder suspected, as an actor's finding has it); the alarm raised (out of the character's hearing:
** it's no actor), each of its faction's records about the body (RF_R squares, out, not actors) roused and gathered to
** it, on a square of its own about it, each a step less well disposed to the character, staying there a while
** (RF_STAY), their day after; a leader's body (its rank), each known lost to them (D_LOST: their bonds to it gone as
** they next reckon, part morale's), the finder's too.  Part body_found's (part day_kept's room; asked only while its faction has a body not found: unf) */
#define RF_R            24                      /* (The gathering's reach: an actor's, ACT_R) */
#define RF_STAY         6000                    /* (Ten minutes there, at least) */
#pragma code-name (push, "SW_body_found_CODE")
#pragma rodata-name (push, "SW_body_found_RODATA")
void s_rfound (void)
{
    struct den* r = POP->den;
    unsigned char i, j, lead, kd;
    unsigned bx, by, x, y;

    hy_bank (pb);
    for (i = 0; i < hd.ndens; ++i, ++r) {
        if ((r->flags & (D_DEAD | D_MET)) == (D_DEAD | D_MET) && r->fac == D.fac && r->sn == D.sn &&
            apart (r->x - D.x, r->y - D.y) <= 4) {
            break;
        }
    }
    if (i == hd.ndens) {
        hub_map (0);
        return;
    }
    r->flags &= ~D_MET;
    bx = r->x;
    by = r->y;
    lead = D_RANK (r->flags);
    kd = r->kind;
    hub_map (0);
    --unf[D.fac & (NFACT - 1)];
    if (!lead) {
        kx_get (kd);
        lead = X.rank;
    }
    if (hd.fatt[D.fac & (NFACT - 1)] > AT_HOSTILE) {
        --hd.fatt[D.fac & (NFACT - 1)];
    }
    if (lead) {
        D.flags |= D_LOST;
    }
    if (D.attitude > AT_HOSTILE && D.attitude < AT_ALLIED) {
        --D.attitude;
    }
    for (i = 0; i < hd.ndens; ++i) {
        hy_bank (pb);
        r = &POP->den[i];
        if (r->fac != D.fac || r->sn != D.sn || (r->flags & (D_OUT | D_ACTOR | D_DEAD)) != D_OUT || r->id == D.id ||
            apart (r->x - bx, r->y - by) > RF_R) {
            continue;
        }
        if (lead) {
            r->flags |= D_LOST;
        }
        if (r->attitude > AT_HOSTILE && r->attitude < AT_ALLIED) {
            --r->attitude;
        }
        r->ready = now + RF_STAY;
        hub_map (0);
        for (j = 0; j < 8; ++j) {               /* (A square about the body, its own) */
            x = bx + head_x[(j + i) & 7];
            y = by + head_y[(j + i) & 7];
            if (ck_at (D.sn, x, y) && open_sq (at (D.sn, x, y)) && !taken (0xFF, x, y) && !rec_on (D.sn, x, y)) {
                hy_bank (pb);
                r->x = x;
                r->y = y;
                r->face = bearing (bx - x, by - y) & 6;
                break;
            }
        }
    }
    hub_map (0);
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* Record D (its kind's K), out but not an actor, moved by its day as it's due (roam's: lim squares about its home it
** may go, 0 none, off its lair's stratum): asleep at its bed or at its meal (its lair's home, or a square beside it),
** due again as it wakes or its meal's done; at leisure where its pastime's had (target's), due as it ends; at work in its work's room; on watch, in the room of its rounds the clock
** says; else about, a square of its range, as ever (the same dice).  1 if it's come near the character */
unsigned char __fastcall__ s_wander (unsigned char lim)
{
    unsigned char s, j, n = 0;
    unsigned x, y;

    s = sched (D.kind, D.id);
    dsn = D.sn;
    rhx = tx = D.hx;
    rhy = ty = D.hy;
    if (!target (s, s == SC_WORK ? NACTORS : (unsigned) (now >> 11) + D.id, D.id)) {
        s = SC_ABOUT;                           /* (No such room made: about) */
    }
    x = tx;
    y = ty;
    if (s == SC_ABOUT) {
        j = n = 2 * lim + 1;                    /* (Its squares across and down, about its home) */
        if ((K.flags & K_LAIR) && lim == D.lrx) {
            j = D.lrx;
            n = D.lry;                          /* (A lair keeper's: its lair's room, s_place's; out for food, fends's,
                                                **   twice its width about it.  Leash's round 2) */
        }
        x = D.hx + random (j) - (j >> 1);
        y = D.hy + random (n) - (n >> 1);
        n = 0;
    } else if (s == SC_MEAL && apart (D.x - x, D.y - y) > 1) {
        meal ();
    }
    for (j = s == SC_ABOUT ? 8 : 0; lim && j < 9; ++j) {   /* (Its place, or a square beside it) */
        if (x == D.x && y == D.y) {
            break;                              /* (There already) */
        }
        if (ck_at (D.sn, x, y) && open_sq (at (D.sn, x, y)) && (!deep_at (D.sn, x, y) ||
            (kx_get (D.kind), wades (X.water, D.sn, x, y))) && !taken (0xFF, x, y) && !rec_on (D.sn, x, y)) {
            D.x = x;
            D.y = y;
            D.face = random (4) * 2;
            n = D.sn == pcs && apart (x - pcx, y - pcy) <= ACT_R + 16;    /* (Near the character now) */
            I_TROD_TKIND (im) = D.kind;         /* (Its passing: the world's traces, kept where it holds the chunk) */
            I_TROD_SN (im) = D.sn;
            I_TROD_X (im) = x;
            I_TROD_Y (im) = y;
            I_TROD_HOW (im) = D.face;
            I_TROD_STAY (im) = 0;               /* (A passing, no stay) */
            trodden ();
            break;
        }
        x = tx + head_x[(j + D.id) & 7];
        y = ty + head_y[(j + D.id) & 7];
    }
    if (s == SC_WATCH && unf[D.fac & (NFACT - 1)]) {
        rfound ();                              /* (A body of its faction's on its rounds: part day_kept's, 2026-11-02) */
    }
    x = pcrest ? 10 * ROAM_T : ROAM_T;          /* (The character resting: ten times the while, the long durations'
                                                **   coarser ticks) */
    D.ready = now + (s == SC_SLEEP || s == SC_MEAL || s >= SC_LEISURE ? (unsigned long) smins * 600 : x + random (x));
    if (s == SC_WORK && (K.styles & (K_DIGS | K_MINES)) && work_dig (0x80 | NACTORS) != 0xFF) {
        D.ready = now + SPELL;                  /* (At its lair's dig's face: a spell of it, the world's, coarse:
                                                **   part tunnellers's) */
    }
    return n;
}

/* Actor k (the copy a, its kind's K) by its day, as it's about nothing else (decide's: nothing sensed, no foe, no
** noise heard), on its lair's stratum: to its bed and asleep there (its home), snoring now and then; to its meal there;
** to its work's room and at work; on watch, walking its rounds (its lair's chunk's rooms in turn, a fellow on watch
** near talked to as it gets to each); out of the character's sight at the turns pace, coarsely, a few squares at a
** time.  Its step, 0xFE a wait (wt), or 0xFF (about: decide's own idle ways, as ever) */
#pragma code-name (push, "SW_day_kept_CODE")
#pragma rodata-name (push, "SW_day_kept_RODATA")
unsigned char __fastcall__ s_daily (unsigned char k)
{
    struct actor* q;
    unsigned char s, d, j, was;

    hub_map (0);
    q = &HUB->actor[k];
    was = q->doing;
    if ((int) (md.aday[k] - (unsigned) (now >> 8)) <= 0) {
        den_get (a.den);
        plan (k);                               /* (Its day, and its place: part day's, as it changes) */
    }
    if ((s = md.aact[k]) == SC_ABOUT || (s == SC_SLEEP && (int) (md.upto[k] - (unsigned) (now >> 8)) > 0)) {
        return 0xFF;                            /* (About; or woken a while, up) */
    }
    if (s == SC_ATE) {
        s = SC_MEAL;                            /* (At its meal, had: no more of it this sitting) */
        was = DO_EAT;
    }
    WANT_GET (k);
    if (s != SC_SLEEP && s != SC_MEAL && (unsigned char) (NOW_U - wa) >= W_OUT) {
        return 0xFF;                            /* (Folk past a sitting missed, none at their larder nor on them: out for
                                                **   food, about and ranging the further (s_hungry's): forage (food lying
                                                **   taken up and eaten, s_take_way's), rob (a robber's, its nature, as it's
                                                **   about), by their nature; Ac4's Hungry, one19's) */
    }
    if (s == SC_LEISURE + PT_DRINK) {
        q->mood |= AM_DRUNK;                    /* (At its cups: in drink a while after, doze's) */
        md.drunk[k] = (unsigned) (now >> 8);
    }
    a.doing = s + DO_SLEEP - SC_SLEEP;
    if (s == SC_WORK && (K.styles & (K_DIGS | K_MINES)) && (d = work_dig (0x80 | k)) != 0xFF) {
        return d;                               /* (At its lair's dig: a spell at its face, or a step to it: part
                                                **   12's) */
    }
    d = 0xFF;
    if (apart (a.x - md.atx[k], a.y - md.aty[k]) > 1 + (s >= SC_WORK && s != SC_WATCH)) {
        if (s != SC_WATCH) {
            a.doing = DO_ROAM;                  /* (On its way: about its business) */
        }
        refx = md.atx[k];
        refy = md.aty[k];
        if (turns && !(*at (a.sn, a.x, a.y) & T_VIS)) {
            for (j = 0; j < 4 && (d = step_for (k, 2 * K.range + 8, S_TOWARD)) < 8; ++j) {
                a.x += dir_x[d];                /* (Unseen: a few squares at once, of no time, as coarse's) */
                a.y += dir_y[d];
                a.face = DH (d);
                I_STEP_WAY (im) = I_STEP_DEN_W1 (DH (d), 1, 0);
                I_STEP_SENSE (im) = I_STEP_DEN_W2 (1, 0);
                act (I_STEP, k);
            }
            d = j || d == 0xF8 ? 0xFE : 0xFF;   /* (A door on its way worked: way's, 2026-11-02) */
            wt = pcrest ? 6000 + random (6000) : 60 + random (60);
        } else {
            d = step_for (k, 2 * K.range + 8, S_TOWARD);
        }
        refx = pcx;
        refy = pcy;
        if (d != 0xFF) {
            return d;
        }
        a.doing = s + DO_SLEEP - SC_SLEEP;      /* (No way nearer: there, as near as it gets; on watch, on to the
                                                **   next room) */
    }
    hub_map (0);
    if (s == SC_SLEEP && HUB->actor[k].pos == POS_STANDING) {
        I_RISE_POS (im) = POS_PRONE;            /* (At its bed: lain down to sleep, prone, the world's; 2026-11-02) */
        act (I_RISE, k);
    }
    if (s == SC_WATCH && unf[a.faction & (NFACT - 1)] && found (k)) {
        d = DE_ALARM;                           /* (A body found: the alarm raised) */
    } else if (s == SC_WATCH) {
        ++md.pway[k];                              /* (On to the next room: its place asked again) */
        md.aday[k] = (unsigned) (now >> 8);
        hub_map (0);
        for (j = 0, q = HUB->actor; j < NACTORS; ++j, ++q) {
            if (j != k && q->name[0] && q->doing == DO_GUARD && q->faction == a.faction && q->sn == a.sn &&
                apart (q->x - a.x, q->y - a.y) <= 3 && !random (2)) {
                d = DE_TALK;                    /* (A fellow on watch near: a word with it as they go) */
            }
        }
    } else if (s == SC_MEAL && was != DO_EAT) {
        if ((unsigned char) (NOW_U - wa) >= 2) {
            md.aact[k] = SC_ATE;                /* (A meal a sitting: none again as its sitting's begun again, its doing
                                                **   turned and back, one19b's) */
            FILL (k, I_EAT, 1, 1);             /* (A meal, one of its three a day (Ac4's Hungry, one19's), hungry at all:
                                                **   the world's act, at its larder first, else what it carries (wfeed.c's
                                                **   choice), the larder used up as any food is (T3), its want fed by it) */
        }
        if ((unsigned char) (NOW_U - wd) >= PINT_U) {
            FILL (k, I_DRINK, NOW_U - wd, PINT_U);   /* (And its lair's water) */
        }
    } else if (s == SC_SLEEP && !random (4)) {
        d = DE_SNORE;
    } else if (s > SC_LEISURE + PT_READ && s < SC_LEISURE + PT_MEND && !random (3)) {
        d = s - SC_LEISURE + DE_PASTIME;        /* (Its pastime heard: dice rattling, a song, voices ...) */
    }
    if (d != 0xFF) {                            /* (Heard, or seen: where it stands, as a rally's, the world's) */
        I_GOTO_DOING (im) = I_GOTO_FACE (im) = 0xFF;
        I_GOTO_X (im) = a.x;
        I_GOTO_Y (im) = a.y;
        I_GOTO_HEARD (im) = d;
        I_GOTO_LOUD (im) = d == DE_ALARM ? ALARM_LOUD : d == DE_TALK || d >= DE_PASTIME + PT_TALK ? TALK_LOUD : SNORE_LOUD;
        post (I_GOTO, k + 1);
    }
    wt = (s == SC_SLEEP ? 150 : s == SC_WATCH ? 20 : 100) + random (100);
    if (pcrest) {
        wt *= 10;                               /* (The character resting: the coarser ticks) */
    }
    return 0xFE;
}

/* Actor k at leisure (was: its doing, DO_LEISURE + its pastime) risen to act (decide's: it's sensed the character, or
** a foe, or flees): its pastime let go, where it stands (DE_UP + its pastime: "The bandit lets the dice fall."), seen
** (the UI's; heard, nothing), as a rally's */
void __fastcall__ s_roused (unsigned char k, unsigned char was)
{
    if ((unsigned char) (a.doing - DO_WATCH) >= DO_DOWN - DO_WATCH && dnow != 0xFC && dnow != 0xFA) {
        return;
    }
    I_GOTO_DOING (im) = I_GOTO_FACE (im) = 0xFF;
    I_GOTO_X (im) = a.x;
    I_GOTO_Y (im) = a.y;
    I_GOTO_HEARD (im) = was - DO_LEISURE + DE_UP;
    I_GOTO_LOUD (im) = 1;
    post (I_GOTO, k + 1);
}
#pragma code-name (pop)
#pragma rodata-name (pop)

#pragma code-name (pop)
#pragma rodata-name (pop)
