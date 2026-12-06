/*
** hthings.c - the things' verbs (COMMANDS-CRITIQUE.md's §5.2, step L, stage 3: the command handlers by meaning,
** cmds.h): a thing taken up, put down, handled (held, stowed, put in or on another, taken from it, worn, taken off,
** lit, put out), hidden, eaten or drunk (part commands's, the commands' own: things_do); and their timed works, a thing
** filled, tied, looked into, one that closes worked (a lid, a tie, a lock: the door verbs' first) and a hide begun
** (overlay 1's: things_work, words.c's in overlay 16 till stage 3, its room).  Each verb's work as it was in main.c's
** s_command and words.c's more; every one the one path for things (main.c's things with IO_GO: §5.2's step H).
*/

#include <string.h>
#include "dq0.h"
#include "tell.h"
#include "hub.h"
#include "cmds.h"

#pragma local-strings (on)                      /* (A function's strings beside it: a part's in it, an overlay's in it) */

#pragma code-name (push, "SW_commands_CODE")
#pragma rodata-name (push, "SW_commands_RODATA")

/* After a thing's handled (taken up, put down ...): what's to hand told the referee.  Its time, and its look in a new
** light, the world's, spent as it answered (things.c's ans_plan: the one-path plan's step 1, 2026-11-26; this was
** s_after, the UI's I_WAIT or I_LIGHT) */
void s_handled (void)
{
    t_flush ();                                 /* (Its words out before the world's asked again: the user's D17) */
    to_hand ();
}

/* A thing handled's answer told (r its result, its words the things'): s_handle's, and its kept request's end
** (main.c's s_kept_end, through things_do's 0x8000): the one telling of it */
void __fastcall__ handle_told (unsigned char r)
{
    msg (tt ());
    if (r == IR_OK) {
        handled ();
    }
}

/* A thing handled (held, stowed, put in or on another, taken from it, worn, taken off, lit, put out), by its name
** (and the other's: y, on 1 for on it): the things' words of it said.  A deed, its intent the kind every actor's is
** (the minds' where a mind posts it; a light's I_LIGHT, its a | IO_STEPS: one20c's) */
static const unsigned char hkind[IO_DOUSE - IO_HOLD + 1] = { I_HOLD, I_STOW, I_PUT, I_TAKEOUT, I_DON, I_DOFF, I_LIGHT, I_LIGHT };
void __fastcall__ s_handle (unsigned char op, const char* x, const char* y, unsigned char on)
{
    strcpy (HUB->ireq.into, y);
    HUB->ireq.to = on | shand;                  /* (A hold's: the hand said, slice 4.1b's) */
    HUB->ireq.x = cmd.other.x;                  /* (A place's square and its words' number: IO_PLACE's, sway.c's */
    HUB->ireq.y = cmd.other.y;                  /*   place_said, P5's) */
    HUB->ireq.qty = cmd.other.n;
    ideed = op >= IO_HOLD && op <= IO_DOUSE ? hkind[op - IO_HOLD] : op == IO_EMPTY ? I_EMPTY : op == IO_PLACE ?
        I_PLACE : op == IO_WASH ? I_WASH : op == IO_RIP ? I_RIP : 0;
    if (things (op | IO_STEPS | IO_GO, x) == IR_GONE) {
        return;                                 /* (Out of reach: walked over to it first, then again; stowed: where,
                                                **   asked) */
    }
    handle_told (HUB->ireq.result);
}

/* A thing put in another, or let fall in it ("drop the dagger into the well", "down the shaft", 2026-11-06; "throw
** the dagger into the well") */
void s_put_in (void)
{
    handle (IO_PUT, cmd.obj.word, cmd.other.word[0] ? cmd.other.word : "shaft", cmd.prep == PR_ON);   /* ("Drop the
                                                **   dagger on the chest": on its lid, step 6b's) */
}

/* H_TAKE: a thing taken up, or taken from another */
static void do_take (void)
{
    if (cmd.prep == PR_FROM) {
        handle (IO_TAKE, cmd.obj.word, cmd.other.word, 0);
    } else if (!cmd.obj.word[0]) {
        unknown (U_WHAT);
    } else {
        take (cmd.obj.word);
    }
}

/* A drop's answer told (r its result): do_drop's, and its kept request's end (main.c's s_kept_end, through things_do's
** 0x8000): the one telling */
void __fastcall__ drop_told (unsigned char r)
{
    if (r == IR_OK) {
        if (*tt ()) {
            msg (lb);                           /* (By the count: "You put down two sacks.", the world's) */
        } else if (worded != 4) {               /* ("You put down the torch." said already, its first words: sway.c's) */
            tell (T_PUT_DOWN);
        }
        handled ();                             /* (Its time the world's: let fall, HOUSE.md's reach; its reach owed
                                                **   for one got out first) */
    } else if (r == IR_NO) {
        msg (tt ());                            /* (Why not: in a thing closed) */
    } else if (r != IR_GONE) {                  /* (The one path for things: several, which asked) */
        say_no (A_HAVE_NO, cmd.obj.word);
    }
}

/* H_DROP: a thing put down */
static void do_drop (void)
{
    if (cmd.other.word[0] || cmd.prep == PR_IN) {
        put_in ();
        return;
    }
    if (!cmd.obj.word[0]) {
        unknown (U_WHAT);
    } else {
        ideed = I_DROP;                         /* (A deed: one20c's) */
        drop_told (things (IO_DROP | IO_STEPS | IO_GO, cmd.obj.word));
    }
}

void __fastcall__ things_use (unsigned char h);    /* (Part thing_verbs's, below: use, push, pull, touch, taste) */

/* The things' verbs, by their handler's number (H_TAKE ... H_TASTE); or, h | 0x8000, a kept request's answer told as
** its end came (main.c's s_kept_end: its kind IO_GET, IO_DROP or a thing handled's, | its result times 256), by the
** handler's own telling: no stub of its own, the UI's main RAM's room */
void __fastcall__ s_things_do (unsigned h)
{
    unsigned char r = h >> 8 & 0x7F;

    if (h & 0x8000) {
        if ((unsigned char) h == IO_GET) {
            take_told (r);
        } else if ((unsigned char) h == IO_DROP) {
            drop_told (r);
        } else {
            handle_told (r);
        }
        return;
    }
    if ((unsigned char) h >= H_USE && (unsigned char) h <= H_TASTE) {
        things_use ((unsigned char) h);         /* (The verbs plan's B4: part thing_verbs's, part commands full) */
        return;
    }
    switch ((unsigned char) h) {
    case H_TAKE:
        do_take ();
        break;
    case H_DROP:
        do_drop ();
        break;
    case H_HIDE:                                /* (P_CONCEAL: a thing; else oneself: HOUSE.md's; main.c's, part door_words) */
        hide (cmd.obj.word);
        break;
    case H_EAT:                                 /* (Eating, drinking: part feed's, slice 4.9's) */
        feed (cmd.action == VB_EAT_OBJECT);
        break;
    default:                                    /* (H_HANDLE: a thing handled, the things' request the verb's, IO_*;
                                                **   "wear"'s IO_DON, worn only: DN_WORN, 2026-11-09) */
        if (cmd.action == VB_HOLD_OBJECT && grip_go (GM_HOLD | GT_TRY)) {
            break;                              /* ("Hold the goblin": a denizen beside, held, a grapple's) */
        }
        handle (cmd.aux == IO_DON_WORN ? IO_DON : cmd.aux,   /* ("Wash" a cloth washed: its own verb's request, IO_WASH) */
            cmd.obj.word, cmd.other.word[0] || cmd.prep != PR_IN ?
            cmd.other.word : "shaft", cmd.aux == IO_DON_WORN ? DN_WORN : cmd.prep == PR_ON);
    }                                           /* ("Put the dagger down the shaft", the hole: its kind said, no word) */
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ---- The things' verbs the plan's batch B4 built (2026-11-10, DECISIONS.md's "The things' verbs: use, push, pull, touch,
** taste"): part thing_verbs's, part commands full.  Its strings are its own: each said (msg, sayf, say_no copy it) before any other part's
** called, none kept across a call */
#pragma code-name (push, "SW_thing_verbs_CODE")
#pragma rodata-name (push, "SW_thing_verbs_RODATA")

/* The command carried out as verb v's, aux its request (0: the row's), the same things: its handler the dispatch table's
** (main.c's s_command's), its command kept as that verb's (a timed work's end, a walk over first: that verb again) */
static void __fastcall__ as_verb (unsigned char v, unsigned char aux)
{
    unsigned h;

    cmd.action = v;
    cmd.aux = aux;
    h = verb_row (v);
    if ((unsigned char) h >= H_SELF) {
        self_do (h);
    } else if ((unsigned char) h >= H_PLACES) {
        places_do (h);
    } else if ((unsigned char) h >= H_WORK) {
        things_work ((unsigned char) h);
    } else {
        things_do (h);
    }
}

/* H_USE ("use", "activate"): the theme's puzzle's first (theme.c's: its rules for the thing, or for the thing on another);
** none, the thing's kind says what using it is: a bandage tends (a wound, or the place said: "use the bandage on my
** arm"), food is eaten, a vial, a waterskin, an antidote, a remedy drunk, a light lit, a tinderbox lights the thing it's
** used on, a key or the lockpicks unlock what they're used on (none said, the door ahead), a rope or a grapple is tied
** (to what it's used on), a whetstone sharpens the blade it's used on (none said, the one in hand), a thing held in a
** hand (a weapon, a tool) is taken in hand; a thing used on a cloth one cuts it up for bandages (rip's) */
static void do_use (void)
{
    char key[8];
    unsigned char k, f;
    char* w = cmd.obj.word;

    if (!*w) {
        unknown (U_WHAT);
        return;
    }
    if (othings (IO_FIND, w, "", 0) != IR_OK) {
        say_no (A_HAVE_NO, w);
        return;
    }
    k = (unsigned char) othings_x;
    if (k != KI_BANDAGES && cmd.other.word[0] && othings (IO_FIND, cmd.other.word, "", 0) == IR_OK) {
        hub_mem (KIND_BANK, &f, &CATALOGUE[(unsigned char) othings_x].mat, 1);
        if (MT_TEXTILE (f)) {                   /* (A thing used on a cloth one, "use the knife on the cloak": a rip,
                                                **   the cloth cut up with it, the textiles' IO_RIP: wcloth.c's, which
                                                **   says what won't cut, by hand if it's no blade) */
            cmd.action = VB_RIP_OBJECT;
            cmd.aux = IO_RIP;
            handle (IO_RIP, cmd.other.word, w, 0);
            return;
        }
    }
    hub_mem (KIND_BANK, key, CATALOGUE[k].tool, sizeof key);
    hub_mem (KIND_BANK, &f, &CATALOGUE[k].flags, 1);
    if (k == KI_BANDAGES) {                     /* (Tend: its patient or its place the thing it's used on, "" the
                                                **   character's worst; the bandages' own batch to say more) */
        strcpy (w, cmd.other.word);
        cmd.other.word[0] = 0;
        as_verb (VB_TEND, 0);
    } else if (!strcmp (key, "food")) {
        as_verb (VB_EAT_OBJECT, 0);
    } else if (k == KI_WATERSKIN || k == KI_VIAL || k == KI_ANTIDOTE || k == KI_REMEDY || !strcmp (key, "water")) {
        if (k >= KI_ANTIDOTE) {
            strcpy (w, k == KI_ANTIDOTE ? "antidote" : "remedy");   /* (feed.c's remedies, by their words) */
        }
        as_verb (VB_DRINK, 0);
    } else if (f & K_LIGHT) {
        cmd.other.word[0] = 0;
        as_verb (VB_LIGHT_OBJECT, 0);           /* (Its request the row's, IO_LIGHT) */
    } else if (k == KI_TINDERBOX || k == KI_KEY || k == KI_LOCKPICKS || k == KI_WHETSTONE) {
        if (cmd.other.word[0] || cmd.other.kind) {
            memcpy (&cmd.obj, &cmd.other, sizeof cmd.obj);   /* (The thing it's used on: lit, unlocked, sharpened) */
        } else if (k == KI_KEY || k == KI_LOCKPICKS) {
            strcpy (w, "door");                 /* (None said: the door there, or which, asked) */
            cmd.obj.kind = OB_DOOR;
            cmd.obj.lies = 0xFF;
        } else if (k == KI_WHETSTONE) {         /* (None said: the blade in hand, not the light) */
            things (IO_HANDS, nil);
            k = HUB->ireq.x;
            f = HUB->ireq.y;
            hub_mem (KIND_BANK, key, &CATALOGUE[k].flags, 1);
            if (*key & K_LIGHT) {
                k = f;
            }
            if (!k) {
                msg ("Sharpen what? (use the whetstone on the blade)");
                return;
            }
            hub_mem (KIND_BANK, w, CATALOGUE[k].name, sizeof CATALOGUE[0].name);
            k = KI_WHETSTONE;
        } else {
            *w = 0;                             /* (The light to hand) */
        }
        cmd.other.word[0] = 0;
        cmd.other.kind = 0;
        if (k == KI_WHETSTONE) {
            strcpy (cmd.other.word, "whetstone");
            as_verb (VB_FILL_OBJECT, IO_SHARP);
        } else {
            as_verb (k == KI_TINDERBOX ? VB_LIGHT_OBJECT : VB_UNLOCK_OBJECT, 0);   /* (The rows' IO_LIGHT, PA_UNLOCK) */
        }
    } else if (k == KI_ROPE || k == KI_GRAPPLE) {
        as_verb (VB_TIE_OBJECT, 0);             /* (To the thing it's used on, or what's nearest that holds) */
    } else if (f & K_HAND) {
        as_verb (VB_EQUIP_OBJECT, IO_HOLD);     /* (A weapon, a tool: taken in hand, wield's) */
    } else if (cmd.other.word[0]) {
        sayf ("\nNothing comes of using the %s on the %s.", w, cmd.other.word);
    } else {
        sayf ("\nYou can't see how to use the %s.", w);
    }
}

/* H_PUSH, H_PULL: a door pushed open, pulled shut (a window's shutters alike); a portcullis pushed up, pulled down; a
** door's bar pushed home in its brackets, pulled out of them (PA_LIFT); a rope pulled, untied (from below, its grapple
** shaken loose: wrope2.c's); a heavy thing shoved a square, dragged a square and the character back a square (the
** world's IO_DRAG, wdrag.c's).  There are no levers */
static void __fastcall__ do_shove (unsigned char pull)
{
    char* w = cmd.obj.word;
    unsigned char k = cmd.obj.kind, r;
    unsigned t;

    if (strstr (w, "bar")) {
        portal (pull ? PA_LIFT : PA_BAR);       /* (A door's bar: its door the kind, the resolver's) */
    } else if (k == OB_DOOR || k == OB_WINDOW || k == OB_PORTC) {
        portal (k == OB_PORTC ? (pull ? PA_LOWER : PA_RAISE) : pull ? PA_CLOSE : PA_OPEN);
    } else if (!*w) {
        unknown (U_WHAT);
    } else if (strstr (w, "rope")) {
        if (pull) {
            as_verb (VB_UNTIE_OBJECT, 0);
        } else {
            unknown (U_CANT);
        }
    } else if (HUB->ireq.to = pull, (r = things (IO_DRAG | IO_GO, w)) == IR_NONE) {
        say_no (A_SEE_NO, w);
    } else if (r != IR_GONE) {                  /* (Out of reach: walked over to it first, then again) */
        k = HUB->ireq.y;
        t = HUB->ireq.x;
        msg (tt ());
        if (r == IR_OK && pull && k != 0xFF) {
            intend2 (I_STEP, I_STEP_W1 (k, 1), 1);  /* (Back a square, the way it came, its facing kept; else its time
                                                **   the world's, spent as it answered) */
        }
    }
}

/* H_TOUCH ("touch", "feel"): in the dark, nothing said or a wall, the floor: the felt words, a feel about (H_FEEL's);
** else the thing examined, by touch in the dark (its make, its state: a close look's, as the hands find them) */
static void do_touch (void)
{
    unsigned char k = cmd.obj.kind;

    if ((!cmd.obj.word[0] || k == OB_WALL || k == OB_ROOM) && sight_get ()->dark) {
        as_verb (VB_OBSERVE_LOCALE, 0);
    } else if (!cmd.obj.word[0] && !k) {
        unknown (U_WHAT);
    } else {
        as_verb (VB_EXAMINE_OBJECT, 0);
    }
}

/* H_TASTE: a sip, not a dose (nothing used up, no remedy taken: DECISIONS.md's): an antidote or a remedy named by a lore
** test (the referee's P_LORE), water fresh or still (its wear: from still water), food still good (none goes off in this
** game); the water it stands in, still or running.  Still water's sip the flux's risk, a sip's (the user's, 2026-11-11):
** the referee told it's drunk foul, no pints (RS_TIME's drink 0x80: a tenth of a drink's chance, afflict.c's).  Three
** seconds */
static void do_taste (void)
{
    struct req* r;
    char key[8];
    unsigned char k, c, f;
    const char* s;

    if (!cmd.obj.word[0]) {
        unknown (U_WHAT);
        return;
    }
    HUB->ireq.to = DG_TASTE;
    if (things (IO_DRAG, cmd.obj.word) == IR_OK) {   /* (The water it stands in, still or running, the world's too:
                                                **   wdrag.c's; its three seconds the world's, spent as it answered) */
        k = HUB->ireq.x;
        c = HUB->ireq.y;
        f = HUB->ireq.qty;
    } else {
        say_no (A_HAVE_NO, cmd.obj.word);
        return;
    }
    hub_mem (KIND_BANK, key, &CATALOGUE[k].keeps, 1);
    if (!(*key & KF_LIQUID)) {
        c = 0;                                  /* (What's in a pack, a sack: not tasted, the vessel's own alone) */
    }
    f = c ? f : *key & KF_LIQUID ? 2 : f;       /* (An empty vessel: 2) */
    hub_mem (KIND_BANK, key, CATALOGUE[c ? c : k].tool, sizeof key);
    if (c == KI_ANTIDOTE || k == KI_ANTIDOTE || k == KI_REMEDY) {
        r = ask_b (RS_TEST, P_LORE, 0);         /* (Lore: what's in it known by its taste) */
        f = G_OK (RS_TEST_GRADE (*r));
        r->state = REQ_FREE;
        s = !f ? "Bitter, and strange: you can't tell what it's for." : k == KI_REMEDY ?
            "Sharp and herby: a physician's draught, a remedy against disease." :
            "Bitter with rue and wormwood: a theriac, an antidote against poisons and venoms.";
    } else if (c == KI_WATER || k == KI_WATER) {
        s = f ? "Flat and stale: still water, not fresh. It may carry the flux." : "Cold and clean: fresh water.";
        if (f) {
            hub_map (0);                        /* (A sip of it: feed.c's drink, foul, no pints) */
            r = &HUB->slot[SLOT_UI];
            RS_TIME_MINUTES (*r) = RS_TIME_BLEEDERS (*r) = 0;
            RS_TIME_DROWNED (*r) = 0;
            RS_TIME_MEAL (*r) = 0;
            RS_TIME_DRINK (*r) = 0x80;
            ask_b (RS_TIME, 0, 0)->state = REQ_FREE;
        }
    } else if (!strcmp (key, "food")) {
        s = "It tastes as it should: it's still good.";
    } else if (!c && f == 2) {
        s = "There's nothing in it to taste.";
    } else {
        s = "It tastes of nothing you'd care to eat.";
    }
    sayf ("\nYou taste the %s. %s", cmd.obj.word, s);   /* (Its answer names its thing: the sweeps') */
}

/* VB_BUILD (H_PUSH's row): a broken door ahead hung again, a passage ahead walled up (the verb's aux, BD_*: "hang the
** door", "wall up the way"), the world's IO_BUILD (wbuild.c's, every actor's: the user's, 2026-11-23); its words the
** world's, its time a wait (done, or gone badly) */
static void do_build (void)
{
    unsigned char r;

    HUB->ireq.to = cmd.aux;
    r = things (IO_BUILD, "");
    msg (tt ());                                /* (Its time the world's, spent as it answered) */
}

/* The verbs plan's B4's, by their handler's number (H_USE ... H_TASTE) */
void __fastcall__ s_things_use (unsigned char h)
{
    if (cmd.action == VB_BUILD) {
        do_build ();
    } else if (h == H_USE) {
        do_use ();
    } else if (h <= H_PULL) {
        do_shove (h == H_PULL);
    } else if (h == H_TOUCH) {
        do_touch ();
    } else {
        do_taste ();
    }
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ---- Their timed works: overlay 1's, through its stub (overlay 16's till stage 3: its room).  An overlay's: the hub
** asked through othings, read by hub_mem (it isn't in the window while an overlay is); the names it gives in the main
** RAM (the window's the hub's as othings asks: nil, "") */
#pragma code-name (push, "OV1CODE")
#pragma rodata-name (push, "OV1RODATA")

/* A thing worked (the things' IO_FILL, IO_SHUT, IO_HIDE: its words said), its time (the request's x): quietly; a
** timed work's (HOUSE.md's long tasks: the reply's qty its long task's kind, item its thing's kind), its first words (a
** long task's begun, task.c's): its time the world's, spent as it answered, and its end the world's too, the test made
** then (the request kept, asked again with IO_DONE as its time's up: the world's LW_ASK, main.c's s_kept_end and
** worked_told below; the one-path plan's step 2, one2's: the command kept and carried out again before, reach 3 and 4) */
static void __fastcall__ worked (unsigned char action)
{
    unsigned char k, n;

    if (action == IR_GONE) {
        return;                                 /* (Walked over to first, or which asked: the one path for things) */
    }
    hub_mem (0, &k, &HUB->ireq.qty, 1);
    hub_mem (0, &n, &HUB->ireq.item, 1);
    if (action != IR_OK || !k) {
        msg (lb);                               /* (Its time the world's, spent as it answered) */
        return;
    }
    what_hi = n & 0x80;
    task_words (TE_BEGUN | (unsigned) k << 8, !(k & LT_STEP) ? n | 0x80 : n);    /* (The steps' kinds, 8 bits: a mang sharpened) */
}

/* A timed work's request told as its end came (main.c's s_kept_end, the world's LW_ASK: its words in lb; things_work's
** h | 0x80): a | 0x80 its end, the test made (its words; the reach's steps to come, the torch to light again by its own steps, HOUSE.md's: that
** command kept, carried out again as the character's free, reach 9), else worked's (a: its result, begun after the
** reach's steps) */
static void __fastcall__ worked_told (unsigned char a)
{
    unsigned char y;

    if (!(a & 0x80)) {
        worked (a);
        return;
    }
    msg (lb);
    hub_mem (0, &y, &HUB->ireq.y, 1);
    if (a == (IR_OK | 0x80) && y == 0xFE) {
        cmd.action = VB_LIGHT_OBJECT;
        cmd.aux = IO_LIGHT;
        cmd.other.word[0] = 0;
        cmd.obj.sel = 0;
        hub_mem (UI_BANK, &UIREC->kept, &cmd, sizeof cmd);
        reach = 9;
    }
}

/* A look into a thing told (a its result, its words in lb): H_LOOK_IN's, and its kept request's end (main.c's
** s_kept_end, things_work's h | 0xA0): the one telling */
static void __fastcall__ inside_told (unsigned char a)
{
    if (a == IR_NONE) {
        say_no (A_SEE_NO, cmd.obj.word);
    } else if (a == IR_OK) {                    /* (IR_NO: a step of the reach first, part reach_steps's) */
        msg (lb);                               /* (A look's three seconds the world's, spent as it answered) */
    }
}

/* The things' timed works, by their handler's number h (H_FILL ... H_HIDDEN): 1 carried out; 0, H_SHUT's: none that
** closes of that name, a door's work then (hplaces.c's H_DOOR).  The verb the command's */
unsigned char __fastcall__ o_things_work (unsigned char h)
{
    unsigned char d = 0;                        /* (Its end the world's: the request kept, things.c's LW_ASK) */
    unsigned char action = cmd.action;

    if (h & 0x80) {
        if (h & 0x20) {
            inside_told (h & 0x1F);             /* (A look into a thing's, its request told as its end came) */
        } else {
            worked_told ((h & 0x1F) | (h & 0x40 ? 0x80 : 0));   /* (Its request told as its end came, h its result,
                                                **   | 0x40 its end: main.c's s_kept_end) */
        }
        return 1;
    }

    switch (h) {
    case H_FILL:                                /* (A light renewed, slice 4.1's: "fill the lantern", "dip the torch in
                                                **   the oil", the things' IO_FILL; its time, quietly: a timed work) */
        if (cmd.aux == IO_SHARP) {              /* (IO_SHARP: "sharpen", "hone", "whet", the verb's; "use the whetstone",
                                                **   part thing_verbs's) */
            d |= IO_SHARP;                      /* (A blade's words: a light has no edge, the things') */
        }
        ideed = I_LIGHT;                        /* (A deed, the minds' fill's kind: one20c's) */
        worked (othings (IO_FILL | IO_STEPS | IO_GO, cmd.obj.word, cmd.other.word, d));
        break;
    case H_LOOK_IN:                             /* (Looked into a thing, onto it: "look in the sack", "look on the */
                                                /*   table", "look into the well", the user's, 2026-10-21; the */
                                                /*   world's IO_INSIDE; a way, "look into the passage", a look */
                                                /*   that way, way.c's) */
        if (cmd.obj.kind) {
            look_ov (VB_OBSERVE_THROUGH);       /* (The window put back as it was: this overlay's, returned to) */
            break;
        }
        inside_told (othings (IO_INSIDE | IO_STEPS | IO_GO, cmd.obj.word, nil, cmd.prep == PR_ON ? 4 : 0));   /* (The
                                                **   one path for things: out of reach, walked over to first, then
                                                **   again; "look on the chest", 4: its lid's top, step 6b's) */
        break;
    case H_TIE:                                 /* (A rope's: the things', wrope.c's, IO_HIDE's shape; a sack's tie, as it's
                                                **   opened or closed.  Tied to a pillar, a window's bars, said by its kind
                                                **   alone: their names, the world's, the user's, 2026-11-17) */
        if (!cmd.other.word[0] && (cmd.other.kind == OB_PILLAR || cmd.other.kind == OB_WINDOW)) {
            strcpy (cmd.other.word, cmd.other.kind == OB_PILLAR ? "pillar" : "bars");
        }
        if (hide (HD_ROPE)) {                   /* (windowcheck: hide: HD_ROPE's return comes before anything that maps) */
            worked (othings (IO_HIDE | IO_STEPS | IO_GO, cmd.obj.word, cmd.other.word,
                d | IO_ROPE | (action == VB_UNTIE_OBJECT ? RP_UNTIE : cmd.aux)));
            break;
        }
        cmd.aux = action == VB_UNTIE_OBJECT ? PA_OPEN : PA_CLOSE;
    case H_SHUT:                                /* (A thing that closes, worked: "open the chest", "untie the sack",
                                                **   "pick the chest's lock", "force the chest", the user's; the world's
                                                **   IO_SHUT, a lid, a tie, a stopper, a lock (lock's PA_LOCK its row's,
                                                **   actions.c's); none of that name, "You see no drawer here." (not the
                                                **   door ahead worked, 2026-11-17), but the lock, a door's work: H_DOOR's,
                                                **   0.  Its verbs the table's TK_CLOSER) */
        if (!cmd.obj.word[0] || cmd.obj.kind) {
            return 0;
        }
        action = othings (IO_SHUT | IO_STEPS | IO_GO, cmd.obj.word, nil, (cmd.aux == PA_SLAM ? PA_CLOSE : cmd.aux) | d);
                                                /* (A lid slammed: shut, 2026-11-21) */
        if (action == IR_NONE) {
            if (!strcmp (cmd.obj.word, "lock")) {
                return 0;                       /* ("Unlock the lock", "force the lock": the door's) */
            }
            say_no (A_SEE_NO, cmd.obj.word);
        } else if (action == IR_NO && (cmd.action == VB_TIE_OBJECT || cmd.action == VB_UNTIE_OBJECT) && strstr (lb, "can't")) {
            unknown (U_CANT);                   /* ("Tie the torch": "You can't tie the torch.", its verb the line's, not the
                                                **   lid's "close" the world worked it as: 2026-11-08) */
        } else {
            worked (action);                    /* (Its lock picked, it forced: a timed work) */
        }
        break;
    default:                                    /* (H_HIDDEN: a thing hidden, begun: main.c's hide, the things' IO_HIDE) */
        worked (IR_OK);
    }
    return 1;
}

#pragma code-name (pop)
#pragma rodata-name (pop)
