/*
** waid.c - (dq0w, swapped part aid: ../dq0/swap.inc) a wound bound, every tender's (one18b's, the one-path rewrite's
** step 10: one-path.md's 1.5; HOUSE.md's wounds over time, its first aid and bandages): the character's "tend my wounds"
** its plan asked (IO_TREAT, the things', things.c's) then its intent (I_ROB FE_TEND TG_GO: tend.c's, the UI's words, its
** patient by name and its bandage got out by its reach's steps), an actor's its mind's (I_ROB FE_TEND: a folk creature's
** own bleeding, the minds' FO_BLEEDS), each by one rule here, routed by part feed's s_feed_act (wfeed.c: its stub).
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
#include "acts.h"
#include "tprim.h"

#pragma local-strings (on)
#pragma code-name ("SW_aid_CODE")
#pragma rodata-name ("SW_aid_RODATA")
#pragma bss-name ("SW_aid_RODATA")              /* (Its statics its own: none kept from one call to the next, no byte of
                                                **   the main RAM's) */

unsigned char __fastcall__ den_means (unsigned char ac);   /* (Part den_acts's: body bd's means for act row ac, B8) */

#define me              ((unsigned char) (bk + 1))   /* (The tender: 0 the character (bk 0xFF meanwhile), else body bd's
                                                **   entry plus 1: wfeed.c's) */

/* One of an actor's lot n used up, quietly (wfeed.c's one_gone's, an actor's) */
static void __fastcall__ one_gone (unsigned n)
{
    if (item_at (n)->qty > 1) {
        --item_at (n)->qty;
    } else {
        item_at (n)->kind = 0;
    }
    hub_map (0);
}

/* ==== A wound bound, every tender's (one18b's, the one-path rewrite's step 10: one-path.md's 1.5, heal.c's binding with
** no act and tend.c's rules gone into it).  The tender (me) binds a wound of its own or another's (the patient, p: 0 the
** character, else an actor plus 1) by one rule: refused with no hands for it (the act table's tend row: a beast's mouth
** none, B8), the patient not beside it, or one that won't let it near (its mind's, Ac4: the character's patient its
** attitude to the character friendly, or down; an actor's its fellow's, its faction's (the user's, 2026-12-03), or down;
** the character the patient of an ally's, or down); then the referee's plan (RS_TREAT a 0, any tender's: in shock
** refused, Combat 14; the wound, the treatment, its time), its long task (the character's its slot's, act.work LW_TEND,
** dq0w.c's lid_begun; an actor's its dtask, DT_TEND), and at its end the referee's roll (a 1), a bandage it took used up
** (the tender's own), a bleeder still bleeding its tourniquet tried again, its own plan's minute.  The character's plan
** asked first (IO_TREAT: things.c's, its words to tell, its bandage got out by its reach's steps, the UI's), begun by its
** intent (TG_GO); its words the referee's (the UI bank's things_text, E_TASK TE_TENDED).  An actor's bleeding bound told
** as it's seen (FO_BOUND, as heal.c's was) */
extern struct ireq iq;                          /* (things.c's: the request's copy, IO_TREAT's) */
void __fastcall__ lid_begun (unsigned char lt, unsigned t, unsigned char how);   /* (Part door_work's: dq0w.c) */
void __fastcall__ fight_told (unsigned o);     /* (Part blow_go's: wfight.c) */
unsigned char __fastcall__ use_key (const char* key);   /* (Part portals's) */

/* Patient p's place by the tender's, and whether it lets the tender near: TD_FAR, TD_NEAR, or 0 */
static unsigned char __fastcall__ near_to (unsigned char p)
{
    const struct actor* q = &HUB->actor[(p - 1) & 7];
    int x, y;
    unsigned char sn;

    hub_map (0);
    if (p == me) {
        return 0;                               /* (Itself) */
    }
    x = p ? q->x : HUB->pc_x;
    y = p ? q->y : HUB->pc_y;
    sn = p ? q->sn : HUB->pc_stratum;
    x -= me ? bd.x : HUB->pc_x;
    y -= me ? bd.y : HUB->pc_y;
    if ((p && !q->state) || sn != (me ? bd.sn : HUB->pc_stratum) || x < -1 || x > 1 || y < -1 || y > 1) {
        return TD_FAR;
    }
    return (p ? q->doing == DO_DOWN || (me ? q->faction == bd.faction : q->attitude >= AT_FRIENDLY) : HUB->pc_out ||
        bd.attitude >= AT_FRIENDLY) ? 0 : TD_NEAR;
}

/* The referee asked (RS_TREAT, the world's slot): a 0 planned (s the part said, the character's) or a 1 done (pl the
** plan), by the tender of patient p; an actor tender's bandages and blade the world's (its best bandage's grade, its
** cloth the tools' letter's, DR_MAT's; a knife or a dagger), the character's the referee's own (its tools) */
static struct req* __fastcall__ treat (unsigned char p, const char* s, const struct tplan* pl)
{
    struct req* r;
    unsigned i = 0;
    unsigned char k, g, m, b = 0, n = 0;

    while (me && (i = items (i, IN_DEN | IN_ITEM, 0)) != 0) {
        k = ip->kind;
        g = ip->wear;
        m = ip->mat;
        if (t_holder (i) == TO_KEY (me)) {
            hub_map (KIND_BANK);
            if (!m) {
                m = CATALOGUE[k].mat;
            }
            if (k == KI_BANDAGES && CL_GRADE (m, g) > (b & 15)) {
                b = CL_GRADE (m, g) | (m >= MT_LINEN ? m - MT_LINEN + 2 : 1) << 4;
            }
            n |= !strcmp (CATALOGUE[k].tool, "knife") || !strcmp (CATALOGUE[k].tool, "dagger");
        }
    }
    hub_map (0);
    r = &HUB->slot[SLOT_WORLD];
    r->kind = RS_TREAT;
    r->actor = me;
    r->other = p;
    r->steps = 0;
    r->a = pl != 0;
    RS_TREAT_THEY (*r) = p && HUB->folk[(p - 1) & 7];
    RS_TREAT_BAND (*r) = b;
    RS_TREAT_KNIFE (*r) = n;
    if (pl) {
        RS_TREAT_WOUND (*r) = pl->b;
        RS_TREAT_HOW (*r) = pl->c;
        RS_TREAT_LOC (*r) = pl->x;
        s = "";
    }
    strcpy (r->text, s);
    return hub_ask (SLOT_WORLD);
}

/* The referee's words (the world's slot's text, its first line) told the character (the UI bank's things_text, E_TASK
** TE_TENDED b how); the slot freed; its second line's start (a bandage's key), or 0 */
static char kbuf[12];                           /* (The bandage's key, "bandage7+") */
static void __fastcall__ words (unsigned char how)
{
    char c[32];
    unsigned o = 0;
    unsigned char k, e = 0;
    struct req* r = &HUB->slot[SLOT_WORLD];

    kbuf[0] = 0;
    do {
        hub_map (0);
        memcpy (c, r->text + o, sizeof c);
        for (k = 0; k < sizeof c && !e; ++k) {
            if (c[k] == '\n') {
                c[k] = 0;
                strncpy (kbuf, r->text + o + k + 1, sizeof kbuf - 1);
            }
            e = !c[k];
        }
        if (!me) {
            hub_map (UI_BANK);
            memcpy (UIREC->things_text + o, c, sizeof c);
        }
        o += sizeof c;
    } while (!e && o < sizeof UIREC->things_text - sizeof c);
    hub_map (0);
    r->state = REQ_FREE;
    if (!me && how != 0xFF) {
        evb = how;
        event (E_TASK, 0, TE_TENDED);
    }
}

/* Its plan's long task begun (t its time): the character's its slot's (lid_begun's LW_TEND, its end work_done's), an
** actor's its dtask (DT_TEND, its end den_tasks's) */
static void __fastcall__ begin (unsigned t)
{
    hub_map (0);
    if (!me) {
        lid_begun (LT_TEND, t, 0);
        return;
    }
    bd.ready = HUB->now + t;                    /* (Its long task from now, as the lights' (wlink.c's)) */
    HUB->dtask[bk].verb = DT_TEND;
    t_due (HUB->dtask[bk].end = (unsigned) bd.ready);
}

/* A wound bound (I_ROB FE_TEND, q; 0 the character's plan, IO_TREAT's: iq.to the patient, iq.name the part said): the
** character's plan 0, or refused TD_* + 1 (iq.x); else 0 */
unsigned char __fastcall__ s_tend_act (const struct msg* q)
{
    struct tplan pl;
    struct req* r;
    char key[sizeof kbuf];
    unsigned i = 0;
    unsigned char p = q ? I_ROB_TEND_PATIENT (*q) : (unsigned char) iq.to, tn = q ? I_ROB_TEND_TN (*q) : 0, k, g, m;

    if (tn & (TG_GO | TG_END)) {
        hub_map (UI_BANK);
        memcpy (&pl, &UIREC->tplan[me], sizeof pl);
        if (tn & TG_GO) {
            begin (pl.t);                       /* (The character's, planned: IO_TREAT's) */
            return 0;
        }
        r = treat (pl.pat & 0x7F, 0, &pl);
        tn = RS_TREAT_UNDONE (*r);
        if (tn != 2 && (tn != 1 || !(pl.pat & TP_TOLD))) {
            words (TD_DONE);                    /* (A bleeder bleeding still told once, the tries after it quietly) */
        } else {
            words (0xFF);
        }
        if (kbuf[0]) {                          /* (A bandage the dressing took: the tender's) */
            if (!me) {
                strcpy (key, kbuf);             /* (On the C stack: part portals copied in over this one) */
                use_key (key);
                ix_make ();
            } else {
                g = kbuf[7] - '0';
                while ((i = items (i, IN_DEN | IN_ITEM, 0)) != 0) {
                    k = ip->kind;
                    m = ip->mat;
                    p = ip->wear;
                    hub_map (KIND_BANK);
                    if (k == KI_BANDAGES && CL_GRADE (m ? m : CATALOGUE[k].mat, p) == g && t_holder (i) == TO_KEY (me)) {
                        one_gone (i);
                        break;
                    }
                }
            }
        }
        hub_map (0);
        if (tn == 1) {
            pl.pat |= TP_TOLD;                  /* (A bleeder bleeding still: its tourniquet tried again, its plan's minute) */
            hub_map (UI_BANK);
            UIREC->tplan[me].pat = pl.pat;
            begin (pl.t);
        } else if (!tn && !pl.c && (p = pl.pat & 0x7F) != 0) {
            bleeds &= ~(1 << ((p - 1) & 7));    /* (An actor's bleeder bound (TR_TOURNIQUET's): the bodies' time's
                                                **   bleeding no more; its own, told as it's seen, heal.c's way) */
            if (p == me) {
                fight_told (FO_BOUND);
            }
        }
        return 0;
    }
    if (me && !den_means (AC_TEND)) {
        k = TD_HANDS;                           /* (No hands for it: a beast's mouth, B8) */
    } else if ((k = near_to (p)) == 0) {
        r = treat (p, !me ? iq.name : "", 0);
        k = RS_TREAT_CANT (*r);
        pl.pat = p;
        pl.b = RS_TREAT_WOUND (*r);
        pl.c = RS_TREAT_HOW (*r);
        pl.x = RS_TREAT_LOC (*r);
        pl.t = RS_TREAT_TENTHS (*r);
        k = k == 4 ? TD_SHOCK : k ? TD_WORDS : 0;
        if (!me) {
            words (0xFF);                       /* (Its words to tell: its first, or why not) */
        } else {
            hub_map (0);
            r->state = REQ_FREE;
        }
        if (!k) {
            hub_map (UI_BANK);
            memcpy (&UIREC->tplan[me], &pl, sizeof pl);
            if (me) {
                begin (pl.t);
            }
            return 0;
        }
    }
    iq.x = k;
    return k + 1;
}

