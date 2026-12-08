/*
** wtend.c - (dq0w, swapped part tend: ../dq0/swap.inc) wounds over time, the world's part (slice 4.3: HOUSE.md's wounds
** over time): the bodies' time told the referee (RS_TIME), a minute at a time while anyone bleeds or the character's
** poisoned, else as the referee's next watch comes (its marks: the shock's recovery, the healing of wounds), what the
** character was about with it (at rest, about, at vigorous work: a venom's interval, the bestiary's); an actor bleeding
** still told its mind (E_FIGHT FO_BLEEDS: its own to bind, I_TEND, an act, one18b's); what came of it for the character
** told the UI (E_TASK's TE_BODY: its words the referee's, RS_DESCRIBE b 4's), a hurt or a death its long task stopped,
** hard.
*/

#include <stddef.h>
#include <string.h>
#include <hydra.h>
#include "../dq0/hub.h"
#include "hub0.h"
#include "../dq0/rs.h"
#include "world.h"
#include "things.h"
#include "wbody.h"

unsigned char __fastcall__ on_pc (unsigned i);   /* (Part things's stub: carried by the character) */

#pragma code-name ("SW_tend_CODE")
#pragma rodata-name ("SW_tend_RODATA")
#pragma local-strings (on)

extern unsigned char pc_hit;                    /* (dq0w.c's: a hurt stops its long task, hard) */
extern unsigned char pc_tired;                  /* (dq0w.c's: a soft question owed) */
void __fastcall__ fight_told (unsigned o);     /* (Part blow_go's: wfight.c) */
unsigned s_body_ask (void);
#pragma bss-name (push, "SW_tend_RODATA")    /* (The part's own, wanted only as it runs: the main RAM's room) */
static unsigned char starved;                   /* (Those the bodies' time found dead of want, one19's) */
#pragma bss-name (pop)

/* The bodies' time (s_body_ask: the referee told the minutes gone, the bleeding's bloodloss, the character's body's,
** slice 4.3's); those dead of it told as a death (died (who): den_died, every cause's), as the UI says, as the
** character sees them; those bleeding still, their minds told, a minute gone (E_FIGHT FO_BLEEDS: to the minds alone,
** each its own to bind or not, its act I_TEND, Ac4: one18b's; heal.c's binding with no act before).  Part tend's
** since one15c (part fight_blows's before: copied in each minute anyone bled, for this and body_ask's call into this
** part; now one call there for a death alone) */
void s_bled (void)
{
    struct msg m;                               /* (On the C stack: the main RAM's room) */
    unsigned w = s_body_ask () | tox_dead;
    unsigned char k;

    for (k = 0; k < NACTORS; ++k) {
        if (w & 1 << k) {
            BD_GET (k);
            fight_told (tox_dead & 1 << k ? FO_POISONED : starved & 1 << k ? FO_STARVED : FO_BLED);
            tox_dead &= ~(1 << k);
            den_died ();
            BD_PUT ();
            ++HUB->den_seq;
        } else if ((w & 0x100) && (bleeds & 1 << k)) {
            hub_map (0);
            memset (&m, 0, sizeof m);
            m.kind = E_FIGHT;
            m.who = k + 1;
            E_FIGHT_DEF (m) = k + 1;
            E_FIGHT_SY (m) = HUB->actor[k].y;
            E_FIGHT_SN (m) = HUB->actor[k].sn;
            E_FIGHT_OUT (m) = FO_BLEEDS;
            m.t = HUB->now;
            hub_devent (&m);
        }
    }
    hub_map (0);
}

unsigned long body_at;                          /* (The minutes told up to: the last one's end; the game's start, s_begin's,
                                                **   hunger and thirst counted from it, slice 4.9's) */
unsigned long body_due = 144000UL;              /* (The same, for the lights' minute: wbody.h's; at first four hours on, so a
                                                **   game begun asks nothing of its first minutes but a hurt's) */

/* What an actor's about, by its doing (DO_*: level.h's), as the character's a is by its task: at rest watching,
** waiting, senseless, asleep, eating, at leisure; at vigorous work digging, fighting, fleeing; else about (one15b,
** 2026-12-01: a toxin's interval by it, every body's) */
static const unsigned char dabout[DO_LEISURE] = { 1, 0, 1, 1, 1, 0, 2, 2, 2, 0, 0, 0, 1, 1 };

/* The bodies' time (wfight.c's bled, as a minute or more has gone: the lights' minute, the denizens' intents): the
** referee told, if there's anything to tell it; the actors dead of it back, | 0x100 if it was told minutes gone */
unsigned s_body_ask (void)
{
    struct msg m;                               /* (On the C stack: the main RAM's room) */
    struct req* r;
    unsigned long due;
    unsigned w, n = 0;
    unsigned char k, a, g, e = 0, lv, sw, un, aq[1 + NACTORS];

    starved = 0;
    hub_map (WORLD_BANK);
    sw = WREC->dwater[0].swim;                  /* (The character's water, the world's by who: step 12's) */
    un = WREC->dwater[0].under;
    for (k = 0; k <= NACTORS; ++k) {
        aq[k] = WREC->dwater[k].air;            /* (The air every body breathes, as it last stepped: step 12's) */
    }
    hub_map (UI_BANK);
    due = UIREC->wdue;                          /* (The referee's next watch: asked then, nothing bleeding) */
    hub_map (0);
    if (!body_at || HUB->now < body_at) {
        body_at = HUB->now;                     /* (The game begun, or carried on: from now) */
    }
    while (HUB->now - body_at >= 600 && n < 6000) {
        body_at += 600;
        ++n;
    }
    for (k = 0; k <= NACTORS; ++k) {
        e |= daff[k];                           /* (A body exposed, every body's: told at once) */
    }
    for (k = 0, a = aq[0]; k < NACTORS; ++k) {
        if (!HUB->actor[k].state || !(HUB->actor[k].move & BM_AIR)) {
            aq[k + 1] = 0;                      /* (An actor in bad air as it last stepped, in the world) */
        }
        a |= aq[k + 1];
    }
    if ((!n || (!bleeds && !poisoned && !(HUB->pcsum.cond & (C_BLEEDING | C_POISONED | C_NEWS)) && HUB->pcsum.health == H_FINE &&
        !a && HUB->now < due)) && un != 0xFF && !HUB->pc_flm && !e) {   /* (Hurt: its rest
                                                **   toward its healing told, a minute at a time; any body in bad air,
                                                **   the same; drowned, part water's, exposed or its flame's news, told
                                                **   at once) */
        return 0;
    }
    k = HUB->pc_task.kind;
    g = HUB->pc_going & 0x3F;
    a = k == LT_WAIT || k == LT_SLEEP ? 0 : g ? (g > GA_JOG + 1 ? 2 : 1) : k == LT_FIGHT || k == LT_DIG ||
        k == LT_BATTER || k == LT_CLIMB || k == LT_FORCE || k == LT_HEAVE || k == LT_BEND ? 2 : k == LT_NONE ? 0 : 1;
    if (sw) {
        a = 2;                                  /* (Swimming, the walk's pace or none: strenuous) */
    }                                           /* (At rest
                                                **   standing still, or waiting, asleep; vigorous at a run, or at
                                                **   strenuous work, a fight; else about) */
    r = &HUB->slot[SLOT_WORLD];
    r->kind = RS_TIME;
    r->actor = 0xFF;
    r->other = 0;
    RS_TIME_ABOUT (*r) = a;
    RS_TIME_PC (*r) = 1;
    RS_TIME_MINUTES (*r) = n;
    RS_TIME_BLEEDERS (*r) = bleeds;
    RS_TIME_DROWNED (*r) = un == 0xFF ? 3 : 0;    /* (Drowned: slice 4.9's) */
    RS_TIME_MEAL (*r) = RS_TIME_DRINK (*r) = 0;   /* (No meal nor drink: the slot's last reply's want there, one19's) */
    RS_TIME_AFF (*r) = TB_AFF (daff[0]);        /* (Exposed, the air, its flame: 2026-10-31, told once; what it's exposed
                                                **   to its body's, daff, every body's: step 12's) */
    RS_TIME_DOSE (*r) = TB_DOSE (daff[0]);
    RS_TIME_AIR (*r) = aq[0];
    RS_TIME_FLAME (*r) = HUB->pc_flm;
    HUB->pc_flm = daff[0] = 0;
    RS_TIME_POISONED (*r) = poisoned;           /* (Each actor's toxin, its course every body's: one15b's) */
    for (k = 0; k < NACTORS; ++k) {
        a = HUB->actor[k].doing;
        RS_TIME_BODY (*r)[k] = daff[k + 1] | (a < DO_LEISURE ? dabout[a] : 0) << 5;
        daff[k + 1] = 0;
    }
    memset (RS_TIME_AIRS (*r), 0, 4);           /* (Each actor's air, AQ_* packed, four bits each: rs.h's AIRS_*) */
    for (k = 0; k < NACTORS; ++k) {
        RS_TIME_AIRS (*r)[k >> 1] |= AIRS_PUT (aq[k + 1], k);
    }
    WANT_LIVE (r, lv);                              /* (Every body's want the ruleset's, one19's: those in the world) */
    r = hub_ask (SLOT_WORLD);
    memcpy (&body_due, &RS_TIME_NEXT (*r), 4);   /* (The referee's next watch: the UI bank's wdue, below) */
    w = RS_TIME_DEAD (*r) | 0x100;
    a = RS_TIME_DIED (*r) | RS_TIME_NEWS (*r);
    tox_dead |= RS_TIME_KILLED (*r);            /* (Dead of it: told as a death, wfight.c's bled, whoever asked:
                                                **   asked for till then) */
    poisoned = RS_TIME_STILL (*r) | tox_dead;
    starved = RS_TIME_STARVED (*r);
    WANT_PUT (r, lv);                               /* (Their want, where the minds read it; */
    WANT_PC (r);                                    /*   the character's, where it's read: step 12's) */
    r->state = REQ_FREE;
    due = body_due;
    hub_map (UI_BANK);
    UIREC->wdue = due;
    hub_map (0);
    if ((a & 8) && HUB->pc_task.kind) {
        pc_tired = TE_ASK_HEARD;                /* (Hungrier, thirstier: its long task asked about, soft, "Keep
                                                **   waiting?", slice 4.9's: the main loop's) */
    }
    if (a & 5) {
        pc_hit = 1;                             /* (Hurt anew, a venom's ache, or dead of it: its long task stopped,
                                                **   hard) */
    }
    if (a & 3) {
        m.kind = E_TASK;                        /* (Its words the referee's: the UI's to ask, RS_DESCRIBE b 4) */
        m.who = 0;
        m.a = m.b = 0;
        m.w1 = TE_BODY;
        m.w2 = 0;
        m.t = HUB->now;
        hub_event (&m);
    }
    return w;
}
