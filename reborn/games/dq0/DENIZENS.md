# Dingus Quest Zero's theme and denizens

The design of what a dungeon is about and who lives in it, as it stands: what it's for, how the engine does it, and,
at the end, what the plans bring later.  When and why each part was decided, in the user's words, is DECISIONS.md's;
the rules the game makes where the book is silent are HOUSE.md's.  The dungeon's shape is DUNGEON.md's; the rules
questions go to the referee in rs.h's terms.

## The aims

- **A theme.**  Each dungeon has a theme, chosen at random as the game starts, aligned with the puzzle the
  character must solve (the pieces to find, the mission: to escape, or to become strong enough to rule the place).
  The theme helps decide how the dungeon grows, what kinds of denizens it has, and their attitudes.
- **Not every denizen is hostile.**  Some can become allies: still run by the denizens' task, but working, perhaps,
  for the player.
- **Influence.**  Rhetoric and the other skills of persuasion and presence can change the attitude of a denizen
  that can be swayed that way; Animalcraft (HarnMaster's skill of handling animals) can do the same with animals.
- **Encounters that aren't contrived.**  The denizens are placed as a stratum's plan is grown, by the theme and the
  style, and go on living there whether they're met or not.

## How

### The theme

A theme is data (a file of the game's, one of several, picked by the game's seed), not code.  It says:

- **the puzzle:** its pieces (what each is, which strata it may lie in, hidden or in plain view), what bringing them
  together does, and the mission's endings (the way out opened, the dungeon ruled);
- **the dungeon's growth:** its strata, from the top down: each one's name, the styles its plan may be grown in
  (one picked by its seed) and its purpose, fortified or open (DUNGEON.md, built to a plan); the words for rooms (by a
  room's kind, and the built rooms' uses) and its rooms' light;
- **its denizens:** the bestiary's kinds that live in it (dq0d/kinds.txt's keys: the denizens' task populates only
  those), or its inhabitants, a faction a line (its theme file's, theme.txt in the save folder: who lives there now,
  as the history left them; popgen places them, below);
- **its own kinds of things:** eight at most (the catalogue's last eight, KI_THEME on, written into the hub's
  catalogue as the game starts), one of them perhaps fixed where it stands (an altar, a throne: never taken up);
- **its history** (HISTORY.md): the region, its peoples and eras, each stratum's layers, the inhabitants now (the
  factions: their kinds, strata, numbers, leaders, lairs, attitudes and how they stand with each other), the goal
  (an artifact, an evil, a prisoner, a far exit: its stratum and its guardians), each piece's era and guardians.

A game's own theme is themegen's (games/themegen, HISTORY.md): its region's history and its theme made from the
game's seed as it begins, a new region each game, its inhabitants among its lines (theme.txt in the save folder).
There are three stand-in themes for the engine and the tests (a seed under 65,536 picks one; the real ones are the
user's to write): a crypt of a dead king (the first: the styles, rooms and light the dungeon was first grown by, the
six kinds the bestiary had then), a drowned temple, a kobold warren; each with a line or two of history and its
factions written down, no layers (nothing of theirs in the save folder: their denizens the stand-in's, below).

- **The data:** a text file a theme (games/dq0/themes, in their files' order; the first has the format), made at build
  time the game's lib/dq0/dq0t.dat (make.js: theme.h's struct theme, 4K a theme with its words).  It says its name and
  its story (told as the game starts); its mission (escape, rule the place, or either); its strata; its rooms' and uses'
  words, and its light; its kinds; its own things; the puzzle's pieces, each a kind of its own, the strata it may lie
  in, hidden or in plain view; the rules of what's done with them, each with its words and its effect; the way out's
  lock in words, shut and open; and the endings' words (escaped, ruled, died).
- **Picked:** a game's own, made by themegen into the save's folder (theme.txt, and its record theme.dat: themec's),
  or for a seed under 65,536 a stand-in by the seed's second byte, counted round them (the tests' small seeds pick
  the first); `dq0 -t FILE` a theme written by hand, filled out by themegen.  Kept in the save (game.dat's Q.theme:
  a stand-in's number, or the folder's own; the puzzle as it stands the world's, its world.dat).  The UI reads it
  into the hub's theme bank (THEME_BANK: every task's to read) and its overlay 5's bank (theme.c's copy: the
  theme's words, its puzzle).
- **The pieces placed with the plan** (DUNGEON.md): each one's stratum is picked from the game's seed among those it
  may lie in; when that stratum's plan is grown its place is decided, a chunk of a region of halls, from the stratum's
  seed (the maker's, dq0m/plan.c: the same each time it's grown), kept in the theme bank; and it's put down when that
  chunk is first made, on a square of a room's floor, by the maker's stock (stock.c), concealed or not, as the theme
  says.  So it was there all along, and found as anything else is: seen, or searched for.
- **The rules:** read X (its words: a clue); combine X with Y (both to hand: they become Z, X's record kept, Y's
  gone); put X on (or in) Y (an offering on an altar, a crown on a throne); use X on the way out (open the way out
  with X).  The world judges a command of the puzzle's by the rules (the UI's request, IO_PUZZLE: the things found to
  hand by the item store, IO_FIND, the rule for their kinds, done: IO_COMBINE, IO_PUT), keeps it done (a bit each in
  its world.dat), and does its effect: none more, or the dungeon solved and the way out opened (the hub's way_open: the world lets the
  character up it, and it's gone: E_LEFT; a place ruled the same, its ending the ruled one's); the UI tells its words
  (DUNGEON.md, who keeps what: the game's own rules).
- **The endings:** escaped (up the way out, opened), ruled (a rule's), or dead (a fatal wound); the theme's words, the
  game over, and the save marked done (dq0 -d on it again begins a new game).

The things lying about come from the maker's styles (dq0m/uses.c's lists, by the style, the rooms' uses, the
chunk's layer of history and the stratum's age), not the theme; the factions are a theme's inhabitants, or the
denizens' own stand-in's (dq0d/factions.txt, below).

### Populations

Nothing is made up as the character turns a corner.  When a stratum's plan is grown (DUNGEON.md), the denizens'
task (games/dq0d) decides its populations at once, from the stratum's seed.  If the theme has inhabitants (its theme
file's faction lines: dq0d/pop.h has their format), they're placed as the history left them by popgen (bank/popgen,
a bank program, bankprog.h's): each faction's number spread over its strata, the most on its lair's
and fewer the further from it, shared among its kinds (the first twice each other's share), in lairs of its kinds'
group sizes, its leader in its home (HOUSE.md, who lives where).  Else the stand-in's: for each of the theme's kinds
that lives in the stratum's style at its depth, its lairs and how many in each.  Each lair lies where its kind lairs
(by the stratum's ways in and out, for those that lair there; else a chunk of a region of halls), each denizen a
record from then on (its kind, its faction, its attitude, where it is, what it's doing, its state: the referee's
sheet once it has one).  The kinds are data, the game's bestiary (dq0d/kinds.txt: twenty-nine, modelled on the HarnWorld
Bestiary's creatures that suit a dungeon, folk of the game's own, and since 2026-10-29 the book's peoples, below; a name, the referee's key, its ways, the styles
and depths it lives in, its numbers, its range, its senses, its pace, its stand-in faction, its mind, its sway, its
eyes, and for the history its habitat, nature, size and arms, and what it leaves dead), made a data file the task
reads into a bank of its own (lib/dq0/dq0d.dat, with the stand-in's factions).  The world's peoples and deities are
data beside them, the world's (WORLDS.md: its peoples.txt and deities.txt, lore.h's), the history's to draw on.  No lair is by the dungeon's way
in (the top stratum's first: where the character begins).

- **Placing:** a lair's denizens are put on squares of their own as the character comes into its chunk or one beside
  it (round the way, or in a room of the chunk), by the lair's own numbers, so it's the same whenever it happens: none
  on the way or beside it, nor beside the character (it comes out there, and isn't boxed in).  Each one's scent is
  left at the lair's home as it's placed (the user's, 2026-10-22: "repeated passage or occupancy should enhance prior
  smells"): a passing and the most stays there are (I_TROD to the world's traces: DUNGEON.md's a stay counts as
  passings), so a lair smells strongly of its keepers from the first ("A musky smell hangs heavy here: giant rats, by
  the smell of it."), and their comings and goings about it keep it fresh.
- **Away:** the denizens placed but not actors move coarsely, every half minute to a minute or so, to a square of
  their range about their lairs (in a chunk that's made: none is made for them), so the dungeon goes on where the
  character isn't; a patrol met at a crossroads was walking its round, the rats in the cellar were there all along,
  and a lair cleared stays cleared.
- **Their lights** (slice 4.1; DUNGEON.md, light kept): a kind that keeps lights (kinds.txt's f: kobolds and their
  lord, bandits and theirs, cultists and their priest) keeps lit the rooms about its lair, as far as its range takes
  it (its range either way from its lair's chunk's middle).  As a stratum's populations are decided, each such lair
  is written to the hub's places kept (KEPT_AT: its stratum, its chunk, its range, its keepers living) and the
  stratum marked done there: the world waits for that before its first chunk is made, and the maker lights the rooms
  by it as it first stocks them (their sconces' torches lit and tended).  As one of its keepers dies the keeping's one
  fewer; the last, and it's gone (the world tends its torches no longer: they burn down).  The dead, the beasts and
  the vermin keep none.  (Sweeping its floors, kinds.txt's t, is the traces'.)
- **Kept:** the records are a cache by region in a bank of the task's own (240 denizens, 64 lairs: those of the
  regions round the character's always), the rest in the save folder by region (DUNGEON.md, no fixed size: each
  denizen and each lair a number of its own); the bank as it is in dens.dat, with its head (the factions' attitudes
  now, the allies' names, which strata are populated, which regions are in the cache), the places kept lit after it.

### Attitudes

Every denizen has an **attitude** to the character, on one scale whatever the ruleset (hub.h's AT_*): **hostile**
(attacks on sight), **unfriendly** (threatens, keeps its distance, attacks if pressed), **wary** (watches, won't
help), **indifferent**, **friendly** (doesn't shy from it), **allied** (comes with the character, takes its
requests).  Each denizen's is in its record, saved with them, and an actor's in the hub's (struct actor's attitude
and faction: the fights read them, a hostile one fights; its foe, an actor of a faction hostile to its own within
four squares).

**Factions** (a theme's inhabitants; else the stand-in's, dq0d/factions.txt, part of the denizens' data file): each
one's tongue (a theme's faction speaks its first kind's stand-in faction's), its attitude to the character as it first
meets it, and how it stands with each other one (hostile, wary, indifferent, friendly: the worse of the two ways it's
said); fifteen at most, a stand-in game's the first seven, the rest (the peoples': dwarves, elves, gargun, soldiers) a
history's only (themegen's inhabitants: HISTORY.md).  Each denizen's record has its faction (a kind may be in two); each kind (kinds.txt) its stand-in faction, its
mind (mindless, a beast, low, average, cunning) and its own steps for or against swaying it.  The denizens' head
keeps each faction's attitude now (its newcomers': a stratum populated later starts from it).

An attitude moves by what happens: a lair intruded on (a kind that keeps to its lair, the character beside its home:
a step down, once a visit), the character seen with an ally of a faction hostile to its own (a step down, once), harm
done (the one harmed hostile, its lair's kin two steps down, the rest of its faction one, the faction's own attitude
one; those of factions hostile to it that sense it a step up, to friendly at most), and an **influence** (below).  And
each acts by its attitude: a hostile one comes at the character (to its side); an unfriendly one keeps three squares
off, a bold one coming that near; a wary or indifferent one by its kind's ways (a shy one keeps its distance); a
friendly one doesn't shy from it.  Denizens of factions hostile to one another keep off one another (a step away
within three squares).

### Influence

The character's words (talk to, persuade, deceive, threaten; calm and befriend an animal) are the UI's request to the
denizens' task (the hub's sway, SW_*): it finds the one meant (a word of its name or its kind's, the nearest seen, or
within four squares), and asks the referee in the UI's slot, lent it while the UI waits: a test as a **contest**
where the denizen resists, of Rhetoric (P_PERSUADE, P_INTIMIDATE), Intrigue (P_DECEIVE) or, for a beast, Animalcraft
(P_ANIMALS), at steps by its attitude (hostile -3 ... friendly +1), its kind's own and its mind (the low easily fooled
and hard to reason with, the cunning hard to fool).  Words want a tongue in common: its faction's, said to the
referee, which knows the character's (common, its own, and its file's "language" lines: HOUSE.md's tests); a threat
doesn't.  Nothing sways the mindless; words don't reach a beast (Animalcraft within eight squares); a critical success
moves the attitude two steps, a success one, a critical failure a step back (a lie found out two, a threat laughed at
hostile), as far as that way goes (talk and deceit to friendly, a threat to wary, calming to indifferent, persuasion
and befriending to an ally).  A round's work (a threat half that).  The character can also look at how one seems.

**Gifts and bribes** *(slice 4.8, 2026-10-30; HOUSE.md's gifts, for review)*: "give the pennies to the bandit", "give 5
pennies to the bandit", "offer the dagger to the orc".  The UI finds the thing the character carries (its worth as a
local takes it, the appraisal's: a unit's times the count; whether it's food) and asks the denizens' task (SW_GIVE):
within reach (a square) of one with a mind; a beast takes only food.  The book's Rhetoric in the target's interest
(Skills 12: a persuasion in its interest the easier), the house's steps for the gift's worth to one of its kind's means
(kinds.txt's standing), food two more; a beast's Animalcraft.  A critical success two steps, a success one, as far as
friendly (a gift doesn't win an ally); a critical failure an insult, a step back, the gift refused.  Taken, the world
hands it over (I_ROB FE_GIFT: a count of a lot split off; "The bandit takes the pennies.").

**Reputation** *(slice 4.8; HOUSE.md's reputation, for review)*: each faction keeps its regard for the character, its
attitude now (the denizens' head's fatt: its newcomers' and those of it not met yet, in the cache, start from it, so it
colours every member's first attitude) and the points of the deeds it knows of towards its next step (the head's
deeds).  Harm done to one of its own lowers it at once (above).  A gift worth its means or more to one of it, and harm
done before its eyes to a foe of its (one of a faction hostile to it, sensing it), raise it: a point each (a gift its
worth's steps less one), a step each four, to friendly at most (dq0d's s_regard).  A freed prisoner's (no prisoners
yet) is the hook's.

**Trading and entertaining** *(2026-11-02; HOUSE.md's the market, entertaining and remedies, for review)*: "buy the
rope from the dwarf", "sell my dagger", "how much for the lantern?", "what will you give for this?", "haggle for the
rope", "sing to the bandit".  The UI finds the goods (the character's, or the trader's: the world's IO_GEAR's goods, the
nearest named, or any, carrying them) and each side's pennies, and asks the denizens' task (SW_BUY, SW_SELL, SW_PRICE,
SW_OFFER, SW_HAGGLE, SW_ENTERTAIN: dq0d's part 16): any folk denizen friendly or better trades (the user's, 2026-11-03), its price from the
goods' worth by its attitude, haggled by the book's Rhetoric in its tongue; the deal done by the one path (its own
I_ROB intents, FE_GIFT the coins or the goods it takes, FE_GIVE its own handed over: the world's wfetch.c).  Entertained
by the referee's performing skill, its attitude moved as words move it, as far as friendly.

### Allies

An ally is still the **denizens' task's**: it moves, fights and acts on its own turn by its own nature, but its goal
is the character's.  One won over follows the character by its own senses (to where it last sensed it, till it's
beside it), comes along with it up and down a way (beside it as it goes: put on a square beside the character on the
stratum it comes to), waits where it's asked, goes its own way when it's dismissed (friendly then).  Its requests are
the parser's: follow me, stay here (every ally in earshot), tell Grub to wait, ask the rat to follow me, dismiss Grub;
a name given it (name the rat Grub: the head's names, kept) is its own from then on (DUNGEON.md, names).  Left
waiting out of the character's reach an hour, it goes its own way; harmed, it's hostile.  The party, designed for
from the start, is the character and its allies.

- **Following at a distance** *(slice 4.8, 2026-10-30)*: "tell Grub to follow me at 3 squares" (the parser's number, the
  sway's ix): it keeps that far behind (8 at most), not beside; told to follow again without one, beside.
- **In the way** (D10, slice 4.8): a friendly one or an ally the character's walk stops short of (the world's E_NOWAY,
  N_DEN) moves aside at once, a square off the way the character comes (not straight on along it), open and no one's,
  if there's one; not one told to wait (it may be guarding), nor one fighting, fleeing or senseless.  The walk is still
  stopped ("Grub is in the way."): the character goes on as it's told again.
- **Fetching** *(slice 4.8; HOUSE.md's fetching, for review)*: "tell Grub to fetch the key", "ask the dwarf to bring
  me the torch" (the parser's errand: the order's word, the thing its other).  The UI finds the thing first among those
  the character sees lying about (the world's IO_FETCH: its item, where it lies; not one in a thing closed, carried, or
  on another stratum: told so, and nobody's asked), then asks the ally (an ally only: the rest "isn't your ally"; the
  first in earshot if none's named).  The ally walks to it (dq0d's part 5, s_ally: its own errand, not the record's,
  dropped if it stops being an actor), takes it up beside it (I_ROB FE_TAKE, the world's: still there, within its
  reach, light enough for it, a free hand), brings it back to where it last sensed the character, and hands it over
  beside it (FE_GIVE: into the character's hand or pack, else set down at its feet).  Each step told (E_TASK
  TE_FETCHED: "Grub picks up the key.", "Grub hands you the key.", "Grub can't carry the anvil.", "The dwarf has its
  hands full: it can't take the torch.").  Failing, it follows again.
- **Errands at a door** *(2026-11-02, the one path)*: "ask the dwarf to open the door", "tell Grub to shut the door",
  "ask the dwarf to unlock the door" (the parser's order words open, close, shut, unlock: OR_OPEN, OR_CLOSE, OR_UNLOCK).
  The UI finds the door as the character's own command does (its square), and asks the ally (one with hands: a beast
  "doesn't know how"); it walks to beside the door (the four ways), and posts the character's own intent, I_PORTAL (its
  PA_OPEN, PA_CLOSE, PA_UNLOCK: its key if it carries one), the world's to carry out (wport.c, told E_DEN DE_OPENS ...);
  then it follows again.  No way to it, it gives up and follows.
- **A gift without "to"** *(2026-11-02)*: "give the bandit 5 pennies", "offer the orc my dagger": the one given it the
  line's first word after the verb that isn't the thing's, a number or a little word (the UI's, errand.c).

### In the tasks

- **The world** owns every body, the character's and the denizens' near it (the actors) alike: it carries out what
  each means to do by the same rules, strikes every blow (the referee asked), keeps the character out of the
  denizens' squares, and tells what happened as events (the character's and the dungeon's, its own queue; the
  denizens' bodies', the denizens' queue).
- **The senses** answer for every actor (DUNGEON.md: perception as layers): which bodies the character sees, added to
  what it perceives (the world reports the bodies, the senses decide); and, as each denizen's mind asks, whether it
  senses the character.
- **The denizens' task** is their minds: it decides what each denizen means to do, by its kind, its attitude, its
  faction and what it senses (the senses tell it, by the same layers as the character's: its kind's sight,
  darkvision, hearing and eyes); allies by the character's requests; and says so, its intents to the world, as the UI
  says the character's (minds and bodies, below).  The populations, the records and the denizens away from the
  character are its own.  At the real paces its minds wait while the UI has a command in hand (the hub's ui_cmd, a
  second at most), as the senses' look does, so a command's answer doesn't wait for them.  A denizen's things drawn, and what's
  behind them in the ring, hold back from a line's first key too (three seconds at most: HOUSE.md's holding back); its plain
  intents don't.  And the kernel's
  foreground (TASKFORE) puts the answer's tasks first meanwhile: the UI for good, the world, the command parser, the
  senses and the referee while a command's in hand; the minds, the maker and the sound are the background, their
  turn the rest of a tick after eight of the foreground's (DECISIONS.md, 2026-10-30).
- **The referee** answers the tests and contests (influence, morale, combat), and keeps each creature's sheet.
- **The UI** words it all, and passes the player's influence and requests to the denizens ("persuade the goblin",
  "tell Grub to wait").

### Minds and bodies

Every body is the world's, the character's and the denizens' alike, and every blow (DUNGEON.md, who keeps what).  The
denizens' task is their minds.

- **The minds:** the denizens' task decides for each actor from what it perceives (the senses'), its attitude, its
  faction and its plans (an ally's request, a noise heard, fleeing), and says what it means to do, as the UI says the
  character's: its intents, a ring of their own in the hub (di) that the world reads.  I_STEP a square (H_*;
  STEP_COARSE, a coarse move's: no time, nothing heard), I_GOTO a dash (past the character, two squares), I_CLIMB
  along with the character up or down (to a square beside it), I_WAIT, I_ATTACK a blow (the one struck at, the aim),
  I_ROUSE its wait cut short (a noise, a word, harm), and I_ENTER and I_LEAVE as it becomes an actor (its body handed
  the world from its record: its place, its step, its time, whether it bleeds) and stops being one; each with what
  it's doing (the world keeps it, and tells as one notices the character or loses it) and the way it faces.  The
  populations, the records (their places while they aren't actors: the coarse moves away from the character are the
  task's own), the attitudes, the memories, the sway, the names stay the task's.
- **The bodies:** an actor's record in the hub is two halves, its body the world's (a body there, its stratum,
  square, facing, when it's free, its step, its position, what it's doing) and its mind the denizens' (its name, its
  record, attitude, faction, foe, kind, its remains, timid), each written by its own.  The world carries out the
  intents in turn by the character's rules (dq0w/wbody.c): a square it can walk (no wall, no shut door), no one on it,
  nor the character, nor where the character's move ends (the hub's pc_tx, pc_ty); its time its step's (a walk; hurried,
  its jog, half that, by what it's doing and its heart: the user's, 2026-11-03, HOUSE.md's their paces), more uphill,
  steeply down, on steps, as the character's.  It tells what the bodies do (E_DEN, the denizens' events), and bumps
  den_seq for the senses to look at them again (those the character sees in what it perceives).  A denizen doesn't
  set off a trap underfoot, nor a door's as it opens it.  A door it works by the character's parts (its doors, below).
- **The blows** (dq0w/wfight.c): the character's (I_ATTACK, the world's ffoe: struck at once at the real paces; at
  the turns pace as the clock moves on, before it, so the denizens see it first in the slice) and a denizen's (its
  I_ATTACK) alike, the referee asked RS_ATTACK in the world's own slot.  The world keeps what the blow left the body
  in (senseless, the time it's out; fleeing; shaken, a round held back; bleeding; dead: its remains, a body or a
  skeleton's bones, put down at once, and looked at again), puts the fights' words in their ring (FIGHT_AT, in the
  denizens' events' bank: the actors' names, the referee's lines) and tells it (E_FIGHT).  The referee answers and
  writes nothing of the hub's (its words its reply's).  The denizens take each blow to heart as they read it
  (fought): one broken flees a while, unfriendly; its kin, as one falls, test their courage (RS_MORALE, in their own
  slot: those that hear it, by the field about each and its bonds, HOUSE.md's morale); one the character struck at turns
  on it with its own (harmed); one dead, its record so.  The bleeding lose
  blood a minute at a time (RS_TIME, the world's), seen to as the denizens' intents come in (and their turns' ends,
  every five seconds at the real paces); a body dead or gone from the world's keeping isn't reckoned.  The referee
  sees the requests in one order: the character's blow, the morale tests it brings, the bleeding, the denizens'
  blows.
- **The turns pace's handshake:** the world gives the denizens their turn (the hub's den_go, bumped, their doorbell
  rung) at each slice of the clock, and at the same clock after work of its own (an event told since their last: the
  character arrived somewhere, its work done, free again), and as the character gets somewhere, after the look and
  before the denizens it sees are told (so those placed there, as the look's chunks are made, are in it).  They act
  only in their turn, and say when they've done (I_DONE, the turn's number); the world carries out their intents as
  they come, asleep on its doorbell between, and goes on once the I_DONE is in (one slow to, five seconds, is left to
  catch up as it can).  So the game is the same whatever the tasks' timing.  The intents that change what another's
  decision reads (a step, a dash, a blow, a rouse, an entry) are waited for; a wait isn't, but goes with the next, the
  ring's order the world's.

### Acting, and time

- **Actors:** those within 24 squares of the character are actors (the hub's, eight at most): each, as it's free,
  senses the character (the senses asked, the hub's dsense: seen lit, by its own light or the light layer's where it
  stands, within the kind's sight, or unlit within its darkvision, the less as its eyes are still used to more light
  than there is, along a line clear of rock, walls and shut doors; heard working, nearer; a far one answered coarsely,
  how far it may go with the answer standing, no line cast), and wanders about its lair (a few squares, or its range),
  keeps to it, watches the character, keeps its distance (a shy one: till it's a few squares further; cornered close
  by, a step no nearer, a way round; cornered beside the character, it darts past it), or comes towards it (a bold
  one), by its attitude (above); and it's moved a square at a time by the character's rules, by the world, as its
  mind says.  No two denizens share a square, and none goes onto the character's, nor where the character's move ends.
- **Time:** the denizens decide for their own, on their own time, at every pace: they read the world's clock (the
  hub's now) as they go, and the world never asks them anything.  At the turns pace the world moves the clock on
  through what the character does a slice at a time (ten seconds: TURN_SLICE), the denizens given their turn at each
  (the handshake, above), so they act through all of it: a ten-minute spell of digging gives them ten minutes, and
  they may come and go while it lasts.  In its turn the task decides for its actors cheaply: those out of the
  character's sight and not sensing it a few squares at a time (coarse), a watcher left a while unless the character
  changes (moves, its light, busy or not).  At the real paces they act as the clock runs, the world never waiting for
  them (one fallen behind makes up a few seconds at most).

### Daily life *(2026-10-31: slice 4.5's leftover; HOUSE.md's the denizens' day, for review)*

Each denizen keeps a day by its kind and the game's clock (dq0d.c's part 9): the hour of the day the clock's and the
hour the game began at, by its seed (the user's, 2026-11-03; dq0 -E's dusk, the tests').

- **Its day** (kinds.txt's day, from the bestiary's habits): diurnal (up at six, asleep at ten at night: the cave
  basilisk, the cultists and their priest, the bandits' and the soldiers' leaders, the dwarf miners and elders),
  nocturnal (asleep from eight in the morning to four in the afternoon: the giant rats, the cave spiders, the ghouls,
  the bats, the small, black, white and red orcs, their king, the kobolds' lord), crepuscular (about at dawn and dusk,
  asleep at midday and midnight: the cave bear, the adder, the lindworm), or never asleep (the skeletons, the wights,
  the shade).  Each a little later than its fellows (up to half an hour, by its number), so a lair stirs one by one.
- **Watches** (kinds.txt's day w: the faction's guards, the kobolds, the bandits, the brown orcs, the dwarf warriors,
  the elves, the men-at-arms): a lair keeps watch by thirds (its denizens' numbers), each third four hours on watch,
  four asleep, four about, in turn, so a third is always on watch; the watch changes every four hours (midnight, four,
  eight ...), the next third relieving it.
- **Asleep** at its lair's home (its bed: the square, or one beside it), lying still (DO_SLEEP): its senses dulled
  (its eyes shut, its hearing halved: the book's Awareness at half asleep), so the character can creep past a lair
  asleep; snoring now and then (DE_SNORE, heard as "snoring" round corners and through doors, muffled; seen, "The kobold
  snores.").  Woken by a noise it hears, by harm or by sensing the character, it's up ten minutes or so, then back to
  bed if its day still says so.  One made an actor asleep comes asleep.
- **Its meals** (folk's: dq0d.c's meal, the bodies' want): a meal as it wakes, the first hour, and another halfway
  through a long day (the diurnal and the nocturnal), at its lair's home, its larder (DO_EAT, "eating"): fed as it
  sits down to it (the record's ate, an actor's, the clock's), so folk keep to their meals and seldom go hungry.  A
  beast's meal is its prey (its want's: below), no slot in the day.
- **At work** (kinds.txt's work: a room's use): about but not on watch, in its work's room of its lair's chunk if it
  has one (DO_WORK, "at work"): the cultists and their priest at the chapel's altar, the dwarves and the kobolds at
  their workshop, the dwarf elder, the bandits' lord, the kobolds' lord and the orc king in their solars, the captain
  in the guardroom; else about its range, as ever.
- **On watch** (DO_GUARD, "on watch"): walking its rounds, the rooms of its lair's chunk in turn (a step at a time to
  each room's middle, greedily: no way nearer, on to the next), and a word with a fellow on watch it comes near
  (DE_TALK: heard as "voices", seen "The soldier says something to its fellow.").  A body of its own faction's lying
  near a room of its rounds (within 4 squares), not found before, is found: the alarm raised (DE_ALARM, as loud as a
  rally: heard as "a shout of alarm", seen "The soldier raises the alarm."), its faction's attitude to the character
  a step worse (the intruder suspected) and each of its faction's actors' too, each woken and alerted; a leader's body,
  each told of its leaders' deaths (part 6's hook: known lost, its courage tested).
- **At leisure** (2026-10-31, the user's: DECISIONS.md's leisure; HOUSE.md's for review): folk with pastimes (kinds.txt's
  pastimes) spend a part of their time about at them (DO_LEISURE and its pastime): a watch-keeper two hours after its
  free watch's meal, a long day's last four hours.  The pastime by its number and the day's (dq0d.c's part 9: pastime);
  a social one (dice, a board game, talk, song, drink) its lair's, so those at leisure together share it, gathered in a
  hall, guardroom, barracks or quarters of its chunk (else its home); reading, mending and whittling alone at its bed.
  Seen ("Two soldiers are ahead, 20 feet away, at dice."), heard (DE_PASTIME: dice rattling, counters clicking,
  laughter, singing, cups clinking; tell.c's words), less watchful (its senses halved, quartered at its cups: doze), in
  drink an hour after its cups (AM_DRUNK: the world's blow two steps worse for it, two easier at it), and its pastime
  let go as it rises to act (DE_UP, seen: "The soldier lets the dice fall."; dq0d.c's part 10, roused).  An actor's
  day and place are kept (dq0d.c's aact, atx, aty: part 9's plan, asked as its day changes and at each room of its
  rounds), so its moments at leisure cost no swap of part 9.
- **Lazily, by the clock** (the 65C02's time): nothing's polled.  A record away from the character is looked at as
  it's due (roam's): asleep, it's put at its bed and due again as it wakes; at a meal, as the meal ends; about, at
  work or on watch, a square of its range, its work's room or its rounds' room each half minute to a minute as ever.
  An actor's day is asked as it decides with nothing else to do (no foe, nothing sensed, no noise heard); a sleeper's
  next decision some fifteen to thirty seconds on (its dulled senses' look).
- **Seen and heard:** the stir's words say what each does ("Two soldiers are ahead, 30 feet away, on watch.", "A giant
  rat is to your left, 10 feet away, asleep."), so a player learns the routine by watching it: when the guards pass,
  when a lair sleeps.
- **Unaware:** asleep, eating, at work or on watch, an actor hasn't noticed the character (as one going about its
  business): it engages no one (the world's engagement zones), and one asleep isn't an engaging foe nor a foe in
  range for a long wait's stop.

### Events: the denizens in the background

What the denizens' bodies do is **published as events**: a queue of their own in the hub (the denizens' events, in a
bank of their own, DEN_BANK: one writer, the world, each reader its own place, as with the world's events), each an
E_DEN: who (the actor), what (DE_*: a step, a noise of its own, the character sensed, lost), how loud (0, silent, to
9), where (its stratum, its square), when, its kind, whether the character sees that square now (the senses' marks: a
hint for its perceiver), and with each loud one what lies between it and the character (x[3]: the squares of wall
or rock, the shut doors).  An event doesn't say who perceives it.  Nobody waits for one, nor is rung: whoever reads
them reads them as it goes, late or not at all, and holds nothing up.  The protocol stays neutral: the world's events
are the character's and the dungeon's, the denizens' events the denizens'; a perceiver (the UI, the senses, the sound
task, an ally's mind one day) reads either and applies its own senses, and the hub only carries them.

### Seen and heard

- **Seen:** the senses add the actors on squares the character sees to what it perceives, after each look; and as
  they change (the world bumps the hub's den_seq as it moves one, or what one's doing changes) the world asks them to
  look at them again (LK_DENS), and the UI says what stirs ("Something stirs.") only when one has come into sight,
  gone from it ("The giant rat to your left is gone from sight."), moved, or is doing something else (watching, coming
  towards it, keeping its distance, going about its business): not at each step, and nothing if it's as it was told
  (dq0/dens.c keeps what was told).  Those alike are told together ("Two giant rats are ahead to your right, 10 feet
  away.").  Not while the character's on its way somewhere (it looks about as it gets there); while it digs, yes.
  At the real paces a stir that comes while the player types a line is held, and told once the line's entered and
  answered (or let go), as it is now: the line's echo and its Enter not behind the stir's words (2026-10-30: an
  inventory typed as the rats stirred was answered 240,000 cycles late).
- **Heard:** the denizens' events go out as the world moves their bodies (a step quietly, a noise of their own every
  eighth, loud as a squeak; a dash past the character louder; the character sensed, or lost, silently).  The UI tells
  those the character hears and doesn't see (one it sees is told as seen), in each kind's sound's words (SOUND.md):
  heard within loudness times (hearing + 3) / 2 squares (the character's hearing, the referee's, 0-9), the way the
  sound goes (the senses' sound layer, slice 4.5's: round corners, each shut door two squares further, each square of
  a room's wall four; the background where the character is taken off its loudness), by the way it lies ("You hear a
  scurrying behind you to your left."), the same way not again for half a minute, nor any for five seconds; and the
  sound task plays them on the chips (SOUND.md).  A denizen hears the character as it's busy (the senses' answer, by
  the layer: its loudness the world's, its steps by its pace, its armour and its Stealth), the others' events (within
  its kind's hearing times the loudness over two) and the world's (the character's noises: E_NOISE, digging, the
  senses asked by the layer): it turns to face the noise, stands a while, and looks for the character again at once
  (and so may see it).
- **Stalking** (slice 4.6, HOUSE.md's): a hostile hunter by smell (K_NOSE) coming at the character moves quietly, its
  Stealth tested as it begins (the referee's, by its sheet), its steps unheard on a success, as a step on a marginal
  failure, louder on a critical one, no noise of its own meanwhile.
- **Smelt** (slice 4.1): a kind with a nose (kinds.txt's nose, 0-9) smells the character in still air within a third
  of it (squares: a rat's 2, a bear's 2, a man's none), along a line the air passes (no rock, wall nor shut door): the
  senses answer it with what's seen and heard (the hub's dsense: its nose's reach asked, SN_SMELT told), and it's
  sensed as if seen.  The character's scent the stronger as it stays where it is (hub.h's TR_MORE, of a passing each
  four minutes there: the minds' own count, pcstay), the nose's reach a third of the nose and those points more (a
  rat's 3 squares once the character's been on its square some three quarters of an hour, a man's 1).  Downwind
  further, upwind less or not at all, with the air (slice 4.5, HOUSE.md's: its draught's figure, (2 + w) / 2 of it, a
  draught of 2 three times as far straight downwind), along the way the air goes (no shut door, closed window nor wall
  on it).
- **A stay** (the user's, 2026-10-22): an actor standing, resting or fighting where it is leaves its scent the
  stronger there, a passing each four minutes on its square (dq0d.c's stayed, as each goes by: I_TROD's TS_STAY, the
  world's traces).
- **A scent followed** (slice 4.1; the user's, 2026-10-21: keen noses follow a scent far longer than an hour): a kind
  with a keen nose (6 or more, K_NOSE: giant rats, ghouls, cave bears, cave adders, lindworms), hostile, that doesn't
  sense the character follows its trail, coming after it: the world's journal of the character's last 64 squares,
  the freshest beside it that its nose can still smell (hub.h's SCENT_LIFE: the character's sweat's smell, by its
  nose: a rat's most of a day, a bear's a day and a half), and on to the next; past them, the world's store's older
  trail (its intent STEP_SCENT: the world finds the way the character went from its square, or the freshest square
  beside it, each square's scent lasting the longer for the passings and the character's stays there: hub.h's
  TR_MORE; none, it stands a moment and goes about its business, and sniffs again ten seconds on).  So a rat that
  lost the character round a corner comes on after it, and a trail where it waited lasts the longer.
- **In the way:** the character can't walk onto a denizen's square: a walk along a passage, across a room or up to
  a square stops short of one (the way across a room found round them), and one in the very next square is told ("A
  giant rat is in the way.": E_NOWAY's N_DEN, the actor's).

### The peoples *(2026-10-29: Phase 4's, the user's answer 11; HOUSE.md's the peoples, for review)*

The HarnWorld Bestiary's peoples beside the game's own: the five Gargun (the small, brown, black, white and red orcs:
HarnMaster's Gargun 4-8) and their king, the Khuzdul (a dwarf, a dwarf miner, a dwarf elder), a Sindarin warden (an
elf), men-at-arms (a soldier) and their captain.  Their factions (factions.txt's dwarves, elves, gargun, soldiers: their
tongues khuzdul, sindarin, gargun, common) are a history's (themegen's inhabitants: HISTORY.md), or a theme file's
written by hand; the stand-in themes have none of them.  Their minds by their ways, as the factions and attitudes allow
now: the Gargun hostile to all, the dwarves above all; a brown orc a robber hiding its takings, a black and a red orc
killers, their king a robber of its tribe's spoils, a small orc a shy hunter by smell, a white orc sparing a fallen foe; the dwarves wary, keeping
to their halls and their lights, hard to fool; the elf wary and aloof, keeping its distance; the soldiers unfriendly at
their posts.  Their sheets the referee's (the Gargun's the book's, their fur's armour the better of it and what they
wear; a black orc sooner berserk than fled); the null referee's by their gear as anyone's.  Left for later (HOUSE.md):
the black orcs' slaves and the tribes' feuds, the Gargun cowed by strength, the dwarves' and the white orcs' trade.

### Fights

- **Sheets:** each actor has the referee's sheet (RS_NEW_ACTOR, by its kind's key, its record's number:
  dq0harn/beasts.c's bestiary: the HarnWorld Bestiary's for the like creature, where it has none its nearest kin's; each attribute varied by a die of its own so no die of the referee's is spent on it: HOUSE.md's
  fights), made the first time and kept after (its wounds, its state) in a
  bank of the referee's, saved with the game (beasts.dat).
- **Blows** (the referee's HarnMaster melee, behind rs.h's RS_ATTACK): a hostile actor sensing the character beside it
  strikes at it, a round at a time (the referee's round: at the turns pace a slice; at the real paces as the clock
  runs); an unfriendly one only when the character is beside it; a hostile one comes towards it.  The character
  strikes at one beside it ("attack the rat", "hit", "fight": a round of its time, the world's I_ATTACK, the blow
  posted, ffoe) with the best weapon it holds (else its fists; or a fist, a foot, its head as it says: punch, kick,
  head butt the rat, by Unarmed, the book's hand, foot and head), defending as the referee chooses each blow (a
  round's defences, HOUSE.md's: a block or a dodge, each once a round; its stance, "defend dodge", "block", "counter",
  "none", "best", puts one first, a counterstrike only so); its armour is what it wears (the things tell the referee
  what's held and worn, and how well made: RS_EQUIP's marks).  Each blow is told (E_FIGHT in the denizens' queue, its
  words in a ring in their bank: the referee's for the wounds and the armour, the UI's for the rest), heard by the
  others (they turn to it) and played (the sound task's *hit, *swish).
- **As it first comes to strike or shoot at the character,** not fighting it already, it tests its courage (MR_FACED, a beast's as well, not the mindless: broken, no blow: the user's, 2026-11-03; once fleeing and cornered beside it, it strikes at bay, untested; no decision of a mind's without a thing done or a moment waited, 2026-11-04;
  HOUSE.md's morale), the character's might, by its size and its best weapon skill as a creature's is, weighing on it.
- **After:** a denizen wounded tests its morale (RS_MORALE: HOUSE.md's fights), its heart its steps (below): broken (or
  a shy one cautious) it flees a minute; cautious, it holds back a round.  As one falls its kin among the actors (its
  kind and, since 2026-10-29, its faction) that hear it test their courage (HOUSE.md's morale, since 2026-10-30, in
  place of the peoples' two steps and four).
- **Morale** (the user's, 2026-10-29; HOUSE.md's morale, for review): every intelligent actor and the character sway
  the field about them, by their rank (kinds.txt's) and their influence skill (the referee's summary's lead), for their
  friends and against their foes, less with distance, by how each is doing; and each mind is bonded to its leaders
  above it (its band's head, its faction's), wherever they are, by their rank, the time together and the contact (the
  records' serve and contact, aged by the clock).  Reckoned only as a test is made, or may be: an actor's heart (the
  hub's: the steps the world's blow carries to the referee) as it engages and as one near it falls (dq0d's part 6).  A
  leader's fall heard tests its band at once, its influence and bond removed; dead, known lost (the record's D_LOST);
  unheard (far off, below, senseless), the bond holds till it's told (the hook: a runner's word, a survivor's, to
  come).  A dead leader's post is taken by the most influential of those directly below it (the user's,
  2026-10-30: succession, dq0d's part 7; the record's D_RANK and D_PROM), a new leader's bonds to it but its own
  band's, rallying its fellows where the character sees or hears it (DE_RALLY); the post a successor leaves filled the
  same way, on down the chain.  One knocked senseless falls and lies there till it comes round,
  doing nothing meanwhile (its mind's intents and rouses not carried out, words not heard: HOUSE.md's hands and
  limbs, 2026-10-29), and is finished if it's struck meanwhile; come round, its first turn is getting up, or, its last
  shock roll failed, it comes round in shock and does nothing (strikes nothing, defends nothing) till a watch's roll
  brings it out (slice 4.3's); one bleeding loses blood a minute at a time (RS_TIME, the minutes gone) and may die of
  it, a folk one binding its own bleeding the minute it isn't fighting ("The bandit binds its bleeding wound."); every
  creature's wounds heal by the book's rolls as the days pass, wherever it is (HOUSE.md's wounds over time); one dead
  leaves its body (an item: a body, a skeleton's bones: the world's, put down as it dies) and never comes back.  A
  blow is harm done (attitudes, above); one that flees is unfriendly after.  The character knocked senseless waits it
  out (it can't defend meanwhile), fallen, up again as it comes round; dead, the game ends.
- **The character helpless** (senseless, or in shock: the referee's conditions in the hub's summary, C_UNCONSCIOUS
  while it lies out, C_STUNNED): what a foe does to it is its mind's, by its kind's nature (the user's, 2026-10-21;
  kinds.txt's ways k and r, the kind's record's K_HELP; HOUSE.md's fights).  A killer strikes on (the referee finishes
  one senseless where it lies); a robber comes up to it and robs it (I_ROB: the world takes what it holds and its
  pennies off to the robber's lair's home square), then flees a while, unfriendly; one that only defended itself
  flees a while, unfriendly, without another blow.  No foe engages it meanwhile (the world's engage initiative test
  waits for it to be itself again), and none cornered beside it strikes.  To come: a captor leading it away, an ally
  standing over it.
- **Missiles** (slice 4.7, 2026-10-29: HOUSE.md's missiles, for review): a hostile actor with a launcher of its own (a
  sling, a bow, a crossbow among its things: the world's agear AG_SHOOTS, as it tells the referee its things) and its
  missiles, sensing the character further off than beside it, shoots at it a round at a time (its mind's: I_ATTACK's
  AIM_SHOT, the world's to say if it can, dq0w/wshoot.c): its launcher taken up from its back or its belt first, its
  round's ("The bandit unslings its shortbow."), not if its hands hold something else; no shot to be had from where it
  stands (out of range, no clear line: AG_NOSHOT), it comes on till the character moves (then it looks for a shot again); its missiles spent, it shoots no more.
  The character beside it, it lets its launcher fall ("The bandit drops its shortbow.": no time) and draws its weapon.
  Its shots told as its blows are ("The bandit shoots at you with its shortbow: a serious puncture to your thigh"), its
  missiles lying where they fall.

### Their things

*(2026-10-27: the outfits' gear, the plan's phase 1; HOUSE.md's the denizens' gear, for review.)*

- **Made as a lair's placed:** for each of its folk and its dead the denizens' task posts I_KIT (its kind, its
  number, its lair's home square); the world draws its kind's role (games/dq0/outfits.txt's [role KEY], the index's
  entry by the kind's number: outfits.js's), every line given, on a die of its own, by the character's outfit's code
  (dq0w/outfit.c, outdraw.c, outmake.c: parts 57-59), and makes each thing its own at once.  They're the item store's
  (items.h's IW_DEN: its lair's home square, its number in the record's owner and hide), filed with that chunk (the
  paging's, ipage.c: in its region's file while the chunk's out), not seen lying there.
- **An actor's:** the hub's actor its denizen's number and its lair's home (did, hx, hy, hsn: the denizens'); the
  world reads its lair's chunk into the store as it comes near (I_ENTER) and keeps it there while it's an actor
  (ipage.c's kept_for), and tells the referee what it holds and wears (RS_EQUIP for the actor, the character's marks:
  dq0w/wlimbs.c's part 60), again as they change (drawn, let fall, taken up).  The referee keeps each actor's weapon,
  shield and pieces (gear.c's dwr, dsh, dpc) till it's made an actor again (RS_NEW_ACTOR): its blow by the weapon it
  holds, its armour by its pieces (fight.c's beast_side and guard; folk none but them, BF_FOLK).  Never told (a
  beast, dq0 -K), the bestiary's as before; the null referee ignores them.
- **Drawn as it strikes:** its hands empty of a weapon, its first blow draws the best on its belt instead, its round
  (WB_DRAWS); its weapon in one hand and a shield slung on its back, the next unslings the shield into its other hand
  (WB_READIES, 2026-10-29).  A weapon let fall is its own (the same record, on the floor and back in its hand); one broken on a block (the book's Weapon Damage, HOUSE.md's what strikes: X_DROP's x[1]), or its shield, falls as a broken weapon, no thing to take up, its fists after.
- **Its shield** *(2026-10-29; HOUSE.md's the denizens' gear, for review)*: held, it blocks with it when that's the
  best of its defences, once a round (the referee's: fight.c's defence, gear.c's den_side; the null referee's two
  steps), told "it fends off the blow with its buckler" (rs.h's AF_SHIELD, the fight ring's FW_SHIELD).
- **Dead:** what it held where it fell, the rest on its body (the remains a surface: KF_ON), anyone's to take.
- **Where it sleeps** *(2026-10-27: the plan's phases 2 and 3; HOUSE.md's the denizens' belongings, for review)*: its
  lair's home is the room of its chunk its kind likes best (kinds.txt's home), its bed a square of that room's floor
  (its role's bed and stash things: a blanket, a kobold's straw and stash), its lair's own things with its first
  denizen's I_KIT (KT_LAIR: outfits.txt's [lair KEY], the larder, the water, the spare arms, the candles, the hoard);
  each lying there (IW_SQUARE, owner its kind's faction, a hoard's OW_HOARD | it), paged with that chunk as any.
- **First met:** as it's first made an actor (s_enlist; its record's D_MET, kept) its personal things (I_KIT KT_PURSE:
  [purse KEY], else [standing N] by kinds.txt's standing): its purse in its pouch, its valuables worn, a box at its bed
  locked with its key (a key made locks the last lidded thing made before it, and fits it alone), a thing worn beneath
  its clothes hidden (found by searching its body).  Since 2026-10-28 by the book's Personal Possessions (Treasure 2-3:
  each kind its category, its silver, gold and jewels by the table's chance and dice; DECISIONS.md's money, HOUSE.md's):
  a bandit a Brigand/Outlaw, its lord a Warrior/Noble too, the high priest a Cleric, the kobolds the Gargun's
  Hunters/Tribesmen; its things' condition the Treasure condition table's Person column (most good); its coins today's
  mints', four in five the region's own.
- **A robber's takings** (I_ROB's x[2], b): to its faction's hoard, in the chest at the home of a placed lair of its
  faction's leader (kinds.txt's keeps H; or, 2026-10-29, a theme's home with its leader, its theme's faction the
  robber's: the leader's own lair things, its hoard, made with that home as it's placed) on its stratum (RB_HOARD); else hidden at its home if its kind hides its
  things (RB_HIDE); else lying there.
- **Seen:** the world keeps each actor's look (the hub's agear, AG_ARMED, AG_ARMOUR: as it tells the referee), the
  senses copy it with its body (struct sden's gear), the look words it ("a bandit, armed and armoured"); examined or
  assessed (IO_GEAR, the world's: dq0w/things.c's part 62) what it holds, wears and has at its belt, as far as the
  eyes make out (HOUSE.md's what's seen of an actor).
- **The beasts' dens and the dead's lairs** *(2026-10-29; HOUSE.md's the denizens' belongings, for review)*: a beast's
  lair's things too with its first's I_KIT (KT_LAIR alone: dq0d.c's place), outfits.txt's [lair KEY] for the giant
  rats, the cave spiders, the bear, the basilisk, the lindworm, the ghouls, the skeletons, the wights and the shade:
  bedding, its prey's bones, a past victim's remains with its things, the dead's grave goods, found (Treasure 1's Found
  column) and of old (their stratum's age; their coins its oldest era's people's).
- **The peoples'** *(2026-10-29; HOUSE.md's the peoples, for review)*: the Gargun's by the book's equipment, their own
  make, the mankar and the mang (the catalogue's), their nests' straw, a brown or red orc's stash at its bed, their
  lairs' bones, their king's hoard; the Khuzdul's fine arms and mail, a miner's tools, their stores and their elder's
  hoard (the dwarves' gold); an elf's longknife and hartbow; the soldiers' issue, their stores and spare arms, their
  captain's strongbox (outfits.txt's [role], [lair] and [purse] sections by their keys).
- **A robber's stash:** a brown orc's takings hidden at its home (RB_HIDE: its kind's keeps h, no king of its tribe's
  placed on the stratum), found there by searching; a kobold's its lord's (RB_HOARD).

### Their bodies *(2026-10-31: every actor's, HOUSE.md's the denizens' bodies, for review)*

- **Tiring:** every actor tires in a fight as the character does (each round it's in strenuous work, the rest between
  its rounds rest), the referee's (dq0harn/tire.c: a bank of the creatures' bodies beside their sheets, reckoned by the
  clock as it's wanted; the null ruleset's rounds counted), its fatigue in every test of its; a beast a level more
  tired by its round tests its courage, and may break off (FF_FLEES: its mind's flight, as one broken).
- **Water:** each kind's way with it (kinds.txt's water: the deepest it wades, swims, flies over); the minds keep it off
  squares deeper than that (dq0d's wades: their steps, coarse moves, darts, placing, roaming), so it goes round; a step
  into water the longer (a wait after it, the world's), by its depth over its kind's.
- **Hunger and thirst:** each record's ate and drank (the clock as it last did, coarse), reckoned as it's wanted (part
  8's: roam's fends for those away, hungry's for the actors), never ticked: folk eat at their larder, a beast hunts
  (twice its range, prey found now and then), a very hungry hunter hunts the character; food given the more welcome
  the hungrier (gifts, slice 4.8's), and eaten; the want's fatigue the referee's (RS_NEW_ACTOR's c).  The larders are
  the daily round's: its meals a slot in the day (a meal: the record's ate the clock's: daily life, above).
- **Bad air** (2026-10-31: HOUSE.md's poison, bad air and disease): the minds know where the air's bad (a chunk's
  pocket, the maker's) and keep their steps, their placing and their roaming out of it (dq0d's wades: foul_at), the
  dead too.  Short of air (the user's, 2026-12-07: WORLD-MODEL.md's Ac4; step 12's, one21d's): one in a pocket (its
  body's BM_AIR, as it last stepped or came) leaves it first, a step to a square it can walk to further from the
  pocket's middle, or out (part foes's air_out, asked by keep_off); exposed while it's there, by the referee's rule for
  every body.  One under water with half its breath held or more makes for the surface (I_TREAD: its swim tested now,
  the character's tread), a swimming kind apart (its own swim its nature's).  A beast leaves bad air fleeing it,
  hurried (its doing DO_FLEE: the world's jog); folk walk out of it (the user's Ac4, 2026-12-08: "A beast leaves bad air
  as it flees a foe, hurried; folk walk out of it"; step 12's, one21e's).  The dead don't breathe (the user's Ac4,
  2026-12-08): the world never marks them in bad air nor holds their breath under water (part water's breathes ()), so
  they're never exposed nor drowned, and they neither leave bad air nor make for the surface (air_out leaves them be,
  by their nature too).
- **Hurt:** one wounded with nothing after it goes home to its lair to rest.

### Tunnellers *(2026-11-01: slice 4.11; HOUSE.md's tunnellers, for review)*

- **Who digs:** kinds.txt's ways d (a burrower, by its claws, rubble, earth and soil, no rock, the same at work and at
  prey: the user's, 2026-11-03; the giant rat, the ghoul) and m (a miner, by the tools it
  carries: the dwarf miner, the kobold, the brown orc; a pick, a shovel, a spade or a mattock among its things, the
  world's agear AG_PICK and AG_SPADE, as it tells the referee its things).
- **The minds choose where** (dq0d.c's dig_way, part 12, at need: no polling): a hostile tunneller kept by rock, a
  wall or rubble from the character it senses beyond it, or from where it last sensed it (drawn on), no step nearer,
  digs the square beside it that brings it nearest (the four first; a diagonal nearer as the crow flies: round a shut
  door or a portcullis), within its reach of its home; it keeps to the way it's digging while that's nearer, and
  digging spends none of its being drawn on.  Its intent's I_KIT KT_DIG (b the heading, x[2] its tools: DG_*), the
  world's to carry out.  A step on a diagonal way nearer as the crow flies (as near across and down) is a step nearer
  for every denizen, so it comes through what it dug.
- **The world digs it** (dq0w/wdig.c, part 79): by the character's rules (DUNGEON.md's digging): a spell of ten
  minutes, the tool's rate on what's there (the claws the house's), the actor's own test by its sheet for anything
  harder than earth (the referee's RS_TEST P_DIG with the actor: HarnMaster's its Strength times five, the null
  ruleset's flat odds), the rock's hardness the rate's (rock.h's, part 1 asked), the hole kept (DUG, the character's
  record: either can go on with the other's), and through, the square a passage (a diagonal's corners cut).  The
  spell's feet are reckoned as its mind asks again at its end (the hub's dig_t: when it began); another intent loses
  it, a rouse sends it back to it (the rest of its spell).  Its doing DO_DIG ("digging", in the look's words).
- **Told** (the denizens' events): its first spell (DE_DIG: seen, "The dwarf miner digs into the wall."; heard, "You
  hear a scraping in rock ahead to your left."), its spells after (DE_DIGS: the denizens hear them, the player's not
  told again), the way through (DE_DUG at the square dug: seen as it was, "A fresh tunnel opens ahead.  Spoil lies
  heaped by it."; heard, "You hear rock falling ..."); the rock carrying a pick's knock where the air doesn't.
- **At its work** (2026-11-02, slice 4.11's rest: dq0d.c's work_dig, part 15's, asked by the day's, part 9's target
  and part 10's daily, as its work's hours come: never polled): a miner digs its faction's mine (from its lair's home
  across to its region's vein, rock.h's rock_vein, then along it), a burrower its lair's burrow (one of the four ways
  from its home, eight squares, as far as its claws bite: no rock); the way worked out each time from the dungeon as it is (no
  record of it kept: the open squares and doorways on it walked through, a door or a portcullis raised), the first
  wall, rock or rubble its face, dug
  from the square before it (its stand: an actor steps to it, a shut door on the way opened by the doors' own, part
  14's door_way, as one following the character; then posts its spell, I_KIT's KT_DIG, w1 w2 the face), within its
  home's chunk; its stand another's, it waits a minute or two (a record's due again a spell on).  A kind with work of its own digs when there's a vein;
  one with none, half of them (by their numbers) dig through their waking hours (sched's SC_WORK).  A lair that finds
  nothing to do asks again as the clock's high word moves, near enough two hours (the records' nowork, by its number:
  part 15's a dear swap for each one due, so a door broken down or a way dug in is seen to within two hours).
- **Away from the character** (roam's records, part 9's wander): one at its dig's stand posts its spell coarse (I_KIT's
  KT_DIG, who 0: w1 w2 its face, x[2] its stratum, x[0] its tools), due again a spell on; the world digs it at once,
  untested, untold (wdig.c's), the hole and the way through kept as an actor's.
- **One spell, every actor's** (the one-path plan's stage 2, digging, 2026-11-23: HOUSE.md's tunnellers, "One
  code"): each of its spells is the character's own (dq0w.c's dig_spell, part 1's): the act table's dig row's ten
  minutes and noise, the referee's test by its own sheet with the tool among its own things (and its claws) that
  suits best, the referee's rate and wear (the world's copy of the rates gone), its own tool worn; a record's spell the
  referee's rate unasked of dice (RS_DIG_QUERY). Asked as it begins whether anything it has bites (the character's
  question). A hidden door is dug at as the wall it seems (the minds' dig_way: dug_as) and found as its facing comes
  off (DE_DIGFOUND, the act table's digfound row).
- **Poor rock** (wdig.c): a tunneller's spell critically failed in shale fills two feet of its hole again, told
  (DE_ROOF: "The dwarf miner is showered with rock from the roof.", heard rock falling; no harm: the referees' sheets
  are the character's).  Its spells and its way through played by the sound task (dq0s: a dig, a smash).
- **Builders** (2026-11-02: HOUSE.md's builders, for review): a miner at work first puts up again a door broken down
  in its home's chunk (PS_WRECKED), from a square beside it: I_KIT's KT_BUILD (w1 w2 the door), the world's wdig.c a
  spell's work, the door's change records (PORTAL_STATE shut and whole, PORTAL_HARM none), told (DE_HANGS: "The dwarf
  miner hangs a new door.", heard hammering).  Then walls up a way dug into a room there by others (dq0d's way_in: a
  change record of its region, T_CORR, still a passage, a room's floor beside it, the character not on it, not of its
  own mine; nothing kept but the records): KT_BUILD again, an hour's work, the square T_WALL by the world's change
  (DE_WALLS: "The dwarf miner walls up the way.", heard stones being laid).

### Doors *(2026-11-02: Phase 3C's one path; HOUSE.md's denizens and doors, for review)*

- **The minds** (dq0d.c's door_way, part 14, asked only when a door's beside the actor in its own chunk: door_by, the
  main RAM's cheap test): its intent the character's own, I_PORTAL (a its PA_*, b PW_DOOR, w1 w2 the door's square,
  t a forcing's end or a battering's blows), the world's to carry out (wport.c by wdoor.c and wblow.c, DUNGEON.md's one
  path).  Each actor's tries at a door kept (atry: the door's way, the stage, the count).
  - **Through it, toward its foe** (hostile, sensing the character or drawn on where it last sensed it; an ally
    following it): no step nearer but through a shut door, it opens it; barred on its side, it lifts the bar first;
    locked, it tries its key (one of its lair's, if it carries it: the world's); still shut and hostile, it forces it
    (two tries, ten seconds' straining each) and then batters it (a dozen blows), then gives it up and goes round as
    its steps can.  Without hands (body BD_TWO's), a beast opens none, but a large hostile one (its size 5 or more)
    batters it.
  - **Against the character** (fleeing, shy, or watching it, the character beyond the door and sensed, no one in the
    doorway): it shuts it, fleeing slammed ("The bandit slams the door shut.").
  - **On its rounds** (on watch): a door the character has handled (PP_KNOWN) left open, it shuts it, and stands alert
    a minute.
- **Told** (E_DEN at the door's square: seen if the door or the denizen is, by its name; else heard): DE_OPENS ("The
  bandit opens the door.", a door opening), DE_SHUTS, DE_SLAMS, DE_UNLOCKS and DE_LOCKS (a key in a lock), DE_BARS,
  DE_UNBARS, DE_STRAINS ("strains at the door", a door creaking), DE_BURSTS, DE_HOLDS, DE_BATTERS ("batters at the
  door", blows on a door), DE_BREAKS ("breaks the door down", a door crashing in): the UI's words, part 6's.
- **Keys:** each locked door of a lair's chunk has its key, two at most, its first denizen's own (DUNGEON.md's keys).

### Things taken *(2026-11-02: Phase 3C's one path; HOUSE.md's denizens taking things, for review)*

- **The minds** (dq0d.c's take_way, part 14, once in a hundred seconds at most, as it isn't fighting or digging):
  what it wants (TW_*), a folk denizen's (a beast takes nothing up: it hunts): a weapon, none to hand (its
  agear's AG_ARMED off: its own let fall and gone, none of its own); food (the catalogue's key, rations), hungry; coins of any kind and jewels, a robber
  (kinds.txt's ways r); an ally none (its errands its own).  Its intent the character's own, I_TAKE (a its wants), the world's to carry out, as it goes on
  with what it decided (its doing and its face kept: nothing else changes if there's nothing to take).
- **The world** (wtake.c, part 81): the first thing lying within its reach it wants (a weapon held in a hand, not a lot
  counted; food; pennies, jewels), by the take rule (DUNGEON.md's one path): taken up (two seconds), its own (the
  store's IW_DEN, filed at its lair's home), held; a weapon in hand as its own let fall is taken up again (the referee
  told, its agear's AG_ARMED), "The bandit snatches up its sword." (E_BEAT WB_PICKS).  Nothing at its own home (its
  lair's own, a robber's takings put down there).  None in its reach, the nearest it sees within four squares told its
  mind (the hub's dig_t, TW_SEEN | its offsets): idle, it steps toward it and asks again beside it.

### Things handled *(2026-11-04: Phase 3C's one path, the rest; HOUSE.md's denizens handling things, for review)*

- **Eaten** (its take's I_TAKE, TW_FOOD, wtake.c): hungry with food in hand, it eats it (a lot one less; five minutes, as the character's meal; "The soldier eats its rations."), its mind told (the hub's dig_t, TW_ATE; fed, and an I_TAKE of no wants clears it).
- **Handed over** (I_ROB FE_PASS, its mind's take_way: not hungry, a hungry fellow of its faction beside it): the food it holds, if any, into the fellow's hands if it has one free (the take rule's hands), two seconds; "The soldier hands its rations to its fellow."  The fellow eats it as its own next look comes.
- **Let fall** (I_ROB FE_DROP): one broken and fleeing lets go of what it holds that's no weapon nor light, no time, where it stands (a shaft's head takes it, as the character's), "The bandit drops its rations."; and one wanting a weapon, its hands full, puts down what's in them to take it up.
- **Thrown** (I_ROB FE_THROW, an ally's errand): the thing it fetched, no way nearer the character, and in the character's sight: thrown over by the character's own throw (the catalogue's reach, the bands, the referee's Throwing by its sheet), "The dwarf throws you its rope." (it lies at the character's feet, or by a band's end "it falls short").  A throw at the character as a blow has been one code since slice 4.7.
- **Seen**: told only if its square's in the character's sight (these, and the things it takes up).

### Ways, positions, bodies found *(2026-11-02: the minds' leftovers; HOUSE.md's, for review)*

- **Ways found** (dq0d.c's parts 17 and 18): every S_TOWARD step of the minds (step_for's: a hunter after its foe,
  one drawn on, an ally following, a hurt one home, one to its bed, its meal or its rounds, a thing seen) that finds
  no step nearer has a way found (a field over the squares about it and its mark, in a bank of the ways' own, each
  square's step toward the mark), and follows it a step at a time till it's there, the greedy step's dice as ever; a
  shut door on the way worked (door_way, wayj: for one about its day too).  The other agents' code gets it by calling
  step_for (k, lim, S_TOWARD) with refx, refy set (the builders': no entry of its own).
- **Positions:** a sleeper lies down at its bed (I_RISE's POS_PRONE, the world's wbody.c), up as it next acts (a
  step's or a blow's Rise as before, else I_RISE's POS_STANDING: wlimbs.c's den_legs); a sleeper struck at ignores the
  blow (rs.h's RS_ASLEEP: the book's Ignore).
- **A portcullis and a lock** (door_way, part 14; the world's wport.c by wwin.c and wdoor.c): one with hands raises a
  portcullis down in its way by its winch, or heaves it from the far side, then (hostile) bends its bars, then gives up;
  lets one fall against the character from its winch's side; a robber's kind picks a lock it has no key to before it
  forces it.  Told (E_DEN): DE_WINDS ("winds the portcullis's winch"), DE_HEAVES, DE_RAISES, DE_LOWERS, DE_BENDS,
  DE_BENT, DE_PICKING ("works at the lock"), DE_PICKS.
- **Bodies found on the records' rounds** (part 19's rfound, wander's): a record on watch that comes on a body of its
  faction's: the faction's attitude a step worse, its others about the body gathered to it, each less well disposed,
  a leader's loss known to them (D_LOST).

## A rope in place (2026-11-04: HOUSE.md's rope and grapples)

A denizen's mind climbs only with the character: an ally coming along, up or down a way between strata, by I_CLIMB, whatever way that was, a rope's as any; none goes up or down one on its own, none crosses a ledge by one (the region's ways keep to its steps), and none unties or cuts one, or takes it up: its kind's fixed where it stands, the take rule's.  Its grapple's clang, and a spike's driving, are E_NOISE, heard as work's noise is.

## Still to come

- **Their bodies' rest** (2026-10-31's leftovers, HOUSE.md's the denizens' bodies): a swim tiring a denizen, a denizen
  drowning (knocked senseless in water: none goes in deeper than it wades yet), a stream's current; their larders eaten
  from (the day's meals feed folk, the larder's stores not yet counted) and run out; one tending another's wounds; stings and envenomed creatures; a denizen's own poisons and diseases (a lair's
  sickness spreading among its folk, by the clock), one blundering into bad air choking or dying of it, the explosion's harm; an ally's
  hunger (fed by the character's gifts now) leading it off to eat.

What the plans bring later, by the slice or phase that brings it:

- **History and themes** (Phase 3D): a region's history generated first (themegen), its eras, peoples and goal;
  factions that fit the region and the history, from the bestiary (built: the denizens placed as a theme file's
  inhabitants say, by popgen, with their relations, numbers, leaders and lairs); four goal kinds (an artifact found,
  evil cleared, a prisoner rescued, a way through); the theme checker.
  The theme format completed (Phase 7): factions and tongues, the bestiary's kinds and numbers, the pieces' keepers
  (a guardian, a faction's hoard), the strata's ages and sizes, the things lying about by theme.
- **The command interpreter** (Phase 3C, begun 2026-11-02: the doors and things taken, above; DUNGEON.md's one path):
  left (portcullises and a lock picked built 2026-11-02, above), windows, the food it takes eaten, things put down,
  given and thrown.
- **Daily life** (slice 4.5, built 2026-10-31: above): left (a patrol noticing a door left open: built
  2026-11-02, the doors' above; the records' patrols finding bodies, ways found, a sleeper lying down and its
  defence, built 2026-11-02: above), routes kept between a faction's lairs and its gates for the records away (they
  move coarsely, no way wanted yet). (The character telling the hour, "sleep until
  dawn": built 2026-10-31, DUNGEON.md's the time of day believed; the denizens' routines learnt as its clues still to
  come.)
- **Body position and moving quietly** (slice 4.6, built for the character and a hunter's stalk, 2026-10-29): every
  actor's position and gait (the denizens' but prone still to come), their noises by the layer to one another (an
  actor's own still heard as the crow flies).
- **Fights complete** (slice 4.7): one combat path, missiles (a bow through an arrow slit), allies fighting beside the
  character, factions fighting each other, morale from the layers (leaders seen, darkness; the field, the bonds and a
  fall heard by its din since 2026-10-30).  Built 2026-10-30 (HOUSE.md's missiles): the denizens throwing (a taburi,
  a shorkana, a spear or a dagger in hand, another weapon kept), a weapon put up for a bow and drawn again for melee,
  a miss's stray striking one beside its mark (an actor struck by another's shot: the one blow between two actors the
  referees take, its mind's dismay and death as any blow's); left: a rock picked up, the denizens' positions but
  prone (a shooter crouched behind cover: a cover map wanted; HOUSE.md's ways, positions).
- **Fetching and influence** (slice 4.8, built 2026-10-30: fetching, gifts and bribes, reputation, D10, a follower's
  distance, above): left,
  a gift to one that isn't a person (an altar), a faction's regard by a freed prisoner, a rescue or a piece of the
  puzzle, other errands (fetching built, doors built 2026-11-02: a lock picked, a door forced or barred for the
  character, a thing put down or given to another); the market's left (HOUSE.md's: change, crowns, farthings over a penny (a price under one is in farthings, 2026-11-03), coins
  by mint, a merchant kind).  ("give the bandit 5 pennies", entertaining and bargaining built 2026-11-02.)
- **Tunnellers and builders** (slice 4.11, built 2026-11-01 and 2026-11-02: tunnellers, above): left, builders
  shoring a passage, the materials as things, the spoil as a thing, harm from falling rock on a
  denizen, a mine past its home's chunk.
- **Psionic and magical denizens** (slices 5.4, 5.7): kinds with talents, shielded minds, casters, the undead.

Designed, but in no slice of the plans yet (DECISIONS.md has the user's words for most):

- **The denizens exploring**: a denizen that goes where nobody has been has the chunks made for it as the character
  would, and what it disturbs there (another faction's lair, a sleeping beast, a guarded door) is an event like any
  other, the disturbed acting against it and its own faction answering in turn; a lair cleared moved into by
  something else, as the theme's rules say.
- **Breaking** a wall or bringing a ceiling down, on purpose or by mishap, the denizens' as the character's.
- **More of the attitudes**: a **devoted** one past allied (following the character into anything); **entertain**
  and **bargain** beside persuading, deceiving and threatening; an attitude moved by the character's strength as the
  denizen sees it (rs.h's power, 0-100: the strong feared, the weak despised or pitied), by a rescue, or by a piece of
  the puzzle shown or taken; limits a guard's duty or a hunter's hunger sets on words.

## Hiding *(2026-11-04: A12; HOUSE.md's Hiding oneself)*

The character hidden, a denizen's senses answer SN_LOOK for what they'd have seen (dq0p/sense.c), and its mind tests the look (dq0d's part 20, hid_mind's HM_LOOK:
the hider's Stealth at its cover's steps and how near the looker is, once a nearness, the hub's hlook; a marginal failure its Awareness); found, it posts I_RISE
with POS_HIDE | HD_FOUND (the world's part 94 ends the hiding and tells it).  Heard, it's drawn to the place; smelt, it's known.
A robber (ways r) hears the character coming, unseen: it lies in wait (HM_AMBUSH: I_RISE POS_HIDE | HD_IN, the world's to say if there's cover; the actor's state says
how well, ST_HID), held by HM_LURK till the character's beside it, it's spotted, two minutes pass, or the character lies down to rest; out, it's DO_WATCH (aware: it comes on, not
hiding again at its next turn).  Its blow from hiding is the book's Ignore (the world's blow, RS_ASLEEP).  The character at rest (2026-11-06: HOUSE.md's those that want it, as it
rests): no robber lies in wait for it; one beside it, unnoticed, robs it as it lies (HM_FILCH: its Stealth for the book's Legerdemain, the character's Awareness, half
asleep, the referee's; I_ROB's x[3] RB_PURSE, | RB_CAUGHT the better: the world takes only its coins, or nothing and stops its rest; E_TASK TE_ROBBED, the how in w1's
high byte, RB_ASLEEP the world's); and any with a mind coming at it stalks it (its Stealth tested as it begins, as a hunter by smell).
