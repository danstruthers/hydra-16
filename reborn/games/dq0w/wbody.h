/*
** wbody.h - (dq0w) the denizens' bodies (DENIZENS.md: in the tasks), the world's as the character's is: what the
** main code (dq0w.c) and their swapped parts share, in the main RAM: wbody.c's part den_bodies (their intents carried out),
** wfight.c's part fight_blows (the blows, the bleeding).
*/

#ifndef _WBODY_H
#define _WBODY_H

extern struct actor bd;                         /* The body at hand, copied out of the hub's header (bd_get) */
extern unsigned char bk;                        /*   its entry */
extern unsigned bpx, bpy;                       /*   and the character's square and stratum, as the hub has them */
extern unsigned char bps;
extern struct msg bev;                          /* An event told */
extern unsigned char evb;                       /* (dq0w.c's: the world's events' one sender, work.h's too: kind, who,
                                                **   w1, evb its b; the hub's header in the window after) */
void __fastcall__ event (unsigned char kind, unsigned char who, unsigned w1);
extern unsigned char bleeds;                    /* The bodies bleeding: bit k, entry k */
extern unsigned char poisoned;                  /* The bodies with a toxin in them (the referee's: RS_TIME's still), bit k,
                                                **   entry k, and those exposed to one now (one15b, 2026-12-01: B4) */
extern unsigned char daff[1 + NACTORS];         /* What each body is exposed to now (rs.h's TB: AK_*, its dose), by who
                                                **   (0 the character's, an actor's its entry plus 1), told the referee
                                                **   with the bodies' time (every body's: step 12's, one21) */
extern unsigned char hband;                     /* The last harm's worst wound's band (part harm's body_harm, every
                                                **   body's: 0 unhurt) */
extern unsigned char tox_dead;                  /* Those the bodies' time found dead of a toxin (part tend's) */
extern unsigned long body_at;                   /* When their bloodloss was last reckoned: the minutes told up to (wtend.c's;
                                                **   bled_at, its low word, before: one18b's, the main RAM's room) */
extern unsigned char den_done;                  /* The denizens' turn they've done (their I_DONE's: the hub's den_go) */
extern unsigned char den_saw;                   /* A body fallen: the world to look about again */

/* A square's time to walk into, every actor's (dq0w.c's, the main RAM's: one body rule, GAME-CRITIQUE.md's E4,
** 2026-11-17): its step s, its rise dz, how (SC_*: on steps, a diagonal, its multiplier) */
unsigned __fastcall__ step_cost (unsigned char s, int dz, unsigned char how);
#define SC_STEPS        0x01                    /* (Onto steps: half again) */
#define SC_DIAG         0x02                    /* (A diagonal: seven feet to a square's five) */
#define SC_MUL(m)       ((m) << 2)              /* (Its time times m: a slow pace's, lame, crawling, feeling its way) */

/* Body k copied out (bd, bk; the character's place, bpx ...), and back (its body's bytes only: its mind's the
** denizens'); the hub's header in the window after (each part its own: BD_GET, BD_PUT) */
#define BD_GET(k)       (bk = (k), hub_map (0), memcpy (&bd, &HUB->actor[bk], sizeof bd), bpx = HUB->pc.x, \
                         bpy = HUB->pc.y, bps = HUB->pc.sn)
#define BD_PUT()        (hub_map (0), memcpy (&HUB->actor[bk], &bd, offsetof (struct actor, name)))

/* Hiding oneself (HOUSE.md's: dq0w.c's part hide_self, hid_op's op): the character's, begun (I_RISE's POS_HIDE, the UI's), its time
** up, a stop at a walk's end, a search, a blow, ended (HO_END | HW_*: its words); a denizen's, body bd (HO_DEN | HD_*: its mind's) */
#define HO_GO           0
#define HO_DONE         1
#define HO_MOVED        2
#define HO_SEARCH       3
#define HO_BLOW         4                       /* (Body bd in a blow, the attacker if att is its entry plus 1) */
#define HO_BLOWN        5                       /*   (the same, bd the defender) */
#define HO_THING        6                       /* (A thing handled, the hub's ireq: if it's a doing) */
#define HO_END          0x20
#define HO_STOP         0x80                    /* (A stop with no long task: | the kind it names) */
#define HO_DEN          0x40
void __fastcall__ hid_op (unsigned char op);

/* A blow's missile (wfight.c's: RS_MISSILE's, set before part fight_blows's shot_blow by wshoot.c's, 0 after): what it's shot
** with or the thing thrown, its range's band, MS_* (rs.h's; its range none, 2026-10-30: no referee's) */
struct mshot {
    unsigned char   kind, band;
    unsigned        flags;
};
extern struct mshot mshot;
#define AIM_FIRE        0x20                    /* (den_blow's z: a missile's blow, mshot set: part missiles's) */
unsigned char __fastcall__ shot_op (unsigned char op, unsigned char k, unsigned char z);   /* (Part missiles's: wshoot.c)
                                                **   The missiles' calls: */
unsigned char __fastcall__ pc_shot (unsigned char k);  /* (Part shots's) The character's shot at actor k; 0xFF: the
                                                **   nearest foe it can shoot at, plus 1 (0 none); PS_DEN body bd's
                                                **   shot or throw at the character; PS_UNBOW its launcher let fall */
#define PS_DEN          0xE0                    /* (| its mark (0 the character, else an actor's entry plus
                                                **   1), | PS_HARD thrown hard: one17's) */
#define PS_HARD         0x10
#define PS_UNBOW        0xFD
#define PS_AUTO         0xFC                    /* (The nearest foe within the auto-target range, the hub's pc_auto, its
                                                **   launcher taken as what it shoots with: plus 1, 0 none) */
enum { SO_ARMS, SO_REACH, SO_DEN };             /* what an actor shoots with (k: 0 the character, 1 body bd); whether
                                                **   the character can shoot at k (plus 1: 2, 1 senseless, 0 not);
                                                **   what body bd has to shoot or throw, and a shot (DS_*) */
#define DS_BOW          0x01                    /* (SO_DEN's: its launcher and a missile, not in hand; in hand; */
#define DS_HELD         0x02
#define DS_THROW        0x04                    /*   a thing to throw in hand; to draw; */
#define DS_DRAW         0x08
#define DS_SPENT        0x40                    /*   its launcher spent in its hand; a shot from there) */
#define DS_LINE         0x80
struct stray {                                  /* (A miss's stray's: part shots's, from where it was shot at whom, the
                                                **   thing thrown) */
    unsigned char   sn;
    unsigned        sx, sy, tx, ty, thr;
};
unsigned char __fastcall__ mfall (unsigned char sn, unsigned sx, unsigned sy, unsigned tx, unsigned ty, unsigned char out,
    unsigned char mk, unsigned thr);            /* (Part missile_fall's) Where a missile falls (out a blow's O_*); or
                                                **   (out MF_LINE) thing thr thrown at a square by mk (0 the character,
                                                **   else an actor plus 1) from sx, sy, coming down at tx, ty: a body it
                                                **   passes struck, its entry (0xFE the character), else 0xFF */
#define MF_LINE         0xFE
unsigned __fastcall__ gath_op (unsigned char op, unsigned char a);  /* (Part gather's) The missiles gathered (begun, a
                                                **   their family; its next, 2 on) */
enum { GO_GATHER, GO_ON };
unsigned load_go (void);                        /* (Part missile_fall's) A launcher loaded: its time */

/* ---- The parts' (bank.s's stubs) */
extern unsigned char kit_off;                   /* (dq0w.c's: a denizen's things given way to a command, KO_GAVE; and
                                                **   KO_KEYS, its lair's keys made; the keys made so far, KO_KEY each:
                                                **   wport.c's door_keys, cmd2's, 2026-11-26) */
#define KO_KEYS         1
#define KO_GAVE         2
#define KO_KEY          4
unsigned char ui_first (void);                  /* (dq0w.c's) The UI's command in hand: the denizens' intents wait */
unsigned char ui_long (void);                   /* (And a long job, a line being typed too) */
unsigned char den_held (void);                  /* (dq0w.c's) The denizens' intents held: as main's job a line's keys
                                                **   too, else the command in hand alone (ui_first's) */
void den_intents (void);                        /* (Part den_bodies) The denizens' intents carried out (the hub's di), they
                                                **   rung after */
#define DEN_INTENTS()   (HUB->di_tail != HUB->di_head)  /* (Some to carry out: the hub's header in the window) */
extern unsigned t_end;                          /* (dq0w.c's: the soonest an actor's long task is done, the hub's dtask, */
extern unsigned char dkeep_n;                   /* (dq0w.c's: a game carried on's actors' long tasks kept, wgame.c's) */
extern unsigned char t_live;                    /*   if one's under way: den_due's look, den_tasks') */
void __fastcall__ spend (unsigned char who, unsigned long t);   /* (dq0w.c's: the time actor who spends, every actor's) */
void __fastcall__ t_due (unsigned e);           /* (dq0w.c's: an actor's long task to be done at e, the clock's low word) */
void __fastcall__ t_cut (unsigned char k);     /* (dq0w.c's: actor k's (its entry plus 1) long task broken off) */
unsigned char __fastcall__ t_cut_k (unsigned char kind);  /* (dq0w.c's: body bd's long task broken off by an intent of
                                                **   kind kind, not a door's) */
void den_tasks (void);                          /* (Part den_limbs: wlimbs.c) The actors' long tasks come to their end done */
void den_came (void);                           /* (dq0w.c's: body bd come to the square it's on as its ready says) */
void __fastcall__ blow_due (unsigned char def, unsigned long* r);   /* (dq0w.c's: a blow at def due at *r, no sooner than
                                                **   def came there: every actor's) */
void pc_blow (void);                            /* (wfight.c's, the main RAM's: parts fight_blows, blow_go, one16d's) The
                                                **   character's blow at the actor it's posted (ffoe) */
extern unsigned char ffoe, faim, fstrike, fshand, fstance;   /* (dq0w.c's: the character's fight's choices, its intent's,
                                                **   as an actor's are its intent's and its arm (step 12's, one21e): its
                                                **   blow posted, the actor struck at plus 1 (0 none); its aim (Z_*);
                                                **   what it strikes with (SK_*: the parser's, I_ATTACK's, I_CLOSE's,
                                                **   I_PORTAL's x[1]; SK_OF a kind, a thing; fighting back unbidden,
                                                **   what it holds: RS_WIELD's) and the hand that holds it (items.h's
                                                **   IH_*: the intent's x[2] if it's said, else its hand that holds one
                                                **   of that kind, the main hand's first; 0, a part of it); its stance
                                                **   (rs.h's D_*: the UI's WQ_SET).  Told the referee with each blow,
                                                **   RS_ATTACK's strike, hand and stance, as an actor's are) */
void __fastcall__ den_blow (unsigned char def, unsigned char z);  /* (Part blow_go) Body bd's blow at def (I_ATTACK's: the
                                                **   character, or any actor, one16's) */
void __fastcall__ den_close (unsigned char def, unsigned char z);  /* (Part grapple: wfight.c) Body bd's attack begun at def,
                                                **   its aim z: closed with the character, told first (DE_CLOSES) */
extern unsigned long blow_t;                    /* (wfight.c's: the moment body bd's blow was meant, its intent's (its
                                                **   ready as part den_bodies took it); 0, the clock's: 2026-11-13) */
extern unsigned char gh[NACTORS + 1];           /* (wfight.c's: each body's hold, HOUSE.md's grappling, 2026-11-09; any
                                                **   holder, any held, one16b's: gh[0] the character's, gh[k + 1] actor
                                                **   k's): whom it holds (an actor's entry plus 1, GH_PC the character;
                                                **   0 none), | the rounds it's been choked times 16 (GH_CHOKED), | GH_PIN
                                                **   pinned */
#define grip            gh[0]                   /* (The character's, every body's gh by who) */
#define GH_PC           0x0F
#define GH_CHOKED       0x70
#define GRIP_OF(g)      ((g) & 0x0F)
extern unsigned char gany;                      /* (wfight.c's: every hold's bits together, 0 none: den_intents' to look) */
void __fastcall__ grip_off (unsigned char told);    /* (Part intent_more) The hold of holder told >> 4 (0 the character,
                                                **   else an actor's entry plus 1) let go (told & 1: "You let go of ...",
                                                **   "The bandit lets go of you.", or none held; 0 quietly) */
void __fastcall__ grip_held (struct msg* m);    /* (Part grapple) Body bd's intent m: a move off lets go of the one it
                                                **   holds; held, anything but a wait or a blow its try to break free */
void __fastcall__ grip_moved (struct msg* m);   /* (Part grapple) The character's intent m, any hold at all: a move off
                                                **   lets go of the one it holds; held, the same try */
#define MOVES   (1UL << I_GO | 1UL << I_CLIMB | 1UL << I_GOTO | 1UL << I_STEP | 1UL << I_TAKE | 1UL << I_CLOSE |                  1UL << I_DISENGAGE | 1UL << I_TRAVEL)
#define IS_MOVE(k) ((k) < 32 && ((unsigned char) (MOVES >> (k)) & 1))   /* (A move's kind: the kinds past 31 none, one20's, a long's shift
                                                **   no further than its bits) */
struct gleft {                                  /* (A blow's, for grip_left: its attacker, defender, aim, what it left */
    unsigned char   att, def, z, ff;            /*   them in) */
};
extern unsigned char dfight;                    /* (wfight.c's: body bd's blow at a foe engaging it, a thing it handles a
                                                **   grope: s_den_blow's, one16b's) */
void __fastcall__ grip_left (const struct gleft* g, unsigned char out);    /* (Part grapple) The holds as a blow left
                                                **   them (g's; how it came out) */
void __fastcall__ den_rob (const struct msg* m);    /* (Part robbery) The character robbed by body bd, what it takes
                                                **   put down at m's w1, w2, or in its faction's hoard there, or hidden
                                                **   there (I_ROB's) */
unsigned char __fastcall__ den_pry (unsigned char who, unsigned n, unsigned char how);    /* (Part robbery: wfight.c) Thing
                                                **   n, in another, reached by a robber (who 0 the character, robbing body
                                                **   bd; else body bd, robbing the character) through each compartment
                                                **   on its way out, by the lid deed (how: PR_*): 1, 0 left; 2 a lock's
                                                **   timed work begun on the way, its slot's (one7, 2026-11-28) */
unsigned __fastcall__ way_open (unsigned c, unsigned a);   /* (Part lid: wfight.c) Ac5's way into compartment a >> 4 & 15
                                                **   of thing c for actor a & 15 (| WAY_PLAN asked only): what's closed
                                                **   opened (a key turned), its levels' bits; WAY_NO refused; wk.tt */
void __fastcall__ way_close (unsigned c, unsigned a);   /* (Part lid) The same closed again after (a's high byte
                                                **   way_open's result) */
#define WAY_PLAN        0x100                   /* (way_open's a: asked only) */
#define WAY_NO          0xFFFF                  /* (way_open's: refused; else way_close's a, the levels its high byte) */
#define WAY_LV          3                       /* (way_open's levels on the way opened, at most: a thing in a sack in a
                                                **   chest in a ...; one further out closed refused) */
#define WAY_DONE        0x8000                  /* (way_close's a: the handling done, every actor's: the way's time spent
                                                **   with it; refused, none, Ti1) */
void __fastcall__ rob_on (unsigned char k, unsigned char f);   /* (Part den_store: wthings.c) A lock's timed work on the
                                                **   character's robbery's way done: its robbery of body k again (f PR_*) */
#define PR_QUIET        0x02                    /* (A lock not forced: a robbery unawares, a filch) */
extern unsigned char pr_end;                    /* (wfight.c's: a lock's timed work on a robbery's way, its end come: */
#define PR_PICKED       0x10                    /*   its picking's, the first lock met its test made now; */
#define PR_FORCED       0x20                    /*   its forcing's; den_pry's, taken as it's used) */
#define PR_VIC(v)       (((v) & 1) | ((v) & 6) << 1 | ((v) & 8) << 3)   /* (A robbery's victim (0 the character, else an
                                                **   actor plus 1) in a den_pry's how and a DT_LID's at: one17's) */
#define VIC_OF(a)       (((a) & 1) | ((a) >> 1 & 6) | ((a) >> 3 & 8))
unsigned char __fastcall__ lid_deed (unsigned char who, unsigned n, unsigned char cc, unsigned char w);   /* (Part robbery:
                                                **   wfight.c) The lid deed, every actor's (w: PA_* | LD_*): its words' SA_*
                                                **   (LD_NONE none), wk.out IR_OK or IR_NO, wk.tt its time, wk.task a
                                                **   timed work begun (LT_PICK, LT_FORCE), wk.link its key turned, wk.open
                                                **   what it shows to tell, wk.climb what lies on its lid to slide (who 0) */
#define LD_DONE         0x80                    /* (A timed work's end: its test made now) */
#define LD_PLAN         0x40                    /* (Asked only: nothing changed, no noise, no test: the character's reach first) */
#define LD_VERB         0x1F
#define LD_NONE         0xFF                    /* (No words: a timed work begun, its first words the UI's) */
unsigned __fastcall__ tool_of (unsigned char who, unsigned char k, unsigned id);   /* (Part robbery: wport.c) A thing of
                                                **   kind k carried by actor who (0 the character, else body bd), a key
                                                **   one that fits lock id: its number, or 0 (2026-11-21) */
signed char __fastcall__ act_test (unsigned char who, unsigned char p, signed char steps);
unsigned char __fastcall__ feed_act (const struct msg* q);   /* (Part feed: wfeed.c) Eating and drinking, every eater's
                                                **   (I_EAT, I_DRINK: q->who 0 the character, else body bd;
                                                **   one18's); a wound bound, every tender's (I_TEND, one18b's: the
                                                **   character's plan, IO_TREAT's, 0, or refused TD_* + 1) */
void __fastcall__ den_fetch (const struct msg* m);  /* (Part errands: wfetch.c) Body bd's errand: a thing fetched taken
                                                **   up, handed over; a gift taken (I_RECEIVE: slice 4.8's) */
void __fastcall__ den_take (const struct msg* m);   /* (Part take_rule: wtake.c) Body bd's own take, by the take rule (I_TAKE's: a
                                                **   its wants, TW_*; Phase 3C's one path) */
void bled (void);                               /* (Part tend) The bleeding's bloodloss, a minute at a time */
void __fastcall__ den_told (unsigned what, unsigned char loud, unsigned x, unsigned y);   /* (Part den_doors: wport.c) Body
                                                **   bd's doing (an E_DEN's DE_*, or hub.h's DEN_TOLD: an act of the
                                                **   one set's, its kind's den form), how loud (0-9, | DT_*), at square
                                                **   x, y, told: a door worked, a tunneller's, a builder's (wdig.c's) */
#define DT_SEEN         0x80                    /* (den_told's loud |: seen whatever its square shows now: a dug square */
#define DT_DOOR         0x40                    /*   as it was; a door's work: what lies between from the door, seen too
                                                **   if the body's own square is) */
extern unsigned long body_due;                  /* (Part tend's: the referee's next watch, wtend.c's) */
unsigned char __fastcall__ den_first (unsigned char k, unsigned char f);    /* (Part zones: wstep.c) Body k's tactical
                                                **   advantage over f: backed away, 2; or its blow first at f, 1 */
unsigned char __fastcall__ den_rare (unsigned char op);    /* (Part zones: wstep.c) Body bd's rarer turns: RA_DASH
                                                **   its dash, or a noise where it stands (1 to be told); RA_DOWN its
                                                **   intent dim as it lies senseless; else op its step out of an
                                                **   enemy's zone (its side | 0x80), told */
extern struct msg dim;                          /* (wbody.c's: den_intents' intent at hand) */
#define RA_DASH         0
#define RA_DOWN         1
#define RA_LEAVE        2                       /* (A rouse den_bodies's own again: one16c's) */
extern unsigned char zeng;                      /* (wbody.c's: an enemy come up beside, the engage test's: the mover
                                                **   plus 1, | the other (0 the character, else an actor's entry plus 1)
                                                **   times 16) */
extern unsigned char den_xs;                    /* (wport.c's: den_told's x[2], | the seen bit, and 1 till told:
                                                **   DE_BACKS', DE_FIGHTS' foe and their own bits, hub.h's DX_*) */
extern unsigned char den_out;                   /* (wport.c's: act_noise's told outcome, an actor's, if not its row's
                                                **   (a spell's grade, wdig.c's: the character's D_GOOD, D_POOR, D_SLIP),
                                                **   0 the row's; 0 again once told) */
unsigned char __fastcall__ unlit_at (unsigned char sn, unsigned x, unsigned y);  /* (dq0w.c's) A square dark to
                                                **   a denizen: unseen lit, no room's own light (the chunk in the window) */
void equip_now (void);                          /* (Part limbs: wlimbs.c) What's to hand told the referee at once */
unsigned __fastcall__ out_still (unsigned char who);    /* (Part bearings: dq0w.c) A senseless one's shock rolls due
                                                **   asked (RS_ROUSE): the tenths it's senseless still, 0 come round */
void __fastcall__ drop_held (unsigned char h, unsigned char ring);   /* (Part limbs) What the character holds in hands h
                                                **   (DH_*) let go of, fumbled: told in the denizens' ring (ring 1) or
                                                **   the world's */
void harm_fx (void);                            /* (Part limbs) A harm's effects: dropped, prone; a fall's, its bearings */
void __fastcall__ bearings_off (unsigned feet); /* (Part bearings: dq0w.c) The character's bearings shaken: 0, a harm's (a
                                                **   fall's), or BO_OUT, knocked senseless (slice 4.2's) */
#define BO_OUT          0xFFFFU
unsigned char den_reach (void);                 /* (Part den_limbs: wlimbs.c) Body bd's weapon let fall, in its reach */
void den_took (void);                           /* (Part den_things) Taken up again, told */
unsigned char __fastcall__ den_grip (unsigned n, const struct actor* a);   /* (Part den_acts: wthings.c) Actor
                                                **   a's hands free for thing n, as they are (B5, the one rule: H1) */
unsigned char __fastcall__ den_free (unsigned n, unsigned keep);   /* (Part den_acts) Body bd's hands for thing n made
                                                **   free by B5's rule, keep kept; | GR_PLAN, whether they would be */
#define GR_PLAN         0x8000
void __fastcall__ den_word (const char* t, unsigned char n);   /* (Part den_limbs) Its weapon's word: line n of t */
unsigned char __fastcall__ look_more (unsigned n, unsigned char mode);   /* (things.c's stub: LM_ROPES, dq0w.rop read in) */
void __fastcall__ den_drop (unsigned char b);                           /* (Part den_drop) Its weapon on the floor, told */
unsigned char den_legs (void);                  /* (Part den_limbs) Its legs at a move's start: 1 no move */
void __fastcall__ den_other (const struct msg* m);  /* (Part den_limbs) A denizen's things made (I_KIT's) */
void __fastcall__ den_more (const struct msg* m);    /* (Part den_doors: wport.c) Body bd's rarer intents (part den_bodies's room):
                                                **   come along (I_CLIMB), a robbery (I_ROB), its door work (I_PORTAL:
                                                **   Phase 3C's one path, the character's parts); and a lair's doors'
                                                **   keys made (I_KIT's KT_LAIR: part den_limbs's) */
unsigned char __fastcall__ pc_dig (unsigned char w);    /* (Part pc_dig: dq0w.c) The character's dig's own */
void __fastcall__ den_dig (const struct msg* m);    /* (Part den_dig: wdig.c) A tunneller's dig (I_KIT's KT_DIG: slice
                                                **   4.11's), a spell at a time */
void __fastcall__ den_enter (const struct msg* m);  /* (Part den_things) Come near (I_ENTER's): its body's from it, its
                                                **   things in the store, the referee told */
unsigned char __fastcall__ den_draw (unsigned char want);  /* Its weapon drawn from its belt (or one it put
                                                **   up), its hands empty of one: 1 (its round's), or 0; want not 0, a
                                                **   thing of its own of that kind taken in hand, what it holds put up
                                                **   (a launcher, a thing to throw: wshoot.c's).  The main RAM's: part
                                                **   60's den_draws asked only of one with a thing of its own */
unsigned char __fastcall__ den_draws (unsigned char want);  /* (Part den_things) den_draw's work */
void __fastcall__ den_strip (unsigned body);    /* (Part den_limbs) Dead: its things on its body (body, its remains), what
                                                **   it held beside it */
#define LN_NOT_UP       0xFFFF                  /* (limb_news's w: a prone attacker's try to get up for its blow failed,
                                                **   b the attacker: its round spent, told (wlimbs.c's not_up: strike's,
                                                **   part fight_blows's room, no stub of its own, one16d's) */
void __fastcall__ limb_news (unsigned w, unsigned char b);  /* (Part limbs) The limbs' news, the denizens' ring's (E_BEAT's
                                                **   w; b whose: 0 the character, else the actor's entry plus 1) */
unsigned char __fastcall__ beat_seen (unsigned char b);    /* (dq0w.c's, the paged ROM's) Body b's news (E_BEAT's whose)
                                                **   as the character takes it, where it happens now: 1 seen, 2 a fall
                                                **   heard near, 0 neither (E_BEAT's sensed; the character's 0) */
unsigned char __fastcall__ ef_seen (unsigned w);  /* (dq0w.c's, the paged ROM's) A blow's seen marks, E_FIGHT's words':
                                                **   its attacker's (w's low byte) EF_A_SEEN, its defender's EF_D_SEEN */
struct req* __fastcall__ blow_ask (unsigned w);  /* (dq0w.c's, the paged ROM's) A blow asked (RS_ATTACK, the world's
                                                **   slot), its seen marks as it begins first (the hub's w_bseen) */
unsigned char __fastcall__ engaged (unsigned char eng, unsigned char def);  /* (dq0w.c's part engage_test) The engage
                                                **   initiative test: eng engaging def (0 the character, else an
                                                **   actor's entry plus 1) */
void __fastcall__ time_kept (unsigned n);       /* (Part time_drift's stub, wtime.c's: the clock's minute n; past any minute,
                                                **   POOL_OP's codes, lamp oil's pools (the user's H15) and the flasks'
                                                **   oil (H16), wpool.c's pool_op: no stub of their own, the main RAM's
                                                **   room) */
#define POOL_OP         0xFFF0                  /* (The character stepped onto its square, + 1 body bd: slipped in it,
                                                **   prone, or burnt in it) */
#define POOL_ADD        0xFFF9                  /* (+ 0 the character, 1 body bd: oil poured out where it stands) */
#define POOL_TIME       0xFFFB                  /* (Their minute) */
#define POOL_MARK       0xFFFC                  /* (The things' numbers so far marked, an outfit to be made) */
#define POOL_FILL       0xFFFD                  /* (The flasks of oil made since the mark filled) */
extern unsigned char npools;                    /* (dq0w.c's: how many pools there are, its low bits; | PC_WOKE, the
                                                **   character struck in its sleep, K11's, wfight.c's) */
#define PC_WOKE         0x80
extern unsigned char noinit;                    /* (dq0 -I: no engage initiative test: the tests') */

/* The step and its hazards, every actor's (wstep.c, part step: the one-path plan's stage 2, 2026-11-23) */
unsigned char __fastcall__ den_hz (unsigned char d);   /* (hz.s's) Body bd's step its way d (before it: 1 it goes no
                                                **   further, in its pit, a trap ahead noticed), or DT_ON (on its square
                                                **   after: 1 dead of it): the step's cheap test (a pit it's in, a chunk
                                                **   with traps, a pool), then part step's den_trap */
#define DT_ON           0xFF
unsigned char __fastcall__ den_trap (unsigned char op, unsigned char d);  /* (Part step) den_hz's work: its step's way d */
#define DT_NOTICE       0                       /* (Before its step: in its pit, a round's climb; a hidden trap ahead
                                                **   noticed, it stops short) */
#define DT_SPRING       1                       /* (On x, y: the trap there set off) */
#define DT_PIT          2                       /* (den_trap's: in a pit, a round's climb out) */
void den_died (void);                           /* (Part harm) Body bd dead: its remains, its things on them (wstep.c's:
                                                **   died (who), every cause's, one15's) */
void den_drowned (void);                        /* (Part harm) Body bd drowned: told as a death, then den_died */
unsigned __fastcall__ body_harm (unsigned char who, unsigned char by);  /* (Part harm) The world's harm to a body (0 the
                                                **   character, else body bd's actor plus 1: RS_HARM, the world's slot's
                                                **   request made; by a trap's kind, TK_*): the tenths it's out for, a
                                                **   fall's hold caught 0xFFFF (step 7's, one15's) */
#define BH_WORK         0x80                    /* (body_harm's by: a work's harm, the character's long task the work's) */
unsigned __fastcall__ harm_by (unsigned char who, unsigned char c, unsigned char b, unsigned char d, unsigned char w1);
                                                /* (Part harm) A strike (b its aspect | its place times 32) or a burn (c
                                                **   HC_STRIKE, HC_FIRE; d its dice, w1 more) from no one: body_harm's */
unsigned __fastcall__ roof_fall (unsigned char who);    /* (Part harm) The roof come down on a digger: dodged, or a
                                                **   strike at its head (step 7's, one15's) */
void __fastcall__ knocked (unsigned char who, unsigned t);  /* (Part harm) Knocked senseless t tenths with no wound (a
                                                **   gas's), every actor's */
void __fastcall__ own_traps (const struct msg* m);  /* (Part trap_told) A lair of folk placed (I_KIT's KT_TRAPS): its chunk's
                                                **   traps its faction's own */
void __fastcall__ trap_beat (unsigned char kind, unsigned w1);  /* (Part trap_told) A trap's outcome for body bd, told (an
                                                **   actor's work's E_TRAP: dq0w.c's work_told) */
extern unsigned char bclimb[NACTORS];           /* (wbody.c's: each body's climb out of its pit so far, feet) */
extern unsigned btime;                          /* (wbody.c's: body bd's step as it's taken, the one step's, one13's: its time, */
extern unsigned char bstep;                     /*   its pace's step (rubble's, the water's: part water's wade), */
extern unsigned char bfl;                       /*   BF_*: its square ahead dark to it, no darkvision; hurried) */
#define BF_DARK         1
#define BF_HURRY        2
#define BF_WET          4                       /* (Rubble there, or water in its chunk: hz.s's, part water's wade) */
#define ST_COARSE       0x01                    /* (den_step's stc: no time, a coarse move's, a backing away's; */
#define ST_FEELS        0x02                    /*   no darkvision; */
#define ST_DASH         0x04                    /*   a dash's landing, from the character's square (I_GOTO); */
#define ST_TELL         0x08                    /*   told as it's on, DE_MOVED 1, a backing away's) */
extern unsigned char stc;
unsigned char __fastcall__ den_step (unsigned char d);   /* (Part den_bodies) Body bd's step its way d, the one step's: 0
                                                **   refused, 1 stopped by its hazards, 2 on (wbody.c's) */
#define DT_TRIP         3                       /* (den_trap's: hurried in the dark, a thing in its way stumbled over) */

/* Every body's want the ruleset's (one19's: WORLD-MODEL.md's B9): the actors in the world, a bit each (RS_TIME's x[31]),
** (lv), and what the referee's reply r says of each of them (x[14 + k], x[24 + k]) put where the minds read it (the UI
** bank's dwant: through the C stack, the two in the one window; the rest as they were, one enlisted not yet in the world
** its RS_NEW_ACTOR's).  A macro, each part its own: no stub in the main RAM */
#define WANT_LIVE(r, lv) { unsigned char k_; for (k_ = (lv) = 0; k_ < NACTORS; ++k_) { \
                            if (HUB->actor[k_].state) { (lv) |= 1 << k_; } } (r)->x[31] = (lv); }
#define WANT_PUT(r, lv) { unsigned char w_[2 * NACTORS], k_; hub_map (UI_BANK); memcpy (w_, &UIREC->dwant, sizeof w_); \
                          hub_map (0); for (k_ = 0; k_ < NACTORS; ++k_) { if ((lv) & 1 << k_) { w_[k_] = (r)->x[14 + k_]; \
                          w_[NACTORS + k_] = (r)->x[24 + k_]; } } \
                          hub_map (UI_BANK); memcpy (&UIREC->dwant, w_, sizeof w_); hub_map (0); }
/* And the character's (step 12's: its referee's own, told in the reply's x[8-13], a struct pwant) put where it's read,
** the UI bank's pcwant and dmeal[0]: as minutes pass, as it eats and drinks */
#define WANT_PC(r)      { unsigned char p_[sizeof (struct pwant)]; memcpy (p_, RS_TIME_WANT (*(r)), sizeof p_); \
                          hub_map (UI_BANK); memcpy (&UIREC->pcwant, p_, sizeof p_); hub_map (0); }

#endif
