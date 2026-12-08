/*
** rs.h - Dingus Quest Zero's rulesets: what the game asks a ruleset, and in what terms it answers, the same whatever
** the ruleset (HarnMaster, Castles & Crusades, ...).  The game never names a skill, a class or a die: it asks for a
** purpose (notice a sound, climb, resist poison), gives the circumstances as steps (each 5%, for the better or the
** worse: the scales below), and gets back a grade, conditions, effects and words.  A ruleset is a program of its own,
** the referee (dq0harn, dq0null, dq0cc ...: lib/dq0/dq0NAME, dq0 -r NAME's), that answers through the hub (hub.h: its
** request and reply areas), and a character generator (hmchar ...) whose files it reads, the referee's RS_HELLO
** naming it (RULESETS.md: what a ruleset answers, and what the game assumes of it).
**
** Only the requests the game makes are here (ENGINE-CRITIQUE.md's section 8, 2026-11-11: ten never asked, and the neutral
** character for converting between rulesets, gone).
*/

#ifndef _RS_H
#define _RS_H

/* ---- The scales and the units: one each, the game's, for every difficulty, size, weight and distance it keeps, asks
** a ruleset about or reads from its data (a data file's written in them, or made them by its compiler, once; the
** game's code converts only to word them, a square's distance told in feet, a weight in pounds)
**   A difficulty, and every circumstance of a test: steps (a request's steps, + easier, - harder; a record's
**     difficulty, the steps worse a test of it goes), each 5 points of a d100 test (STEP_PCT: HarnMaster's; a d20's
**     1).  As a guide: 1 or 2 a little harder (haste, a simple lock), 4 hard (an iron door to force), 6 to 8 very
**     hard (a sound lock, a thing hidden well, a window's bars), 10 or more all but beyond most (a thing hidden
**     cunningly)
**   A size: pints (a thing's bulk, a container's room)
**   A weight: quarter pounds (WT_LB a pound's: a data file's pounds made quarters by its compiler)
**   A distance: feet (a height, a depth, a fall, a reach, a door's width), kept in whole feet but where a field says
**     otherwise: across the map, in its squares (SQ_FT feet each: a light's reach, a creature's sight and hearing,
**     how far off a thing's made out; a data file's feet made squares by its compiler), a slope in quarter feet a
**     square, a thickness in eighths of an inch (TH_IN an inch's) */
#define STEP_PCT        5
#define WT_LB           4
#define SQ_FT           5
#define TH_IN           8

/* ---- Grades: how a test went, the game's own scale of four (2026-11-11: once HarnMaster's levels' names): failed
** badly, failed, passed, passed well; a ruleset maps its own outcomes onto it, in its referee (HarnMaster's levels one
** for one, dq0harn's grade (): a critical failure, a marginal failure, a marginal success, a critical success; a d20's
** a natural 1, a miss, a hit, a natural 20 or a hit by 10 or more) */
#define G_BADLY         (-2)
#define G_FAIL          (-1)
#define G_PASS          1
#define G_WELL          2
#define G_OK(g)         ((signed char) (g) > 0)

/* ---- Purposes: what a test is for (the ruleset picks its skill, attribute or save).  A notice (P_NOTICE_*) is the
** worse for the actor's state as the ruleset has it, and for its pace while it moves (the hub's pc_going: the
** referee's steps); P_NOTICE_SIGHT's b 1 a hidden hazard underfoot (a trap stepped onto), its steps the hiding's own:
** the referee's chance, a passing glance's or (searching as it goes) a search's */
enum {
    P_NOTICE_SIGHT, P_NOTICE_SOUND, P_NOTICE_SMELL, P_SEARCH,
    P_STEALTH, P_CLIMB, P_JUMP, P_SWIM, P_BALANCE, P_FORCE, P_LIFT,
    P_PICKLOCK, P_DISARM,
    P_ENDURE, P_RESIST_POISON, P_RESIST_MIND, P_DODGE_HAZARD,
    P_FIRST_AID, P_LORE, P_TRACK, P_PERSUADE, P_INTIMIDATE, P_ANIMALS,
    P_DIG,                                      /* Digging (b: the material, MAT_*): judged by the tool to hand that
                                                **   suits it best (the referee's choice: its key in the reply's
                                                **   text, the wear the spell did it in w2); the reply's w1 the half-feet
                                                **   a spell of work makes, its result 1 if nothing it has can dig that */
    P_APPRAISE,                                 /* A thing judged (b: the craft that knows it, AP_*): its make, its
                                                **   worth; the grade how near the judgement comes */
    P_CONCEAL,                                  /* Concealment: a thing hidden (oneself is P_STEALTH's: HOUSE.md's hiding oneself): the
                                                **   grade sets a thing's difficulty to find */
    P_ASSESS,                                   /* A mechanism made out (a trap's, before it's disarmed: never
                                                **   deadly, however it goes) */
    P_DECEIVE,                                  /* Guile: a creature talked round by a tale, a bluff (the persuading
                                                **   is P_PERSUADE's, a threat P_INTIMIDATE's, an animal P_ANIMALS's;
                                                **   any of them in words: the text the tongue they're said in, the
                                                **   reply's result 2 if the character doesn't speak it) */
    P_THROW,                                    /* A thing thrown at a mark (its range band in the steps: Throwing,
                                                **   the book's missile ranges) */
    P_INITIATIVE,                               /* Quickness in a fight: who acts first as two are newly engaged
                                                **   (RS_CONTEST's, the engage initiative test) */
    P_GROPE,                                    /* A thing handled in a fight, engaged (taken up, drawn, put away:
                                                **   the book's grope, an attribute's test) */
    P_STUMBLE,                                  /* Keeping one's feet, over a thing in the way (the book's stumble
                                                **   roll: its steps the darkness, the thing, the pace, 2026-10-22) */
    P_RISE,                                     /* Getting up, prone (the book's Rise, Combat 8; asked each time: the
                                                **   ruleset's whether it's a test, HarnMaster's house's for one
                                                **   seriously or grievously wounded, its summary's LB_HURT, or with no
                                                **   good arm; never with no leg to stand on: slice 4.1b's) */
    P_DRAW,                                     /* A map drawn as one goes, a stretch or a room of it (slice 4.2's:
                                                **   the book's Drawing, its Cartography specialty first): its grade how
                                                **   true it's drawn (DUNGEON.md, the map kept); the reply's result 1 if
                                                **   the test opened the skill (the house's, HarnMaster's: Drawing, the
                                                **   first map drawn) */
    P_BEARING,                                  /* Keeping one's bearings underground, the way come by bending, or
                                                **   felt across a room in the dark, or come round from a fall or
                                                **   senseless (the world's: DUNGEON.md's bearings underground, slice
                                                **   4.2's; its steps HOUSE.md's): the reply's result on a failure a
                                                **   d8 less one (0-7), the world's to make a drift's way of (odd the
                                                **   other way) or where a north astray now lies, the north the
                                                **   character believes in the world's to keep (the hub's pc_skew);
                                                **   its dice the referee's own, apart from its other tests', so they
                                                **   roll as they did; one whose species knows north (its summary's
                                                **   northsense) isn't asked, and never fails */
    P_ACT,                                      /* Acting: dead or asleep feigned, a contest against each that senses
                                                **   it (the plan for the verbs not done yet, 2026-11-09: pretend) */
    P_ORATE,                                    /* Oratory: a speech to all in earshot (orate) */
    P_RITUAL,                                   /* The character's own deity's Ritual: a prayer (HarnMaster's the
                                                **   deity's own skill; none worshipped, the referee's to refuse) */
    P_FILCH,                                    /* Legerdemain: a thing filched from one beside, unfelt (a purse cut,
                                                **   one robbed asleep: the user's, 2026-11-23), against its hearing
                                                **   (P_NOTICE_SOUND); a creature's by its sheet (HarnMaster's house: its
                                                **   Dexterity, the bestiary having no Legerdemain) */
    P_TIMBER,                                   /* A door hung (HarnMaster's Timbercraft), */
    P_MASONRY,                                  /*   a way walled up (Masonry): building, every actor's (the user's,
                                                **   2026-11-23; the world's wbuild.c) */
    P_THEME,                                   /* A theme's own, P_THEME + n (named in its data) */
};
#define P_READ          P_LORE                  /* A writing read (the plan for the game between dungeons, its step 9):
                                                **   P_LORE with words, its text "TONGUE *SCRIPT" (the theme's people's:
                                                **   "khuzdul *delvic"), its steps the writing's condition (asked once a
                                                **   writing: the UI keeps what was read, its clue); the reply's result
                                                **   0 tested (its grade), 1 the character reads no script at all, 2
                                                **   not the tongue, 3 not the script.  The
                                                **   book's (Skills 11): only one who knows both reads it, tested at
                                                **   their masteries' average */
#define TIME_STEPS      100                     /* (P_BEARING's steps from 64 on: keeping count of the time underground,
                                                **   out of the sun's sight, its steps these less TIME_STEPS (the
                                                **   world's: DUNGEON.md's the time of day believed, 2026-10-31; its
                                                **   steps HOUSE.md's): an hour's or more awake gone by, a sleep's length
                                                **   or a black-out's guessed as it wakes; the reply's result on a
                                                **   failure a d8 less one, the world's to make the drift's way of (odd
                                                **   the earlier); the time it believes the world's to keep (the hub's
                                                **   tb); its dice the referee's own, mixed from the game's and put
                                                **   back, so its other tests roll as they did; one with absolute
                                                **   timesense (its summary's timesense) never fails.  The bearings'
                                                **   purpose, so the referee's tables and its main RAM are as they
                                                **   were) */

/* How a hidden thing's hidden (P_SEARCH's b): found by searching, or only by magical means (the referee's: a spell,
** a power, an ability; its result 1 if the searcher has none); and how a trap's set (P_DISARM's b: magic only
** dispelled, the same) */
enum { HIDE_MECHANICAL, HIDE_MAGICAL };

/* The crafts that know things (P_APPRAISE's b): a warrior knows weapons and armour, not books of magic */
enum { AP_WEAPON, AP_ARMOUR, AP_METAL, AP_WOOD, AP_HIDE, AP_CLOTH, AP_POTTERY, AP_JEWEL, AP_BOOK, AP_FOOD, AP_BONE,
    AP_STONE, AP_GLASS, AP_ROCK, NAP };         /* (Stone: a mason's; glass: a glazier's; the rock where it lies:
                                                **   a miner's, slice 4.10's) */

/* What a dig is into (and what a fall lands on): a floor's flags (the user: a material of their own) are lifted, not
** cut */
enum { MAT_EARTH, MAT_STONE, MAT_MASONRY, MAT_FLAGS, MAT_SOIL };    /* (Earth hard-packed, soil soft: the only one
                                                **   bare hands dig, the user's, 2026-10-20) */

/* ---- Paces: how fast an actor goes, the slowest first (a creep, a slow walk, a walk, a jog, a run, a sprint); the
** summary's gstep each one's time a square; RS_EXERT's a the one the time went at (GA_REST: standing still; GA_WORK:
** strenuous work, not a pace, HOUSE.md's tiring: a climb's rounds, a dig's spells, a battering's blows, and swimming
** when there's water, slice 4.9) */
enum { GA_CREEP, GA_SLOW, GA_WALK, GA_JOG, GA_RUN, GA_SPRINT, NGAITS };
#define GA_REST         0xFF
#define GA_WORK         0xFE
#define GA_STOOD        0xFD                    /* (RS_EXERT's a: standing still on its feet, awake: rest, but a load's borne:
                                                **   HOUSE.md's a load borne, the user's, 2026-11-03; GA_REST lying, sitting,
                                                **   kneeling, asleep, senseless) */

/* ---- Conditions (bits): what the world must know of an actor's state */
#define C_PRONE         0x0001
#define C_UNCONSCIOUS   0x0002
#define C_DEAD          0x0004
#define C_STUNNED       0x0008                  /* (Stunned: in no state to do more than rest or walk slowly away, as the
                                                **   ruleset says when: HarnMaster's shock, its referee's) */
#define C_BLEEDING      0x0010
#define C_FATIGUED      0x0020                  /* (Tired, or tiring: rest owed it, RS_EXERT's) */
#define C_ARM_USELESS   0x0040                  /* (An arm useless, either: the summary's limbs say which) */
#define C_LEG_USELESS   0x0080                  /* (A leg useless, either) */
#define C_BLINDED       0x0100
#define C_ASLEEP        0x0200
#define C_POISONED      0x0400
#define C_FRIGHTENED    0x0800
#define C_LAME          0x1000                  /* How its limbs move it (slice 4.1b's, every actor's: the world's to
                                                **   apply): at half its move, a leg useless on four (the book's
                                                **   quadruped on three good legs, Combat 14); */
#define C_CRAWLS        0x2000                  /*   at a crawl's pace only, on one good leg (hopping, or a crutch's
                                                **   walk) or none (crawling, its arms enough); */
#define C_STUCK         0x4000                  /*   not at all (no leg to stand on, nor arms enough to crawl) */
#define C_MOVE          (C_LAME | C_CRAWLS | C_STUCK)
#define C_NEWS          0x8000                  /* (The character's alone: the referee has words for it not told yet,
                                                **   a skill opened by its use: the world's to ask for them, RS_TIME,
                                                **   as it does for what time did, slice 4.4's) */

/* ---- Health: how hurt an actor is, in words any ruleset can say */
enum { H_FINE, H_HURT, H_BADLY, H_CRITICAL, H_DOWN, H_DEAD };

/* ---- How an attack came out, for the words (O_DISPATCH: a helpless one finished; O_RISE: the attacker, fallen,
** only got to its feet, or tried, a 1, and is still down; O_REARM: the attacker took up its weapon again, RS_REARM).
** A grapple's (RS_GRAPPLE, 2026-11-09): O_HOLD the defender seized and held, O_SLIP not (it twisted free); O_THROWN
** thrown down (prone, its hurt the effects'), O_PINNED pinned (prone, held), O_CHOKED choked (senseless, if it is, the
** effects'), O_RESISTS the throw, pin or choke failed (still held); the held one's try: O_FREE broken free,
** O_STRUGGLES still held; O_LETGO the world's own, no referee's (the hold let go: the player's, or moved apart) */
enum { O_MISS, O_DODGED, O_BLOCKED, O_HIT, O_BOTH_HIT, O_COUNTER_HIT, O_FUMBLE, O_STUMBLE, O_ADVANTAGE, O_CRIT,
    O_DISPATCH, O_RISE, O_REARM, O_HOLD, O_SLIP, O_THROWN, O_PINNED, O_CHOKED, O_RESISTS, O_FREE, O_STRUGGLES,
    O_LETGO };
#define O_BEGUN         0xFE                    /* (RS_ATTACK's result while the referee works a creature's blow at the
                                                **   character out at the real paces, its strike sure: the UI's to tell its
                                                **   first words meanwhile, blows.c's fight_begin, one19d.  A referee's to set
                                                **   if it will, none's needed: its final outcome over it as it replies) */

/* ---- Defences: the stance the player sets (the ruleset decides what each means; auto: its best; D_OWN the ruleset's
** own stance, the player's word for it "counter" (HarnMaster's counterstrike: a round's defences, a block or a dodge
** each once a round, a counterstrike only on D_OWN, HOUSE.md; a ruleset with none of its own takes it as D_AUTO) */
enum { D_AUTO, D_BLOCK, D_DODGE, D_OWN, D_NONE };

/* ---- An attack (RS_ATTACK): actor strikes at other (0 the character, else an actor's entry plus 1) with what it has
** in hand (the character's: RS_EQUIP's, the best weapon held; else its fists) or its own (a creature's claws, bite
** ...): a its aim (Z_*), b its aspect (AS_*, AS_BEST: what it does best), c the others engaged with the defender
** besides the attacker (outnumbered), steps the circumstances.  The defence is the ruleset's: the character's by its
** stance (RS_ATTACK's stance, D_*), a creature's by its nature; one senseless is finished (the character by a
** killer alone, RS_KILLER: no blow, result 0xFF, else).  The reply: result how it
** came out (O_*; 0xFF: none struck), a whose a fumble or a stumble was (1 the attacker's, 2 the defender's, 3
** both's), b the defence (D_*), c AF_*, its effects (x: X_WOUND, X_DEATH, X_COND_ON: C_PRONE, C_UNCONSCIOUS;
** X_DROP: what a hand held fumbled, its x[0] the hand, DH_*), w1 the attacker's health (H_*) and the defender's times
** 256, w2 the tenths one knocked senseless is out for; its words in the text, four lines: the attacker's weapon ("sword", "bite"), the defender's,
** what the attacker's strike did ("a serious cut to its left thigh (S2)", "your ring byrnie": the armour that stopped
** it), and the defender's (a counterstrike's, a block's on a bare arm or a claw).  A creature's blow and the
** character's at one (the world's, its slot: it keeps what the blow did, and puts the words in the fights' ring,
** hub.h's FIGHT_AT): the request's w2 1 if the creature is shy (a shaken one flees), and RS_PRONE_A if the attacker
** lies prone, RS_PRONE_D the defender (their bodies' positions, the world's: one prone is the easier to strike, and gets
** up as its turn, O_RISE, the world's to stand it up; one that falls, a stumble, a leg giving way, an X_COND_ON
** C_PRONE effect, the world's to lay it down); the reply's grade what it left
** them in (hub.h's FF_*: the creature's courage tested if it was wounded and stands, RS_MORALE's: FF_FLEES, or
** AF_CAUTIOUS).  The character strikes with what the
** RS_ATTACK's strike says (SK_*: the best it holds, a fist, a foot, the head: Unarmed's, the book's hand, foot and head;
** SK_OF a kind, that thing and no other, the catalogue's (items.h's struct kind, in the hub's CAT_BANK: the
** referee's to read), a weapon of the ruleset's as itself, anything else as the ruleset treats a thing swung, by its
** kind's data, its words the kind's name; a soft one never asked of, the world's: rshouse.h's HOUSE_SWING), in the
** hand RS_ATTACK's hand says (its hand's own: the off hand's penalty, one-handed, an arm hurt: slice 4.1b's).
**
** At a thing (other RS_THING: a door, a portcullis's bars, a window's shutters or glass; the maker's), which ignores it
** (the book's Ignore defence): x[0..3] the thing's resistance to blunt, edge, point and fire (its armour), c the blow's
** number in a run of them; struck with what RS_ATTACK's strike says, as at a denizen.  The reply: w1 the harm the
** thing takes (the impact past its resistance, its aspect the best against it: b), result 2 if a part of the striker
** struck it (its words in the text, the striker's weapon), and its own hurt if the
** blow went wrong (a part only, the house's Unarmed test, HOUSE.md's battering: a marginal failure harms neither, a
** critical failure no harm to the thing, but the part's 2d6, the book's H2 for a part that meets something hard,
** Combat 12; and half the thing's blunt resistance; less the part's armour, a kick's the soles'): HC_STRUCK's, c its
** worst band, w2 the tenths it's out for, result | 1 if it's hurt enough to stop, its words RS_DESCRIBE b 2's; w2
** RS_SHORT, a bare part's hurt stopped short (none: result | 4, the world's to ask) */
#define RS_PRONE_A      0x02                    /* (RS_ATTACK's w2: the attacker lies prone, */
#define RS_PRONE_D      0x04                    /*   the defender) */
#define RS_KILLER       0x08                    /* (RS_ATTACK's w2: the attacker a killer, the character senseless finished
                                                **   where it lies; else the blow held: the minds', by its nature) */
#define RS_ASKER        0xFE                    /* (RS_TEST's other, moving quietly's and a creature's: by the asker's own
                                                **   dice, moved on: not moving quietly's, the same till the game's move:
                                                **   a look at one hidden, each look its own, HOUSE.md's hiding oneself.
                                                **   Since the keyed dice, dice2's, each request's own either way: no
                                                **   two the same roll but the same act at the same moment) */
#define RS_ASLEEP       0x80                    /* (RS_ATTACK's w2: the defender, a creature, asleep: it ignores the
                                                **   blow, the book's Ignore (Combat 9: one unaware); 2026-11-02) */
#define RS_REARM        0x20                    /* (RS_ATTACK's w2: the attacker, its weapon let fall, takes it up again,
                                                **   its turn: O_REARM, slice 4.1b's) */
#define RS_THEY         0x10                    /* (RS_ATTACK's w2 at an actor: the creature in it (the one struck: the
                                                **   defender if it's an actor, else the attacker) one of the speaking
                                                **   peoples, the hub's folk, the world's: its words "their", the user's,
                                                **   2026-11-17, one source; RS_SHORT's bit, which a thing's blow alone
                                                **   has) */
#define RS_SHORT        0x10                    /* (RS_ATTACK at RS_THING's w2: a bare part (no armour on it: the
                                                **   fists, the feet, the head) that would be hurt stopped short of it,
                                                **   unhurt, result | 4: the first time at a door, HOUSE.md's) */
#define RS_MISSILE      0x40                    /* (RS_ATTACK's w2: a missile's attack, shot or thrown (slice 4.7's, the
                                                **   book's Combat 15-17): c the kind it's shot with or the thing
                                                **   thrown (the catalogue's KI_*), b its range's band (0 short ... 3
                                                **   extreme, the world's: its ranges' table), w1 the range in squares,
                                                **   a the aim (Z_*), steps the circumstances; the defender aware of it
                                                **   or not (MS_UNAWARE: the book's Ignore), behind cover (MS_COVER: a
                                                **   slit's or a window's sill, the strike below its head on the
                                                **   stone), or a stray's (MS_STRAY: a miss that struck one beside its
                                                **   mark, the book's, a strike of one die, no test); the reply as a
                                                **   blow's (O_FUMBLE a wild shot, the attacker's fumble roll: a
                                                **   launcher let fall, X_DROP), its words the same four lines (the
                                                **   attacker's weapon its kind's name) */
#define RS_HEART(r)     ((signed char) (r)->x[0])  /* (RS_ATTACK's x[0], the request's, before the reply's
                                                **   effects take its place: the creature's heart, its morale's
                                                **   steps (the hub's actor's: the denizens' field and bonds, HOUSE.md's
                                                **   morale), its courage tested with them as it's wounded) */
#define RS_GRAPPLE      0x1000                  /* (RS_ATTACK's w2: a grapple, not a blow (HarnMaster's grappling,
                                                **   2026-11-09: HOUSE.md's grappling): a the move (GM_*), c the hold
                                                **   as it stands (GH_PIN | the rounds it's been choked); a hold the
                                                **   attacker's Unarmed against the defender's Dodge or Unarmed; a
                                                **   throw, a pin, a choke (from a hold), and the held one's try to
                                                **   break free (GM_BREAK: the holder the defender), against its
                                                **   Unarmed or Strength.  The reply a blow's: its outcome O_HOLD ...
                                                **   O_STRUGGLES, a throw's hurt and fall, a pin's fall (X_COND_ON
                                                **   C_PRONE), a choke's senselessness (C_UNCONSCIOUS, w2 the tenths
                                                **   out), its words the same four lines, the third a throw's hurt) */
enum { GM_NONE, GM_HOLD, GM_THROW, GM_PIN, GM_CHOKE, GM_LETGO, GM_BREAK, GM_SEIZE };   /* (A grapple's move:
                                                **   commands.verbs' aux, the hub's I_ATTACK's b with AIM_GRAPPLE; GM_LETGO
                                                **   the world's own, no referee's; GM_SEIZE the minds', a creature that
                                                **   seizes (the user's, 2026-12-01): the world's a hold, then a pin, then
                                                **   a choke, as the hold stands, one16b's) */
#define GH_PIN          0x80                    /* (RS_GRAPPLE's c: the defender pinned, not only held) */
/* A blow between any two (one16, 2026-12-01: the one-path rewrite's step 8, strike (att, def) for every pair; the
** referees open to actor against actor): the attacker and the defender both actors, the defender's the creature's
** fields above (RS_THEY, the shy bit, RS_HEART), the attacker's these; the reply's what it left the attacker in, its
** a's AW_* (FF_FLEES, AF_CAUTIOUS and AF_BLEEDING the defender's then).  And the defender senseless as the world has it
** (a gas's knockout, B3: every cause's the same state), the referee's own or not: finished where it lies (a killer's, the
** character's), any other's blow held */
#define RS_DOWN_D       0x2000                  /* (RS_ATTACK's w2: the defender senseless, the world's) */
#define RS_THEY_A       0x4000                  /* (The attacker one of the speaking peoples, both actors) */
#define RS_SHY_A        0x8000                  /* (The attacker shy, both actors) */
#define RS_HEART_A(r)   ((signed char) (r)->x[1])  /* (The attacker's heart, both actors: x[1], RS_HEART's beside) */
#define AW_FLEES        0x04                    /* (The reply's a, both actors: the attacker flees now, */
#define AW_CAUTIOUS     0x08                    /*   holds back a round, */
#define AW_BLEEDING     0x10                    /*   bleeds) */
#define MS_UNAWARE      0x100
#define MS_COVER        0x200
#define MS_STRAY        0x400
#define MS_HARD         0x800                   /* (The world's own: a throw's, two steps the harder in the request's steps) */
#define AF_STOPPED      0x01                    /* The attacker's strike stopped by armour (its line the armour's) */
#define AF_STOPPED_D    0x02                    /*   the defender's */
#define AF_TA           0x04                    /* The defender's tactical advantage: an action more, at once */
#define AF_CAUTIOUS     0x08                    /* The creature in it, wounded, holds back a round (its courage) */
#define AF_BLEEDING     0x10                    /*   bleeding (the referee's RS_TIME a minute at a time) */
#define AF_SHIELD       0x40                    /* The defender blocked with its shield (a creature's: its words the
                                                **   shield's, "it fends off the blow with its buckler": FW_SHIELD) */
#define AF_NEWS         0x80                    /* The character's body's news (a venomous bite's venom: the referee's
                                                **   words, RS_DESCRIBE b 4's; the world's E_TASK TE_BODY, slice 4.3's) */
#define AF_AGAIN        0x20                    /* The one knocked senseless out already, struck again as it lies (the
                                                **   reply's w2 the longer of the two: its black-out told once) */

/* ---- Morale (RS_MORALE): an actor's courage tested (steps: how its fight goes): the grade, and result its state.
** The denizens' (HOUSE.md's morale): steps the field about it and its bonds, its situation besides; a why (MR_*), b the
** field and c the bonds (points, signed: the referee's to ignore, the tests' to read), w1 the fallen's record (or the
** leader's lost), w2 its leaders' records reckoned (its band's head, its faction's times 256; 0xFF none) */
enum { M_STEADY, M_CAUTIOUS, M_BROKEN, M_DESPERATE, M_BERSERK };
enum { MR_NONE, MR_FELL, MR_LEADER, MR_TOLD, MR_FACED };   /* (Why: a friend seen or heard to fall; its leader; told of its
                                                **   leader's loss) */

/* An effect of a reply: what happened to whom (up to RS_EFFECTS a reply) */
#define RS_EFFECTS      4
struct rs_effect {
    unsigned char   target;                     /* An actor */
    unsigned char   kind;                       /* X_* */
    unsigned char   band;                       /* A wound's severity, 1 slight ... 4 mortal */
    unsigned char   phrase;                     /* Its words: a line of the reply's text (0: none) */
    unsigned        cond;                       /* Conditions set (X_COND_ON) or cleared (X_COND_OFF) */
    unsigned char   x[2];
};
enum { X_NONE, X_WOUND, X_HEAL, X_COND_ON, X_COND_OFF, X_DEATH, X_DROP, X_EXTRA_ACTION, X_IMPROVED };
/* (An X_WOUND's cond: the conditions it leaves the actor in; its x[0] where it is, the ruleset's own (HarnMaster's
** harn.h's locations; the null ruleset's 0: the game reads only its words), and x[1] its aspect, AS_*.
** An X_DROP's x[0] the hands that let go what they held, DH_*: the character's, what it holds there, the world's to put
** down, a neighbouring square or the same one; a creature's, its weapon, held in its right) */
#define DH_LEFT         0x01                    /* (items.h's IH_* the same) */
#define DH_RIGHT        0x02

/* ---- Harm (RS_HARM): its cause (the request's a), and the rest by cause:
**   HC_FALL     w1 its height in feet; b the ground it lands on (GR_*); c HF_* (a clear fall; holds to grab)
**   HC_STRIKE   a trap's (a blade, darts, spikes, a deadfall), or any blow with no one behind it: b its aspect
**               (AS_*), c its dice (d6s), w1 impact more, w2 where it strikes (Z_*)
**   HC_FIRE     a burn: c its dice, w1 more, w2 where
**   HC_STRUCK   the actor's own part hurt by its blow at a thing (an RS_ATTACK at RS_THING's: the referee's own):
**               c the part (the ruleset's own: HarnMaster's harn.h's hand, foot, skull), w1 its impact (its armour off it), w2 the blow's number in a
**               run of them (0: its words begun anew, else added to); a blunt hit on it, and the reply's result 1 if
**               it's hurt badly enough to stop (the referee's say)
** The reply: its effects (x: up to RS_EFFECTS, X_NONE after the last), b the worst wound's band (0: unhurt), w2 the
** tenths the actor's out for (knocked senseless), result 1 a fall stopped (a hold grabbed); its words in the text,
** a line (and RS_DESCRIBE b 2's: the last harm's) */
enum { HC_FALL, HC_STRIKE, HC_FIRE, HC_STRUCK };
#define DIG_BETTER      8                       /* (P_DIG's text: the tool named as it's asked, "" the best to hand; the
                                                **   reply the tool taken; a query's, at this offset, a better one to
                                                **   hand, "" none: the user's, 2026-11-03) */
#define RS_DIG_QUERY    127                     /* (P_DIG's steps: only what would bite into it, the tool and its rate
                                                **   asked, no test and no wear: told at once, a dig begun) */

/* ---- Afflictions (2026-10-31: HOUSE.md's poison, bad air and disease, every ruleset's to keep): what the world exposes
** the character to (RS_TIME's x[18], its dose x[19]), the ruleset's to judge (resisted, caught, its course, its cure):
** a poisoned dart's or needle's (a trap's), a contact poison's (a lock's, a chest's), spoiled food's, foul water's (a
** still pool drunk from: the flux).  A creature's bite that carries venom or disease the ruleset's own (its bestiary) */
enum { AK_NONE, AK_DART, AK_CONTACT, AK_FOOD, AK_FLUX, NAK };
#define AK_CURE         0x10                    /* (The UI's RS_TIME, a remedy taken, 2026-11-02: its x[15] RT_TAKEN | 1 an */
#define AK_REMEDY       0x20                    /*   antidote, against the toxin; | 2 a remedy, against the disease; the
                                                **   null ruleset's x[18] these: HOUSE.md's remedies) */
#define RT_TAKEN        0x40
/* An actor's body as the bodies' time tells it (RS_TIME's x[23 + k], the world's, one15b, 2026-12-01: B4, poison every
** body's): what it's exposed to now (AK_*, 0 none), its dose (1 slight ... 3 strong), what it's about (as the
** character's a: 0 at rest, 1 about, 2 at vigorous work) */
#define TB(aff, dose, about)    ((aff) | (dose) << 3 | (about) << 5)
#define TB_AFF(b)       ((b) & 7)
#define TB_DOSE(b)      ((b) >> 3 & 3)
#define TB_ABOUT(b)     ((b) >> 5 & 3)
/* The air (the world's, as it moves: the hub's pc_air, RS_TIME's x[20]): its kind times 16, and its strength (1 a little
** ... 3 much: the draught's thinned it): blackdamp (stale air: too little to breathe, choke-damp), whitedamp (the
** smoke of fire and of a blast: poisonous, giving no warning), firedamp (marsh gas, in the coal and shale beds: it burns,
** a pocket bursting into flame at a naked one) */
enum { AQ_GOOD, AQ_BLACK, AQ_WHITE, AQ_FIRE };
#define AQ_KIND(q)      ((q) >> 4)
#define AQ_STR(q)       ((q) & 3)
/* Each actor's air in RS_TIME's airs[] (x[4-7], the world's: step 12's, every body exposed to the air it breathes, the
** user's Ac4, 2026-12-07), four bits each, actor k's in airs[k / 2]'s low four bits (k even) or high: its kind times 4,
** its strength */
#define AIRS_PUT(q, k)  ((AQ_KIND (q) << 2 | AQ_STR (q)) << ((k) & 1) * 4)
#define AIRS_GET(a, k)  ((a)[(k) >> 1] >> ((k) & 1) * 4 << 2 & 0x30 | (a)[(k) >> 1] >> ((k) & 1) * 4 & 3)
#define FLM_LIT         0x01                    /* (RS_TIME's x[21]: a naked flame lit, carried (a torch, a candle), */
#define FLM_LAMP        0x02                    /*   a lantern lit, */
#define FLM_NEW         0x80                    /*   the air changed as it came there (its words told: a flame's way in
                                                **   it, the breath's), */
#define FLM_OUT         0x20                    /*   its flames put out by the air (blackdamp's: the world's), */
#define FLM_BURST       0x40                    /*   the air burst into flame at its own (firedamp's: the world's harm
                                                **   after) */
enum { AS_BLUNT, AS_EDGE, AS_POINT, AS_FIRE, AS_BEST };     /* (items.h's DM_* in the same order) */
enum { Z_MID, Z_HIGH, Z_LOW };
enum { GR_FLOOR, GR_DEEP_WATER, GR_SHALLOW_WATER, GR_SOFT, GR_HARD, GR_ROCKY };    /* Earth; water; mud; paving;
                                                **   broken rock */
#define HF_CLEAR        0x01
#define HF_HOLDS        0x02
#define RS_THING        0xFF                    /* (other: not an actor) */

/* An actor's summary: what the world needs often, kept by the referee in the actor's record so as not to ask */
struct rs_summary {
    unsigned        cond;                       /* C_* */
    unsigned char   health;                     /* H_* */
    unsigned char   step;                       /* Tenths of a second to go a square (walking) */
    unsigned char   gstep[NGAITS];              /*   and at each pace (GA_*) */
    unsigned char   attacks;                    /* Attacks a round */
    unsigned char   sight, hearing, smell;      /* 0 (none) ... 9 (keen) */
    unsigned char   darkvision;                 /* Ultravision: squares it sees with no light at all (0: none) */
    unsigned char   nightvision;                /* Night vision: how far faint light carries for it, times (1: as
                                                **   anyone's) */
    unsigned char   morale;
    unsigned char   load;                       /* Encumbrance: 0 none, 1 a little burdened, 2 heavily, 3 overloaded */
    unsigned char   power;                      /* 0-100: how mighty, the same scale whatever the ruleset */
    unsigned char   northsense;                 /* 1: it always knows which way north is underground (its species':
                                                **   a dwarf's); 0: it can lose its bearings (P_BEARING) */
    unsigned char   limbs;                      /* Its hands and limbs (LB_*: the character's, slice 4.1b's) */
    unsigned char   limp;                       /* Its legs hurt, slowing its walk and faster paces (0: none; the
                                                **   levels, the referee's, its steps above the slower for them) */
    unsigned char   mapmind;                    /* Its map in mind (DUNGEON.md, the map kept: slice 4.2's): how well it
                                                **   keeps what it sees, mapping as it goes (0-100; half that, not), */
    unsigned char   mapfade;                    /*   and the game minutes it takes to lose a tenth of it (1 on) */
    unsigned char   lead;                       /* Its influence skill: how it sways those about it (HarnMaster's
                                                **   Oratory or Rhetoric, the better: its mastery, 0-100 and on), the
                                                **   morale field's (HOUSE.md's morale) */
    unsigned char   timesense;                  /* 1: absolute timesense, it always knows the hour (a rare trait, the
                                                **   house's: hmchar's "timesense" line); 0: it keeps count (rs.h's
                                                **   TIME_STEPS) */
};
#define LB_LEFT         0x01                    /* (A summary's limbs: its main hand the left, left-handed; */
#define LB_AMBI         0x02                    /*   either, no off hand, ambidextrous; */
#define LB_ARM_L        0x04                    /*   its left arm useless (its hand holds nothing), */
#define LB_ARM_R        0x08                    /*   its right; */
#define LB_LEG_L        0x10                    /*   its left leg useless (it bears no weight), */
#define LB_LEG_R        0x20                    /*   its right; */
#define LB_HURT         0x40                    /*   seriously or grievously wounded: getting up its test, P_RISE) */

/* ---- The requests (the hub's referee areas carry one, and its reply) */
enum {
    RS_HELLO,                                   /* -> its name, its round (tenths), its standard action times; its
                                                **   text a line its name, a line its character generator (a
                                                **   program in the game's folder, run NAME -o FILE -s SEED; none:
                                                **   "", RS_LOAD_PC's path empty, the referee's own character); then
                                                **   the ruleset's words, a line each: the state C_STUNNED is ("in
                                                **   shock"), the word for its own stance, D_OWN ("counter": "" none),
                                                **   and that stance told ("You will strike back first.") */
    RS_LOAD_PC,                                 /* A character file (a 1: a game carried on, its hunger and thirst the
                                                **   file's; else none, a dungeon begun) -> its name, calling, summary;
                                                **   a and b the pace and the watchfulness its file says (GA_WALK and 0
                                                **   if none: the world's to set, a new game's); x[8-13] its want, the
                                                **   referee's own (step 12's: the UI bank's pcwant its copy) */
    RS_NEW_ACTOR,                               /* A creature by key (and its tier, size, kind) -> its summary:
                                                **   actor its entry plus 1, the key in the text, w1 its record (the
                                                **   denizens' task's: its sheet's, kept and saved with the game; made
                                                **   the first time, the same one after) */
    RS_TEST,                                    /* An actor, a purpose, steps -> a grade */
    RS_CONTEST,                                 /* Two actors' tests (actor and other: 0 the character, else an
                                                **   actor's entry plus 1), each its purpose (a the actor's, b the
                                                **   other's), steps the actor's circumstances, c the other's (a
                                                **   signed char) -> grade the actor's, c the other's (signed),
                                                **   result 1 if the actor did better, 2 if the other did, 0 alike
                                                **   (the engage initiative test: P_INITIATIVE each, the actor the
                                                **   one whose move engaged them) */
    RS_ATTACK,                                  /* Attacker, defender, weapon, mode, range, steps -> the outcome */
    RS_HARM,                                    /* A cause (fall, fire, poison ...) and its dice -> effects */
    RS_TIME,                                    /* Minutes passed (w1, the world's, a minute at a time while anyone
                                                **   bleeds or the character's poisoned, else at each watch, four hours,
                                                **   of the clock: slice 4.3's): the bleeders' blood lost (w2's bits, the
                                                **   actors bleeding; x[0]'s, those of them fighting), the character's
                                                **   too (b 1), its venom's course by what it was about (a: 0 at rest,
                                                **   1 about, 2 at vigorous work), and as the clock passes the ruleset's
                                                **   marks the shock's recovery, the healing of wounds, infection (every
                                                **   sheet's; actor 0, the character's alone) -> w1 the actors dead of
                                                **   it, c those that bound their bleeding, result 1 the character dead,
                                                **   b its health, grade 2 news of it (its words RS_DESCRIBE b 4's) | 4
                                                **   hurt anew (a hard stop: a venom's ache), w2 the tenths it's
                                                **   senseless (0), x[4..7] the clock when it's next to be asked if
                                                **   nothing bleeds (a long's: the ruleset's next mark); the
                                                **   afflictions' (2026-10-31: below, AK_*): x[18] one the character's
                                                **   exposed to now (AK_*, 0 none), x[19] its dose (1 slight ... 3
                                                **   strong), x[20] the air it breathes (AQ_*: its kind times 16, its
                                                **   strength), x[21] its flame (FLM_* below) */
    RS_EXERT,                                  /* Time passed (w1 tenths) moving at a pace (a: GA_*), at strenuous
                                                **   work (GA_WORK), or standing still (GA_REST): fatigue gained, or
                                                **   rested off (its summary anew; result 1, a level more) */
    RS_TREAT,                                   /* First aid, a wound treated (slice 4.3's): the character the healer,
                                                **   other the patient (0 itself, else an actor's entry plus 1), its
                                                **   text the part said ("left arm", "" any); a 0, planned: b the wound,
                                                **   c the treatment, x[0] where, w1 its time (tenths), the text its first
                                                **   words; result 1 nothing to treat, 2 not one it can treat itself, 3
                                                **   no patient (its words why).  a 1, done (b, c, x[0] the plan's): the
                                                **   text its words, and on a line after them the key of a thing used
                                                **   up ("bandage"); result 1 a bleeder still bleeding (a minute more),
                                                **   2 the plan gone */
    RS_EQUIP,                                   /* An item taken up (a 1) or put away (a 0): its key in the text
                                                **   ("pick"); or all that's to hand anew (a 2: the keys, each after
                                                **   a mark, * held, + worn, a space neither, and its quality after it,
                                                **   a digit 0-9: " pick4*blade5+ltunic3"): the referee judges tests
                                                **   by it, a skill used taking the tool that suits, a fight by what's
                                                **   held and worn; a 2's w1 the load, all the actor carries (its
                                                **   weight): its encumbrance the referee's, in the summary (its
                                                **   load, its step) and its tests; an actor's (actor its entry
                                                **   plus 1, a 2: the world's, its things held and worn, the
                                                **   outfits' gear, 2026-10-27), its blow and its armour by them */
    RS_MORALE,
    RS_DESCRIBE,                                /* An actor's sheet, wounds, or a line -> words (b 3: its state, the
                                                **   hub's pace and watchfulness its first lines; a 1, those only; b 4,
                                                **   what time did to its body since it was last told: RS_TIME's news,
                                                **   slice 4.3's; b RD_DEITY, the deity it worships, its name: "" none,
                                                **   2026-11-09) */
    RS_SAVE,                                    /* The character written (the text its path), and its creatures' sheets
                                                **   (the save folder's beasts.dat) */
    RS_DICE,                                    /* (A test's: the referee's unit tests, tests/ram/t_rules) Its dice
                                                **   fixed: x the faces the next dice show, in turn, to a 0, and b
                                                **   every die's after them (0: the dice as they fall); a 1, its dice
                                                **   seeded anew from w1.  The reply what was rolled since the last:
                                                **   w1 the dice, c the faces forced but not rolled, x the first
                                                **   ones' sides (0 past the last) */
    RS_WIELD,                                   /* What the character would strike with, nothing named (the user's,
                                                **   2026-10-22: what's in its hands, never a better thing carried
                                                **   unasked), at a denizen (b 0) or a thing (b 1): x[0], x[1] the
                                                **   kinds it holds (the catalogue's: 0 none; the things' IO_HANDS) ->
                                                **   result the one to strike with by the ruleset's reckoning (1 x[0]'s,
                                                **   2 x[1]'s; a soft thing's the least), 0 its hands empty; and then
                                                **   the key of the best it carries for such a blow, if it does better
                                                **   than its bare hands, in the text ("" none: the UI's to ask) */
    RS_OUTFIT,                                  /* The character's outfit (the world's, a new game's kit: 2026-10-27,
                                                **   the ruleset's games/REFEREE/outfits.txt) -> w1 the money it has to spend (its
                                                **   family's wealth, the ruleset's: farthings, 2026-10-28), w2 a seed for its draw (the
                                                **   character's own numbers), a its wealth (0 poor, 1 average, 2
                                                **   rich), x[0] and x[1] its tags (the bits of its outfits.txt's tags
                                                **   line's words, in that order: its culture, its class, its
                                                **   wealth, its sex, a bit each, the ruleset's to set: dq0harn.h's
                                                **   OT_*), the text a line its occupation's
                                                **   name (its outfit's section), then a line each its open skills'
                                                **   names, the highest first (each its section's: weapons, tools);
                                                **   result 0, or 0xFF none (the kit as it was) */
    RS_ROUSE,                                   /* A senseless one (actor: 0 the character, else its entry plus 1),
                                                **   its time out come: its shock rolls due by now rolled, a round each
                                                **   as the game's time passes (the user's, 2026-11-21) -> w2 the tenths
                                                **   it's senseless still (its next roll's), 0 come round (a referee
                                                **   with no such rolls: 0, the world's w2 as it asked; dead as it
                                                **   lay, 0xFFFF: it never comes round) */
    RS_SCENE                                    /* (A test's: hub.h's scene, the world's SO_RS) An actor's sheet set as
                                                **   the scene says (a: SCN_*), in the ruleset's own terms -> result 0;
                                                **   0xFF one it hasn't (the null referee's all but SCN_OUT) */
};
#define SCN_OUT         1                       /* (RS_SCENE's a: senseless till x[4-7], the clock's tenths (a creature
                                                **   out; the character out and come round in shock as its rolls fall); */
#define SCN_WELL        2                       /*   unhurt: awake, no blood lost, no wound; */
#define SCN_HURT        3                       /*   a minor wound of b levels, every test the worse; */
#define SCN_LAME        4                       /*   lamed: a serious wound, its agility 1 (its getting up a test failed); */
#define SCN_ATT         5                       /*   its attribute c (the ruleset's order) b; */
#define SCN_TIRE        6                       /*   its body's fatigue: b levels, w1 its exertion, x[4-7] when last
                                                **   reckoned; */
#define SCN_RAM         7                       /*   (any actor's) the referee's own main RAM at w1, c bytes of x[4-7]
                                                **   (4 at most); */
#define SCN_HUB         8                       /*   (any actor's) the hub's header's bytes the referee writes, at w1:
                                                **   its summary, pcsum ...; */
#define SCN_BLEED       9                       /*   (a creature's) bleeding: a serious wound a bleeder, b its blood
                                                **   lost already (one15c's: a bleeder's death in the bodies' time)); */
#define SCN_WANT        10                      /*   (any body's) its want (one19's: the ruleset's): w1 its hunger's minutes,
                                                **   x[4-5] its thirst's, b its meals left of a ration begun; the
                                                **   character's c its levels as last told (step 12's: the referee's
                                                **   want_pc; the UI bank's copy the scene's)) */
#define RD_DEITY        5                      /* (RS_DESCRIBE's b: the deity the character worships, its name) */

#endif
