/*
** feed.c - (dq0, swapped part feed: swap.inc) eating and drinking, the UI's part (slice 4.9: HOUSE.md's water, hunger and
** thirst): "eat", "drink" posted to the world (wfeed.c's act, every eater's: one18's), a remedy taken (the referee's)
*/

#include <string.h>
#include "dq0.h"
#include "hub.h"
#include "level.h"
#include "rs.h"
#include "actions.h"

#pragma code-name ("SW_feed_CODE")
#pragma rodata-name ("SW_feed_RODATA")
#pragma local-strings (on)

/* ---- Eating and drinking (slice 4.9: HOUSE.md's water, hunger and thirst, every ruleset's): "eat" a meal, "drink" its
** fill, the character's intent (I_EAT, I_DRINK: the world's act, every eater's by one rule, wfeed.c's, one18's:
** the food and the water, their times, the referee told); here the words, its mind's choice (not hungry, not thirsty,
** fasting: refused), how much it wants, and its reach's steps (the rations, the waterskin got out first: a ration begun,
** dmeal[0], none; water where it stands, or a well within reach, none).  Its want the referee's (rf/want.c's want_pc),
** read in the UI bank's copy, pcwant (step 12's).  A remedy drunk the referee's (RT_TAKEN) */
/* The thing named for eating or drinking (cmd.obj's word) one that is: food, a meal; water, a waterskin, the well; or one
** to hand whose kind's key is food, or water.  1 so, or none named; else 0, refused by its name ("You can't eat the
** pot.", "You have no apples.": dq0sweep2's, 2026-11-07, the rule that a command's answer names its thing) */
static unsigned char __fastcall__ fed_on (unsigned char eat)
{
    static const char* const ok[] = { "food", "meal", "meals", "water", "waterskin", "well" };
    char key[8];
    const char* w = cmd.obj.word;
    unsigned char k;

    if (!*w) {
        return 1;
    }
    for (k = eat ? 0 : 3; k < (eat ? 3 : 6); ++k) {
        if (!strcmp (w, ok[k])) {
            return 1;
        }
    }
    if (othings (IO_FIND, w, "", 0) != IR_OK) {
        say_no (A_HAVE_NO, w);
        return 0;
    }
    hub_mem (KIND_BANK, key, CATALOGUE[(unsigned char) othings_x].tool, sizeof key);   /* (Its kind: othings', the window put back) */
    if (!strcmp (key, eat ? "food" : "water")) {
        return 1;
    }
    unknown (U_CANT);
    return 0;
}

static void __fastcall__ feed_do (unsigned char eat)
{
    struct msg m;                               /* (On the C stack: the main RAM's room) */
    struct req* r;
    struct pwant pw;
    unsigned w;
    unsigned char p, wt;

    if (!strcmp (cmd.obj.word, "antidote") || !strcmp (cmd.obj.word, "remedy")) {   /* (A remedy taken, 2026-11-02:
                                                **   HOUSE.md's remedies; the referee's to judge, RT_TAKEN) */
        if (othings (IO_USE, cmd.obj.word[0] == 'a' ? "cure" : "remedy", "", 0) != IR_OK) {   /* (Its key: a tool key's seven letters) */
            say_no (A_HAVE_NO, cmd.obj.word);
            return;
        }
        sayf ("\nYou drink the %s.", cmd.obj.word);
        hub_map (0);
        r = &HUB->slot[SLOT_UI];
        RS_TIME_MINUTES (*r) = RS_TIME_BLEEDERS (*r) = 0;
        RS_TIME_DROWNED (*r) = 0;
        RS_TIME_MEAL (*r) = 0;
        RS_TIME_DRINK (*r) = RT_TAKEN | (cmd.obj.word[0] == 'a' ? 1 : 2);
        ask_b (RS_TIME, 0, 0)->state = REQ_FREE;
        body_words ();                          /* (The remedy's work told at once: the referee's news) */
        intend2 (I_WAIT, 50, I_WAIT_W2 (0, 0, 1));
        return;
    }
    if (eat && fasting) {                       /* (A vow of fasting, hself.c's: a meal refused till its day's out, or
                                                **   it's broken; hunger counting on, the referee's: 2026-11-10.  The
                                                **   eater's own choice, its mind's, Ac4: one18's) */
        hub_map (0);
        if (fasting > HUB->now) {
            w = (unsigned) ((fasting - HUB->now + 35999UL) / 36000UL);
            sayf ("\nYou're fasting, with %u hour%s of your vow to go: you leave the food be. (\"break my fast\" ends the vow.)",
                w, w == 1 ? "" : "s");
            return;
        }
        fasting = 0;
        msg ("Your day's fast is over.");
    }
    if (!fed_on (eat)) {
        return;
    }
    hub_mem (UI_BANK, &pw, &UIREC->pcwant, sizeof pw);     /* (Its want and its meals left: the referee's, its copy) */
    hub_map (0);
    w = eat ? pw.hunger : pw.thirst;
    if (w < (eat ? 120 : 60)) {                 /* (Not hungry, not thirsty: its mind's choice, Ac4) */
        if (cmd.obj.word[0]) {                  /* (Named: its answer names it) */
            sayf (eat ? "\nYou're not hungry. You leave the %s be." :
                "\nYou're not thirsty. You leave the %s be.", cmd.obj.word);
        } else {
            msg (eat ? "You're not hungry." : "You're not thirsty.");
        }
        return;
    }
    memset (&m, 0, sizeof m);                   /* (Its intent, the world's to eat and drink by: I_EAT, I_DRINK,
                                                **   wfeed.c's, every eater's one rule, one18's) */
    p = 1;                                      /* (A meal) */
    if (eat) {
        if (!pw.meals && tool_out (1)) {
            return;                             /* (Got out first: the command again as it's up; 2026-11-04) */
        }
        m.kind = I_EAT;
    } else {
        p = (unsigned char) ((w + 359) / 360);  /* (Its fill, pints: what it wants) */
        hub_mem (WORLD_BANK, &wt, &WREC->dwater[0].wet, 1);   /* (Water where it stands: the world's, by who) */
        if (!strcmp (cmd.obj.word, "waterskin") || (!wt && othings (IO_FIND, "well", "", 0) != IR_OK)) {
            if (tool_out (2)) {
                return;
            }
            p |= FD_VESSEL;                     /* (From what it carries: none where it stands, nor a well) */
        }
        m.kind = I_DRINK;
    }
    I_EAT_PINTS (m) = p;
    hub_map (0);
    if (hub_send (&m)) {
        busy = 1;
        t_prompt (0);
    }
}

void __fastcall__ s_feed (unsigned char eat)
{
    unsigned b = hub_here ();                   /* (Called from overlay 2: its window put back) */

    feed_do (eat);
    hub_back (b);
}
