/*
** dq0harn.h - (dq0harn) the referee's parts: the character's sheet and the words into a reply (dq0harn.c's), the
** sheet in words and harm taken on it (sheet.c's, overlay 1: called through bank.s's stubs), fights and the
** creatures' sheets (fight.c's, overlay 2), the banks (bank.s)
*/

#ifndef _DQ0HARN_H
#define _DQ0HARN_H

#include "../dq0/referee.h"                /* (The skeleton's: the words into a reply, what's to hand) */
#include "../dq0/rsmeta.h"                   /* (The sheet's tongues and scripts, the meta programs' too) */

/* RS_OUTFIT's tags (rs.h's x[0], x[1]): HarnMaster's cultures, classes, wealth and sexes, a bit each, as its outfits.txt
** (this folder's) words them in its tags line, in order: the referee's own (2026-11-11: rs.h's once) */
enum { OT_FEUDAL, OT_IMPERIAL, OT_VIKING, OT_TRIBAL, OT_SINDARIN, OT_KHUZAN, OT_SLAVE, OT_SERF, OT_UNGUILDED,
    OT_GUILDED, OT_NOBLE, OT_POOR, OT_AVERAGE, OT_RICH, OT_FEMALE, OT_MALE };

/* dq0harn.c (and limbs.c's, overlay 5's: health_of, limbs_of, cond_of, rise_of) */
extern harn_char pc;                            /* The character */
extern char name[16], calling[20];
#define TONGUE_LINES    META_TONGUES            /* (rsmeta.h's, 8: tongues and scripts past its own: the book's most, a Save-K'nor
                                                **   cleric's church tongue, two more tongues, its church script, a second and
                                                **   its native one, Character 23, six; and room for what a master teaches,
                                                **   the scholar's, the plan's step 12.  The account's and the scholar's too:
                                                **   a sheet with more is refused, loudly, never cut short) */
#define TONGUE_MOST     14                      /* (A line's most in the store: " *sunglyph=100", a name of 8 letters at most,
                                                **   history.txt's) */
#define TONGUES_N       (8 + TONGUE_LINES * TONGUE_MOST)
extern char tongues[TONGUES_N];                 /* Its tongues and scripts (the plan for the game between dungeons, its
                                                **   step 8): each a word after a space, a tongue as the denizens name it
                                                **   ("khuzdul=12"; the first, "common", its own, the Language skill's), a
                                                **   script a * before it ("*delvic=83"; "*ardic", its native one, the
                                                **   Script skill's): its file's "language NAME=ML" and "script NAME[=ML]"
                                                **   lines (hmchar's), written back as they are; one that won't fit, its first
                                                **   byte '!', and the sheet's refused (RS_LOAD_PC's result 2) */
extern unsigned char age;                       /* Its age in years (0: not known, no life's record: dq0 -d's) */
unsigned __fastcall__ cond_of (const harn_char* c);        /* Its conditions (rs.h's C_*) */
unsigned char __fastcall__ limbs_of (const harn_char* c);  /* Its limbs (rs.h's LB_*), each one's hurt in lhurt */
signed char __fastcall__ rise_of (const harn_char* h);  /* (Overlay 5's, limbs.c's) Getting up, prone: its grade (the
                                                **   book's Rise, the house's test) */
signed char __fastcall__ bearing_of (signed char steps);   /* (Overlay 5's, bearing.c's) The character's bearings kept
                                                **   (P_BEARING), or the time it keeps (its steps from 64 on: rs.h's
                                                **   TIME_STEPS): its grade, bway a failure's d8 less one */
extern unsigned char bway;                      /* (A failure's d8 less one: the world's) */
extern unsigned char lhurt[4];                  /* (The injuries' levels on its left arm, its right, its left leg, its
                                                **   right) */
extern unsigned char cplan;                     /* (A creature's body, cond_of's: BF_*, the bestiary's) */
extern unsigned char hheld;                     /* (The character's hands that hold something, RS_EQUIP's: DH_*) */
#define BF_MINDLESS     0x01                    /* (The bestiary's flags: bones that move, mindless; */
#define BF_BIPED        0x02                    /*   on two legs, its hands free (folk, the dead); */
#define BF_QUAD         0x04                    /*   on four (its forelegs the strike table's arms); neither, no legs
                                                **   to lose: a snake's, a bat's wings, a spider's many); */
#define BF_FOLK         0x08                    /*   folk, its armour only what it wears, its things told: the outfits'
                                                **   gear, DECISIONS.md's answer 7); */
#define BF_BERSERK      0x10                    /*   one that would sooner go berserk than flee (the Gargu-khanu: its
                                                **   breakdown never a flight, the house's, 2026-10-29).  A person, "they",
                                                **   not the bestiary's: the hub's folk, the world's and the UI's in the
                                                **   requests, RS_ATTACK's RS_THEY, RS_TREAT's w2 (one source, 2026-11-17) */
#define conditions()    cond_of (&pc)           /* The character's */
unsigned char __fastcall__ health_of (const harn_char* c); /* Its health (rs.h's H_*) */
extern struct kind wk;                          /* A thing's kind, the catalogue's (RS_ATTACK's strike's, SK_OF;
                                                **   RS_WIELD's, each held in turn), */
void __fastcall__ kind_in (unsigned char k);    /*   copied in (from an overlay too: the window put back) */
signed char __fastcall__ grade (unsigned char level);   /* A level of success (harn.h's) as rs.h's grade */
struct pstate {                                 /* (The character's state's words need, the hub's: copied) */
    unsigned char   gait, watch;                /* Its pace, its watchfulness (rs.h's GA_*, hub.h's WA_*) */
    unsigned char   light, dark;                /* Its light's reach (squares), its square unlit (by feel; 2, its pace
                                                **   said outright there, held to nothing) */
    unsigned char   full;                       /* 1 all of it; 0 the pace and watchfulness only (changed) */
    char            lamp[14];                   /* What gives its light */
    unsigned char   go;                         /* (The pace it's going at: the hub's pc_going, for noticing) */
};
extern struct pstate ps;
extern unsigned tired, rested;                  /* The character's exertion toward the next fatigue level, its rest
                                                **   toward the next gone (sheet.c's units) */
extern unsigned char spent_at;
extern unsigned long tnow;                      /* (The clock, the hub's, as a request's answered) */
extern unsigned char stance;                    /* (The character's stance, RS_ATTACK's, the same) */
extern unsigned long gseed;                     /* (The game's seed) */
extern unsigned wealth;                         /* (The family's wealth, its file's: 0 none; RS_OUTFIT's) */
extern char bkey[8];                            /* (RS_NEW_ACTOR's key, from the request's text) */

/* skills.c (overlay 7): the character's skills as it goes (slice 4.4, HOUSE.md's skills by use), and its load */
extern unsigned char stress_lv;                 /* (How much stress a skill's used under now, wounds apart: a foe near or
                                                **   a fight, a trap's danger, the dark without a light, a point each:
                                                **   set as a request's answered, HOUSE.md's) */
void __fastcall__ skill_line (char* l, unsigned char rd);    /* Its growth's lines in its file (skills.c's) */
extern unsigned char pc_might;                  /* (How fearsome it is: by its size and its best weapon skill, a creature's
                                                **   reckoning, fight.c's new_beast; develop's, as it's read and rises) */
extern unsigned char fresh;                     /* (Words for it in news not flagged yet: a skill opened; rs.h's
                                                **   C_NEWS, cond_of's) */
void __fastcall__ skill_used (unsigned char sk);    /* Skill sk used by the character (a test of it, its weapon in a
                                                **   fight): a [First Use] one opened, told; an open one's growth */
void __fastcall__ develop (unsigned m);         /* m minutes of rest (RS_TIME's): a night's of it, the rolls each
                                                **   skill's earned, each that rose told */
void __fastcall__ set_load (unsigned qp);       /* The load it carries (quarter pounds), its free pounds less
                                                **   (D13's): its equipment as harn.h has it */
void __fastcall__ equip (const char* key, unsigned char on);    /* A tool to hand (on), or not: its key (RS_EQUIP a
                                                **   1, 0: dtext's copy) */
#define HEFT_MAX(s)     ((s) >= 13 ? 2 : (s) >= 6 ? 1 : 0)  /* The heaviest version of a weapon (TQ_HEFT's: 0 light,
                                                **   1 average, 2 heavy) wielded at Strength s without penalty (D13's,
                                                **   the house's: the book's table's rows, Combat 3) */
extern harn_equip carried;                      /* (Its load as harn.h has it: wt its encumbering part, cost the whole,
                                                **   tenths of a pound) */

/* A creature's sheet (a denizen's record's: kept in a bank of the referee's, 32 bytes each, by the record's number):
** what it is (the bestiary's entry), its own attributes, its state, its injuries; made the first time it's an actor */
struct beast {
    unsigned char   kind;                       /* Its bestiary entry plus 1 (0: none yet) */
    unsigned char   att[5];                     /* Strength, Stamina, Dexterity, Agility, Will */
    unsigned char   wt;                         /* Its weight, in 4 lb */
    unsigned char   state;                      /* HARN_CONSCIOUS ... (| BS_DISARMED) */
    unsigned char   bl;                         /* Bloodloss */
    unsigned char   ninj;
    harn_injury     inj[3];                     /* (More: the last takes their levels) */
    unsigned long   out;                        /* Senseless till then (the clock's tenths) */
};
#define BS_DISARMED     0x80                    /* (Its state's: its weapon let fall, its fists till it takes it up:
                                                **   fight.c's, slice 4.1b's) */
#define BS_SHOCKED      0x40                    /* (Its state's, senseless: it comes round in shock, the book's last
                                                **   shock roll's, sheet.c's wake; in shock, its out its shock's
                                                **   healing rate: slice 4.3's) */
#define NSHEETS         256
typedef char beast_fits[sizeof (struct beast) * NSHEETS <= 0x2000 ? 1 : -1];
extern struct beast bs;                         /* (A sheet, copied out of the bank) */

/* A creature's body (2026-10-31, every actor's tiring: HOUSE.md's fights): its fatigue, by the character's rules
** (sheet.c's o_spent: a level 6000 units, strenuous work 2 a tenth, rest a unit a tenth and then a level each ten
** minutes), kept in a bank of the referee's beside the sheets (fb: 16 bytes each, by the same number), reckoned at
** need by the clock, never ticked: each round of a fight charged as strenuous work (the book's second variant, a level
** each five minutes of it), the time since its last round rest */
struct bbody {
    unsigned char   fl;                         /* Its fatigue levels (its want's among them: wfl) */
    unsigned char   wfl;                        /* Those of its hunger and thirst (BW_FL: its want's levels', the
                                                **   character's measure, not rested off), | its meals left of a ration
                                                **   begun times 16 (BW_MEALS), | BW_NONE it wants nothing (the dead) */
    unsigned        ex;                         /* Its exertion toward the next level */
    unsigned long   at;                         /* The clock it was last reckoned at (its last round's end; 0 never) */
    unsigned        h, t;                       /* Its want (one19's: WORLD-MODEL.md's B9, the ruleset's, every body's):
                                                **   its minutes of hunger and of thirst (rf/want.c's measure), */
    unsigned        wat;                        /*   as of the clock's minute (its low 16 bits): reckoned at need, never
                                                **   ticked (tire.c's) */
    unsigned char   air[2];                     /* The air it's breathed (rf/air.c's air_den: its whitedamp's doses, its
                                                **   blackdamp's strength times 64 and minutes; step 12's, every body
                                                **   exposed, WORLD-MODEL.md's Ac4): its breath's levels held in its
                                                **   fatigue (air_held), as the character's are */
};
#define BW_FL(w)        ((w) & 15)
#define BW_MEALS        0x30
#define BW_NONE         0x80
#define BBODIES         (NSHEETS * sizeof (struct bbody))
typedef char bbody_fits[sizeof (struct bbody) == 16 ? 1 : -1];
extern unsigned char sb;                        /* (The sheets' bank) */
extern unsigned char fb;                        /* (Their bank) */
extern struct bbody bb;                         /* (tire.c's, overlays 7 and 11's: a body, copied out) */
unsigned char __fastcall__ tire (unsigned char n, unsigned w);  /* Sheet n's body brought up to now (bb), w tenths of
                                                **   strenuous work ending now: 1 a level more (not kept) */
unsigned char __fastcall__ worked (unsigned char who);  /* Actor who's round of a fight charged, kept: 1 a level more */
void __fastcall__ want_new (unsigned n, struct req* r); /* Sheet n's want as it's an actor (n | 0x100: a new creature):
                                                **   RS_NEW_ACTOR's (r a copy), its record's, the reply's (tire.c's) */
extern unsigned char aden[NACTORS];             /* (Each actor's record: its sheet's number) */
void __fastcall__ sheet_get (unsigned char n);  /* Sheet n into bs */
void __fastcall__ sheet_put (unsigned char n);  /*   and back */

/* sheet.c (overlay 1) */
extern char hurt[200];                          /* The last harm's words */
void sheet (void);                              /* The sheet, into the reply */
void brief (void);                              /*   its short lines */
void state (void);                              /*   its state: pace, watchfulness, condition, light (ps's) */
signed char __fastcall__ noticing (const struct req* r);  /* A notice's steps by its state (r a copy; ps's) */
void __fastcall__ spent (unsigned t);           /* Time spent (t tenths) at spent_at's pace (or GA_WORK, GA_REST):
                                                **   fatigue */
void __fastcall__ harm (struct req* r);         /* A harm (r a copy, in the main RAM, but its text) */
unsigned char __fastcall__ wound (harn_char* c, unsigned char loc, unsigned char aspect, int impact,
    unsigned char by);                          /* A wound taken (harn_wound's, HARN_W_*), the game's ways round it:
                                                **   the record's room, the shock roll of one in shock; by what dealt
                                                **   it (BY_*: the character's, kept in pc_by) */
void __fastcall__ wound_words (char* w, unsigned char sev, unsigned char loc, unsigned char aspect, unsigned char il,
    unsigned char by);                          /* A wound's words into w, the main RAM's ("a serious bite to your
                                                **   right elbow (S2)"; by | BY_ITS, "to its"; sev HARN_KILL, a death's) */
void __fastcall__ xs_jump (unsigned long n);    /* (Overlay 10's: xsjump.c) The dice stream moved on n numbers */
unsigned char __fastcall__ dice_pass (unsigned n);  /* (Part scene's: dq0harn.c) A test's dice hook set, n d6 passed
                                                **   over (rolls sure to fail): 1, counted as rolled, if it forces none */
void __fastcall__ rouse (harn_char* c, unsigned long* o, unsigned char i);    /* (Overlay 10's: sheet.c) A senseless
                                                **   one's shock rolls due by now, one a round as its time comes */
void unrouse (void);                            /* (Overlay 10's: sheet.c) The character not senseless, its rolls none:
                                                **   a file read (load_pc's; overlay 4's room, part sheets's image there) */
extern unsigned long ko_at[NACTORS + 1];        /* (sheet.c's: each senseless one's fall, 0 the character, an actor's
                                                **   entry plus 1; */
extern unsigned ko_n[NACTORS + 1];              /*   its shock rolls since) */
#define KOS             ((unsigned char*) 0x8000 + BBODIES + 0x100)    /* (A creature's fall and rolls kept by its
                                                **   sheet's number, 6 bytes each (ko_at, ko_n), in fb past the skills'
                                                **   growth (skills.c's GROW): saved in beasts.dat with the bodies, read
                                                **   back as it's an actor again, the user's K16, 2026-11-21) */
#define KOSZ            (NSHEETS * 6)
#define KOSAVE          ((char*) 0x8000 + 224 * sizeof (struct beast))  /* (The actors' falls and rolls as they're saved:
                                                **   in sb past the denizens' records (dq0d's NDENS, 224), each its
                                                **   sheet's number, ko_at, ko_n: beasts.dat no bigger, K16's) */
struct ctox {                                   /* A creature's toxin (one15b, 2026-12-01: B4, poison every body's, the
                                                **   character's course): its healing rate (0 none), where it's got to,
                                                **   its kind (afflict.c's) and its symptoms' levels held times 16, its
                                                **   interval's minutes gone (at rest's) */
    unsigned char   hr, loc, kind, left;
};
#define TOX             ((unsigned char*) KOSAVE + 64)  /* (Kept by its sheet's number, the denizens' records' (under
                                                **   NTOX), in sb past the actors' falls: saved with the sheets, an old
                                                **   save's none, zeros) */
#define NTOX            224
#define PCSAVE          ((unsigned char*) KOS + KOSZ)   /* (fb's: the character's sheet aside while a creature's toxin
                                                **   runs its course in its place, afflict.c's aff_den) */
unsigned char __fastcall__ aff_den (unsigned char n, unsigned char b, unsigned m);   /* (Overlay 8's: creature n's
                                                **   toxin, its sheet in cr, its body b (TB_*), m minutes: 1 dead of
                                                **   it, 2 a toxin in it still) */
unsigned char __fastcall__ air_dens (const unsigned char* a, unsigned char live, unsigned char* sts, unsigned m);
                                                /* (Overlay 11's, rf/air.c's: each creature in the world's air, its
                                                **   bodies' states (bb's air) by actor; those dead of it: step 12's) */
unsigned char __fastcall__ air_held (unsigned char* st);   /* (Overlay 11's: a creature's breath's levels held) */
extern unsigned char crw;                       /* (fight.c's: the creature unpacked, its actor's entry plus 1) */
unsigned __fastcall__ knocked_out (harn_char* c, unsigned long* o, unsigned char* f);  /* Knocked senseless: the
                                                **   tenths till it comes round, *o its time out (AF_AGAIN in *f) */

/* What dealt an injury, for its words (the character's: pc_by, each injury's, kept with its sheet): BY_ASPECT its
** aspect's (a weapon's, a fall's, a trap's); else a creature's own part (the referee's bestiary's weapons, by their
** words: claws and talons alike) */
enum { BY_ASPECT, BY_BITE, BY_CLAWS, BY_STING, BY_HORNS, BY_VENOM };   /* (BY_VENOM: a venom's ache where it's
                                                **   spread, heal.c's) */
#define BY_ITS          0x80                    /* (wound_words's: to a creature, "to its"; */
#define BY_THEIR        0x40                    /*   with it, a person, "to their": the hub's folk, 2026-11-17) */
extern unsigned char pc_by[HARN_INJMAX];
extern unsigned char pc_dr[HARN_INJMAX];        /* (The dressing on each of the character's injuries, its bandage's grade
                                                **   plus 1, 0 none: dress.c's, kept in step with pc_by; its file's
                                                **   "dressed" line, HOUSE.md's bandages, 2026-11-10) */
#define DR_GRADE        0x0F                    /* (Its grade plus 1; */
#define DR_MAT          0x70                    /*   its cloth, DM_* times 16 (0 not known: a file's from before it was
                                                **   kept), the tools' letter's (the world's s_tools, R ... U): the
                                                **   user's, 2026-11-11, the sheet's "dressed in linen, soiled"; */
#define DR_SOILED       0x80                    /*   soiled by the days since it went on, heal.c's, and dq0acct's days
                                                **   between dungeons, the user's, 2026-11-11) */
enum { DM_NONE, DM_HEMP, DM_LINEN, DM_WOOL, DM_SILK };  /* (A dressing's cloth: the tools' letter less 'Q', the "dressed"
                                                **   line's less 'q') */
#define DR_SOIL(d)      (((d) & DR_GRADE) > 4 ? ((d) & (DR_GRADE | DR_MAT)) - 3 | DR_SOILED : ((d) & DR_MAT) | 1 | DR_SOILED)
                                                /* (A dressing a day the more soiled: three grades the worse, 1 the
                                                **   filthiest, its cloth kept) */
void __fastcall__ dress_line (char* l, unsigned char out);  /* (Overlay 9's, dress.c: its file's "dressed" line read, or
                                                **   written into l) */
#define IF_POOL         0x80                    /* (An injury's flags, the referee's own, the library's never: the
                                                **   lesser hurts past the record's room, folded together: wound's) */

/* missile.c (overlay 7): a missile's attack (RS_ATTACK's RS_MISSILE: fight.c's, its sides made), and fight.c's that
** it calls (through their stubs) and shares: the sides, the request, its effects, its words */
unsigned shot (void);                           /* (Its declarations after struct side's, below) */
struct side;
void __fastcall__ heft (struct side* s);        /* (skills.c's) Side s's weapon's version: its impacts, a Strength's
                                                **   penalty (D13's) */

/* fight.c (overlay 2) */
void __fastcall__ fight (struct req* r);        /* RS_NEW_ACTOR, RS_ATTACK, RS_MORALE, RS_TIME, RS_CONTEST (a
                                                **   creature's side: r a copy, as harm's) */
extern unsigned long pc_out;                    /* (The character senseless till then, the clock's tenths) */
extern harn_char cr;                            /* (A creature's sheet unpacked: the fight's, heal.c's too) */
unsigned char __fastcall__ beast_flags (unsigned char kind);   /* (A sheet's kind's BF_*, the bestiary's) */

/* heal.c (overlay 6): wounds over time (slice 4.3) */
#define NEWS_N          120
void __fastcall__ want (struct req* r);         /* (Overlay 11's, want.c: hunger and thirst, RS_TIME's, r a copy: the
                                                **   character's, and every actor's, one19's) */
extern unsigned char wantfl;                    /* (Its fatigue from want: the world's hunger and thirst, RS_TIME's
                                                **   x[1], slice 4.9's; not rested off; kept in its file's "body" line) */
extern struct pwant want_pc;                    /* (Its hunger and thirst, the referee's own: ../dq0/rf/want.c's, kept in
                                                **   its file's "body" line, step 12's) */
extern char news[NEWS_N];                       /* (What time did to the character, in words: RS_DESCRIBE b 4's) */
extern char tpart[16];                          /* (RS_TREAT's part said: its text's, copied) */
struct venom {                                  /* (The character's toxin, a venom or a poison: its healing rate, 0 none;
                                                **   where it's got to; its kind, afflict.c's; its interval's minutes
                                                **   gone, at rest's) */
    unsigned char   hr, loc, kind;
    unsigned        left;
};
extern struct venom pv;
struct sick {                                   /* (Its disease: its healing rate, 0 none; its kind, afflict.c's; its
                                                **   day's minutes gone; its incubation's minutes left, 0 shown) */
    unsigned char   hr, kind;
    unsigned        left, inc;
};
extern struct sick pd;
extern unsigned char afffl;                     /* (Its afflictions' fatigue levels: its symptoms', its breath's; held,
                                                **   not rested off) */
extern unsigned char aff_breath;                /* (Its breath's among them: bad air, rf/air.c's) */
extern unsigned rest_m;                         /* (Its rest toward its healing rolls, minutes: RS_TIME's at rest) */
void __fastcall__ body_req (struct req* r);     /* RS_HARM, RS_TIME, RS_TREAT (r a copy) */
unsigned char __fastcall__ envenom (const char* key, unsigned char loc, int impact);   /* (fight.c's: a venomous
                                                **   bite, 1 told; a sickly one's, its disease caught or not) */
void body_state (void);                         /* (The status's: sheet.c's o_state's) */
unsigned char __fastcall__ aff_time (struct req* r);    /* (Overlay 8's: its afflictions' course, RS_TIME's, r a
                                                **   copy: the grade's bits) */
void __fastcall__ body_line (char* l, unsigned char rd);    /* (Overlay 8's: the save's "body" line made, or read) */
extern unsigned out_t;                          /* (Knocked senseless by a venom's ache: RS_TIME's w2) */

/* The bestiary (beasts.c's, overlay 5's read-only data since 2026-10-29: the peoples' room in overlay 2): by the kinds'
** keys, each one's attributes (Strength, Stamina, Dexterity, Agility, Will), its weight (4 lb), its size (1 tiny ... 4 a
** man ... 6 very large), its Initiative (its courage: morale) and Dodge, its hide's protection (blunt, edge, point,
** fire), and its weapons (a word, its ML, its impact, its aspect, the part it strikes with: 0xFF a weapon held), the
** first the one it uses most; an entry copied out into the main RAM as it's wanted (fight.c's beast) */
struct nweapon {
    char            word[7];
    unsigned char   ml, imp, aspect, part;
};
struct bkind {
    char            key[8];
    unsigned char   att[5];
    unsigned char   wt, size, ini, dge;
    unsigned char   arm[4];
    unsigned char   flags;
    struct nweapon  w[2];
};
#define NBEASTS         29                      /* (beasts.c's entries: its check) */
extern const struct bkind bestiary[NBEASTS];    /* (Overlay 5's: read with bread, never in the window here) */

/* A side of a fight, as a blow wants it (fight.c's; gear.c's for the character) */
#define SIDE_BLK        4
#define BARE_ARM        NTOOLS
struct side {
    harn_char*      c;
    unsigned char   who;                        /* 0 the character, else an actor's entry plus 1 */
    unsigned char   size;
    int             aml, dml, dodge;            /* Its attack's EML, its block's (with what it holds), its dodge's */
    signed char     imp[3];                     /* Its weapon's impacts */
    unsigned char   part;                       /* (Its weapon a part of it: the part it strikes with; else 0xFF) */
    unsigned char   bare;                       /* (Its block a bare arm's) */
    unsigned char   nblk;                       /* (The character's: what blocks, each thing it holds that can, else a
                                                **   bare arm: up to SIDE_BLK; each one's */
    unsigned char   bslot[SIDE_BLK];            /*   slot in tools, BARE_ARM a bare arm's, */
    int             bml[SIDE_BLK];              /*   block's EML) */
    unsigned char   aslot;                      /* (And the slot of what it strikes with: BARE_ARM a part of it) */
    unsigned char   dslot;                      /* (And of what it defended with last: BARE_ARM a bare arm, 0xFF a
                                                **   dodge: gear.c's pc_defence) */
    const struct bkind* b;                      /* (A creature's entry; 0: the character) */
    char            word[14];                   /* Its weapon, in a word (a thing named, its kind's name) */
    unsigned char   sk;                         /* (The character's: the skill it fights with, pc_side's) */
    unsigned char   they;                       /* (A creature one of the speaking peoples: its words "their", the
                                                **   world's RS_THEY, RS_THEY_A; one16's, a blow between any two) */
};

#define SHOT_DROP       0x8000                  /* shot's value: what it shot with let fall (fight.c's effect); else */
#define SHOT_HIT(n, z, a, loc)  ((n) << 8 | (z) << 10 | (a) << 12 | (loc))  /* a strike of n dice at z (fight.c's
                                                **   strike, the attacker's aspect a, at location loc); 0 none */
#define PD_SHIELD       0xFE                    /* pc_defence's f: the best block of the shields the character holds
                                                **   (their EML; its word in d's), 0 none: a missile's */
extern struct side A, D;
extern struct req* R;
extern unsigned char nfx, prones;
extern unsigned char fbegun;                     /* (fight.c's: a creature's blow at the character begun, sure to strike,
                                                **   its rest to come: rf_answer's mark, O_BEGUN, then fight again) */
extern char line[2][72];
void __fastcall__ effect (unsigned char target, unsigned char kind, unsigned cond, unsigned char band,
    unsigned char loc, unsigned char aspect);   /* (fight.c's, through its stub) An effect of the reply's */
void __fastcall__ strike (struct side* s, struct side* t, unsigned char n, unsigned char z, unsigned char part,
    char* w, unsigned char stop);               /* (fight.c's, through its stub) Side s strikes side t: n dice */
void __fastcall__ on_side (const struct side* s);   /* (fight.c's, through its stub) Side s's sheet the one in cr (a
                                                **   creature's: two in a blow between actors, one at a time, one16's) */
void hbeast (void);                             /* (fight.c's, through its stub) A creature's harm, side D's (RS_HARM at
                                                **   an actor) */

/* grapple.c (overlay 9): grappling (RS_ATTACK's RS_GRAPPLE: fight.c's, its sides made; HOUSE.md's grappling) */
void grip (void);

/* gear.c (overlay 3): the character's weapons and armour */
void __fastcall__ hit_thing (struct req* q, struct side* s);   /* A blow at a thing (RS_ATTACK at RS_THING: fight.c's,
                                                **   side s the attacker's) */
void __fastcall__ pc_side (struct side* s);     /* Its side of a fight: what it strikes with (pc_way's), blocks with,
                                                **   dodges */
unsigned char __fastcall__ pc_defence (struct side* d, unsigned char f, unsigned char armed);  /* Its defence (HARN_*)
                                                **   against foe f this round (a round's defences, the user's) */
void __fastcall__ pc_wield (struct req* r);     /* RS_WIELD: what it would strike with, of what it holds (r a copy,
                                                **   its words put); its hands empty, the best it carries */
unsigned char __fastcall__ fumbled (const struct side* s, unsigned char att);  /* The hands that let go of what side s
                                                **   fumbled (its attack's, att 1; its block's), rs.h's DH_* */
unsigned char __fastcall__ wq_of (const struct side* s, unsigned char att);  /* Its Weapon Quality, of what it strikes with
                                                **   (att) or blocked with: 0 none */
extern unsigned char nobreak;
unsigned char w_damage (void);                  /* A block's Weapon Damage, A's and D's: 1 the attacker's broken, 2 the defender's */
unsigned char __fastcall__ wound_drops (const struct side* t, unsigned char loc);  /* The hand an arm's wound at loc
                                                **   lets go of what it holds (DH_*) */
unsigned char __fastcall__ pc_armour (unsigned char loc, unsigned char aspect);    /* Its armour at loc against an
                                                **   aspect (HARN_*), all its worn pieces', the last named in arm
                                                **   (""); loc SOLE: its soles' (a kick at a thing) */
#define SOLE    0x7F
extern char arm[16];
#define DPIECES 8                               /* (An actor's pieces worn, at most: the denizens' gear) */
#define DTEXT_N 80
extern unsigned char dwr[NACTORS];              /* (Each actor's weapon held, its row: 0 none, 0xFF untold, the bestiary's;
                                                **   the world's RS_EQUIP for an actor, the outfits' gear) */
extern unsigned char dsh[NACTORS];              /* (Its shield held, its row) */
extern char dshw[14];                           /* (The shield's word, den_side's: a block's words, 2026-10-29; */
extern signed char dshi[3];                     /*   its impacts, a fist's or a claw's that meets it) */
extern unsigned char dpc[NACTORS][DPIECES];     /* (Its pieces worn) */
extern char dtext[DTEXT_N];                     /* (Its marks, RS_EQUIP's text, copied in) */
void __fastcall__ den_equip (unsigned char k);  /* Actor k's things told (dtext's marks) */
void __fastcall__ den_side (struct side* s, unsigned char k);  /* Its blow by the weapon it holds (fight.c's: s's aml
                                                **   and word its kind's own weapon's) */
unsigned char __fastcall__ den_armour (unsigned char k, unsigned char loc, unsigned char aspect);  /* Its armour at
                                                **   loc against an aspect, its pieces' (the last named in arm) */
extern unsigned char pc_way;                    /* (RS_ATTACK's strike, the character's side's, as a request's answered: SK_*; SK_OF a
                                                **   kind, its kind in wk) */
extern unsigned char pc_hand;                   /* (RS_ATTACK's hand: the hand that holds it, items.h's IH_*) */

/* bank.s */
void __fastcall__ setbank (unsigned char b);
unsigned char getbank (void);
void __fastcall__ bread (unsigned char bank, const void* from, void* to, unsigned n);
void __fastcall__ bwrite (unsigned char bank, void* to, const void* from, unsigned n);
extern unsigned char ovbank[];                  /* (bank.s's, OVMAX of them: OVLS, the build's count of dq0harn.cfg's) */

#endif
