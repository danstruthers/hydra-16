# Dingus Quest Zero's rulesets

(The setting, a dungeon's history, its peoples, tongues and deities, is a world's, swapped as a ruleset is: WORLDS.md.)

The game is ruleset-neutral: everything it knows of the rules it asks a referee, in rs.h's terms (a purpose, the
circumstances in steps, a grade and conditions, effects and words back), and the referee is the only place a
ruleset's rules live.  This is what a ruleset must answer, what the game still takes for granted of one, and what it
no longer assumes.  Phase 3A (2026-10-19) made it so and proved it with a second, tiny ruleset, the null one; the real
second ruleset comes in Phase 8.

## A ruleset

- **Its referee** is a program of the game's, games/dq0NAME, on the card as lib/dq0/dq0NAME: a task in the referee's
  role (dq0NAME SEG ROLE DIR), answering rs.h's requests in the hub's three referee slots (the world's, the UI's, the
  denizens' task's), the asker rung with the reply (hub.h's protocol).  It writes the hub's pcsum (the character's
  summary) and pcstatus (its words on the status line), and nothing else of the hub's but its slots' replies (hub.h's
  owners' table; tests/lib/hubown.js checks it in every dq0 test).
- **The ruleset is chosen at the start:** dq0 -r NAME (harn if none's given: HarnMaster's), kept in the save
  (game.dat's referee): a game carried on keeps its own.  The UI knows the referee's program only by that name.
- **Its character generator,** if it has one, is named by its referee's RS_HELLO (the reply's second line: hmchar);
  the UI runs it in the window when no character file is given (dq0 -c), as NAME -o FILE -s SEED, and gives the file
  it made to RS_LOAD_PC.  None (an empty line): RS_LOAD_PC's path is empty, and the referee makes its own character.
- **Its files:** the character's file is the referee's to read and write (RS_LOAD_PC, RS_SAVE: the save's pc.hm), and
  its creatures' sheets its own (dq0harn and dq0null both keep theirs in the save folder's beasts.dat).  A save is its
  ruleset's.

The two so far:

| Name | Referee | Generator | What it is |
|------|---------|-----------|------------|
| harn | games/dq0harn | hmchar | HarnMaster 3.5 (the C SDK's harn.h): the game's own ruleset |
| null | games/dq0null | none (its own, Dingus, a wanderer; any file's name, occupation, pace and language lines) | Flat odds, no skills: HOUSE.md's last section |

## What a ruleset must answer

Each request the game makes today, who makes it, and what of the reply it reads: rs.h has these and no others (the
ten no one made, RS_DROP_ACTOR, RS_TEST_MANY, RS_REST, RS_INITIATIVE, RS_EXPERIENCE, RS_POWER, RS_EXPORT, RS_IMPORT,
RS_RESTORE and RS_QUIT, and the neutral character, struct rs_neutral, deleted 2026-11-11: ENGINE-CRITIQUE.md's section 8).
RS_DICE is the referee's unit tests' alone (tests/ram/t_rules: the
next dice's faces fixed, the dice rolled since said back; dq0harn answers it, a ruleset needn't); one it doesn't know
it answers with result 0xFF.  RS_SCENE is the tests' too (hub.h's scene, the world's SO_RS, scene1, 2026-11-24): an
actor's sheet set as a test's scene says, in the ruleset's own terms (a: rs.h's SCN_OUT senseless till x[4-7], SCN_WELL,
SCN_HURT b levels, SCN_LAME, SCN_ATT c to b, SCN_TIRE; SCN_RAM and SCN_HUB, raw bytes of its own RAM or of the hub's
header it writes); a ruleset answers what it has (dq0harn all, dq0null SCN_OUT for the character and the raw two), 0xFF
the rest.

**The dice are keyed** (dice2, 2026-11-24: the skeleton's dice.inc, dice_key): a request's dice are a function of its
key alone, the game's seed and its dice offset (dq0 -R), the asker's slot, the request's kind, actor, other, a and b,
its moment (the clock; a blow's its own; a creature's sheet its record's number) and how many requests that moment had
its tag before it, so no roll elsewhere moves them and no two requests roll alike but the same act at the same moment.
What it keeps is the hub's (hub.h's struct dkey, the referee's).  **A test's rigged dice** are the tests' alone
(hub.h's struct rig, set by a test's scene, tests/lib/dq0.js's sc.rig; no game but a test's has one, and no menu
shows it): a request that matches an entry (its kind, its purpose or aim, its actor, while its uses last) has its first
dice show the entry's faces, the rest the key's.  dq0harn has them (its RS_DICE hook; HarnMaster's d100 test shows a
critical success at 5, a marginal one at 1, a marginal failure at 99 and a critical one at 100, whatever the mastery);
dq0null hasn't.

| Request | Asked by | The game reads |
|---------|----------|----------------|
| RS_HELLO | the UI, as the game starts | w1 the round (tenths: the world's clock, a climb's round, a creature held back); the text's lines: its name, its character generator ("": none) |
| RS_LOAD_PC | the UI (its slot's text the file's path; "" none; a 1 a game carried on, its hunger and thirst the file's, else none: a dungeon begun) | result (0, or 1: no character); the text's lines, the name and the calling; a and b the pace and watchfulness the file kept (GA_WALK and 0 if none); x[8..13] its hunger and thirst (the referee's own, step 12's: hub.h's struct pwant, the UI bank's pcwant its copy); pcsum and pcstatus set |
| RS_SAVE | the UI (the path of the save's pc.hm) | nothing (the referee writes its character, and its creatures' sheets into the save folder: the hub's savedir) |
| RS_EQUIP | the UI (a 2: every key to hand, each after its mark, held: < its left hand, > its right, * both; + worn; and with its quality, a weapon's version after it, L light, H heavy, none average; w1 the load in quarter pounds); the world, for an actor (actor its entry plus 1, a 2: the keys of its things held and worn, the same marks: the outfits' denizens' gear, 2026-10-27; a referee may ignore it, its creatures fighting by their own numbers) | nothing (pcsum anew: load, step, limbs; an actor's, its blow and its armour by them after) |
| RS_TEST | the world, the UI, the denizens' task (an actor's own: actor its entry plus 1, by its sheet, a hunter's Stealth as it stalks, slice 4.6's; HarnMaster's Agility times 5, the null ruleset's flat odds) | grade (G_BADLY ... G_WELL; P_RISE's the ruleset's whether a test: HarnMaster's for one seriously or grievously wounded, or with no good arm, G_BADLY with no leg to stand on); result 1 can't (no tool, magic only), 2 a tongue it doesn't speak; P_BEARING's result on a failure a d8 less one (0-7: the world keeps the belief, a drift's way by it, odd the other, or a north astray anywhere), its dice the bearings' own (rshouse.h's bdice), so the others roll as they did, and one whose summary's northsense is set never asked; P_DIG's text the tool's key ("hands": bare), w1 the half-feet, w2 the wear; P_SWIM's w1 the squares a minute's swimming makes (0: it sinks), w2 the seconds it holds its breath (slice 4.9's) |
| RS_EXERT | the world (w1 tenths at pace a, or at strenuous work, GA_WORK: a climb's rounds, a dig's spells, a battering's blows; or GA_REST) | result 1 if it tired the character a level more (the world's soft question); pcsum anew |
| RS_CONTEST | the world (the engage initiative test: actor the engager, other the defender, a and b P_INITIATIVE) | result (2: the other did better, its tactical advantage; 1 the actor, 0 alike), grade and c the two grades |
| RS_HARM | the world (a cause, HC_*, and its numbers) | x the effects (rs.h's struct rs_effect, X_NONE after the last); b the worst wound's band (0 none); w2 the tenths it's senseless (0); result 1 a fall stopped by a hold; the text its words; pcsum anew (cond: C_DEAD ends the game) |
| RS_WIELD | the UI (a blow with nothing named: b 1 at a thing, x[0] the kind in its main hand, x[1] the other's, the things' IO_HANDS); the world (fighting back unbidden) | result the one held to strike with (1, 2: the main hand's, but a soft thing; 0 its hands empty); then the text the key of a better thing carried, to ask about ("" none) |
| RS_OUTFIT | the world (a new game's kit, 2026-10-27: games/dq0/outfits.txt) | result 0 (0xFF: none, the kit as it was); w1 the money the outfit's bought with (HarnMaster's the family's wealth, hmchar's file's; the null ruleset's 49, the universal kit's); w2 the draw's seed (the character's own numbers); a its wealth (0 poor, 1 average, 2 rich); x[0], x[1] its tags (the ruleset's bits of outfits.txt's tag words, dq0harn.h's OT_*: culture, class, wealth, sex); x[2] its weapons' version (items.h's WV_*, 0 average: HarnMaster's by its Strength, D13's; the null ruleset's 0); the text a line its occupation (its outfit's section; the null ruleset's none), then a line each its open skills, the highest first |
| RS_ATTACK | the world (a blow: actor at other, a its aim, b AS_BEST, w2 shy and prone bits, x[8-13] each side's choices (what the attacker strikes with and its hand, the defender's, the defender's stance, the character's its own and an actor's SK_BEST, 0, D_AUTO: its sheet's and its nature's; FW_FIRST its words'), RS_REARM a creature's weapon let fall taken up again, its turn; RS_MISSILE a missile's attack, shot or thrown, c the kind it's shot with or the thing thrown, b the range's band, w1 the range in squares, MS_UNAWARE, MS_COVER, MS_STRAY in w2's high byte (slice 4.7's: HarnMaster's Combat 15-17, dq0harn/missile.c; the null referee's flat test, two steps a band); the hub's pc_strike what the character strikes with: SK_*, or SK_THING and a kind, the catalogue's) | result O_* (0xFF: none struck; O_RISE the attacker's turn getting up, a 1 if it's still down; O_REARM its weapon in hand again), a whose fumble or stumble, c AF_* (AF_CAUTIOUS, AF_BLEEDING; AF_SHIELD the defender, a creature, blocked with its shield: 2026-10-29), grade hub.h's FF_* (senseless, dead, flees, fallen), w2 the tenths one's out for, x the effects (X_COND_ON C_PRONE: fallen; X_DROP what a hand let go of, the character's or a creature's weapon, the world's to put on the floor), the text its four lines (below); at RS_THING (other): w1 the harm the thing takes, c, w2 and result's bit 0 the striker's own hurt (bit 1: a part of it struck) |
| RS_TIME | the world (slice 4.3's wounds over time: w1 the minutes gone, a minute at a time while anyone bleeds, the character's poisoned or hurt, else at the ruleset's next mark; actor 0xFF, w2's bits the actors bleeding, x[0]'s those fighting; b 1 the character's too, a what it was about: 0 at rest, 1 about, 2 vigorous; x[2] 3 drowned: the world's; and its hunger and thirst, every referee's (rf/want.c: the character's its referee's own, want_pc, kept in its file, told in the reply's x[8..13] (hub.h's struct pwant: its minutes, its levels as last told, its meals left), the world putting it in the UI bank's pcwant, step 12's; the UI's RS_TIME as it eats and drinks, w1 0, x[14] the meals, | 0x80 a day's ration begun, x[15] the pints): slice 4.9's) | w1 the bits of those dead of it, c those that bound their bleeding; result 1 the character dead; grade 2 news of it (RS_DESCRIBE b 4), 4 hurt anew (a hard stop); w2 the tenths it's senseless; x[4..7] when it's next to be asked, nothing bleeding (the sooner for hunger's or thirst's next level); hunger's and thirst's levels rising told as news (grade 2, and 8: the long task asked about, soft), dead of them result 1; the afflictions (2026-10-31: rs.h's AK_*, AQ_*, FLM_*, rf/air.c's air every ruleset's): x[18] what the character's exposed to (a dart's, a smear's, spoiled food's poison, foul water's flux), x[19] its dose, x[20] the air where it stands, x[21] its flame (lit, a lantern, the air changed, put out, burst), the world's (actor 0xFF); the UI's drink of still water its x[15] | 0x80; a referee may hold news of its own between (HarnMaster's a skill opened by its use, slice 4.4's): the summary's cond C_NEWS set, the world asks within the minute and the reply's grade 2 tells it; the minutes at rest its own to count (HarnMaster's skills' development rolls after a night's rest) |
| RS_TREAT | the UI (first aid, slice 4.3's: other the patient, 0 itself; its text the part said) | a 0, the plan: result 0 (1 nothing to treat, 2 not its own to treat, 3 no patient), b the wound, c the treatment, x[0] where, w1 its time (tenths), the text its first words; a 1, done (b, c, x[0] the plan's): result 1 a bleeder bleeding still (a minute more), 2 the plan gone; the text its words, a line after them the key of a thing used up ("bandage": the things' IO_USE) |
| RS_NEW_ACTOR | the denizens' task (its text the kind's key, w1 the record's number) | x a struct rs_summary (cond: C_BLEEDING) |
| RS_MORALE | the denizens' task (an actor, the steps) | result M_* (M_BROKEN, M_CAUTIOUS flee) |
| RS_DESCRIBE | the UI | b 0 the sheet (said whole); b 1 the map panel's lines (each 15 characters at most); b 2 the last harm's words; b 3 the state (status: the pace, the watchfulness, the condition, the light; a 1, the pace and watchfulness only); b 4 what time did to the character's body since it was last told (RS_TIME's news, once: slice 4.3's; and the referee's own, a skill opened or improved, slice 4.4's) |

The words the game knows in a reply (a convention every referee keeps):

- **RS_ATTACK's four lines:** the attacker's weapon, the defender's, what the attacker's strike did, what the
  defender's did.  A strike's line beginning "a " is a wound (": a serious cut ..."); any other a piece of armour that
  turned it ("your ring byrnie"); empty, no harm.  The character's weapon "foot" is a kick, "head" a butt; a thing
  named that strikes (SK_THING) its kind's name ("bar"); a creature's "bite" bites and "claws" claws; a creature's
  empty one just strikes.
- **P_DIG's tool** is a key of the things' catalogue, or "hands"; the UI names the tool by the thing it takes.
- **The keys to hand** (RS_EQUIP) are the catalogue's (items.h's tool keys: "pick", "picks", "ltunic" ...): a referee
  maps them to its own weapons and armour.  A held one's mark is its hand (slice 4.1b's: < the left, > the right, *
  both), and the thing that strikes is in the hand RS_ATTACK's hand says: a referee's own penalties by them (the off
  hand's, one-handed), and its main hand its summary's limbs (rs.h's LB_*, with the limbs made useless: the world's
  hands hold nothing there).

## A referee: the skeleton, the house's rules, the ruleset's answers

The user's choice (2026-11-11, ENGINE-CRITIQUE.md's section 8, option (a)): swappable rules are a real goal, so a
referee is three things, and only the last is a ruleset's own:

- **The skeleton** (games/dq0/referee.h; games/dq0/rf/rf.c and rf/sheets.c, compiled into each referee by a file of
  its own that #includes them, its #pragmas first where its room is): the main loop (the hub attached, its dice seeded
  from the game's, each slot answered as it's rung, each request's dice keyed: dice.inc's dice_key), the words into a reply
  (put, putn), what's to hand (tools, tflag, tqual: RS_EQUIP 2's keys, equip_all; has), the creatures' sheets read back
  once as a game's carried on and written after the character (beasts.dat: sheets_open), the bearings' dice's state.
- **The house's rules** (games/dq0/rshouse.h's declarations; their code games/dq0/rf/dig.c, notice.c, state.c,
  bdice.c, want.c, air.c, linked functions, each referee compiling the ones it uses where its room is: dq0harn's
  hdig.c in part 3, hnotice.c in overlay 1, hbdice.c in overlay 5, hwant.c in overlay 7, hair.c in overlay 8;
  dq0null's house.c in its main RAM): rules the game makes where no ruleset speaks (HOUSE.md, marked *every
  ruleset's*), so a second ruleset plays them alike: the tools that dig and their rates (digger, house_dig_tool), a
  notice's steps by the pace and the watchfulness (house_notice: a creep a step better, a jog two worse ...; a hazard
  underfoot by a glance or a search; listening), the state's words of the pace, the watchfulness and the light
  (house_pace, house_watching, house_light), the bearings' own dice (bdice: the generator swapped for theirs about a
  P_BEARING test, so a game's other tests roll the same whether its walks bend or not), hunger and thirst (want_of)
  and the air breathed (air_of), their words through the ruleset's want_say and air_say.  What's an expression, not a
  function, a macro: what a thing does swung that isn't a weapon of the ruleset's (HOUSE_SWING: soft, light or hefty,
  by its kind's data; the world's too, a soft thing's single attempt its own, never asked of a referee), moving
  quietly's and an appraisal's own dice (QUIET_IN, JUDGE_IN).  Lockpicking wants "picks" to hand and magic's hiding
  wants magic in both referees (a line each).
- **The ruleset's answers**: rf_start (its arguments, its overlays and banks), rf_begin (its beginning), rf_answer
  (each request), rf_sheets (its creatures' sheets in beasts.dat), rf_after (its summary's rest after a reply, below).
  dq0null is the proof: it needs no HarnMaster header.
- **The summary after a reply** (the user's T4, 2026-11-22: "the referee's reply carries the blow's own summary fields,
  the rest of the summary recomputed after it"): a reply carries the character's summary's fields its request changed
  that the world reads as the reply comes (struct rs_summary's cond, health, limbs, limp, step and gstep, and the
  status line); the rest (the senses, morale, load, power, lead, the map in mind, the traits: what no blow, harm, time
  or exertion changes) a ruleset may leave for after it, setting rf_later in rf_answer.  The skeleton then lets the
  asker run first (a tick at most, at the real paces) and calls rf_after before it answers anything else.  dq0harn leaves its encumbrance
  and the rest after a blow, a harm, time and exertion (status_now before the reply, status_rest after it); dq0null
  keeps its summary whole (its rf_after nothing).

## Between dungeons: the ruleset's own program, and its sheet

The programs between dungeons (dq0life, dq0acct, dq0town, dq0schol) talk to the ruleset through games/dq0/rsmeta.h
(2026-11-11), not through a referee's own headers:

- **The rulesets' table** (RULESETS): each ruleset's referee and its own program for the time between dungeons (its
  healing, its skills' growth, the town; lib's acct folder), or none.  dq0life runs the one the save's ruleset names
  (game.dat's referee): HarnMaster's dq0acct; the null ruleset's dq0nacct (rsmeta.h's RULESETS).  dq0acct is
  HarnMaster's own program, and reads dq0harn's headers as part of that ruleset.
- **The sheet as a meta program sees it**: meta_line (a line of the sheet read: what the ruleset keeps of it, any other
  line the program's own), meta_ml (a mastery by what it's for: MK_LANGUAGE, MK_SCRIPT, MK_FOLKLORE, MK_RECKON,
  MK_ASTROLOGY, MK_HERALDRY), meta_taught (what a master's month opens a tongue or a script at), META_TONGUES (the
  tongues and scripts a sheet holds past its own), META_SHEET.  HarnMaster's in games/dq0harn/meta/meta.c, which the
  scholar's house (dq0schol) compiles in; dq0schol names no HarnMaster skill and includes no harn.h.

## What the game no longer assumes (fixed in Phase 3A)

- **The referee's program** was named in the UI (start ("dq0harn")): now the ruleset's, dq0 -r NAME's, kept in the
  save (SAVE_VER 11).
- **The character generator** was the UI's (gamedir/hmchar, run before the referee started): now the referee's to
  name (RS_HELLO's second line), run after it's started; a ruleset with none makes its own.  pcfile's 64 bytes of
  the UI's main RAM went with it.
- **The house's rules lived in the HarnMaster referee** (dq0harn.c's digger table and tool choice, sheet.c's notice
  steps and state words): now rshouse.h, which both referees include.
- **A climb's round** was the world's 100 tenths (dq0w.c's ROUND_T): now the ruleset's (the hub's round,
  RS_HELLO's); dq0.h's unused ROUND (HarnMaster's 10 seconds) is gone.
- **A creature's blow with no weapon named** read "strikes at you with its ": now "strikes at you".
- **Skill names and the book's terms outside the referee:** the code's comments named the skills a test would use
  (Lockcraft, Awareness, Animalcraft, Concealment, Timbercraft, Metalcraft, Masonry, HarnMaster's Climbing, Mining,
  melee, walking, Combat 18): now the purposes (P_PICKLOCK, P_SEARCH, P_ANIMALS, P_CONCEAL, P_APPRAISE ...), in
  wdoor.c, wtrap.c, dq0w.c, wfight.c, dq0d.c, kinds.txt, hub.h, items.h and main.c.  The player never saw a skill's
  name but in the referee's own words (the sheet, the state).
- **Grade words:** the game uses rs.h's four grades (G_BADLY, G_FAIL, G_PASS, G_WELL: its own scale, named so
  2026-11-11, once HarnMaster's levels' names) to judge what came of a test (a climb's feet, a hiding's difficulty, a
  sway's steps, an appraisal's sureness): a referee maps its own outcomes onto them (dq0harn's grade (), the book's
  levels one for one; rs.h says how a d20's would), and no grade's word ("critical", "marginal") reaches the player but in a referee's words.
- **HarnMaster's lists behind the referee** (2026-11-11): the outfit tags (OT_*) dq0harn.h's, the strike locations
  (rs.h's BP_* once) gone (an effect's x[0] the ruleset's own number: the game reads only its words), the stance
  "counter" the ruleset's own (D_OWN: HarnMaster's counterstrike).
- **Tables read by other tasks:** none read the character's file but the referee (the UI only names its path).  But
  see below: the world's worn places are harn.h's locations.

## What it still takes for granted (known, not fixed)

- **The bestiary is in the HarnMaster referee** (beasts.c's, by kinds.txt's keys): the creatures are the game's, their
  numbers HarnMaster's.  Phase 3D's bestiary as the game's data
  (the pop agent's) is to give the referee a kind's numbers; a ruleset with no bestiary (null) treats every creature
  alike.
- **The fight words key on the referee's weapon words** ("foot", "head", "bite", "claws": above).  A ruleset must use
  them for the UI's verbs; better, RS_ATTACK's reply naming the kind of blow (a kick, a butt, a bite, a claw) as a
  number.
- **The file names:** hmchar's output is /ram/dq0.hm and the save's character pc.hm (HarnMaster's extension) whatever
  the ruleset; harmless, and the tests read them (dq0harm, dq0pace, dq0watch).
- **The state's words are the referee's** (RS_DESCRIBE b 3): the pace's and watchfulness's words are shared
  (rshouse.h), but the UI asks the referee for them.  The game's own words could be the UI's, the referee giving only
  the condition and the feet a round; the UI's room (pace.c, part 4) has it.
- **"You are in shock."** (task.c's and tend.c's words for C_STUNNED): the condition's meaning in rs.h is the
  ruleset's (stunned: in no state to do more than rest or walk slowly away; HarnMaster's shock); the words read plainly for any ruleset, but a ruleset with a stun that isn't shock would want "stunned".
- **The grammar's comments** (commands.ebnf) cite HarnMaster's books as the source of its verbs (Rhetoric, Unarmed,
  Combat 6-9, Religion, Magic): the grammar's own words are the game's; left for the command interpreter's work (3C).
- **HOUSE.md mixes the two:** the rules every ruleset plays (marked) and HarnMaster's use of the book (the referee's
  own: untrained skills at their opening level, shock four worse, the bestiary's variation ...).

- **The world's worn places** (2026-11-10, left 2026-11-11): items.h's WP_* and dq0w/kinds.c's places a thing's
  worn are harn.h's locations (the world includes harn.h), worn.c's words for them too: the biggest piece of
  HarnMaster left in the engine.  The UI's word "counter" (D_OWN) and its "in shock" words, outfits.txt's skill
  sections and tag words (RS_OUTFIT's) are the others.

## The meaning checks with the null ruleset

RULES=null node sim/test.js runs the dq0 tests with the null referee (dq0 -r null added to each dq0 line typed); with
no test named, those marked meaning: true in tests.js (their checks are about what happened, not the ruleset's words
or numbers).  The soak too: RULES=null node games/dq0/tools/soak.js.

On 2026-10-19 (Phase 3A) the 57 dq0 tests ran with it, 33 passing.  Then the tests were cut to meaning (each system's
tests check what happened, read from the hub: tests.js's dq0Turns, tests/lib/dq0meaning.js; the game's sentences held to
in three tests about wording alone, dq0words, dq0wordsfix and dq0wordsthings), 48 dq0 tests (dq0cmd, the command
interpreter's, among them) and the referee's unit tests, dq0rules.  These 29 pass with it, and are marked: dq0,
dq0deep, dq0dig, dq0talk, dq0items, dq0equip, dq0save, dq0vast, dq0soak, dq0names, dq0denizens, dq0prompt, dq0answer,
dq0sound, dq0soundx, dq0portc, dq0choose, dq0veraplain, dq0pure, dq0stairtrap, dq0rebar, dq0pace, dq0steps, dq0theme,
dq0pieces, dq0plan, dq0gate, dq0start0, dq0start1.

The other 19 depend on HarnMaster on purpose, and aren't meaning checks for a second ruleset:

- **HarnMaster's dice at a seed, each outcome in its turn (what happened, but the referee's to decide):** dq0fight,
  dq0armour, dq0flee (its melee: blows dodged, a rat knocked senseless at the fourth, the armour that turns a claw,
  the kin fleeing), dq0batter (blows at doors: the striker's hurt by its armour), dq0break (the bars broken and bent,
  the sill climbed at the first try), dq0traps (a door holding, then bursting; the mechanism made out, then
  disarmed), dq0sway (Animalcraft 90's coaxing, a step each time), dq0watch (Awareness 95's search as it goes;
  fatigue's universal penalty, the status line's "UP n"), dq0glow (Eyesight 4's reach, the eyes' adapting by it),
  dq0load (encumbrance's bands by the load), dq0harm (pc.hm's inj and pace lines: HarnMaster's sheet).
- **HarnMaster's words:** dq0words and dq0wordsthings (wording alone: the status line's feet a round, a door afar by
  Eyesight 4; dq0wordsfix passes too, but is about wording, not marked), dq0vera (its status line must read "UP 0"),
  dq0veraserial (hmchar's questions in the game: HarnMaster's character generator).
- **A reference made with HarnMaster's referee:** dq0looks.
- **dq0heard** passes with it, but holds the UI's words of a sound ("You hear ... to your right"): not marked.
- **dq0cmd** (the command interpreter's words, a command-system test): its dagger thrown at the closest rat misses
  by HarnMaster's Throwing at this seed, and its words say so.
