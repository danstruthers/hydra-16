/*
** items.h - Dingus Quest Zero's things (DUNGEON.md: items, the dungeon's layer of things): a catalogue of kinds (what
** a thing is: its name, its weight and bulk, a container's room, a belt's slots, a light's reach, a tool's key for
** the referee), and the items themselves, each a record of what it is and where: on a square of the dungeon, an
** actor's (carried, worn, held), or inside another item.  Both in the hub's banks (after the dungeon's), the world's
** alone (hub.h's who writes what: games/dq0w/things.c, its item store): the maker lists a chunk's ordinary things as
** it first makes it (struct stock), the world puts them down, and a denizen's remains as it dies; the others
** read them (the senses, what the character perceives; the UI, a thing's record seen) and ask the world (ireq).
*/

#ifndef _ITEMS_H
#define _ITEMS_H

/* What a thing's made of: its resistance to each kind of harm (0 none ... 9 all but proof: the referee's impact, not a
** difficulty), and its toughness (the durability a quarter pound of it gives, at middling quality) */
enum { MT_NONE, MT_WOOD, MT_IRON, MT_STEEL, MT_BRONZE, MT_LEATHER, MT_CLOTH, MT_BONE, MT_CLAY, MT_STONE, MT_GLASS,
    MT_SILVER, MT_OTHER, MT_WAX, MT_TALLOW, MT_GOLD, MT_LINEN, MT_WOOL, MT_SILK, NMATS };   /* (Beeswax and tallow: a
                                                **   candle's, slice 4.1's; gold, the valuables', 2026-10-27; linen,
                                                **   wool and silk the cloths, MT_CLOTH hemp and sacking (rope, a sack,
                                                **   paper): the bandages', 2026-11-10) */
#define MAT_TOUGH       { 1, 3, 6, 8, 5, 3, 1, 2, 1, 8, 1, 4, 1, 1, 1, 3, 1, 1, 1 }
#define MT_TEXTILE(m)   ((m) == MT_CLOTH || (m) >= MT_LINEN)    /* (Cloth: torn up for bandages, washed, soiled) */
#define CL_WORN         64                      /* (A textile's cleanliness, its wear: under 32 clean (new, bought),
                                                **   32-127 worn, 128-254 soiled, 255 bloody (a dressing taken off);
                                                **   each band's own, as the bandages' lots have it, these: HOUSE.md's
                                                **   bandages, 2026-11-10) */
#define CL_SOILED       192
#define CL_BLOODY       255
#define CL_SUIT(m)      ((unsigned char) "\0\0\0\0\0\0\3\0\0\0\0\0\0\0\0\0\11\5\7"[(m) < NMATS ? (m) : 0])   /* (A
                                                **   cloth's suitability for bandages, 0-9: linen 9, silk 7, wool 5,
                                                **   hemp and sacking 3, the rest none) */
#define CL_GRADE(m, w)  (CL_SUIT (m) * ((w) < 32 ? 10 : (w) < 128 ? 7 : (w) < CL_BLOODY ? 3 : 0) / 10)   /* (A bandage's
                                                **   grade, 0-9, the referee's tool digit: its suitability by its
                                                **   cleanliness, clean the whole, worn 0.7, soiled 0.3, bloody none) */
enum { DM_BLUNT, DM_EDGE, DM_POINT, DM_FIRE, DM_COLD, DM_ACID, NDMG };  /* Kinds of harm (the referee's, by aspect) */
struct material {
    char            name[8];
    unsigned char   resist[NDMG];
    unsigned char   tough;
};

/* A kind of thing (the catalogue's: a stand-in for the theme's data), in rs.h's units */
#define NKINDS          206                     /* (In a bank of their own, the hub's KIND_BANK: 206 x 37 bytes, their
                                                **   words after them, the outfits' list at its top, outfit.h's: room
                                                **   for no more; 2026-11-03, 150 of them used.  A kind's number a whole
                                                **   byte everywhere (the striker's rs.h's SK_OF, a long task's what's top
                                                **   bit the UI's what_hi, an actor's arm, a light's and a pack's
                                                **   E_TASK): 252 at most by SK_OF, 255 by the records' byte) */
struct kind {
    char            name[14];                   /* "torch", "backpack" ... */
    unsigned char   flags;                      /* K_* */
    unsigned char   weight;                     /* Its weight: quarter pounds (255, near 64 pounds, at most) */
    unsigned char   bulk;                       /* Its size: pints */
    unsigned char   cap_bulk;                   /* A container's (a surface's): the size it holds, pints, */
    unsigned        cap_weight;                 /*   and the weight it bears, quarter pounds */
    unsigned char   slots;                      /* A belt's: things that hang from it; a carrier's (a container
                                                **   that isn't a belt) and a weapon's or a missile's, its family
                                                **   (FM_*: a scabbard keeps a sword, a quiver arrows, and nothing
                                                **   else; 0, anything: a pouch, a sack) */
    unsigned char   light;                      /* A light's reach, lit: squares */
    unsigned char   seen;                       /* How far off it's made out, past a speck: squares (1 a key, 4 a
                                                **   sword, 7 a chest; 15 at most) */
    char            tool[8];                    /* Its key for the referee's tests ("pick", "picks"), or "" */
    unsigned char   mat;                        /* What it's mostly made of, as a rule (MT_*: one may differ) */
    unsigned char   craft;                      /* The craft that knows it (rs.h's AP_*: its appraiser's) */
    unsigned        value;                      /* Its worth, a sound one, new: in farthings (four to the penny,
                                                **   HarnWorld 23: 2026-10-28) */
    unsigned char   keeps;                      /* A container's: the forms it keeps in (KF_*: a basket not sand nor
                                                **   water, a sack not water); KF_ON: a surface, things lie on it;
                                                **   what closes it (KF_LID, KF_TIE, KF_STOPPER; none, it's open) */
    unsigned char   form;                       /* Its own form (KF_*; 0: KF_SOLID, a thing whole); KF_COUNT, a lot
                                                **   counted (its qty how many: rations, pennies, arrows) */
};
#define K_CONTAINER     0x01                    /* Holds things inside it */
#define K_BELT          0x02                    /* Things hang from it, each in a slot */
#define K_LIGHT         0x04                    /* Can be lit */
#define K_WEAR          0x08                    /* Worn */
#define K_HAND          0x10                    /* Held in a hand (a tool, a weapon, a light) */
#define K_HANG          0x20                    /* Hangs from a belt (a pouch, a sheath, a quiver) */
#define K_PLURAL        0x40                    /* Its name's a plural ("bones", "rations") */
#define K_TWO           0x80                    /* Held in both hands (a pick, a shovel) */
#define KF_SOLID        0x01                    /* Forms: a thing whole; */
#define KF_SMALL        0x02                    /*   small things, grains (coins, sand: through a basket's weave); */
#define KF_LIQUID       0x04                    /*   a liquid; */
#define KF_GAS          0x08                    /*   a gas */
#define KF_ON           0x10                    /* (A kind's keeps: a surface, a table's, a chair's) */
#define KF_FIXED        0x80                    /* (And fixed where it stands, never taken up: a theme's altar) */
#define KF_LID          0x20                    /* (A kind's keeps: what closes it, the user's, 2026-10-21: a lid, a
                                                **   chest's, a pot's, a backpack's flap; */
#define KF_TIE          0x40                    /*   a tie, a sack's, a pouch's; */
#define KF_STOPPER      0x60                    /*   a stopper, a waterskin's, a flask's; none, a basket, a quiver) */
#define KF_CLOSES       0x60
#define KF_FORMS        0x0F                    /* (A kind's form's own: KF_SOLID ... alone) */
#define KF_COUNT        0x40                    /* (A kind's form: a lot of them counted, its qty how many, split and
                                                **   joined again as they're moved: rations, pennies, arrows) */
#define KF_LONG         0x80                    /* (A kind's form: long and sturdy, a haft, a pole, a staff: it serves
                                                **   as a crutch, held: slice 4.1b's) */
#define KF_BACK         0x20                    /* (A kind's form: worn on the back, a backpack: taken off to reach
                                                **   into, and put on again after, HOUSE.md's reach, 2026-10-26; any
                                                **   other worn thing is open to the hand: a quiver, a bandolier) */
#define KF_TENS         0x10                    /* (A kind's form: a lot whose weight and bulk are by the ten, the
                                                **   missiles', a tenth of a pound each: arrows, bolts, sling stones,
                                                **   the outfits', 2026-10-27; with KF_SMALL, coins, its weight by the
                                                **   64, in drams: a silver penny a dram, a gold crown an ounce,
                                                **   Treasure 2's, 2026-10-28) */
#define LOT_WT(f, w)    ((f) & KF_SMALL ? ((w) + 32) >> 6 : ((w) + 9) / 10)    /* (A lot's weight by the ten, w its
                                                **   kind's times its count, form f: quarter pounds) */
enum { FM_NONE, FM_SWORD, FM_KNIFE, FM_ARROW, FM_BOLT, FM_SHOT, FM_THROWN };    /* A carrier's family and its things'
                                                **   (a kind's slots, not a belt's: a scabbard's swords, a sheath's
                                                **   knives and daggers, a quiver's arrows, a bolt case's bolts, a
                                                **   pouch of sling stones, a bandolier's throwing knives) */

/* A holder's compartments (COMMANDS-CRITIQUE.md's §4.9, step 6b, 2026-11-15): every place a thing is put in another, on
** it, or hung from it is one of that holder's compartments, a row of the catalogue's table (dq0w/kinds.c's comps, at
** the start of the catalogue's bank, CAT_BANK: the world's to read), a kind's rows together, compartment 0 first: what
** it is to a thing put there (in, on, hung from), the forms it keeps and what closes it, its room, the weight it bears,
** the family it keeps, its own name ("lid": a chest's top, on it).  Compartment 0's is its kind's record's own (keeps,
** cap_bulk, cap_weight, slots: dq0w/make.js holds them the same); a kind with no rows (a theme's) has its record's alone.
** A thing in another: its record's y IC_MARK | its compartment's prep << 4 | its number (1 on); any other y (an old
** save's, the stock's, the outfits') compartment 0.  Each compartment's closed bit in its holder's shut (IS_SHUT_C):
** compartment 0's IS_CLOSED, its lock its own (IS_LOCK ...); 1 to 3, 0x20, 0x40, 0x80, no lock of their own yet */
struct comp {
    unsigned char   kind;                       /* Its holder's kind (KI_*; 0, the table's end) */
    unsigned char   prep;                       /* What it is to a thing put there: CP_IN, CP_ON, CP_HUNG */
    unsigned char   keeps;                      /* The forms it keeps, what closes it (a kind's keeps': KF_SOLID ...,
                                                **   KF_LID, KF_TIE, KF_STOPPER; not KF_ON, KF_FIXED) */
    unsigned char   bulk;                       /* Its room, pints */
    unsigned        weight;                     /* The weight it bears, quarter pounds */
    unsigned char   fam;                        /* The family it keeps (FM_*: a scabbard's swords; 0 anything); a
                                                **   belt's, CP_HUNG, its slots */
    unsigned char   noun;                       /* Its own name (CN_*: "the lid"; 0 its holder's) */
};
enum { CP_IN, CP_ON, CP_HUNG };
enum { CN_NONE, CN_LID, CN_TOP, CN_DRAWER, CN_POCKET, CN_BOTTOM, CN_SECRET, NCN };   /* (Its own name: dq0w/kinds.c's
                                                **   cnouns, "lid", "top", "drawer", "side pocket", "false bottom",
                                                **   "secret drawer": the one name match's, a thing's, things.c's pick) */
#define CN_LEN          16                      /* (At most 15 letters: a name's room, xn's and yn's) */
#define CN_MASK         0x0F                    /* (A row's noun's own name, CN_*: its high bits CC_*) */
#define CC_INNER        0x20                    /* (Reached through its holder's first: a false bottom, closed as that
                                                **   is, opened only with it open) */
#define CC_LOCK         0x40                    /* (It has a lock of its own: a drawer's, its holder's key fitting it) */
#define CC_HIDDEN       0x80                    /* (Hidden till it's found: a false bottom, a secret drawer, unseen and
                                                **   unnamed, a search's to find, the referee's test) */
/* Each compartment past the first's own state (the user's, 2026-11-16): a holder's record's fuel (a light's and a
** fuel's alone else), four bits a compartment, 1 to 3: locked, its lock burst, found (a hidden one), none (a hidden one
** this one hasn't: decided as it's made its own, things.c's make_own) */
#define CS_LOCKED       1
#define CS_BURST        2
#define CS_FOUND        4
#define CS_NONE         8
#define CS_AT(c, b)     ((unsigned) (b) << ((c) - 1) * 4)
#define CS_UNSEEN(n, f, c)  (((n) & CC_HIDDEN) && ((f) >> ((c) - 1) * 4 & (CS_FOUND | CS_NONE)) != CS_FOUND)   /* (Compartment
                                                **   c, its row's noun n, its holder's fuel f: hidden, not found, or none) */
#define NCOMP           4                       /* (A kind's compartments at most: shut's bits) */
#define IC_MARK         0xFF00u                 /* (A thing in another's y: its compartment given) */
#define IC_OF(y)        ((unsigned char) ((y) >= IC_MARK ? (y) & 0x0F : 0))     /* (Its compartment, unchecked) */
#define IC_PREP(y)      ((unsigned char) ((y) >> 4 & 3))   /* (Its prep, where IC_OF's given) */
#define IS_SHUT_C(c)    ((unsigned char) ((c) ? 0x10 << (c) : IS_CLOSED))   /* (Compartment c's closed bit) */
#define LID_BULK(b)     ((b) / 4)               /* (A lid's top's room, its holder's size b: a quarter of it, its
                                                **   footprint's; and the weight it bears, ten quarter pounds a pint of
                                                **   that: the user's, 2026-11-16, "a lid's top holds by its chest's
                                                **   size"; dq0w/make.js holds each lid's row to it) */
#define LID_WEIGHT(b)   ((b) / 4 * 10)
/* A carcass (KI_BODY: a denizen dead, the world's den_died; the user's, 2026-12-03 and 2026-12-04: WORLD-MODEL.md's B9, one19b's):
** its meat's meals left in its fuel (a kill's by its size as it died, MEALS_OF's), eaten where it lies; when it died in its
** size and thick (the clock's high word, 65536 tenths, near enough 1.8 hours), rotten after ROT_U of them where it lies on
** the top stratum, ROT_DEEP more for each stratum below ("Meat rots in three days (longer where it's cooler or deeper)":
** deeper is cooler, below ground; the world keeps no other warmth: the house's figures, tunable) */
#define BODY_DIED(p)    ((p)->size | (unsigned) (p)->thick << 8)
#define ROT_U           40                      /* (Three days) */
#define ROT_DEEP        13                      /* (A day) */
#define ROT_OF(p)       ((unsigned char) (ROT_U + ROT_DEEP * (p)->sn))   /* (Its rot's time where it lies) */

/* The catalogue's kinds, by number (things.c's order: the maker puts them down by these) */
enum { KI_NONE, KI_TORCH, KI_BACKPACK, KI_BELT, KI_POUCH, KI_DAGGER, KI_WATERSKIN, KI_RATIONS, KI_TINDERBOX, KI_PICK,
    KI_SHOVEL, KI_LOCKPICKS, KI_CHISEL, KI_ROPE, KI_BONES, KI_PENNIES, KI_KEY, KI_CANDLE, KI_LANTERN, KI_SACK, KI_CHEST,
    KI_SKULL, KI_BROKEN_SWORD, KI_CLOAK, KI_POTSHERDS, KI_SWORD, KI_BASKET, KI_SAND, KI_TABLE, KI_CHAIR, KI_QUIVER,
    KI_ARROWS, KI_BAR, KI_PANE, KI_BARS, KI_SHARDS,  /* (A door's bar, a window's pane and its bars: a portal's parts,
                                                **   IW_PORTAL; a pane broken, its shards) */
    KI_BODY,                                    /* (A denizen dead: the denizens' task's) */
    KI_LEATHER_CAP, KI_LEATHER_TUNIC, KI_GAMBESON, KI_RING_BYRNIE, KI_MAIL_HAUBERK, KI_GAUNTLETS, KI_BOOTS,  /* Armour (its
                                                **   key the referee's piece) */
    KI_HELM, KI_SANDALS, KI_SHOES, KI_HOBNAIL, /* (A helm; footwear: its soles the referee's, against a kick) */
    KI_MACE, KI_SPEAR, KI_SHIELD,               /* Weapons (the referee's by their keys) */
    KI_POT, KI_STRAW, KI_STUBS, KI_WELL,        /* What a room's use left (dq0m/uses.c): a kitchen's pot, a barracks'
                                                **   straw, a chapel's candle stubs; a well, fixed */
    KI_OIL, KI_PITCH,                           /* A light's fuel (slice 4.1's): a flask of oil (a lantern's, a
                                                **   torch's), a pot of pitch (a torch's) */
    KI_SCONCE,                                  /* A room's sconce, on its wall (slice 4.1's: the maker's, fixed): a
                                                **   torch in it, lit and tended where the room's kept, else cold */
    KI_AXE,                                     /* A hand axe (a kobold lord's, let fall: slice 4.1b's) */
    KI_PAPER, KI_PARCHMENT, KI_CHARCOAL, KI_PENCIL, KI_QUILL, KI_INK, KI_MAP,  /* The things to draw a map with, and
                                                **   the map (slice 4.2's: by their keys, things.c's chart_now) */
    KI_CHALK,                                   /* (Another point that draws, used up soon: HOUSE.md's things used up,
                                                **   2026-10-26) */
    KI_SCABBARD, KI_SHEATH, KI_BANDOLIER, KI_BOLT_CASE, KI_STONES, KI_BOLTS, KI_WATER,     /* The outfits' (2026-10-27):
                                                **   the carriers and missiles, */
    KI_KNIFE, KI_TABURI, KI_SHORTSWORD, KI_FALCHION, KI_LONGKNIFE, KI_BASTARD, KI_CLUB, KI_STAFF, KI_HATCHET,
    KI_SHORKANA, KI_BATTLEAXE, KI_POLEAXE, KI_SLING, KI_SHORTBOW, KI_LONGBOW, KI_HARTBOW, KI_CROSSBOW, KI_SICKLE,
    KI_NET, KI_WHIP, KI_WARHAMMER,              /*   the weapons, */
    KI_BUCKLER, KI_KSHIELD, KI_KITE, KI_TOWER,  /*   the shields, */
    KI_CLOTHES, KI_ROBE, KI_LVEST, KI_KHELM, KI_MCOWL, KI_MBYRNIE, KI_SBYRNIE, KI_GHELM, KI_MLEGS, KI_SURCOAT,
    KI_JERKIN, KI_SHROUD, KI_MASK,              /*   armour and clothes, */
    KI_CROWBAR, KI_BANDAGES, KI_LETTER, KI_RING, KI_GRAPPLE, KI_HAMMER, KI_HERBS, KI_VIAL,   /*   tools and
                                                **   belongings */
    KI_OWN_END,                                 /* (The theme's eight next: theme.h's KI_THEME, 120) */
    KI_HIGH = 128,                              /* (The kinds past the theme's, from 128) */
    KI_FURS = KI_HIGH, KI_BLANKET, KI_CASK,     /* The denizens' belongings (2026-10-27: a bed's, a store's) */
    KI_CROWNS, KI_BROOCH, KI_NECKLACE, KI_PENDANT, KI_GOBLET, KI_GEM, KI_TALISMAN, KI_DICE,  /*   and valuables (a
                                                **   jewel's or a plate's worth its kind's for silver: HOUSE.md's worth
                                                **   by material) */
    KI_FARTHINGS,                               /* (A silver penny cut in four, HarnWorld 23's: the user's, 2026-10-28,
                                                **   "Please keep farthings as they might be useful for denizens") */
    KI_MANKAR, KI_MANG,                         /* The Gargun's weapons (Combat 3's (G): Phase 4's peoples, 2026-10-29;
                                                **   past the theme's, the own kinds' room full: struck with as the
                                                **   best held, never named as the striker) */
    KI_WHETSTONE,                               /* (A blade's edge renewed: HOUSE.md's every use of a tool, 2026-11-02) */
    KI_ANTIDOTE, KI_REMEDY,                     /* (The remedies, 2026-11-02: an antidote, a theriac against poisons
                                                **   and venoms; a remedy, a physician's draught against a disease;
                                                **   drunk, their keys the things' IO_USE's: HOUSE.md's remedies) */
    KI_WRECK,                                   /* (A weapon broken, its pieces useless: HOUSE.md's, the book's Weapon Damage, 2026-11-03) */
    KI_STONE_CHISEL, KI_WOOD_CHISEL, KI_MATTOCK, KI_SPADE,  /* (Tools, 2026-11-03: a stone chisel as a chisel is, a wood
                                                **   chisel no use on stone, a mattock and a spade for earth: HOUSE.md's
                                                **   digging) */
    KI_SPIKE, KI_DRIVEN, KI_MOOR, KI_POST, KI_TIED, KI_HUNG,  /* (Rope and grapples, 2026-11-04, the user's A16: HOUSE.md's: an
                                                **   iron spike, the same driven in for good; a ring in the wall, a
                                                **   post, fixed where they stand, a rope's to tie to; a rope in place,
                                                **   its top's and its foot's: dq0w/wrope.c) */
    KI_WRITING, KI_COPY,                        /* A writing carried out of its dungeon (a theme's kind with a read rule:
                                                **   the next theme's numbers are other things') and a copy of one (a sheet
                                                **   written on): their clue by their fuel (life.h's CLUE_*: the plan for
                                                **   the game between dungeons, its steps 9 and 10) */
    KI_SCARF, KI_EARRINGS, KI_SHEET, KI_TOWEL,  /* (Worn places, the user's, 2026-11-10: a scarf, earrings, worn where
                                                **   they're put; a linen sheet, a folk bed's; a towel) */
    KI_DESK, KI_CABINET, KI_CASE, KI_SHELVES,   /* (Furniture, its compartments the catalogue's comps: the maker's placers
                                                **   put it in rooms whose use fits, the user's, 2026-11-16) */
    KI_LAMP_OIL,                                /* (Lamp oil, a liquid of its own, poured and carried in any vessel as
                                                **   water is: the user's H14, 2026-11-19; its record's fuel the minutes
                                                **   of burning it holds, its qty the pints, OIL_PINT a pint) */
    KI_COUNT };
#define OIL_PINT        360                     /* (A pint of lamp oil, a lantern's fill: six hours, in minutes, kinds.c's
                                                **   burns) */
/* The places on the body a thing's worn at (the engine's own, 2026-11-12: ENGINE-CRITIQUE.md's section 8; HarnMaster's
** harn.h locations till then, the same numbers, so a save's places read as they were): the head (the ears a pair),
** the face, the neck, a shoulder, an upper arm, an elbow, a wrist (the forearm), a hand, the breast, the waist, the
** groin, a hip, a thigh, a knee, a calf, a foot.  PB_SIDED: a limb's, the shoulder to the hand and the hip to the foot,
** a left and a right.  What a place is to a ruleset (a strike location, what armour covers) is its referee's mapping
** (dq0harn.c's: HarnMaster's locations in the same order) */
enum { PB_HEAD, PB_FACE, PB_NECK, PB_SHOULDER, PB_UPPERARM, PB_ELBOW, PB_WRIST, PB_HAND, PB_BREAST, PB_WAIST, PB_GROIN,
    PB_HIP, PB_THIGH, PB_KNEE, PB_CALF, PB_FOOT, NPB };
#define PB_SIDED(l)     (((l) >= PB_SHOULDER && (l) <= PB_HAND) || (l) >= PB_HIP)
/* Where a thing's worn (the user's, 2026-11-10: "should keep track of where worn"; HOUSE.md's worn places): a worn
** thing's sn, of a kind worn in more than one place (kinds.c's wplaces: rings, jewelry, a scarf), its place on the body
** (PB_HEAD ... PB_FOOT), WP_RIGHT its right side, WP_PAIR one of each side (earrings); WP_NONE a thing worn the one way
** (clothes, a pack: one of a kind) */
#define WP_LOC          0x0F
#define WP_AT           0x10                    /* (Its place given: a worn thing's sn without it, 0x20 clear, has none yet,
                                                **   its kind's own: an outfit's, its sn 0) */
#define WP_PAIR         0x40
#define WP_RIGHT        0x80
#define WP_NONE         0xFF
#define WP_KIT          0x80                    /* (kit.dat's: a worn thing's place in its ofit's in, WP_KIT | its loc
                                                **   | WP_PAIR, 0x20 its right side: never a container's entry, NOFIT
                                                **   at most) */
struct wplace {                                 /* (kinds.c's wplaces: a kind worn in more than one place) */
    unsigned char   kind, dflt;                 /* Its kind; its place unsaid (WP_*: a place, PB_*; WP_PAIR) */
    unsigned        allow;                      /* The places it may be worn at (1 << PB_*) */
};
#define NWPLACES        7
#define ROPE_FEET       50                      /* (A coil's length: the house's) */
#define IO_ROPE         0x20                    /* (IO_HIDE's to: a rope's work, RP_* in its low bits: wrope.c's) */
#define RP_OP           0x03
enum { RP_TIE, RP_UNTIE, RP_THROW };
enum { RK_SHAFT = 1, RK_LEDGE, RK_PIT, RK_SKY };    /* (A rope in place's fuel, the low four bits: what it goes down) */
#define RK_HOW          0x0F
#define RK_SLIP         0x80                    /* (Its grapple's to give as a climber's weight comes on it) */
#define RA_LOOK         0x4000                  /* (The rope stub's: wrope.c's s_rope) */
#define RA_LOOSE        0x8000
#define RA_JOIN         0x4000                  /* (rope3's: wrope3.c's s_rope3) */
#define RA_GONE         0x8000
#define RA_SCAN         0x2000
#define RA_HANG         0x1000

#define GODS_AT         ((const char*) (CATALOGUE + NKINDS - 2) + 1)    /* (The world's deities' names, 0-ended, spaces between,
                                                **   in the last two kinds' records, none (a first 0, their empty name):
                                                **   dq0w/make.js's, for the UI's words for the parser, 2026-11-04) */
#define KIND_WORDS      ((const char*) (CATALOGUE + NKINDS))     /* (In the kinds' bank after them: the words of
                                                **   their names, each once, a space after each, a 0 after all: the
                                                **   build's, dq0w/make.js's, for the command parser) */

/* An item */
#define NITEMS          (ITEM_BANKS * (0x2000 / sizeof (struct item)))
#define WV_LIGHT        1                       /* (A weapon's version, its item's size: light, a quarter lighter; */
#define WV_HEAVY        2                       /*   heavy, a quarter heavier; 0 average: the book's custom weapons,
                                                **   Combat 3; D13's, slice 4.4's) */
struct item {
    unsigned char   kind;                       /* 0: a free record; else the catalogue's (1 on) */
    unsigned char   flags;                      /* I_* */
    unsigned char   where;                      /* IW_* */
    unsigned char   sn;                         /* (On a square: its stratum; held, the hand it's in: IH_*) */
    unsigned        x, y;                       /* On a square: it; an actor's: x the actor (0 the character); in
                                                **   an item: x that item's number */
    unsigned char   qty;
    unsigned char   owner;                      /* Whose it is (0: nobody's; a faction's, an actor's) */
    unsigned char   wear;                       /* Its wear, 0 new ... 255 (a blade dug with, dulled) */
    unsigned char   hide;                       /* Concealed on purpose (I_HIDDEN): how hard to find, the steps worse
                                                **   a search for it goes (rs.h's: the method's and the concealer's
                                                **   skill's; 0 a floor's dust and corners only); a sconce's (never
                                                **   hidden): its room's light as the world last made it (SC_LIT; and
                                                **   SC_NOW, a pass's mark: a light in it lit), DUNGEON.md's light kept */
    /* Its own (no two alike: the world's, as it first comes to it, a look's; id 0 till then) */
    unsigned        id;                         /* Its number, never another's (record 0's x the last given) */
    unsigned char   quality;                    /* How well it's made: 0 crude ... 9 a master's */
    unsigned char   mat;                        /* What it's made of (MT_*: its resistances) */
    unsigned        dur, dur_max;               /* Its durability: the harm it can take before it breaks, what's
                                                **   left (its most by its quality, its material, its weight) */
    unsigned char   size;                       /* Its measure, where it matters (a portal's part's: its portal's
                                                **   opening, world.h's: feet, its width the low four bits; or 0; a
                                                **   weapon's version, WV_*) */
    unsigned char   thick;                      /*   and its thickness, in eighths of an inch (or 0) */
    unsigned        fuel;                       /* A light's burning left, minutes (0: burnt out; or not its own yet,
                                                **   its life decided as it's made its own), the world's as it burns
                                                **   (DUNGEON.md: light; HOUSE.md's burning); a fuel's (a flask of
                                                **   oil, a pot of pitch), what's in it, in the same minutes */
    unsigned char   shut;                       /* A thing that closes (its kind's KF_CLOSES): closed, locked (IS_*:
                                                **   decided as it's made its own, found closed, a chest locked
                                                **   sometimes; the kit's open, but what's stoppered) */
};
#define OW_HOARD        0x80                    /* (An owner: a faction's hoard, | the faction, kinds' stand-in's: a
                                                **   robber's takings put in it; else a lair's things the faction's
                                                **   number; a denizen's own, IW_DEN, its did's low byte) */
#define SC_LIT          0x01                    /* (A sconce's hide: its room lit by it, as the world last made it; */
#define SC_NOW          0x02                    /*   a light in it lit now, the world's pass's mark) */
#define IS_CLOSED       0x01                    /* Closed (its lid down, its tie tied, its stopper in): nothing put in
                                                **   or taken out, nothing in it seen */
#define IS_LOCKED       0x02                    /* Locked (picked, or forced: P_PICKLOCK, P_FORCE) */
#define IS_SPENT        0x10                    /* (A fire-maker found empty: it knows, refused at once from now on) */
#define IS_LOCK         0x04                    /* It has a lock (a chest's: its lid's) */
#define IS_NOCKED       0x08                    /* (A launcher's: loaded, its missile set to it, an arrow nocked, a
                                                **   crossbow spanned and its bolt in it: slice 4.7's) */
#define IS_BURST        0x08                    /* Its lock forced, burst: it won't lock again */
#define I_LIT           0x01                    /* A light, lit */
#define I_HELD          0x02                    /* In a hand (its sn which: IH_*) */
#define I_WORN          0x04                    /* Worn (a belt, a pack, armour) */
#define I_HIDDEN        0x08                    /* Hidden (found by searching) */
#define I_MAGIC         0x10                    /*   by magic (found only by magical means) */
#define I_LOOT          I_MAGIC                 /* (On a thing not hidden, a denizen's own: a robber's takings, carried
                                                **   on its body till its lair (the user's C10, 2026-11-23: FE_STASH),
                                                **   cleared as it's put down, or taken from it, or it dies) */
#define I_KNOWN         0x20                    /* Known to the character (seen, or found) */
#define I_NAMED         0x40                    /* Named by the character (the UI's names: hub.h's struct tname, by
                                                **   its id; marked in what's carried, worded: "#id a sword") */
#define I_TENDED        0x80                    /* A light its keepers tend (a kept room's sconce's torch: the keepers'
                                                **   to set, slice 4.1's): it never burns down while it's tended;
                                                **   moved by the item store (taken up, put down, handled) it's tended
                                                **   no longer, and burns as any light does */
#define IH_LEFT         0x01                    /* (A held thing's hand, its sn: the character's left, slice 4.1b's; */
#define IH_RIGHT        0x02                    /*   its right; */
#define IH_BOTH         0x03                    /*   both, a two-handed thing or one held so; rs.h's DH_* the same) */
#define IH_OTHER        0x04                    /* (IO_HOLD's to: its other hand, not the one it's in, or the off hand) */
enum { IW_SQUARE, IW_ACTOR, IW_ITEM,
    IW_PORTAL,                                  /* A portal's part (a door's bar, a window's pane or bars: the maker's,
                                                **   as it stocks a chunk), in it: sn, x, y its square (a bar's, the
                                                **   square on its bar's side), seen and judged as a thing lying there
                                                **   is, not taken up (IR_FIXED) but lifted out (the maker's) */
    IW_DEN };                                   /* A denizen's own (the outfits' gear, 2026-10-27: worn, held, hung
                                                **   from its belt; what's in them IW_ITEM's), made as its lair's
                                                **   placed (I_KIT's): sn, x, y its lair's home square (filed with
                                                **   that chunk, as a thing lying there is, but not seen there; its
                                                **   chunk kept in the store while it's an actor), owner and hide its
                                                **   number, the denizens' id (its low byte, its high: the hub's
                                                **   actor's did); held (I_HELD), its hand by its kind (two-handed
                                                **   both, a shield or a light the left, else the right); it dead, on
                                                **   its body (IW_ITEM), what it held beside it */

#define ITEM_BANKS      2

/* A request to the things (the world's item store: one at a time, the hub's): what's done, to which item, by whom, and
** what came of it */
struct ireq {
    RQH;                                        /* (hub.h's protocol; kind: IO_*) */
    unsigned        item, to;                   /* The item; where it goes (a container's number) */
    unsigned char   result;                     /* IR_* */
    char            name[16];                   /* A thing's name (IO_GET's, IO_DROP's; IO_KIT's things more are in
                                                **   things_text, commas between) */
    unsigned        x, y;                       /* IR_NOT_HERE's: where it is (and item the thing: I_TAKE's) */
    unsigned char   craft, quality, mat, plural, qty;   /* IO_DESCRIBE's: what it is (its kind's name in name); mat a step's
                                                **   too (IO_STEP's): where it puts its thing, that thing's kind (the
                                                **   pack, the sconce, the scabbard: its words', main.c's reach_said) */
    unsigned        dur, dur_max, value;
    unsigned char   size, thick;                /*   (and its size, its thickness: the item's) */
    char            into[16];                   /* The other thing's name (IO_PUT's, IO_TAKE's: in it, on it, from it) */
    unsigned char   sel, osel;                  /* Which of several of that name, the thing's and the other's (the
                                                **   command's: struct cmd's SL_*, its n times 16; SL_THE none said,
                                                **   the one most to hand; the world's to choose, things.c's) */
    unsigned char   count;                      /* How many (the command's: 0 one, unsaid; CT_ALL, CT_HALF): of
                                                **   several alike, or of a lot (its qty) */
};
#define CT_ALL          0xFF
#define CT_HALF         0xFE
enum { IO_KIT, IO_GET, IO_DROP, IO_LIST, IO_SAVE, IO_RESTORE,
    IO_TOOLS,                                   /* The tools' keys of all it carries, into things_text (for the
                                                **   referee: a skill used, the right tool to hand takes itself) */
    IO_WEAR,                                    /* The tool with the key (name) worn by to: its name back in name */
    IO_SEARCH,                                  /* The things concealed about it searched for (the referee's tests,
                                                **   each at its difficulty), as far as to reaches (the search's,
                                                **   E_PORTAL's a): the result the number found, worded in
                                                **   things_text */
    IO_DESCRIBE,                                /* A thing (carried, or seen) looked at closely: what it truly is,
                                                **   in the request (for the appraiser's judgement: the UI's) */
    IO_HIDE,                                    /* A thing carried hidden where it stands (P_CONCEAL, the referee's
                                                **   test): its difficulty back in qty */
    IO_FIND,                                    /* The thing named that's to hand (carried, or within reach: the
                                                **   theme's puzzle's): its kind back in x, and 256 if carried */
    IO_COMBINE,                                 /* The things named (name, into) to hand made one: name's becomes kind
                                                **   to (a theme's: its rule's), into's gone */
    /* A thing handled (name; into the other): each worded into things_text, the time it took back in x (tenths) */
    IO_HOLD,                                    /* Taken into a hand (two at most; a two-handed thing both): to the
                                                **   hand wanted (IH_*; 0, the one that suits it: a weapon or a tool
                                                **   the main hand, a shield or a light the other, the free one; one
                                                **   held already moved to it) */
    IO_STOW,                                    /* Put in the pack (its room, its weight, what it keeps) */
    IO_PUT,                                     /* Put in into (to 0) or on it (to 1: a surface's; a belt's: hung) */
    IO_TAKE,                                    /* Taken from into: into the pack, else a hand */
    IO_DON, IO_DOFF,                            /* Worn (a thing that isn't worn but is held: held, equip's; to
                                                **   DN_WORN, refused); taken off (into a hand, else the pack) */
    IO_LIGHT, IO_DOUSE,                         /* Lit (a tinderbox carried, or a flame); put out ("": the first) */
    IO_BAR };                                   /* A door's bar to hand (carried, or within reach, not in brackets):
                                                **   the widest's width back in x (to 0: result IR_NO, x 0 none); or
                                                **   it set in a door's brackets (to 1: the maker's barred it), a
                                                **   portal's part again, IW_PORTAL, on the request's x, y (the
                                                **   character's square, the bar's side), its item the stratum */
#define IO_NAME         (IO_BAR + 1)            /* A thing (carried, or seen) marked named (to 1: I_NAMED), or not
                                                **   (to 0) */
#define IO_THEME        (IO_BAR + 2)            /* The theme's kinds (the theme bank's, the UI's) into the catalogue */
#define IO_BEGIN        (IO_BAR + 3)            /* The game begun (the UI's last as it starts: the world's on to its
                                                **   dungeon, the things asked so far, the kit) */
#define IO_THROW        (IO_BAR + 5)            /* The thing named carried ("": the first in its hands) thrown at a
                                                **   mark (x, y: a square it sees), how (to: struct cmd's manner): how
                                                **   it went back in qty (TH_*), where it lies in x, y (the world's
                                                **   throw: the catalogue's throws, its reach; the referee's test) */
enum { TH_HIT, TH_MISS, TH_SHORT, TH_STRAY };   /* (IO_THROW's: it hit the mark, missed it, fell short of it; struck one
                                                **   it passed on its way, a stray: one17b's) */
#define IO_FILL         (IO_BAR + 6)            /* A light renewed (name: a lantern filled, a torch dipped) from a fuel
                                                **   (into: a flask of oil, a pot of pitch; "": the first carried that
                                                **   it takes), as much as it has room for: the things' words of it in
                                                **   things_text, the time it took back in x (tenths); IR_NO refused,
                                                **   the words why.  A timed work (HOUSE.md's long tasks), as IO_SHUT's
                                                **   picking and forcing are: begun (no words, x its time, qty its long
                                                **   task's kind, LT_FILL, item its thing's kind: its first words the
                                                **   UI's), and done (to | IO_DONE: as its time's up, the UI's again) */
#define IO_SHUT         (IO_BAR + 7)            /* A thing worked that closes (name, carried or within reach: a chest,
                                                **   a sack, a flask), as to says (PA_OPEN, PA_CLOSE, PA_UNLOCK: its
                                                **   lock picked, the referee's P_PICKLOCK; PA_FORCE: forced, P_FORCE;
                                                **   PA_LOCK): its words in things_text, its time in x (tenths); IR_NONE
                                                **   no such thing (the UI's door work then), IR_NO refused (the words
                                                **   why).  Its lock picked, it forced, a timed work (HOUSE.md's long
                                                **   tasks: the user's, 2026-10-22): begun (the means asked, no words,
                                                **   x its time, qty its long task's kind, LT_PICK, LT_FORCE, item its
                                                **   thing's kind: the UI's to word and wait as a long task), then its
                                                **   test made and its outcome told as it's done (to | IO_DONE: the
                                                **   UI's again as its time's up, not stopped) */
#define PL_NOSTEPS      1                       /* (hub.pc_lump: dq0 -J's; a run on one line, more things to come, the pack left off;
                                                **   its pack told off and on already, the rest of the line by the lump) */
#define PL_MORE         2
#define PL_TOLD         4
#define PL_ALL          64                      /* ("Take all" under way, its last thing too: what's taken up the pack first,
                                                **   not a hand, the world's get; PL_MORE, more to come, the pack left off) */
#define PL_NOFACE        32                     /* (dq0 -I, the tests': no test of courage on facing the character, no weapon broken, their games as they were: 2026-11-03) */
#define PL_DUSK         16                      /* (dq0 -E, the tests': the game begins at dusk, not at the seed's hour: their games as they were) */
#define PL_NOFIT        8                       /* (dq0 -F, the tests': the outfit as it's drawn, unfitted to its strength) */
#define IO_STEPS        0x40                    /* (A request's kind |: the UI goes by the reach's steps, a step's reply
                                                **   IO_STEP's; HOUSE.md's, part reach_steps's) */
#define IO_ASKED        0x3D                    /* (The UI come to its request kept, its end (E_TASK's TE_ASKED): that
                                                **   served again by the world, as it was asked (a timed work's end: | IO_DONE),
                                                **   its reply this one's; none kept, kind IO_ASKED still, IR_NONE.  The
                                                **   one-path plan's step 2, one2's: the UI's command kept and asked again
                                                **   before, main.c's reach 3 to 6) */
#define IO_CUT          0x3E                    /* (The reach's steps stopped, between two of them: the UI's, a stop told as
                                                **   nothing to stop, its reach 5, part reach_steps's) */
#define IO_STEP         0x3F                    /* (The reply's kind: a step of the reach begun, result IR_NO, no words;
                                                **   its long task's kind in qty, its thing's kind in item, its time in
                                                **   x: the UI's first words, its wait, the command kept and asked again
                                                **   as it's up: main.c's reach 5.  qty 0: a grope failed, the things'
                                                **   words, x the round wasted) */
#define IO_SHARP        0x40                    /* (IO_FILL's to: said as sharpening, "sharpen the torch": a light's no edge) */
#define IO_SPENT        0x80                    /* (The reply's kind |: the deed's time the world's, spent as it answered (the
                                                **   one-path plan's step 1: its wait the UI's no more), the character busy, its
                                                **   E_READY to come: things.c's ans_plan, dq0w.c's ans_go) */
#define IO_PART         0x80                    /* (The request's kind |: a step of another deed, its time that one's (the
                                                **   hide's thing taken up first): none spent for it, ans_plan's) */
#define IO_DONE         0x80                    /* (IO_HIDE's too: a thing hidden a minute's work, begun, x its time,
                                                **   qty LT_HIDE, item its kind; done, its hiding in qty) */
#define IO_INSIDE       (IO_BAR + 8)            /* What's in a thing, or on it (name: carried, or seen within reach; a
                                                **   well: its shaft), in words into things_text (shut: "The chest is
                                                **   closed."); to 1: as it's looked at ("look at": the thing, then
                                                **   what's in it) */
#define IO_LOOK         (IO_BAR + 9)            /* A thing (carried, or seen: the one most to hand, of several) looked at
                                                **   as anyone sees it, no test (to: LM_*), in words into things_text:
                                                **   IR_NONE no such thing; IR_NOT_HERE (its weight felt, it gone over for
                                                **   traps: out of reach) where it lies in x, y (2026-10-22) */
#define IO_SEEK         (IO_BAR + 10)           /* A search's thing (2026-10-22: name, to its form, SF_*): for one
                                                **   (SF_FOR: the time to find it back in x, tenths, 0 a whole search's;
                                                **   the world's tests made now, told as it ends), on or in one (SF_ON:
                                                **   carried, or within reach: IR_NONE, none; IR_NOT_HERE, seen out of
                                                **   reach, where it lies in x, y), the name kept for IO_SEARCH's */
#define IO_HANDS        (IO_BAR + 11)           /* The kinds of what the character holds (a blow with nothing named:
                                                **   what's in its hands strikes, the user's, 2026-10-22): x the
                                                **   first's, y the second's (0 none) */
#define IO_SWAP         (IO_BAR + 12)           /* What's in the character's hands changed over, left to right and right
                                                **   to left (slice 4.1b's: "swap hands"), worded into things_text, its
                                                **   time in x (tenths); IR_NO refused, the words why */
#define IO_GEAR         (IO_BAR + 13)           /* A denizen's things as the character makes them out (the user's,
                                                **   2026-10-27: a look general, examining more, assessing their
                                                **   quality; the eyes and the distance setting how much): name the
                                                **   actor named (its name, or a word of it: the nearest the character
                                                **   sees), to its level (1 examined: what it holds, wears and has at
                                                **   its belt; 2 assessed: each one's make and condition too) | the
                                                **   eyes' sight times 16 (the senses' eye, 0-9); its words in
                                                **   things_text, IR_NONE none (2026-10-27) */
#define IO_USE          (IO_BAR + 14)           /* A thing the character carries used up by its key (name: the
                                                **   catalogue's tool key, "bandage": a dressing's, the UI's first aid,
                                                **   slice 4.3's): a lot one less, its last gone, told; IR_NONE none */
#define IO_FETCH        (IO_BAR + 15)           /* The thing named (slice 4.8's, 2026-10-30): to 0, one seen lying about
                                                **   for an ally to fetch, its item back in item, where it lies in x, y
                                                **   (IR_NO: in a thing closed, carried, on another stratum); to 1, one
                                                **   the character carries, for a gift: IO_DESCRIBE's reply (its worth
                                                **   in value, a unit's, the appraisal's; its qty, its craft), its item
                                                **   in item; IR_NONE none */
#define IO_DON_WORN     (IO_BAR + 16)           /* (No request of the world's: "wear"'s aux, commands.verbs', sent as
                                                **   IO_DON, to DN_WORN, hthings.c's; 2026-11-09, DECISIONS.md's) */
#define DN_WORN         0x40                    /* (IO_DON's to: worn, or refused, "You can't wear the sword."; a weapon,
                                                **   a light not held instead, as equip's are) */
#define IO_RIP          (IO_BAR + 17)           /* A textile carried (name: a cloak, a blanket, a shroud) torn up for
                                                **   bandages where it is (its kind made KI_BANDAGES, a lot: its
                                                **   material, its make, its cleanliness kept), with a blade (into: the
                                                **   one said; "" any carried), wool and quilting only with one, leather
                                                **   never, nor one worn: its words in things_text, its time in x
                                                **   (tenths); IR_NO refused, the words why; IR_NONE none (2026-11-10:
                                                **   the textiles' part worn, wcloth.c) */
#define IO_WASH         (IO_BAR + 18)           /* A textile carried washed (name) at running water or a well: soiled
                                                **   or bloody made worn, never clean; as IO_RIP's (wcloth.c) */
#define IO_DRAG         (IO_BAR + 19)           /* (IO_BAR + 17, 18 the textiles') A heavy thing lying
                                                **   about (name: a chest, a table, a cask, a body: the catalogue's bulk
                                                **   DRAG_BULK or more, not fixed) shoved a square away from the
                                                **   character (to DG_PUSH) or dragged a square toward it (DG_PULL: the
                                                **   UI steps it back a square after), Strength against its weight (the
                                                **   referee's P_FORCE), a noise of 3: its words in things_text, its time
                                                **   in x (tenths), y the heading it moved (0xFF: it didn't budge);
                                                **   IR_NOT_HERE out of reach (where it lies in x, y), IR_NO refused (the
                                                **   words why).  To DG_TASTE: the thing named to hand tasted (a sip,
                                                **   nothing used up): its kind in x, what's in it (its first thing's
                                                **   kind, 0 none) in y, that one's wear in qty (water's from still
                                                **   water: the flux's).  dq0w/wdrag.c's, the verbs plan's B4 */
enum { DG_PUSH, DG_PULL, DG_TASTE };
#define DRAG_BULK      40                      /* (Pints: a thing that big is shoved, not carried about: furniture) */
#define IO_EMPTY        (IO_BAR + 20)           /* A thing's things put out (P4, the user's, 2026-11-18): name the thing
                                                **   (carried, or within reach), into the other (to 1, a surface: onto it)
                                                **   or none, down at the character's feet; a liquid in it poured away
                                                **   (a flask's oil too); its words in things_text, its time in x, a
                                                **   take's moment a thing; IR_NOT_HERE out of reach (where it lies in x,
                                                **   y), IR_NO refused (not a thing that holds things, closed, locked,
                                                **   nothing in it; the other one that holds nothing, closed, no room
                                                **   in it), IR_NONE none.  dq0w/wempty.c's, every actor's: to TO_DEN,
                                                **   body bd's own thing item (I_ROB's FE_EMPTY) */
#define IO_PLACE        (IO_BAR + 21)           /* A thing carried (name) put down on square x, y within reach (P5,
                                                **   2026-11-18: "put the key in the corner"), qty the place's words
                                                **   (PW_*: "in the corner"); out of reach, IR_NOT_HERE, the square in x, y (the
                                                **   UI walks there first); a square nothing rests on, IR_NO.  dq0w/
                                                **   wempty.c's, every actor's: to TO_DEN, body bd's own thing item on
                                                **   square x, y (I_ROB's FE_PLACE) */
#define TO_DEN          0x80                    /* (IO_EMPTY's and IO_PLACE's to: a denizen's, body bd's: wbody.c's) */
#define IO_BUILD        (IO_BAR + 22)           /* A door hung, a way walled up, every actor's (the user's, 2026-11-23:
                                                **   "The character builds anywhere, with materials"): to BD_HANG, a
                                                **   broken door's leaf mended and hung in its frame again; BD_WALL, a
                                                **   passage walled up with stones (the spoil of its digging, or the
                                                **   rubble beside it); BD_ANY, whichever the square is (a builder's).
                                                **   The square ahead of the character (TO_DEN: body bd's, square x, y;
                                                **   | BD_REC a record's, away, untested).  A hammer carried; the referee's
                                                **   Timbercraft or Masonry (P_TIMBER, P_MASONRY); the act table's hang
                                                **   and wallup rows' times.  Its words in things_text, its time in x
                                                **   (tenths); IR_NO refused (the words why).  dq0w/wbuild.c's */
#define IO_TREAT        (IO_BAR + 23)           /* The character's tend planned (one18b's: the world's, every tender's
                                                **   one rule, wfeed.c's): to the patient (0 itself, else an actor plus
                                                **   1); name the part said (a * first, a dressing changed).  IR_OK planned
                                                **   (its first words in things_text, the plan the UI bank's tplan: begun
                                                **   by the intent, I_ROB FE_TEND TG_GO); else refused, x why (TD_*: the
                                                **   referee's words in things_text, TD_WORDS) */
enum { BD_ANY, BD_HANG, BD_WALL };              /* (IO_BUILD's to: what's built; the verbs' aux) */
#define BD_REC          0x40                    /* (IO_BUILD's to: a record's, away from the character) */
enum { PW_DOWN, PW_CORNER, PW_MIDDLE, PW_FAR, PW_NEAR, PW_LEFT, PW_RIGHT, PW_LEDGE, PW_PASSAGE };   /* (IO_PLACE's qty:
                                                **   the place's words, "in the corner", "on the far side": wempty.c's) */
enum { LM_AT, LM_CLOSE, LM_COND, LM_WEIGHT, LM_LOCK, LM_TRAPS, LM_KIT, LM_GO, LM_ROPES };   /* (IO_LOOK's: a look at it; a closer look; its
                                                **   condition; its weight; its lock; gone over for traps; LM_KIT the
                                                **   world's own, the character's things kept, kit.dat: slice 4.4's; LM_GO, gone to, walking there) */
#define IO_PUZZLE       (IO_BAR + 4)           /* A command of the theme's puzzle's (theme.h), judged by its rules
                                                **   (the world's): to its verb (TR_*), name the thing (into the other:
                                                **   combine name with into, put name on into; read name; use name on
                                                **   the way out); each found to hand (IO_FIND's), the rule for their
                                                **   kinds looked for, and done (the things made one, IO_COMBINE's;
                                                **   put, IO_PUT's; the way out opened, the hub's way_open): result
                                                **   PZ_*, x the rule done; the things' words of it in things_text
                                                **   (a thing not found, put: "" none) */
enum { PZ_DONE, PZ_NONE, PZ_NO, PZ_FAR, PZ_OLD };       /* (IO_PUZZLE's: a rule done; none for those kinds; not done, the
                                                **   things' words why; the way out out of reach) */
#define SL_WHICH        0x7F                    /* (The chooser's every one of a name, the world's own: its step 5's which) */
enum { WS_LIT = 1, WS_SPENT = 2, WS_NEARLY = 4, WS_LOW = 8, WS_EMPTY = 16 };   /* (IR_WHICH's choices' states: "(lit)",
                                                **   "(spent)", "(nearly spent)", "(burning low)", "(empty)") */
#define WS_AT           32                      /* (A choice worn somewhere, its place's words after it: ", on your left
                                                **   hand", the world's worn_which, 2026-11-10) */
enum { IR_OK, IR_NONE, IR_FULL, IR_HEAVY, IR_NOT_HERE, IR_NO, IR_FIXED, IR_FUMBLED, IR_WHICH };    /* (IR_NO: refused,
                                                **   the things' words why; IR_FIXED: a portal's part, in it; IR_FUMBLED:
                                                **   IO_GET's, I_TAKE's, engaged, a grope failed: the round wasted,
                                                **   the things' words; IR_WHICH: IO_GET's, several lying about that
                                                **   differ, the choices in the text, "id kind count state|" each
                                                **   (WS_*), for the UI to ask which: the designators' step 5) */

/* The world's things' sentences (narration as data, stage 5, the user's, 2026-11-12): the world puts a code in
** things_text, not the words: SAY_AT, the sentence's SA_* | 0x80, the thing's name, SAY_SEP, the other's (the pack's,
** the belt's, a container's; a hand's words, "your left hand"), SAY_SEP.  The UI's tt () words it by said.txt's SA rows
** (said.c, the UI's one renderer: the thing's name its text, the other's its obj), plain text before and after it as
** it is.  kinds.c's said[] before */
#define SAY_AT          0x01
#define SAY_SEP         0x02
#define SAY_AT2         0x03                    /* (A code past 127: SAY_AT2, its SA_* | 0x80, the rest as SAY_AT's; the
                                                **   rope's and the drag's, 2026-11-15) */
#define SAY_LI          0x04                    /* (A thing's own words, coded (things.c's words: the inventory, a search's
                                                **   finds, what's in a thing): SAY_LI, how its count is said and its
                                                **   noun's form (LN_*) | 0x80, its state | 0x80 (bits 0-1 nearly broken,
                                                **   battered; 2 lit; 3-5 empty, spent, burning low, nearly spent), its
                                                **   wear | 0x80 (bits 0-2 dull, dulled, bloody, soiled, worn; 3
                                                **   unstoppered, 4 closed), its count's low seven bits | 0x80 and its
                                                **   next seven | 0x80, its kind's name, SAY_SEP: worded by said.txt's
                                                **   LI.item, the UI's list renderer; the look's lists, the user's,
                                                **   2026-11-16) */
enum { LN_NONE, LN_A, LN_SOME, LN_FEW, LN_COUNT, LN_PINTS, LN_PINT };   /* (SAY_LI's count: none, "a", "some", "two", "12",
                                                **   "12 pints of", "a pint of") */
#define LN_PLURAL       8                       /* (Its noun made more than one, "sacks") */
#define LN_SINGLE       16                      /*   (or one of a lot's, "a ration", "a penny") */
enum {
    SA_HOLD, SA_SHIFT, SA_HELD, SA_HANDS, SA_STOW, SA_NO_PACK, SA_THERE, SA_PUT_IN, SA_PUT_ON, SA_HANG, SA_NO_HANG,
    SA_NO_SLOT, SA_NO_BELT, SA_NOT_HOLDER, SA_RUN_OUT, SA_WONT_GO, SA_ITSELF, SA_PUT_OUT, SA_NO_ROOM, SA_TOO_HEAVY,
    SA_TAKE, SA_NOT_IN, SA_DON, SA_WORN, SA_WEAR_ONE, SA_NO_WEAR, SA_DOFF, SA_NOT_WORN, SA_LIGHT, SA_LIT,
    SA_NO_FLAME, SA_NO_LIGHT, SA_DOUSE, SA_NOT_LIT, SA_NONE_TO_LIGHT, SA_NONE_LIT, SA_NO_SUCH, SA_NO_OTHER, SA_REACH,
    SA_WHERE, SA_WHAT, SA_IN_HAND, SA_IN_PACK, SA_FIXED, SA_BURNT, SA_NO_OIL, SA_SHUT, SA_NO_SPARE, SA_EMPTY,
    SA_TWO_HANDS, SA_SPILT, SA_NO_FILL, SA_NO_STONE, SA_SHARP, SA_HONED,
    SA_NO_LID, SA_NO_CLOSE, SA_NO_OPEN, SA_LOCK, SA_UNLOCK, SA_NO_LOCK, SA_LOCK_BROKE, SA_LOCKED_ALREADY, SA_NO_KEY,
    SA_CLOSED_ALREADY, SA_CLOSE, SA_TIE, SA_STOPPER, SA_OPEN, SA_UNTIE, SA_UNSTOPPER, SA_IS_OPEN, SA_OPEN_ALREADY,
    SA_NOT_LOCKED, SA_NO_FIT, SA_NO_PICKS, SA_PICKED, SA_NOT_PICKED, SA_LOCKED, SA_FORCED, SA_NOT_FORCED,
    SA_NO_THING, SA_FILL_WHAT, SA_NO_FUEL, SA_NO_FUELS, SA_WONT_BURN, SA_FULL, SA_FILL, SA_FILLED, SA_SOAK, SA_SOAKED,
    SA_DOFF_FEET, SA_BOTH_HANDS, SA_ARM, SA_ONE_HAND, SA_HAND_HOLDS, SA_BOTH_YOUR, SA_HANDS_EMPTY, SA_CHANGE,
    SA_LEATHER, SA_NOT_CLOTH, SA_TAKE_OFF_FIRST, SA_EMPTY_FIRST, SA_FOUL, SA_NO_WASH, SA_CLEAN, SA_WASH, SA_BANDAGES,
    SA_NO_TEAR, SA_NO_CUT, SA_STOUT, SA_CUT, SA_TEAR, SA_SKIN_FULL, SA_NO_WATER, SA_FILL_SKIN, SA_LID_OPEN,
                                                /* (The world's parts' own sentences, coded by their SAY_PUT: the locks',
                                                **   the fill's, the hands', the cloth's, the water's; narration as data's
                                                **   rest, 2026-11-15) */
    SA_NO_ROPE_TIE, SA_TIED_OFF, SA_CARRY_NO_ROPE, SA_TIE_GRAPPLE, SA_NO_HOLD_ROPE, SA_NOTHING_HOLDS, SA_NO_DROP,
    SA_TIED_HERE, SA_NO_HAMMER, SA_TIE_EDGE, SA_TIE_EDGE_SHORT, SA_TIE_SHAFT, SA_TIE_SHAFT_SHORT, SA_UNTIE_GRAPPLE,
    SA_NO_ROPE_HERE, SA_UNTIE_ROPE, SA_KNOT_FAR, SA_SHAKE_LOOSE, SA_SHAKE_FAST, SA_HAVE_NO_ROPE, SA_ROPE_ALONE,
    SA_NOTHING_ABOVE, SA_CLIMB_UP, SA_ROPE_THERE, SA_TOO_HIGH, SA_CATCHES, SA_NO_CATCH,
    SA_DRAG_FIXED, SA_NO_SHOVE, SA_NO_ROOM_DRAG, SA_NO_ROOM_SHOVE, SA_STRAIN, SA_DRAG, SA_SHOVE, SA_AGAINST,
                                                /* (The rope's and the drag's: wrope.h's rp_say, wdrag.c's; past 127,
                                                **   SAY_AT2's) */
    SA_WELL_CHOKED, SA_WELL_LODGES, SA_WELL_SPLASH, SA_WELL_LANDS, SA_SHAFT_LODGES, SA_SHAFT_SPLASH, SA_SHAFT_LANDS,
                                                /* (The well's: wwell.c's, wwell2.c's, in the UI bank's trtext, said as
                                                **   the traces' words are, E_VIEW's V_TRACED: words.c's reader, the
                                                **   user's, 2026-11-16; in the order wwell2.c counts them) */
    SA_NOT_ON,                                  /* (Not found on a surface, "You find no chisel on the shelves.": SA_NOT_IN's
                                                **   for a thing that holds things on it, things.c's in_other, 2026-11-17;
                                                **   past 127, SAY_AT2's) */
    SA_NO_FALL,                                 /* (No well nor shaft to let it fall down: wwell2.c's, in things_text,
                                                **   2026-11-17) */
    SA_PIT_FALL,                                /* (Let fall into an open pit within reach: wwell2.c's, in trtext as the
                                                **   well's, 2026-11-17) */
    SA_IN_PIT,                                  /* (Down in a pit, out of reach from its edge: things.c's s_serve, the
                                                **   user's, 2026-11-18, H10) */
    SA_HUNG, SA_WALLED, SA_BUILD_BAD, SA_NO_HANG_HERE, SA_NO_WALL_HERE, SA_BUILD_HAMMER, SA_NO_STONES
                                                /* (Building, every actor's: wbuild.c's, IO_BUILD, 2026-11-23; past 127,
                                                **   SAY_AT2's) */
};

/* What the character carries, for the UI to word (IO_LIST's): each thing, how deep it's in others, its state */
#define NCARRY          16
struct carried {
    unsigned char   n;
    struct {
        char        name[14];
        unsigned char qty, depth, flags;        /* depth: 0 on it, 1 in (or on) the first, 2 ... */
        unsigned    item;                       /* Its number */
    } e[NCARRY];
    unsigned        weight;                     /* In quarter pounds, all told */
};

/* A chunk's things, as the maker stocks it the first time it's made (dq0m/stock.c: from the seed), each one's kind, its
** square, its make; the world puts them down (the world bank's stock, a slot's: struct wrec's, as the slot's CS_FRESH,
** world.h's) in the order the maker stocked the chunks */
#define NSTOCK          38
struct sthing {
    unsigned char   kind;
    signed char     x, y;                       /* Its square, from the chunk's first (a portal's part's may be in the
                                                **   next chunk: a bar's by its door) */
    unsigned char   qty;
    unsigned char   hide;                       /* Concealed: how hard to find (struct item's, steps); ST_SHOWN not;
                                                **   ST_PORTAL a portal's part in it (else a part lies by it) */
    unsigned char   make;                       /* A portal's part's: its material (MT_*) times 16, and its quality */
    unsigned char   size;                       /*   and its size (its portal's opening, a bar's its width) */
};
#define KEY_BOX         0xFF                    /* (A key's make, the maker's: fits the chest last before it in the list) */
#define ST_SHOWN        0xFF
#define ST_PORTAL       0xFE
#define ST_IN           0xFD                    /* (In the thing listed before it, on it: a sconce's torch, cold; */
#define ST_LIT          0xFC                    /*   lit and tended, a kept room's: DUNGEON.md, light kept) */
struct stock {
    unsigned        seq;                        /* The chunks the maker's stocked, counted, as it stocked this one */
    unsigned char   n;
    struct sthing   e[NSTOCK];
};

#endif
