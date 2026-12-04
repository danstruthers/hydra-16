/*
** tend.c - (dq0, swapped part tend: swap.inc) wounds over time, the UI's part (slice 4.3: HOUSE.md's wounds over time):
** first aid ("tend my wounds", "bandage my arm", "first aid", "treat the bandit": VB_TEND), its words and its patient by
** name (the world's to judge, every tender's one rule since one18b: wfeed.c's tend, the referee's plan asked first,
** IO_TREAT, then its bandage got out by the reach's steps, then its intent, I_ROB FE_TEND TG_GO; its time, its outcome,
** the referee's at its end, a bandage it used up and a bleeder's tourniquet tried again the world's, told E_TASK
** TE_TENDED, task.c's); a dressing
** changed ("change the bandage on my arm": the part said a * first, the referee's, HOUSE.md's bandages, 2026-11-10;
** the things' "use the bandage on my arm" this way too: cmd.action VB_TEND, the part in cmd.obj.word, then tend's
** stub); what a character in shock can't do refused (the book's: rest, be led away, a half
** move, Combat 14); and what time did to its body told (E_TASK's TE_BODY: the referee's words, RS_DESCRIBE b 4's),
** held as it sleeps and told as it wakes (main.c's E_READY: news_due).
*/

#include <stdlib.h>
#include <string.h>
#include "dq0.h"
#include "hub.h"
#include "level.h"
#include "rs.h"
#include "actions.h"

#pragma code-name ("SW_tend_CODE")
#pragma rodata-name ("SW_tend_RODATA")
#pragma local-strings (on)

/* ---- In shock (the book's, Combat 14: it may rest, be led away, or make a half move): what it may still do, every
** other command refused before its things are looked for (resolve.c's); first aid the world's to refuse, every tender's
** (one18b's) */
static const unsigned char may[] = {
    VB_NONE, VB_OBSERVE_LOCALE, VB_OBSERVE_DIRECTION, VB_OBSERVE_OBJECT, VB_OBSERVE_THROUGH, VB_OBSERVE_AROUND,
    VB_EXAMINE_OBJECT, VB_EXAMINE_LOCALE, VB_DROP_OBJECT, VB_MOVE_DIRECTION, VB_MOVE_TOWARD, VB_FACE_DIRECTION,
    VB_STEP_DIRECTION, VB_SET_PACE, VB_PACE_SHOW, VB_SAY, VB_FIND_OBJECT, VB_LISTEN, VB_SMELL, VB_TARGET_SET,
    VB_TARGET_CLEAR, VB_TARGET_SHOW, VB_WAIT, VB_SLEEP, VB_SIT, VB_STAND, VB_LIE_DOWN, VB_STOP, VB_META_STATUS, VB_META_HELP,
    VB_META_INVENTORY, VB_META_MAP, VB_META_SAVE, VB_META_QUIT, VB_ENTER, VB_LEAVE, VB_DEFEND, VB_FLEE,
    VB_FOLLOW_OBJECT, VB_REPEAT, VB_WHERE, VB_DISENGAGE, VB_PASS, VB_SEQUENCE, VB_APPROACH_OBJECT, VB_ALLY_COME,
    VB_ALLY_STAY, VB_ALLY_DISMISS, VB_META_SHEET, VB_META_PAUSE, VB_OBSERVE_IN, VB_META_TIME, VB_TEND
};

/* "You're in shock: ..." (the ruleset's words for the state, RS_HELLO's: "in shock"), for command a */
static void __fastcall__ shock (unsigned char a)
{
    strcpy (lb, "You're ");
    strcat (lb, rs_stun);
    strcat (lb, a == VB_TELL_OBJECT || (a >= VB_INTIMIDATE && a <= VB_JUDGE_SINCERITY) || a >= VB_DECEIVE &&
        a <= VB_BEFRIEND ? ": you can't string the words together." :
        ": you can do no more than rest, or walk slowly away.");
    msg (lb);
}

/* Before a command's things are looked for (resolve.c's): 2, refused, in shock (told); 1, first aid's (its own
** patient found here, tend's); 0, on */
unsigned char s_early (void)
{
    unsigned b = hub_here ();
    unsigned char a = cmd.action, k, r = 0;

    hub_map (0);
    if (HUB->pcsum.cond & C_STUNNED) {
        for (k = 0; k < sizeof may && may[k] != a; ++k) {
        }
        if (k == sizeof may) {
            shock (a);
            r = 2;
        }
    }
    if (!r && a == VB_TEND) {
        r = 1;
    }
    hub_back (b);
    return r;
}

/* ---- First aid */

static const char* const body[] = {             /* (Words for the character's own body: no thing to look for) */
    "", "me", "myself", "self", "wound", "wounds", "injuries", "injury", "cut", "bite", "arm", "arms", "leg", "legs",
    "hand", "foot", "head", "skull", "face", "neck", "shoulder", "elbow", "forearm", "chest", "belly", "stomach",
    "body", "groin", "hip", "thigh", "knee", "calf", "bleeding"
};

/* The patient said: 0 the character, else an actor's entry plus 1; 0xFF none (told why).  Whether it's beside it and
** lets it near, the world's (one18b's) */
static unsigned char patient (void)
{
    const char* w = cmd.obj.word;
    const char* h = strrchr (w, ' ');
    const struct actor* p = HUB->actor;
    unsigned char k;

    h = h ? h + 1 : w;                          /* (A part of the body by its last word: "left arm" an arm, its side
                                                **   the referee's, the parser's name whole) */
    for (k = 0; k < sizeof body / sizeof body[0]; ++k) {
        if (!strcmp (h, body[k]) || cmd.obj.sel == SL_ME) {
            return 0;
        }
    }
    for (k = 0; k < NACTORS; ++k, ++p) {
        if (p->state && p->name[0] && name_is (p->name, w)) {
            return k + 1;
        }
    }
    say_no (A_SEE_NO, w);
    return 0xFF;
}

/* First aid (VB_TEND, overlay 2's more's): the world's plan asked (IO_TREAT: every tender's one rule, wfeed.c's tend:
** the patient beside it and letting it near, the referee's plan, in shock refused), its first words or why not told;
** its bandage got out first (the reach's steps: the command asked again as they're done, planned again); then its
** intent, the world's (I_ROB FE_TEND TG_GO: its time, its end, a bandage used up, a bleeder's tourniquet tried again,
** the words the world's, E_TASK TE_TENDED: one18b's; main.c's reach 3 and 4 before) */
void s_tend (void)
{
    unsigned b = hub_here ();
    struct msg m;                               /* (On the C stack: the main RAM's room) */
    unsigned char k, r;
    char t[16];

    hub_map (0);
    if ((k = patient ()) == 0xFF) {
        goto out;
    }
    strcpy (t, cmd.aux ? "*" : "");             /* (A dressing changed, retend's: "change the bandage on my arm",
                                                **   HOUSE.md's bandages, 2026-11-10; the referee's, its plan's) */
    strncat (t, k ? "" : cmd.obj.word, 14);     /* (Its side in its name: "left arm", the parser's) */
    r = othings (IO_TREAT, t, nil, k);
    hub_map (0);
    if (r != IR_OK) {
        if (othings_x == TD_SHOCK) {
            shock (VB_TEND);                    /* (In shock: the ruleset's words for it) */
        } else if (othings_x == TD_FAR) {
            say_no (A_FAR | (HUB->folk[k - 1] ? A_THEY : 0), cmd.obj.word);
        } else if (othings_x == TD_NEAR) {
            sayf ("\nThe %s won't let you near %s wounds.", cmd.obj.word, HUB->folk[k - 1] ? "their" : "its");
                                                /* (A person's "their": the hub's folk, 2026-11-17) */
        } else {
            msg (lb);                           /* (The referee's words why) */
        }
        goto out;
    }
    if (tool_out (0)) {
        goto out;                               /* (A bandage got out first: a tool's steps, part reach_steps's) */
    }
    msg (lb);                                   /* (Its first words, the referee's) */
    memset (&m, 0, sizeof m);
    m.kind = I_ROB;
    I_ROB_ERRAND (m) = FE_TEND;
    I_ROB_TEND_PATIENT (m) = k;
    I_ROB_TEND_TN (m) = TG_GO;
    hub_map (0);
    if (hub_send (&m)) {
        busy = 1;
        t_prompt (0);
    }
out:
    hub_back (b);
}

/* What time did to its body (E_TASK's TE_BODY: task.c's), the referee's words (RS_DESCRIBE b 4: told once); held
** while it sleeps, told as it wakes (news_due, main.c's E_READY); and as it lies senseless (out_told), told as it
** comes round (the user's, 2026-11-14: a knocked-out character senses nothing); 8 if it's dead of it */
unsigned char s_body_words (void)
{
    unsigned b = hub_here ();
    struct req* r;
    unsigned char d;

    hub_map (0);
    d = (HUB->pcsum.cond & C_DEAD) != 0;
    if (!d && (HUB->pc_task.kind == LT_SLEEP || out_told)) {
        news_due = 1;
    } else {
        news_due = 0;
        r = ask_b (RS_DESCRIBE, 0, 4);
        strcpy (lb, r->text[0] == ' ' ? r->text + 1 : r->text);
        r->state = REQ_FREE;
        if (lb[0]) {
            msg (lb);
        }
        if (d) {
            msg ("You are dead.");
        }
    }
    hub_back (b);
    return d ? 8 : 0;
}
