/*
** wfight.c - (dq0w) the blows (DENIZENS.md: fights), every one the world's to strike: the character's at a denizen
** (I_ATTACK, the UI's: a round of its time, the world's ffoe) and a denizen's at the character (its intent, I_ATTACK:
** a round of its own) alike.  The referee asked in the world's own slot (RS_ATTACK: the ruleset's melee), its words
** put in the fights' ring in the denizens' events' bank (FIGHT_AT, the world's: the UI words them), what the blow left
** the body in kept (senseless a while, fleeing, holding back a round, bleeding, dead: its remains put down, the item
** store's), and the blow told (E_FIGHT, the denizens' events: the denizens take it to heart, their minds' courage and
** attitudes; the UI words it; the sound task plays it).  The bleeding's blood lost a minute at a time (RS_TIME), and
** those dead of it told.  And a robber's way with the character helpless beside it (I_ROB: what it holds and its
** pennies taken off to its lair).
**
** All of it swapped part fight_blows's (../dq0/swap.inc: dq0w.cfg's SW_fight_blows), called through its stubs (bank.s's).
*/

#include <stddef.h>
#include <string.h>
#include <hydra.h>
#include "../dq0/hub.h"
#include "hub0.h"
#include "world.h"
#include "things.h"
#include "wbody.h"
#include "work.h"
#include "acts.h"

#pragma local-strings (on)

#define LOUD_FIGHT      5

unsigned char fring;                            /* (The fights' ring's next: part grapple's too) */
unsigned char gh[NACTORS + 1];                  /* (wbody.h's: each body's hold, its rounds choked, pinned) */
unsigned char gany;                             /* (wbody.h's) */
unsigned char dfight;                           /* (wbody.h's) */
static unsigned char slain;                     /* (The character dead of a blow: no blow at its body after, whatever the
                                                **   referee's summary has yet; one16b's) */
struct mshot mshot;                             /* (wbody.h's: a blow's missile, wshoot.c's) */
extern unsigned char pshoot;                    /* (wshoot.c's: the character's fight a missile's) */
#pragma bss-name (push, "SW_fight_blows_RODATA")
static char wb[32];                             /* (A blow's words on their way to the ring, a piece at a time: part
                                                **   15's image's, to_ring's alone, no part called as it's used; the
                                                **   main RAM's room, 2026-10-29) */
#pragma bss-name (pop)
unsigned long blow_t;                           /* (wbody.h's: a denizen's blow's moment, its intent's; 0 the clock's) */

#pragma code-name ("SW_fight_blows_CODE")
#pragma rodata-name ("SW_fight_blows_RODATA")

extern unsigned char pc_hit;                    /* (dq0w.c's: a blow at the character stops its long task, hard) */
extern unsigned char flast;                     /* (dq0w.c's: who struck at the character last; act.fight fighting on's) */
extern unsigned char pc_ko;                     /* (dq0w.c's: the character knocked senseless, main's to see) */
extern unsigned char pc_waited;                 /* (dq0w.c's: its eyes and the time it believes looked to as it's free) */
unsigned __fastcall__ weight_in (unsigned where, unsigned x);  /* (Part things's, things.c's: what's on the character
                                                **   weighs, quarter pounds) */

/* A string's bytes, n at most, from bank 0's s to the ring's record's d (the denizens' events' bank's), through wb,
** as strncpy would (the record cleared first): 1 if its end was among them */
static unsigned char __fastcall__ to_ring (char* d, const char* s, unsigned char n)
{
    static unsigned char j;

    hub_map (0);
    memcpy (wb, s, n);
    for (j = 0; j < n && wb[j]; ++j) {
    }
    hub_map (DEN_BANK);
    memcpy (d, wb, j);
    return j < n;
}

/* ---- strike (att, def): a blow between any two, written once (one16, 2026-12-01: the one-path rewrite's step 8; one-path.md
** 5's divergence 1, a blow two-sided by construction, the other side the character's before).  Each side read by one code
** (side_of), the outcome put on each body by one code (side_fx: its state; its weapon let fall and its death after its
** words, blow's), whoever it is: the character, body bd, or another actor (its hub record; bd put back and got again
** about its weapon and its death).  The part's own data, side_of's and side_fx's, good till another part's called */
struct bx {                                     /* (A blow's outcome to tell (strike's, its caller's C stack): */
    unsigned char   att, def, out, ff, c, wh, dh, z, g;   /* its two, how it came out, FF_*, AF_*, AW_*, the character's
                                                **   hands' things let go of, its aim, a grapple's move; */
    unsigned char   pa, fa, pd, fd;             /*   their positions after it and before; */
    unsigned char   cd[2];                      /*   each side's weapon let fall (1 + the effect's x[1], 0 none), */
    char            wd[2][8];                   /*   its word, the reply's line (wlimbs.c's dword) */
};
unsigned char __fastcall__ strike (unsigned char att, unsigned char def, unsigned char z, struct bx* x);   /* (Its stub) */
#pragma bss-name (push, "SW_fight_blows_RODATA")
static unsigned char spos, sslp, sout, shid, sun, sdrk, stim, sfolk, sht;   /* (A side as side_of read it) */
static unsigned char xatt, xdef, xff, xc, xwh, xsl, xst, xpos[2], xmv[2];   /* (A blow's outcome, side_fx's) */
static unsigned long xbt;
static unsigned char sx[6];                     /* (A blow's sides' choices, s_strike's) */
#pragma bss-name (pop)

/* Body s's (0 the character's, else an actor's entry plus 1): body bd's copy if it's bd's, else the hub's record.  The
** hub's header in the window */
static struct actor* __fastcall__ body (unsigned char s)
{
    hub_map (0);
    return s == bk + 1 ? &bd : &HUB->bodies[s];
}

#pragma register-vars (push, on)               /* (The register bank's pointers: the part's room, one16's) */
/* Side s of a blow (0 the character, else an actor's entry plus 1: body bd's copy, or the hub's) read: its position, asleep,
** senseless as the world has it (a gas's too, B3), hidden, unaware, in drink, shy or a killer, a person, its heart.  The
** hub's header in the window after */
static void __fastcall__ side_of (unsigned char s)
{
    register const struct actor* q;

    hub_map (0);
    q = body (s);                               /* (Every body's: its position, its hiding its state's, ST_HID, its
                                                **   senselessness its doing's, DO_DOWN, till it's ready) */
    spos = q->pos;
    shid = q->state > 1;
    sout = q->doing == DO_DOWN && q->ready > HUB->now;
    if (!s) {
        sslp = HUB->pc_task.kind == LT_SLEEP && !(npools & PC_WOKE);
        sun = 1;
        sdrk = stim = sfolk = sht = 0;
        return;
    }
    sslp = q->doing == DO_SLEEP;
    sun = DO_UNAWARE (q->doing);
    sdrk = q->mood & AM_DRUNK;
    stim = q->timid;
    sfolk = HUB->folk[(s - 1) & 7];
    sht = q->heart;
}

/* Side i of the blow (0 the attacker's, 1 the defender's), an actor's, its outcome put on its body (bd's copy, or the hub's
** record): its legs, its position, woken, senseless, fleeing, shaken, bleeding.  Every actor's alike: what the referee left
** the creature in (FF_FLEES, AF_CAUTIOUS, AF_BLEEDING) the one in it's (the defender's, or the attacker's at the
** character), the attacker's beside it its AW_* (the reply's a, both actors: rs.h's).  The hub's header in the window */
static void __fastcall__ side_fx (unsigned char i)
{
    unsigned char s = i ? xdef : xatt, f;
    register struct actor* q;

    if (!s || (!i && xst)) {
        return;                                 /* (The character's, blow's; a stray's shooter none of it) */
    }
    q = body (s);
    if (xmv[i] != 0xFF) {
        q->move = xmv[i];                       /* (How its legs move it now, C_MOVE's: slice 4.1b's) */
    }
    if (q->pos != xpos[i]) {
        q->move &= ~BM_NOT_UP;                  /* (Risen, or fallen: its next failed try told) */
    }
    q->pos = xpos[i];
    if (i && xsl) {
        q->doing = DO_WATCH;                    /* (A sleeper struck wakes on the first blow, every actor alike: the
                                                **   user's K11, 2026-11-21; up and watching, as one shaken awake is) */
    }
    if (xff & (i ? FF_D_DOWN : FF_A_DOWN)) {
        q->doing = DO_DOWN;                     /* (Senseless: it falls, and lies there till it comes round; up again,
                                                **   its turn, the book's Rise, 2026-10-29) */
        q->pos = POS_PRONE;
        q->ready = xbt;
    }
    f = i || !xdef ? (xff & FF_FLEES ? AW_FLEES : 0) | (xc & AF_CAUTIOUS ? AW_CAUTIOUS : 0) |
        (xc & AF_BLEEDING ? AW_BLEEDING : 0) : xwh;
    if (f & AW_FLEES) {
        q->doing = DO_FLEE;                     /* (Broken: it flees) */
    } else if (f & AW_CAUTIOUS) {
        q->ready += HUB->round;                 /* (Shaken: it holds back a round) */
    }
    if (f & AW_BLEEDING) {
        bleeds |= 1 << ((s - 1) & 7);
    }
}

/* A blow (att at def: 0 the character, else an actor's entry plus 1, any two; body bd one of them, or a stray's struck one,
** another's shot), its aim z: the referee asked (RS_ATTACK, the world's slot: each side as side_of reads it; the creature in
** it shy, a person, its heart, the attacker a killer; both actors, the attacker's own too: rs.h's), its words put in the
** ring at fring (who struck at whom, the actors' names, "" the character; the tenths one's senseless for; whose a fumble or
** a stumble was; the referee's four lines), what it did put on each body (side_fx: senseless, the time it's out; fleeing;
** shaken, a round held back; bleeding; its weapon let fall; dead) and told.  0xFF if none was struck (it can't: senseless,
** dead; a blow held at one helpless) */
unsigned char __fastcall__ s_strike (unsigned char att, unsigned char def, unsigned char z, struct bx* x)
{
    register struct req* r;                     /* (In the register bank, its fields many: the part's room) */
    struct fight* f;
    unsigned char c, out, me, n, i, ra, pa, pd, g;
    unsigned w2, fl;
    register const struct rs_effect* e;
    const char* t;

    me = bk + 1;
    ra = me == att && bd.arm && den_reach ();   /* (Its weapon let fall, in its reach: taken up, its turn, part den_limbs's.
                                                **   Body bd the attacker, or the defender: a stray's at an actor) */
    side_of (att);
    pa = spos;
    i = shid;                                   /* (Hidden: a blow from hiding) */
    g = sdrk ? -2 : 0;                          /* (In drink, from its leisure's cups: its blows two steps worse, struck at
                                                **   two easier, HOUSE.md's, 2026-10-31) */
    fl = (stim & RS_KILLER) | (def ? (stim & 1 ? RS_SHY_A : 0) | (sfolk ? RS_THEY_A : 0) : (stim & 1) | (sfolk ? RS_THEY : 0));
    n = sht;                                    /* (The creature in it's heart: the attacker's at the character) */
    c = sht;
    side_of (def);
    pd = spos;
    xsl = sslp;
    if (sdrk) {
        g += 2;
    }
    if (def) {
        fl |= (stim & 1) | (sfolk ? RS_THEY : 0);
        n = sht;                                /* (The creature in it: the defender) */
    }
    fl |= (sout ? RS_DOWN_D : 0) | (POS_LOW (pa) ? RS_PRONE_A : 0) | (POS_LOW (pd) ? RS_PRONE_D : 0) | (ra ? RS_REARM : 0) |
        (sslp || (i && sun) ? RS_ASLEEP : 0);   /* (A sleeper struck at: no defence, the book's Ignore, 2026-11-02, the
                                                **   first blow only, it wakes (the user's K11, 2026-11-21); one that hasn't
                                                **   seen a blow from hiding coming, 2026-11-04; senseless, the world's
                                                **   (a gas's): finished where it lies, B3) */
    r = &HUB->slot[SLOT_WORLD];
    r->kind = RS_ATTACK;
    r->actor = att;
    r->other = def;
    RS_ATTACK_AIM (*r) = z & ~FW_FIRST;                       /* (Its aim; FW_FIRST, the engage initiative test's: its words') */
    RS_ATTACK_ASPECT (*r) = AS_BEST;
    RS_ATTACK_OUTNUMBERED (*r) = 0;
    RS_ATTACK_STEPS (*r) = g;
    RS_ATTACK_HEART (*r) = n;                   /* (The creature's heart: its courage's steps as it's wounded, the
                                                **   denizens' field and bonds, rs.h's RS_HEART; RS_HEART_A beside it) */
    r->x[1] = c;
    if (!att || blow_t >= HUB->now) {
        blow_t = 0;                             /* (Its moment: a denizen's its intent's, when it meant it, not the
                                                **   clock's as the world got to it (the user's, 2026-11-13), the
                                                **   referee's too; never after the clock; the character's the clock's) */
    }
    RS_ATTACK_WHEN (*r) = blow_t;
    RS_ATTACK_FLAGS (*r) = fl;
    memset (sx, 0, sizeof sx);                  /* (Each side's choices, RS_ATTACK's strike, hand, dstrike, dhand, stance
                                                **   and first: an actor's its sheet's and its nature's, SK_BEST, 0,
                                                **   D_AUTO; the character's its intent's: step 12's, one21e) */
    if (!att) {
        sx[0] = fstrike;
        sx[1] = fshand;
    }
    if (!def) {
        sx[2] = fstrike;
        sx[3] = fshand;
        sx[4] = fstance;
    }
    sx[5] = z & FW_FIRST;                       /* (Struck first, the engage test's: its words', the UI's) */
    memcpy (&RS_ATTACK_STRIKE (*r), sx, sizeof sx);
    g = z & AIM_GRAPPLE ? z & 7 : GM_NONE;      /* (A grapple: its move, HOUSE.md's grappling, 2026-11-09; any holder, any
                                                **   held, one16b's) */
    if (g) {
        c = gh[g == GM_BREAK ? def : att];      /* (The hold as it stands, its holder's) */
        if (g != GM_BREAK) {
            if (GRIP_OF (c) != (def ? def : GH_PC)) {
                g = GM_HOLD;                    /* (Not held yet: a hold taken first) */
            } else if (g == GM_SEIZE) {
                g = c & GH_PIN ? GM_CHOKE : GM_PIN;   /* (A creature's that seizes (the user's, 2026-12-01): held, it
                                                **   pins it; pinned, it chokes it) */
            }
        }
        RS_ATTACK_MOVE (*r) = g;
        RS_ATTACK_HOLD (*r) = (c & GH_PIN) | (c >> 4 & 7);
        RS_ATTACK_FLAGS (*r) |= RS_GRAPPLE;
    } else if (gany) {
        for (c = 0; c <= NACTORS; ++c) {
            if (GRIP_OF (gh[c]) == (att ? att : GH_PC)) {
                RS_ATTACK_STEPS (*r) -= 4;      /* (Held: its blows four steps the worse, the house's) */
            }
        }
    }
    xst = mshot.kind && (mshot.flags & MS_STRAY);
    if (mshot.kind) {                           /* (A missile's, shot or thrown: wshoot.c's, slice 4.7's) */
        if (mshot.flags & MS_HARD) {
            RS_ATTACK_STEPS (*r) -= 2;
        }
        RS_ATTACK_MISSILE (*r) = mshot.kind;
        RS_ATTACK_BAND (*r) = mshot.band;
        RS_ATTACK_FLAGS (*r) = (RS_ATTACK_FLAGS (*r) | RS_MISSILE | mshot.flags) & (xst ? ~RS_PRONE_A : 0xFFFF);  /* (A stray's
                                                **   strike no shooter's: nobody gets up for it) */
    }
    if (att && def) {                           /* (Two actors: out of hiding quietly, neither the character's to tell) */
        if (i) {
            body (att)->state = 1;
        }
        if (shid) {
            body (def)->state = 1;
        }
    } else if (HUB->pc.state > 1 || bd.state > 1) {
        hid_op (me == att ? HO_BLOW : HO_BLOWN);   /* (Out of hiding: part hide_self's) */
    }
    r = blow_ask (att | def << 8);              /* (Each side seen as the blow begins first: dq0w.c's) */
    if ((out = RS_ATTACK_OUTCOME (*r)) == 0xFF) {
        r->state = REQ_FREE;
        return 0xFF;
    }
    if (out == O_REARM) {
        r->state = REQ_FREE;
        den_took ();                            /* (Its weapon in hand again, told: part den_limbs's) */
        return 1;
    }
    if (out == O_RISE) {                        /* (The attacker got up, its turn spent; or tried and is still down,
                                                **   a: the limbs' news, no blow's record, slice 4.1b's) */
        if (RS_ATTACK_DOWN (*r)) {
            r->state = REQ_FREE;
            limb_news (LN_NOT_UP, att);         /* (Still down, its round spent, told: part limbs's not_up, one16d's:
                                                **   part fight_blows's room) */
            return 1;
        }
        pa = POS_STANDING;
    }
    x->att = att;
    x->def = def;
    x->out = out;
    x->z = z;
    x->g = g;
    x->fa = pa;                                 /* (Their positions before it: a fall told, the telling's) */
    x->fd = pd;
    xmv[0] = xmv[1] = 0xFF;
    x->cd[0] = x->cd[1] = x->dh = 0;
    for (i = 0, e = (const struct rs_effect*) RS_ATTACK_EFFECTS (*r); i < RS_EFFECTS && e->kind; ++i, ++e) {
        n = e->target && e->target == def;      /* (Its side: the defender's, else the attacker's) */
        if (e->kind == X_DROP) {
            if (e->target) {
                x->cd[n] = 1 + e->x[1];         /* (A creature's weapon let fall: part den_limbs's; broken, x[1]: 1 its
                                                **   weapon, 2 its shield) */
                t = r->text;                    /* (Its word, the reply's line n: den_word's as it's let fall) */
                if (n && (t = strchr (t, '\n')) != 0) {
                    ++t;
                }
                for (c = 0; t && *t && *t != '\n' && c < sizeof x->wd[0] - 1; ++c) {
                    x->wd[n][c] = *t++;
                }
                x->wd[n][c] = 0;
            } else {
                x->dh |= e->x[0];               /* (The character's hands' things let go of, fumbled: slice 4.1b's;
                                                **   | 0x80 broken) */
            }
        }
        if (e->kind == X_WOUND && e->target) {
            xmv[n] = e->cond >> 12 & 7;         /* (How its legs move it now, C_MOVE's: slice 4.1b's) */
        }
        if (e->kind == X_COND_ON && (e->cond & C_PRONE)) {
            if (e->target == att) {             /* (Fallen: a stumble, a leg's) */
                pa = POS_PRONE;
            } else {
                pd = POS_PRONE;
            }
        }
    }
    if (!att) {
        HUB->pc.pos = pa;
    }
    if (!def) {
        HUB->pc.pos = pd;
    }
    x->pa = xpos[0] = pa;
    x->pd = xpos[1] = pd;
    x->ff = xff = RS_ATTACK_LEFT (*r);
    x->c = c = xc = RS_ATTACK_AF (*r);
    w2 = RS_ATTACK_OUT (*r);
    x->wh = xwh = RS_ATTACK_WHOSE (*r);
    f = FIGHT_AT + fring;                       /* (Its words: the record cleared, then each piece) */
    hub_map (DEN_BANK);
    memset (f, 0, sizeof *f);
    f->out = w2;
    f->which = (xwh & 3) | (z & FW_FIRST) | (c & AF_AGAIN ? FW_AGAIN : 0) | (c & AF_SHIELD ? FW_SHIELD : 0) |
        (!mshot.kind ? 0 : (unsigned char) (mshot.kind - KI_SLING) <= KI_CROSSBOW - KI_SLING ? FW_MISSILE :
        FW_MISSILE | FW_THROWN) | (xst ? FW_STRAY : 0);
    for (i = 0; i < 2; ++i) {                   /* (Each side's name, an actor's: att, then def) */
        if ((n = i ? def : att) != 0) {
            to_ring (i ? f->def : f->att, HUB->actor[(n - 1) & 7].name, sizeof f->att);
        }
    }
    for (i = 0; i < sizeof f->text - 1; i += n) {
        n = sizeof f->text - 1 - i < sizeof wb ? sizeof f->text - 1 - i : sizeof wb;
        if (to_ring (f->text + i, r->text + i, n)) {
            break;
        }
    }
    hub_map (0);
    r->state = REQ_FREE;
    xbt = (blow_t ? blow_t : HUB->now) + w2;    /* (Senseless till then, from its moment, as the referee has it) */
    xatt = att;
    xdef = def;
    if (!def && (xff & FF_D_DEAD)) {
        slain = 1;
    }
    side_fx (0);                                /* (Each actor in it, its state) */
    side_fx (1);
    if (xsl && !def) {
        npools |= PC_WOKE;                      /* (The character struck in its sleep: its sleep over as its long task's
                                                **   stop comes, struck as a sleeper no more meanwhile: K11's) */
    }
    if (xff & (!def ? FF_D_DOWN : !att ? FF_A_DOWN : 0)) {
        HUB->pc.doing = DO_DOWN;
        pc_ko = pc_waited = 1;    /* (Its bearings tested as main next looks, though it's come round
                                                **   by then: not as the passes fall, 2026-11-13.  Senseless: nothing
                                                **   it means done till it comes round, its long task's stop not
                                                **   cutting it short, its eyes and the time it believes looked to
                                                **   then, as a wait's end; the UI's wait for it none, 2026-11-13) */
        if (HUB->pc.ready < xbt) {
            HUB->pc.ready = xbt;                /* (The character senseless: busy till it comes round, so nothing's
                                                **   done meanwhile, however the UI's events come; come round already
                                                **   by the clock, if the blow was meant that long before it: free) */
        }
    }
    return 0;
}
#pragma register-vars (pop)

/* The character's blow at the actor it's posted (the world's ffoe, I_ATTACK's: a round of its time), struck if the
** actor's still beside it (gone, nothing: the UI found it there), body bd the actor's: strike's result, its outcome in x
** to be told (0: pc_told's, part blow_go's), 0xFF none.  Main's pc_blow calls this part and then that, neither calling
** the other: two part copies for the character's blow, not three (one16d's: dq0fightcmd's "wait" at 37 bytes, 92%) */
unsigned char __fastcall__ s_pc_strike (struct bx* x)
{
    unsigned char k, i, r = 0xFF;

    hub_map (0);
    k = (ffoe - 1) & 7;
    ffoe = 0;
    if (pshoot) {
        pc_shot (k);                            /* (A shot, fought on as a blow is: part shots's) */
    } else {
        for (i = NACTORS; gany && i; --i) {     /* (Pinned: every blow its try to break free, at its holder: HOUSE.md's
                                                **   grappling, every held one's, one16b's) */
            if ((gh[i] & (GH_PIN | GH_PC)) == (GH_PIN | GH_PC)) {
                k = i - 1;
                faim = AIM_GRAPPLE | GM_BREAK;
                break;
            }
        }
        BD_GET (k);
        if (bd.state && bd.sn == bps && (unsigned) (bd.x - bpx + 1) <= 2 && (unsigned) (bd.y - bpy + 1) <= 2 &&
            (r = strike (0, k + 1, faim, x)) != 0xFF && r) {
            hub_map (0);                        /* (A turn spent, getting up, told: nothing more to tell, body bd as it
                                                **   was got, the referee's alone asked) */
            ++HUB->den_seq;
        }
    }
    return r;
}

/* ==== Part blow_go (one16, 2026-12-01: part fight_blows's room for strike (att, def), every pair's): a denizen's blow posted, its
** foe beside it, then struck (strike's, part fight_blows) */
#pragma code-name (push, "SW_blow_go_CODE")
#pragma rodata-name (push, "SW_blow_go_RODATA")

/* A blow told (E_FIGHT): attacker att, defender def (0 the character, else an actor's entry plus 1; body bd the one in
** it), how it came out (O_*, FO_BLED), what it left them in (FF_*; af EF_A_FLEES, the attacker fleeing too, both
** actors: one16's); its words the ring's, fring; the ring on */
static void __fastcall__ told (unsigned char att, unsigned char def, unsigned char out, unsigned char f, unsigned char af)
{
    hub_map (0);
    if (out < FO_STARVED) {                     /* (A blow.  Not an FO_* (FO_STARVED the lowest, one19's; s_fight_told's:
                                                **   an actor's own bleeding, toxin, want or binding, its def 0 none): nobody struck, no long task cut, nobody set
                                                **   fighting, the character's no more than any actor's (P2; S1, it may not
                                                **   even sense it): one16d's) */
        t_cut (def);                            /* (A blow at an actor stops its long task, hard, as the character's: the
                                                **   one-path plan's step 2, 2026-11-26; the hub's header in the window) */
        if (!def) {
            if (HUB->pc.pos != POS_PRONE || (HUB->pcsum.limbs & (LB_LEG_L | LB_LEG_R)) != (LB_LEG_L | LB_LEG_R)) {
                act.fight |= 1;                     /* (A hostile one fought, fighting on's, as the character's free; but
                                                **   not one down with no leg to stand on: no blow to come, its word said) */
            }
            flast = att;
        }
    }
    bev.kind = E_FIGHT;
    bev.who = att;
    E_FIGHT_DEF (bev) = def;
    E_FIGHT_LOUD (bev) = LOUD_FIGHT;
    E_FIGHT_SX (bev) = bd.x;
    E_FIGHT_SY (bev) = bd.y;
    bev.t = HUB->now;
    E_FIGHT_SN (bev) = bd.sn;
    E_FIGHT_OUT (bev) = out;
    E_FIGHT_FF (bev) = f;
    E_FIGHT_WORDS (bev) = fring | af | ef_seen (att | def << 8);   /* (Seen where each is now: dq0w.c's) */
    hub_devent (&bev);
    if (!att || !def) {
        hub_ring (T_UI);                        /* (The UI woken to tell it: the denizens' events ring nobody, and a
                                                **   blow at or by the character waited on its nap, four ticks, a line
                                                **   held behind the round with it, start2, 2026-11-20) */
    }
    fring = (fring + 1) % NFIGHTS;
}

/* One fallen in a blow told (E_BEAT's WB_FALLEN, the limbs' news, in the denizens' ring after the blow's words): b 0 the
** character, else the actor's entry plus 1, | 0x80 (the UI's: told seen, else heard if it's near) */
static void __fastcall__ fell (unsigned char b)
{
    limb_news (WB_FALLEN, b ? b | 0x80 : 0);
}

/* Body bd written back, actor s's (its entry plus 1) got in its place */
static void __fastcall__ bd_to (unsigned char s)
{
    hub_map (0);
    memcpy (&HUB->actor[bk], &bd, offsetof (struct actor, name));
    memcpy (&bd, &HUB->actor[bk = (s - 1) & 7], sizeof bd);
}

/* Body bd (entry bk), one the bodies' time found dead of its bleeding or its toxin (out FO_BLED, FO_POISONED), or that
** bound its bleeding (FO_BOUND), told as a blow is (as the UI says, as the character sees it: the ring's name its own):
** part tend's bled, one15c's (bled there, this part copied in for a death or a binding alone, not each minute); or dead
** of want (FO_STARVED, one19's: every body's the ruleset's).  Or
** (FO_CAUGHT) a robber caught at it by its victim, an actor (one17b's: wfight.c's s_den_rob, every robber's): o (out's
** high byte) the victim plus 1, body bd the robber; 0, the character the robber, body bd the victim; told as a blow, the
** victim's mind's to take to heart as one (the minds' fought) */
void __fastcall__ s_fight_told (unsigned o)
{
    unsigned char a = bk + 1, d = 0, out = (unsigned char) o;
    struct fight* f;
    char nm[12];

    if (out == FO_CAUGHT) {
        d = o >> 8;
        if (!d) {
            d = a;
            a = 0;
        }
    }
    nm[0] = 0;
    if (d) {
        hub_map (0);
        memcpy (nm, d == bk + 1 ? bd.name : HUB->actor[(d - 1) & 7].name, sizeof nm);
    }
    hub_map (DEN_BANK);
    f = &FIGHT_AT[fring];
    strcpy (f->att, a ? bd.name : "");
    memcpy (f->def, nm, sizeof nm);
    f->text[0] = f->which = 0;
    told (a, d, out, out == FO_BOUND || out == FO_CAUGHT ? 0 : FF_A_DEAD, 0);
}

/* The character's body's news told the UI (E_TASK's TE_BODY: a venomous bite's venom, its words the referee's) */
static void news_ev (void)
{
    struct msg m;

    hub_map (0);
    m.kind = E_TASK;
    m.who = m.a = m.b = 0;
    m.w1 = TE_BODY;
    m.t = HUB->now;
    hub_event (&m);
}

/* A blow struck (x, strike's: att at def, any two), told: its words in the fights' ring and its event (told), each
** fall, what the character let go of, each actor's weapon let fall and its death (bd another's meanwhile, its own put
** back and got again after), the character's venom */
static void told_wait (void);
static void __fastcall__ hit_told (struct bx* xp)
{
    struct bx x;
    struct gleft g;
    unsigned char i, n, me = bk + 1, att, def, z;

    memcpy (&x, xp, sizeof x);
    att = x.att;
    def = x.def;
    z = x.z;
    if (x.g | gany) {
        g.att = att;                            /* (The holds as it left them: part grapple's) */
        g.def = def;
        g.z = z;
        g.ff = x.ff;
        grip_left (&g, x.out);
        if (x.g) {
            x.fa = x.pa;                        /* (A throw's, a pin's fall its own words) */
            x.fd = x.pd;
        }
    }
    told (att, def, x.out, x.ff, x.wh & AW_FLEES ? EF_A_FLEES : 0);
    if (!def) {
        told_wait ();                           /* (A blow at the character, a line in hand: its words told before its
                                                **   tail, each fall, what it let go of, the venom (part limbs's and
                                                **   wdice's copies, some 70,000 cycles: dq0pcfelled's played "wait 1
                                                **   minute" at 91 bytes, lag 31,000, 98.6%, one18c's), not beside them) */
    }
    if (x.pa == POS_PRONE && x.fa != POS_PRONE && !(x.ff & (FF_A_DOWN | FF_A_DEAD))) {
        fell (att);                             /* (Every fall told as it falls, after the blow's words: a stumble's, a
                                                **   leg's wound's, a missile's, the attacker's or the defender's, seen
                                                **   or heard; its rise told once, later: 2026-10-30) */
    }
    if (x.pd == POS_PRONE && x.fd != POS_PRONE && !(x.ff & (FF_D_DOWN | FF_D_DEAD))) {
        fell (def);
    }
    if (x.dh) {
        drop_held (x.dh, 1);                    /* (Told after the blow, in the denizens' ring) */
    }
    for (i = 0; i < 2; ++i) {                   /* (Each actor's weapon let fall, its death: after the blow's words) */
        n = i ? def : att;
        if (n && (x.cd[i] || (x.ff & (i ? FF_D_DEAD : FF_A_DEAD)))) {
            if (n != me) {
                bd_to (n);
            }
            if (x.cd[i]) {
                den_word (x.wd[i], 0);
                look_more (0, LM_ROPES);        /* (Part den_drop read in, the first time: things.c's) */
                den_drop (x.cd[i] - 1);         /* (Its weapon on the floor, told: part den_limbs's) */
            }
            if (x.ff & (i ? FF_D_DEAD : FF_A_DEAD)) {
                den_died ();
            }
            if (n != me) {
                bd_to (me);
            }
        }
    }
    if (x.c & AF_NEWS) {
        news_ev ();                             /* (A venomous bite: its venom told after it, slice 4.3's; the last of
                                                **   the blow's, in the world's ring: the rest in the denizens', told
                                                **   first as the UI comes to this one, main.c's heard, however the
                                                **   tasks' timing falls.  Posted before what the bite made it drop, the
                                                **   two were told either way round: dq0lockquiet's -R 13, vera's) */
    }
}

/* A blow, att at def (any two: s_strike's, part fight_blows), struck and told (hit_told).  strike's result: 0xFF none
** struck */
static unsigned char __fastcall__ hit (unsigned char att, unsigned char def, unsigned char z)
{
    struct bx x;
    unsigned char r;

    if ((r = strike (att, def, z, &x)) == 0) {
        hit_told (&x);                          /* (Else none struck; or a turn spent, getting up, a weapon taken up: told) */
    }
    return r;
}

/* The character's blow struck (x: s_pc_strike's, part fight_blows), told, body bd the actor's put back */
void __fastcall__ s_pc_told (struct bx* x)
{
    hit_told (x);
    BD_PUT ();
    ++HUB->den_seq;                             /* (Changed: the world looks again at what the character sees) */
}

/* A blow at the character told (its events posted) with a line in hand at the real paces, the line held behind its round
** (fix2's): the world asleep till the UI has told it (its place in the denizens' ring, ui_dq, past it), an eighth of
** a second at most, so the part copied back after this one (den_bodies) and the world's next jobs (the clock's, the
** step's parts) are not in the UI's words' window, the line's first letter: dq0pcfelled's played "wait 1 minute",
** 802,032 cycles at lag 25,000, 82,000 of them the world's as the UI told the felling bite (one15c's).  Asked first as
** its words are posted, before its tail (hit_told's: each fall, what's let go of, the venom, part limbs's and wdice's
** copies), then again after the blow (one18c's); the hub's header in the window */
static void told_wait (void)
{
    unsigned char d, t = HY_TICK_HZ / 8;

    d = (unsigned char) HUB->dq_head;
    while (hub_map (0), HUB->tpr && HUB->ui_cmd && (signed char) (HUB->ui_dq - d) < 0 && --t) {
        hub_sleep (1);
    }
}

/* Actor def (0 the character, else its entry plus 1) on body bd's stratum and beside it (its square or one of the eight):
** 1, or 0 (gone, dead, apart).  The hub's header in the window after */
static unsigned char __fastcall__ near_by (unsigned char def)
{
    const struct actor* q;
    unsigned x, y;
    unsigned char s;

    hub_map (0);
    if (def) {
        q = &HUB->actor[(def - 1) & 7];
        s = q->state && q->sn == bd.sn;
        x = q->x;
        y = q->y;
    } else {
        s = HUB->pc.sn == bd.sn;
        x = HUB->pc.x;
        y = HUB->pc.y;
    }
    return s && (unsigned) (x - bd.x + 1) <= 2 && (unsigned) (y - bd.y + 1) <= 2;
}

/* A blow struck by body bd (entry bk) at def (0 the character, else an actor's entry plus 1: any foe, one16's), its aim z
** (its intent, I_ATTACK: part den_bodies's); a shot, AIM_SHOT, part missiles's (slice 4.7's) */
void __fastcall__ s_den_blow (unsigned char def, unsigned char z)
{
    const struct actor* q;

    hub_map (0);
    if (!(z & AIM_FIRE)) {
        blow_t = z & FW_FIRST ? 0 : bd.ready - HUB->round;    /* (Its moment: its intent's, its ready before part
                                                **   14 put its round on it; the engage test's blow first the clock's.  A
                                                **   missile's blow, its shot's, set as it was shot) */
    }
    if (!def && (slain || ((unsigned char) HUB->pcsum.cond & C_DEAD))) {
        return;                                 /* (The character dead of a blow this round: no more blows at its body) */
    }
    if (z & AIM_SHOT) {
        pc_shot (PS_DEN | def | (z & AIM_HARD ? PS_HARD : 0));   /* (Its shot or its throw at def, any actor (one17's):
                                                **   part shots's, 2026-10-30) */
        return;
    }
    if (!(z & AIM_FIRE) && !near_by (def)) {
        return;                                 /* (Its foe gone, or not beside it now: no blow, every foe's one rule, the
                                                **   character's at an actor its own, s_pc_blow's: one16's) */
    }
    if ((z & AIM_GRAPPLE) && (bd.pos != POS_PRONE || (z & 7) == GM_BREAK)) {
        hit (bk + 1, def, z);                  /* (Held, its try to break free; a creature's hold: no weapon drawn for it.
                                                **   Down, a hold's round its getting up first, as a blow's: one16b's) */
        return;
    }
    if (z & AIM_GRAPPLE) {
        z = Z_MID;                              /* (Its hold from the ground a blow's request: the referee's O_RISE) */
    }
    if (z & AIM_FIRE) {                         /* (A missile's blow, mshot set: wshoot.c's, part missiles's; its shooter
                                                **   bev's (any actor, the character too: one17's), a stray's too, at def;
                                                **   how it came out bev's, told: 0xFF none) */
        bev.x[1] = 0xFF;
        hit (bev.who, def, z & ~AIM_FIRE);
        mshot.kind = 0;
        return;
    }
    hub_map (0);
    if (HUB->agear[bk] & AG_SHOOTS) {
        pc_shot (PS_UNBOW);                     /* (A launcher in its hands let fall first: part shots's, asked only of one
                                                **   with a launcher or a thing to throw, the part's copy the dearer) */
    }
    hub_map (0);
    q = &HUB->actor[(def - 1) & 7];             /* (Its foe on its feet, awake and aware: engaged with it, a weapon drawn
                                                **   or taken up a grope, every actor's: one16b's) */
    dfight = def ? q->pos != POS_PRONE && q->doing < DO_DOWN && q->doing != DO_ROAM : HUB->pc.pos != POS_PRONE && !HUB->pc.doing;
    if (dfight && bd.arm && den_reach () && !G_OK (act_test (bk + 1, P_GROPE, 0))) {
        limb_news (WB_FUMBLES | (unsigned) bd.arm << 8, bk + 1);   /* (Its weapon let fall taken up a grope, before the
                                                **   referee's asked: failed, its round wasted, it lies there still) */
        dfight = 0;
        return;
    }
    if (!den_draw (0)) {                        /* (Its weapon drawn first, its hands empty: its round's, part den_things's) */
        hit (bk + 1, def, z);
        if (!def) {
            told_wait ();
        }
    }
    dfight = 0;
}


#pragma code-name (pop)
#pragma rodata-name (pop)

/* The character's blow at the actor it's posted (the world's ffoe): struck (pc_strike, part fight_blows), then told
** (pc_told, part blow_go), each part called from here, the main RAM's, neither the other: two part copies for it, not
** the three of part blow_go's calling part fight_blows and copied back after it (one16d, 2026-12-01: dq0fightcmd's
** "wait" at 37 bytes, lag 23,000, 92% of D17, its fight-on blow struck in the line's window from the main loop) */
unsigned char __fastcall__ pc_strike (struct bx* x);   /* (Their stubs) */
void __fastcall__ pc_told (struct bx* x);
#pragma code-name (push, "CODE")
void pc_blow (void)
{
    struct bx x;

    if (!pc_strike (&x)) {
        pc_told (&x);
    }
}
#pragma code-name (pop)

/* ==== Part grapple (2026-11-09: part fight_blows's room): grappling (HOUSE.md's grappling, the user's "full HarnMaster grappling":
** the hold the character has on a denizen, grip, kept as the blows leave it, a held one's intents its tries to break
** free, the hold let go) */
#pragma code-name (push, "SW_grapple_CODE")
#pragma rodata-name (push, "SW_grapple_RODATA")

/* Body bd's attack begun (s_den_intents' I_ATTACK, its doing not a fight's before it; at def, its aim z): a blow at the
** character, not a shot, told first as it closes with it (E_DEN's DE_CLOSES, the one sender's: "The bandit closes with
** you.", the character's own first words the other way round: the user's, 2026-11-17, every actor's first words by the
** same rows); not at one that's struck at the character already, nor at the one it's fighting, nor by one down (its
** blow a try to rise: "The orc king struggles, but can't get up."), nor by one whose engaging the character has just
** stopped its walk ("The cave adder engages you: you stop walking." alone: the user's, 2026-11-18).  A shot at the
** character, each one: "The bandit takes aim at you." (DE_AIMS, the character's "You take aim at ..." the other way
** round, 2026-11-18: wshoot.c's den_shot, as it shoots) */
static unsigned char engaged_by (void)          /* (Its engaging told in the world's last events: 1, or 0) */
{
    unsigned h = HUB->eq_head;
    unsigned char n;
    const struct msg* q;

    for (n = 0; n < 16 && h; ++n) {
        q = &HUB->eq[--h & (EQ_SIZE - 1)];
        if (q->t + 100 < HUB->now) {
            break;
        }
        if (q->kind == E_TASK && !q->who && E_TASK_TE (*q) == TE_ENGAGED && E_TASK_ENGAGED_BY (*q) == bk + 1) {
            return 1;
        }
    }
    return 0;
}

void __fastcall__ s_den_close (unsigned char def, unsigned char z)
{
    const struct actor* q = &HUB->actor[(def - 1) & 7];
    unsigned char b;

    hub_map (0);
    if ((z & AIM_SHOT) || (z & (AIM_GRAPPLE | 7)) == (AIM_GRAPPLE | GM_BREAK) || bd.pos != POS_STANDING) {
        return;                                 /* (A shot's its aim; a held one's try to break free no close-in) */
    }
    if (!def) {
        if (flast != bk + 1 && (HUB->pc_task.kind != LT_FIGHT || HUB->pc_task.foe != bk + 1) && !engaged_by ()) {
            den_told (DE_CLOSES, 1, bd.x, bd.y);
        }
        return;
    }
    b = q->doing != DO_FIGHT ? DX_BOUT | def << 4 : def << 4;    /* (Another actor: "The bandit closes with the giant
                                                **   rat.", seen, both; heard, at the bout's start alone, "You hear
                                                **   fighting ahead.", the user's, 2026-12-01: one16b's) */
    den_xs = b | (beat_seen (def) == 1);       /* (Its foe seen by the senses' own rule: dq0w.c's, hold round 4's) */
    den_told (DE_FIGHTS, LOUD_FIGHT, bd.x, bd.y);
}

/* Every hold's bits together (gany), and the character's the minds' to know (the world's gh[0]: a robbery's, 2026-11-23) */
static void gset (void)
{
    unsigned char i, n = 0;

    for (i = 0; i <= NACTORS; ++i) {
        n |= gh[i];
    }
    gany = n;
    hub_map (0);
}

/* Side s (0 the character, else an actor's entry plus 1) holder i's held one: 1 */
static unsigned char __fastcall__ held_of (unsigned char i, unsigned char s)
{
    return GRIP_OF (gh[i]) == (s ? s : GH_PC);
}

/* The holds as a blow left them (blow's: g its attacker, defender, aim and what it left them in; out how it came out):
** a grapple's (the aim's AIM_GRAPPLE) held, pinned, choked, thrown free, broken free, its holder the attacker (a held
** one's try to break free, the defender); the character's done with its move, its fight over (the world's act.cut: the
** hold got, a hold's own; the throw, the pin, the one choked senseless; broken free); and every hold let go that the one
** senseless or dead was in, holding or held (any holder, any held: one16b's) */
void __fastcall__ s_grip_left (const struct gleft* g, unsigned char out)
{
    unsigned char m = g->z & 7, i, *p;

    if (g->z & AIM_GRAPPLE) {
        p = &gh[m == GM_BREAK ? g->def : g->att];
        if (out == O_HOLD) {
            *p = g->def ? g->def : GH_PC;
        } else if (out == O_PINNED) {
            *p |= GH_PIN;
        } else if (out == O_CHOKED) {
            if ((*p & GH_CHOKED) != GH_CHOKED) {
                *p += 0x10;
            }
        } else if (out == O_THROWN || out == O_FREE) {
            *p = 0;
        }
        if (!g->att && (out == O_THROWN || out == O_PINNED || out == O_FREE || (out == O_HOLD && m == GM_HOLD) ||
            (g->ff & FF_D_DOWN))) {
            act.cut = 1;
        }
    }
    for (i = 0; i <= NACTORS; ++i) {
        if (((g->ff & (FF_A_DOWN | FF_A_DEAD)) && (i == g->att || held_of (i, g->att))) ||
            ((g->ff & (FF_D_DOWN | FF_D_DEAD)) && (i == g->def || held_of (i, g->def)))) {
            gh[i] = 0;
        }
    }
    gset ();
}

/* The one holding side s (0 the character, else an actor's entry plus 1), its holder plus 1; 0 none */
static unsigned char __fastcall__ holder (unsigned char s)
{
    unsigned char i;

    for (i = 0; i <= NACTORS; ++i) {
        if (held_of (i, s)) {
            return i + 1;
        }
    }
    return 0;
}

/* A held one's intent m (its holder h plus 1): but a wait, or a blow while it isn't pinned (or a look, a turn, a noise
** made, the character's), made its try to break free, its round (HOUSE.md's grappling, every held one's) */
static void __fastcall__ try_free (struct msg* m, unsigned char h)
{
    if (m->kind != I_WAIT && m->kind != I_ROUSE && m->kind != I_TURN && m->kind != I_LOOK && m->kind != I_NOISE &&
        (m->kind != I_ATTACK || (gh[h - 1] & GH_PIN) || (I_ATTACK_AIM (*m) & (AIM_SHOT | AIM_GRAPPLE)))) {
        m->kind = I_ATTACK;
        I_ATTACK_FOE (*m) = h - 1;
        I_ATTACK_AIM (*m) = AIM_GRAPPLE | GM_BREAK;
        I_ATTACK_SPLIT (*m) = 0;
    }
}

/* Body bd's intent m (part den_bodies's), any hold at all: its own hold let go as it moves off (a step, a dash, a climb,
** going), told; held (any holder), its holder gone or apart, let go; robbed as it's held (the character's robbery,
** 2026-11-23), as it is; else its try to break free, anything but a wait or a blow while it isn't pinned */
void __fastcall__ s_grip_held (struct msg* m)
{
    unsigned char h, k = m->kind;
    unsigned x, y;

    if (gh[bk + 1] && (k == I_STEP || k == I_GOTO || k == I_CLIMB || k == I_LEAVE || k == I_ENTER || !bd.state)) {
        grip_off ((bk + 1) << 4 | (k != I_LEAVE && k != I_ENTER && bd.state));
    }
    if ((h = holder (bk + 1)) == 0) {
        return;
    }
    hub_map (0);
    if (h > 1) {
        x = HUB->actor[h - 2].x;
        y = HUB->actor[h - 2].y;
        k = HUB->actor[h - 2].state && HUB->actor[h - 2].sn == bd.sn;
    } else {
        x = bpx;
        y = bpy;
        k = bps == bd.sn;
    }
    if (m->kind == I_LEAVE || m->kind == I_ENTER || !bd.state || !k || (unsigned) (bd.x - x + 1) > 2 ||
        (unsigned) (bd.y - y + 1) > 2) {
        gh[h - 1] = 0;
        gset ();
    } else {
        try_free (m, h);
    }
}

/* The character's intent m (intent's, any hold at all): its own hold let go as it moves off (a walk, a step, a climb, a
** take, a close-in, a disengage, a journey), told; held, its try to break free as an actor's (try_free's) */
void __fastcall__ s_grip_moved (struct msg* m)
{
    unsigned char h;

    if (grip && IS_MOVE (m->kind)) {
        grip_off (1);                           /* (Moving off: the hold let go, told; HOUSE.md's grappling) */
    }
    if ((h = holder (0)) != 0) {
        try_free (m, h);
    }
}

/* A hold let go (t: its holder times 16, 0 the character, else an actor's entry plus 1; | 1 told): the player's "let go",
** the character or an actor moving off from the one it holds: told (E_FIGHT O_LETGO, its attacker the holder, its defender
** the one let go, the ring's record their names; the character holding none, none: "You aren't holding anyone."), else
** quietly.  Its event as told's (part fight_blows's), no blow at the character in it */
void __fastcall__ s_grip_off (unsigned char t)
{
    unsigned char h = t >> 4, k = GRIP_OF (gh[h]), i;
    char nm[2][sizeof HUB->actor[0].name];      /* (On the C stack: the hub's not in the window as it's written) */
    struct actor* a;
    struct fight* f;

    gh[h] = 0;
    gset ();
    if (!(t & 1)) {
        return;
    }
    k = k == GH_PC ? 0 : k;
    a = &HUB->actor[((h ? h : k) - 1) & 7];
    for (i = 0; i < 2; ++i) {
        memcpy (nm[i], HUB->actor[((i ? k : h) - 1) & 7].name, sizeof nm[0]);
    }
    bev.kind = E_FIGHT;
    bev.who = h;
    E_FIGHT_DEF (bev) = k;
    E_FIGHT_LOUD (bev) = 0;
    E_FIGHT_SX (bev) = a->x;
    E_FIGHT_SY (bev) = a->y;
    bev.t = HUB->now;
    E_FIGHT_SN (bev) = a->sn;
    E_FIGHT_OUT (bev) = O_LETGO;
    E_FIGHT_FF (bev) = 0;
    E_FIGHT_WORDS (bev) = fring | ef_seen (h | k << 8);
    f = FIGHT_AT + fring;
    hub_map (DEN_BANK);
    memset (f, 0, sizeof *f);
    if (h) {
        memcpy (f->att, nm[0], sizeof f->att);
    }
    if (k) {
        memcpy (f->def, nm[1], sizeof f->def);
    }
    hub_map (0);
    hub_devent (&bev);
    if (h && !k) {
        hub_ring (T_UI);                        /* (The character let go of: the UI woken to tell it, as a blow at it) */
    }
    fring = (fring + 1) % NFIGHTS;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part robbery's (part fight_blows's room, 2026-10-29; part shots's till 2026-10-30, the missiles' room: dq0w.cfg's SW_robbery): a robbery */
#pragma code-name ("SW_robbery_CODE")
#pragma rodata-name ("SW_robbery_RODATA")

static struct item* p;

extern struct comp crow;                        /* (things.c's, the main RAM's: a compartment's row, comp_of's) */
unsigned char __fastcall__ icomp (unsigned i);  /* (things.c's: thing i's compartment in what holds it, its row in crow) */

/* The referee's test, every actor's (acts.h's act_test: the one sender by who, the act table's stage 1, 2026-11-19;
** s_den_test, an actor's, and things.c's tested, the character's, before): who's (0 the character: its stress, the tool
** it wants, the referee's, in SLOT_UI, the things' channel the UI waits on; else an actor's entry plus 1, by its sheet,
** in SLOT_WORLD), for p, the steps the better: its grade, or -100 the tool it wants none (the
** referee's CANT: lockpicks) */
#pragma code-name (push, "SW_lid_CODE")         /* (Part lid's, the lid deed's, one7's: part robbery's room) */
#pragma rodata-name (push, "SW_lid_RODATA")
signed char __fastcall__ s_act_test (unsigned char who, unsigned char p, signed char steps)
{
    struct req* r;
    signed char g;
    unsigned char s = who ? SLOT_WORLD : SLOT_UI;

    hub_map (0);
    r = &HUB->slot[s];
    r->kind = RS_TEST;
    r->actor = who;
    RS_TEST_PURPOSE (*r) = p;
    RS_TEST_HOW (*r) = 0;
    RS_TEST_STEPS (*r) = steps;
    r = hub_ask (s);
    g = RS_TEST_CANT (*r) ? -100 : RS_TEST_GRADE (*r);
    r->state = REQ_FREE;
    return g;
}


/* An act's noise at square x, y (the act table's row ac: its loudness, the character's NZ_*, an actor's told), every
** actor's (acts.h's act_noise: the one sender by who, the act table's stage 1, 2026-11-19): the character's an E_NOISE
** (the minds hear it by the one rule, the sound task plays it); an actor's, body bd's, told as the row says (wport.c's
** den_told, the one sender of an actor's work: an E_DEN's DE_*, or its kind's den form, the character's own outcome,
** den_out's if it's set; told if seen, else heard; its door's square's DT_DOOR when it's not where it stands).  None if the row's is none.  Its row's time (ACT_STEP's flag and all: its caller's to spend); the hub's
** header in the window after */
unsigned __fastcall__ s_act_noise (unsigned char who, unsigned char ac, unsigned x, unsigned y)
{
    struct actq q;                              /* (On the C stack: den_told swaps this part out) */
    struct msg m;

    act_get (q, ac);
    if (den_out) {
        q.r.den = den_out;                      /* (A spell's grade, wdig.c's: told by it) */
        den_out = 0;
    }
    if (!q.r.loud) {
        hub_map (0);
        return q.r.time;
    }
    if (who) {
        den_told (q.r.den | (unsigned) q.r.told << 8, q.r.loud | (x != bd.x || y != bd.y ? DT_DOOR : 0),
            x, y);
        return q.r.time;
    }
    hub_map (0);
    m.kind = E_NOISE;
    m.who = 0;
    E_NOISE_LOUD (m) = q.r.loud;
    E_NOISE_WHAT (m) = q.r.noise;
    E_NOISE_SX (m) = x;
    E_NOISE_SY (m) = y;
    m.t = HUB->now;
    hub_event (&m);
    return q.r.time;
}

#pragma code-name (pop)
#pragma rodata-name (pop)
unsigned __fastcall__ s_tool_of (unsigned char who, unsigned char k, unsigned id);   /* (wport.c's, this part's) */
unsigned char __fastcall__ comp_of (unsigned k, unsigned char c);   /* (things.c's: kind k's compartment c, its row in crow) */

/* The lid deed, every actor's (the one-path rewrite's step 3, one7, 2026-11-28: one-path.md's 3.2 and 3.3, its 1.1's last
** row: things.c's s_shut_work, the character's, wfight.c's den_pry, an actor's reach into a box, and wthings.c's got_at,
** the character's into a denizen's, three codes before): compartment cc (0 its first) of thing n, worked by actor who
** (0 the character; else body bd, its entry plus 1) as w says: PA_OPEN, PA_CLOSE, PA_LOCK (its key), PA_UNLOCK (its key
** if one fits, else picked with its lockpicks: the verb's one meaning, the doors' too), PA_PICK (picked, no key tried),
** PA_FORCE; | LD_DONE, a timed work's end (a lock picked, forced: its test made now); | LD_PLAN, asked only (nothing
** changed, no noise, no test: the character's reach steps to come first, s_shut_work's).  Its key and its lockpicks
** the actor's own (tool_of, every actor's: T1), none carried refused before the referee's asked; its tests the
** referee's by the actor's sheet (act_test, the steps by the thing's make); its noise and its time the act table's row
** (lid, lidkey, lidpick, lidforce: act_noise, every actor's, as it's done).  A timed work begun, its kind in wk.task
** (LT_PICK, LT_FORCE: the actor's slot's, its caller's, Ti2), its test at its end.  Opened, what lay on its lid slid off
** (an actor's untold; the character's its caller's to tell, wk.climb, after the deed's words).  Out: the words' SA_*
** (LD_NONE none), wk.out IR_OK done or begun (IR_NO refused: nothing done, no time, Ti1), wk.tt its time (its caller's
** to spend), wk.link 1 its key turned (the character's reach: rs_tool), wk.open 1 what it shows to be told.  Its locals
** its part's own (the part's room), none needed after a part's called (slide, an actor's noise: their own parts) */
#pragma code-name (push, "SW_lid_CODE")
#pragma rodata-name (push, "SW_lid_RODATA")
#pragma bss-name (push, "SW_lid_RODATA")
unsigned char __fastcall__ s_lid_deed (unsigned char who, unsigned n, unsigned char cc, unsigned char w)
{
    static struct item* q;
    static unsigned id, kn;
    static unsigned char k, s, os, c, h, sh, fu, ql, wd, v, d, pl, pk;
    unsigned char say, ac = AC_LID;             /* (Its words and its row: on the C stack, past the parts called) */

    v = w & LD_VERB;
    d = w & LD_DONE;
    pl = w & LD_PLAN;
    q = item_at (n);
    k = q->kind;
    sh = s = q->shut;
    fu = q->fuel;
    ql = q->quality / 3;
    wd = q->mat == MT_WOOD;
    id = q->id;                                 /* (Its lock's: a key's size and thick that fit it, HOUSE.md's) */
    hub_map (KIND_BANK);
    c = (CATALOGUE[k].keeps & KF_CLOSES) >> 5;
    h = (CATALOGUE[k].flags & K_CONTAINER) != 0;
    wk.out = IR_NO;
    wk.task = wk.open = wk.link = wk.climb = 0;
    wk.tt = 0;
    if (cc) {                                   /* (A compartment past its first: its own closing, its lock (a drawer's,
                                                **   its holder's key: CC_LOCK), its state in its holder's shut and fuel,
                                                **   items.h's CS_*) */
        comp_of (k, cc);
        if ((crow.noun & CC_INNER) && (sh & IS_CLOSED)) {
            return SA_SHUT;                     /* (A false bottom, its holder closed: reached through it) */
        }
        c = (crow.keeps & KF_CLOSES) >> 5;
        fu >>= (cc - 1) * 4;
        s = (sh & IS_SHUT_C (cc) ? IS_CLOSED : 0) | (crow.noun & CC_LOCK ? IS_LOCK : 0) | (fu & CS_LOCKED ? IS_LOCKED : 0) |
            (fu & CS_BURST ? IS_BURST : 0);
    }
    os = s;
    if (!c) {
        return h ? SA_NO_LID : v == PA_CLOSE ? SA_NO_CLOSE : SA_NO_OPEN;
    }
    --c;
    if ((pk = v == PA_PICK) != 0) {
        v = PA_UNLOCK;                          /* ("Pick the lock": picked, no key tried, the user's, 2026-11-17) */
    }
    if ((v == PA_LOCK || v == PA_UNLOCK) && (s & (IS_LOCK | IS_BURST | IS_CLOSED)) == (IS_LOCK | IS_CLOSED) &&
        ((s & IS_LOCKED) != 0) == (v == PA_UNLOCK) && !pk && (kn = s_tool_of (who, KI_KEY, id)) != 0) {
        if (!who) {
            rs_tool = kn;                       /* (Its key got out first, the character's reach: a tool's steps) */
        }
        wk.link = 1;
        s ^= IS_LOCKED;                         /* (With its own key: no test, a few seconds) */
        say = v == PA_LOCK ? SA_LOCK : SA_UNLOCK;
        ac = AC_LIDKEY;
        goto done;
    }
    if (v == PA_LOCK) {
        return !(s & IS_LOCK) ? SA_NO_LOCK : s & IS_BURST ? SA_LOCK_BROKE : s & IS_LOCKED ? SA_LOCKED_ALREADY : SA_NO_KEY;
    }
    say = LD_NONE;
    if (v == PA_CLOSE) {
        if (s & IS_CLOSED) {
            return SA_CLOSED_ALREADY;
        }
        s |= IS_CLOSED;
        say = SA_CLOSE + c;                     /* (Closed, tied shut, stoppered) */
    } else if (!(s & IS_CLOSED)) {
        return v == PA_UNLOCK && (s & IS_LOCK) ? SA_IS_OPEN : SA_OPEN_ALREADY;
    } else if (v == PA_UNLOCK) {
        if (!(s & IS_LOCKED)) {
            return s & IS_LOCK ? SA_NOT_LOCKED : SA_NO_LOCK;
        }
        kn = !pk && s_tool_of (who, KI_KEY, 0xFFFF);   /* (Keys, but none that fits) */
        if (!s_tool_of (who, KI_LOCKPICKS, 0) ||       /* (No lockpicks carried: refused before the referee's asked, T1) */
            (!pl && (signed char) (fu = s_act_test (who, P_PICKLOCK, -1 - (signed char) ql)) == -100)) {
            return kn ? SA_NO_FIT : SA_NO_PICKS;     /* (The referee's own CANT, after) */
        }
        ac = AC_LIDPICK;                        /* (A minute a try, as a door's, a long task, its test made again at its
                                                **   end: its scratching at the lock) */
        if (!d) {
            wk.task = LT_PICK;
        } else if ((signed char) fu > 0) {
            s &= ~IS_LOCKED;
            say = SA_PICKED;
        } else {
            ac = AC_LID;
            say = SA_NOT_PICKED;
        }
    } else if (s & IS_LOCKED) {
        if (v != PA_FORCE) {
            return SA_LOCKED;
        }
        if (!d) {
            ac = AC_LIDFORCE;                   /* (Loud: a lock burst, or a lid wrenched at, ten seconds' of it, its
                                                **   test at its end) */
            wk.task = LT_FORCE;
        } else if (!pl && s_act_test (who, P_FORCE, (wd ? 0 : -2) - (signed char) ql) > 0) {
            s = (s & ~(IS_LOCKED | IS_CLOSED)) | IS_BURST;
            say = SA_FORCED;
            wk.open = 1;
        } else {
            say = SA_NOT_FORCED;
        }
    } else {
        s &= ~IS_CLOSED;                        /* (Opened; forced open, one not locked: what it shows told) */
        say = SA_OPEN + c;                      /* (Opened, untied, unstoppered) */
        wk.open = 1;
    }
done:
    wk.out = IR_OK;
    if (pl) {
        return say;
    }
    if (cc) {
        q = item_at (n);                        /* (A compartment's state back: its closed bit, its lock's) */
        q->shut = (q->shut & ~IS_SHUT_C (cc)) | (s & IS_CLOSED ? IS_SHUT_C (cc) : 0);
        q->fuel = (q->fuel & ~CS_AT (cc, CS_LOCKED | CS_BURST)) | CS_AT (cc, (s & IS_LOCKED ? CS_LOCKED : 0) |
            (s & IS_BURST ? CS_BURST : 0));
    } else {
        for (h = 1; (s & IS_CLOSED) && comp_of (k, h); ++h) {
            if (crow.noun & CC_INNER) {
                s |= IS_SHUT_C (h);             /* (Closed, what's reached through it closed with it: a false bottom) */
            }
        }
        item_at (n)->shut = s;
        if ((os & IS_CLOSED) && !(s & IS_CLOSED) && comp_of (k, 1)) {
            if (who) {
                slide (n | SL_QUIET);           /* (Opened: what's on its lid slides off, an actor's untold, as its
                                                **   opening is: the user's, 2026-11-17) */
            } else {
                wk.climb = 1;                   /* (The character's told after the deed's words: its caller's) */
            }
        }
    }
    if (who) {
        wk.tt = s_act_noise (who, ac, bd.x, bd.y);   /* (Its row: its noise as it's done, its time) */
    } else {
        hub_map (0);
        wk.tt = s_act_noise (0, ac, HUB->pc.x, HUB->pc.y);
    }
    hub_map (0);
    return say;
}
#pragma bss-name (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)
#pragma code-name (push, "SW_den_free_CODE")    /* (A robber's reach into a box, s_den_pry and its lock's work begun:
                                                **   part den_free's, part robbery's room for every robber's and every
                                                **   giver's, one17c's) */
#pragma rodata-name (push, "SW_den_free_RODATA")

/* A lock's timed work on a robbery's way (the lid deed's wk.task) begun as the robber's long task, its slot's (Ti2: one
** system for every actor, broken off by a blow, B3, as the doors' are): body bd's the hub's dtask (DT_LID: its end the
** world's, wlimbs.c's den_tasks, the robbery again then); the character's its own slot (dq0w.c's lid_begun: at its end
** its robbery of body bd again).  Its time spent (the deed's row's), its noise made already */
void __fastcall__ lid_begun (unsigned char lt, unsigned t, unsigned char how);   /* (Part door_work's: dq0w.c) */
static void __fastcall__ pry_begun (unsigned char who, unsigned char how)
{
    unsigned char f = (wk.task == LT_FORCE ? PR_FORCED : PR_PICKED) | (how & (PR_QUIET | PR_VIC (15)));   /* (Its victim
                                                **   kept, a robber's: one17's) */
    unsigned t = (unsigned) wk.tt;

    if (!who) {
        lid_begun (wk.task, t, f);
        return;
    }
    spend (who, t);
    hub_map (0);
    HUB->dtask[bk].verb = DT_LID;
    HUB->dtask[bk].at = f;
    t_due (HUB->dtask[bk].end = (unsigned) HUB->now + t);
}

/* Compartment cc of thing h on a robbery's way opened by actor who, by the lid deed: locked, its key, else its lockpicks
** (a picking begun), else, but PR_QUIET (a robbery unawares, a filch), forced (a forcing begun); its picking's or its
** forcing's end come (pr_end's), its test made now: picked, else forced (begun), else left; burst, opened.  1 open
** now, 0 left, 2 a timed work begun.  The key's time spent; an opening's the robbery's own (its reach's rounds: a
** robber's), the character's owed its reach (rtime, rsteps: got_at's before) */
static unsigned char __fastcall__ pry_one (unsigned char who, unsigned h, unsigned char cc, unsigned char how)
{
    unsigned char r = LD_NONE, e = pr_end;
    struct item* q = item_at (h);

    if (cc ? q->fuel & CS_AT (cc, CS_LOCKED) : q->shut & IS_LOCKED) {
        pr_end = 0;                             /* (Its end's test the first lock's met, this one's) */
        wk.out = IR_NO;
        if (!(e & PR_FORCED)) {
            r = lid_deed (who, h, cc, PA_UNLOCK | (e & PR_PICKED ? LD_DONE : 0));
        }
        if (wk.out != IR_OK || r == SA_NOT_PICKED) {
            if (how & PR_QUIET) {
                return 0;
            }
            r = lid_deed (who, h, cc, PA_FORCE | (e & PR_FORCED ? LD_DONE : 0));
            if (wk.out != IR_OK || r == SA_NOT_FORCED) {
                return 0;                       /* (Held: left, locked) */
            }
        }
        if (wk.task) {
            pry_begun (who, how);
            return 2;
        }
        if (who) {
            spend (who, wk.tt);                 /* (Its key turned: its row's time) */
        } else {
            rtime += (unsigned) wk.tt;
        }
    }
    if (lid_deed (who, h, cc, PA_OPEN) != SA_OPEN_ALREADY && !who) {
        rtime += (unsigned) wk.tt;              /* (Opened, a tie untied, a lid lifted: the lid row's time, the
                                                **   character's reach owed) */
        ++rsteps;
    }
    return 1;
}

/* Thing n, in another, reached by a robber: who (0 the character, robbing body bd; else body bd, robbing the character),
** through each compartment on its way out (the user's, 2026-11-17: its reach respects compartments as the character's
** does): a hidden one it doesn't know of none of its (the character's those it hasn't found; a robber's any: it
** hasn't searched); a closed one opened by the lid deed (pry_one), a false bottom's holder's lid first (CC_INNER: its
** holder's inside reached through first, the character's rule).  1 reached, 0 left, 2 a lock's timed work begun on the
** way (the rest of the robbery at its end).  PR_LOOK, a take's (wtake.c's take rule, every actor's: the character's own rule,
** things.c's get, "The case is closed."; one-path.md 3.3's validation, a closed container): nothing opened, a closed one
** on the way 0, one the character hasn't found 0 (a take reached through each closed lid before, PR_TIMED).  The robbery's, every robber's (s_den_rob; s_den_robbed and got_at's before, the
** character's: a lock left shut, one-path.md 5's divergence 5) */
unsigned char pr_end;
unsigned char __fastcall__ s_den_pry (unsigned char who, unsigned n, unsigned char how)
{
    struct item* q;
    unsigned c, h;
    unsigned char cc, in, r, sc;

    for (c = n; item_at (c)->where == IW_ITEM; c = h) {
        h = item_at (c)->x;
        cc = icomp (c);                         /* (Its compartment, its row in crow) */
        q = item_at (h);
        if (cc && (who ? crow.noun & CC_HIDDEN : CS_UNSEEN (crow.noun, q->fuel, cc))) {
            return 0;
        }
        sc = IS_SHUT_C (cc);
        in = cc && (crow.noun & CC_INNER) && (q->shut & IS_CLOSED);
        if (in && (r = pry_one (who, h, 0, how)) != 1) {
            return r;
        }
        if ((item_at (h)->shut & sc) && (r = pry_one (who, h, cc, how)) != 1) {
            return r;
        }
    }
    return 1;
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ---- A closed container on a take's way or a put's (WORLD-MODEL.md's Ac5, the user's, 2026-11-28: DECISIONS.md 2589;
** one7's "no take reaches through a closed compartment" before): THE ONE RULE, every actor's (things.c's take_from and
** stow, the character's; wthings.c's den_got and put, an actor's; wtake.c's take rule asks it).  Compartment cc of thing
** c (what a thing's taken from, or put in; a false bottom's, its holder's lid), closed, opened by actor who (0 the
** character, else body bd) by the lid deed: unlocked first with its key if it's locked and the actor carries the key
** that fits (its own lock, no test); never picked nor forced (their own deeds).  After the take or put, way_close closes
** it again, its lock turned again if its key was (left as found).  Each part its own row's time and noise (lid, lidkey:
** the lid deed's): an actor's spent (its ready), the character's on its handling's if it's done (things.c's took).
** Every level on the way the same (a thing in a sack in a closed chest: the chest opened, then the sack, the sack closed
** first after; one9's).  Refused, nothing done, no time (Ti1): locked with no key; a refused handling's way no time either.  The character's told by the lid deed's words, into the hub's text ("You unlock
** the case with its key. You open the case." ... "You close the case. You lock the case with its key."; refused, "The
** case is locked.", "The backpack is closed.") */
unsigned way_t;                                 /* (The way's opening time, way_close's: the main RAM's) */
static unsigned wh;                             /* (The way's level: its thing, its compartment, its actor, way_at's;
                                                **   the main RAM's, kept across the lid deed's part, part lid's) */
static unsigned char wc, wo;
#pragma code-name (push, "SW_way_CODE")         /* (Part way's, one9's: part lid's room, every level's) */
#pragma rodata-name (push, "SW_way_RODATA")
#pragma bss-name (push, "SW_way_RODATA")

void __fastcall__ put (const char* s);          /* (tlist.s's: the hub's text, the words put after what's there) */
unsigned char __fastcall__ den_means (unsigned char ac);   /* (Part den_acts's: body bd's means for act row ac, B8) */
unsigned char __fastcall__ in_shut (unsigned i);    /* (things.c's: thing i's compartment in what holds it closed) */
extern unsigned took;
extern unsigned char rs_st;
extern char* tp;
extern char* tpe;
extern unsigned char put_bank;
static char wwb[21];
extern const char cnouns[NCN][CN_LEN];          /* (kinds.c's: the compartments' own names, the catalogue's bank's) */

/* Level l of the way into compartment a >> 4 & 15 of thing c (0 that one; 1 the one c is in, its holder's; ...), for
** actor a & 15: wh its thing, wc its compartment (a false bottom's, its holder's lid: 0), wo the actor; 0 none so far out
** (c lies on a square, is carried or worn) */
static unsigned char __fastcall__ way_at (unsigned c, unsigned a, unsigned char l)
{
    unsigned char cc = a >> 4 & 15;

    wo = a & 15;
    for (; l; --l) {
        if (item_at (c)->where != IW_ITEM) {
            return 0;
        }
        cc = icomp (c);
        c = item_at (c)->x;
    }
    wh = c;
    wc = cc && comp_of (item_at (c)->kind, cc) && (crow.noun & CC_INNER) ? 0 : cc;
    return 1;
}

/* Its lid deed w (0xFF none: its refusal sa told), and the character's words of it (the deed's, thing h's name): its time
** (spent with the handling's, way_close's, if it's done: Ti1) */
static unsigned __fastcall__ way_do (unsigned char w, unsigned char sa)
{
    unsigned h = wh;
    unsigned char who = wo, k;

    if (w != 0xFF) {
        sa = s_lid_deed (who, h, wc, w);
    }
    if (!who) {
        if (w == PA_CLOSE || w == PA_LOCK) {
            put (" ");                          /* (After the handling's words) */
        }
        k = item_at (h)->kind;
        wwb[0] = sa & 0x80 ? SAY_AT2 : SAY_AT;
        wwb[1] = sa | 0x80;
        wwb[2] = SAY_SEP;                       /* (Its name its obj: "The backpack is closed."; else its text: a
                                                **   compartment's own, "the side pocket", else its kind's) */
        if (wc && comp_of (k, wc) && *cnouns[crow.noun & CN_MASK]) {
            memcpy (wwb + 2 + (sa == SA_SHUT), cnouns[crow.noun & CN_MASK], 15);
        } else {
            hub_map (KIND_BANK);
            memcpy (wwb + 2 + (sa == SA_SHUT), CATALOGUE[k].name, 14);
        }
        wwb[18] = 0;
        k = strlen (wwb);
        wwb[k] = SAY_SEP;
        wwb[k + 1] = sa == SA_SHUT ? 0 : SAY_SEP;
        wwb[k + 2] = 0;
        put (wwb);
        if (w == PA_OPEN && wk.climb) {
            put (".");                         /* (What lay on its lid slides off as it opens, told: T2) */
            slide (h);
        }
        put (w == PA_OPEN ? ". " + wk.climb : w == PA_UNLOCK ? " " : "");   /* (Before the handling's words) */
        if (hmode & HQ_COUNT) {
            wend = tp;                          /* (A count's: its way's words kept, s_moved's) */
        }
    }
    hub_map (0);
    return w != 0xFF ? (unsigned) wk.tt : 0;
}

/* The way opened (a: who | the compartment << 4; | WAY_PLAN asked only), each level closed on it (a thing in a sack in a
** chest: Ac5's every level, one9's), outermost first, innermost last opened: way_close's a, its low byte; its high byte
** each level's bit (WAY_LV at most: level l 1 << l opened, 0x10 << l unlocked; 0 all open already); WAY_NO refused,
** nothing done (a level locked with no key, one further out than WAY_LV closed, a body with no means for a lid: B8's).
** A count's (HQ_COUNT, the character's) the way it keeps open the same, none opened again */
void __fastcall__ s_way_close (unsigned c, unsigned a);
unsigned __fastcall__ s_way_open (unsigned c, unsigned a)
{
    unsigned char r, m = 0, l, pl = (a & WAY_PLAN) != 0;
    unsigned t;

    a &= 0xFF;
    if (!(a & 15) && (hmode & HQ_COUNT) && (t = wpend_a) != 0) {
        if (wpend_c == c && (unsigned char) t == a) {
            way_t = 0;
            return t & ~WAY_DONE;               /* (Kept open, a count's: none opened again) */
        }
        wpend_a = hmode = 0;                       /* (Another's: that one closed first) */
        s_way_close (wpend_c, t);
        hmode = HQ_COUNT;
    }
    for (l = 0; way_at (c, a, l); ++l) {
        r = s_lid_deed (wo, wh, wc, PA_OPEN | LD_PLAN);
        if (r == SA_LOCKED) {
            if (l < WAY_LV && s_lid_deed (wo, wh, wc, PA_UNLOCK | LD_PLAN) == SA_UNLOCK) {
                m |= 0x11 << l;
            }
        } else if (r >= SA_OPEN && r <= SA_UNSTOPPER) {
            if (l < WAY_LV) {
                m |= 1 << l;
            } else {
                r = SA_SHUT;                    /* (Too far out: one closed further than WAY_LV, refused) */
            }
        }
        if ((r == SA_LOCKED || r == SA_SHUT) && !(m >> l & 1)) {
            if (!pl) {
                way_do (0xFF, r);               /* ("The case is locked."; "The chest is closed.") */
            }
            return WAY_NO;
        }
        if ((m >> l & 1) && wo && !den_means (m >> l & 0x10 ? AC_LIDKEY : AC_LID)) {
            return WAY_NO;                      /* (No means for its lid: a beast's mouth opens none, B8) */
        }
    }
    way_t = 0;
    if (!pl) {
        for (l = WAY_LV; l--; ) {
            if (m >> l & 1) {
                if (m >> l & 0x10) {
                    way_at (c, a, l);
                    way_t += way_do (PA_UNLOCK, 0);
                }
                way_at (c, a, l);               /* (Again: part lid copied in again on the deed's way, its own data) */
                way_t += way_do (PA_OPEN, 0);
            }
        }
    }
    return a | (unsigned) m << 8;
}

/* The way closed again after (a: way_open's; | WAY_DONE the handling done), innermost first, each lock turned again with
** its key: left as found.  The handling done, the way's time both ways spent with it, the actor's (the character's on
** its handling's, took); refused, none (Ti1: a refused deed costs nobody time, every actor's, one9's), the character's
** a step of the reach begun first, no words (its own, its handling asked again).  A count's (HQ_COUNT) kept open till
** its last (s_moved's), its opening's time the count's */
void __fastcall__ s_way_close (unsigned c, unsigned a)
{
    unsigned t = 0;
    unsigned char l, m = a >> 8 & 0x77;

    if (!(a & 15) && (hmode & HQ_COUNT) && m && !rs_st) {
        if (a & WAY_DONE) {
            took += way_t;
        }
        way_t = 0;
        wpend_c = c;
        wpend_a = a | (wpend_a & WAY_DONE);
        return;
    }
    for (l = 0; l < WAY_LV; ++l) {
        if (m >> l & 1) {
            way_at (c, a, l);
            t += way_do (PA_CLOSE, 0);
            if (m >> l & 0x10) {
                way_at (c, a, l);
                t += way_do (PA_LOCK, 0);
            }
        }
    }
    if (a & WAY_DONE) {
        t += way_t;
        if (a & 15) {
            spend (a & 15, t);
        } else {
            took += t;
        }
    } else if (!(a & 15) && rs_st) {
        put_bank = UI_BANK;                     /* (The text begun again: things.c's text_new) */
        hub_map (UI_BANK);
        tp = UIREC->things_text;
        tpe = tp + sizeof UIREC->things_text - 1;
        *tp = 0;
    }
    way_t = 0;
    hub_map (0);
}

#pragma bss-name (pop)
#pragma code-name (pop)
#pragma rodata-name (pop)

#define WSLOT           (HUB->slot[SLOT_WORLD])
/* The robbery by body bd (its intent, I_ROB: part den_bodies's; a robber's, kinds.txt's ways r), or by the character
** (its intent the UI's, who 0: "rob the bandit", "filch from the bandit", one17b's; body bd its victim then) of its victim (I_ROB's
** victim: 0 the character, else an actor plus 1, any actor: one17's, the one-path rewrite's step 9), judged by the world for
** every robber and every victim (WORLD-MODEL.md's B6, B3, B8):
**   - its means: the rob row's hands, the filch row's hand (a beast's mouth robs nobody: B8), else refused, no time (Ti1);
**   - its victim beside it and helpless (senseless, held: B6), robbed with no contest; asleep or lying at rest (B3: the
**     asleep hear by half), the robber's Legerdemain (P_FILCH, its sheet) against the victim's hearing (P_NOTICE_SOUND,
**     its own): the better the victim's, caught at it, nothing taken, the victim woken and the robber's mind told (the
**     hub's dig_t, TW_CAUGHT); awake and free, refused, no time;
**   - a round's work (the rob row's: the round's and its reach's, a round a reach step more past the first).
** What it takes: what the victim holds (but a light lit: the robber leaves it its light) and its coins (wherever it keeps
** them that it can get into, by their compartments' rules: den_pry's, 2026-11-17); x[3] RB_PURSE (a filch), its coins
** alone; carried off on the robber's body (the user's C10, 2026-11-23: by the carry every actor's, wthings.c's, coins its
** purse, its pack, a hand; no room for it there, hung in its belt as a hung thing is (IW_ITEM, the belt its holder: T1,
** a thing is somewhere, never on a body in nothing: invknown.txt's loose, one16c's); one with no things of its own sets it
** down at its feet), marked its takings (items.h's I_LOOT: put by at its lair as it gets there, its mind's I_STASH; one
** killed on the way gives them back); the referee told at once what's to hand now and the load left, each side's (RS_EQUIP
** 2; the user's, 2026-10-22, "Weight should be recounted immediately after a robbery").  Told: the character robbed (E_TASK
** TE_ROBBED, b the robber plus 1; w1's high byte the how: RB_PURSE, RB_CAUGHT, RB_ASLEEP), if anything was taken or it
** was caught; an actor robbed, as it's seen (E_BEAT WB_ROBS: "The bandit goes through the giant rat's things."); the
** character's robbery told it (E_TASK TE_FETCHED: FT_ROBS, each thing FT_STOLEN, none FT_BARE; refused, FT_ROBFAR,
** FT_AWAKE), its time its one spend; caught by an actor victim, told as a blow (FO_CAUGHT: "You are caught going
** through the bandit's things!"), the victim's mind's to take to heart (the minds' fought) */
unsigned char __fastcall__ den_carry (unsigned n, unsigned char hand_first);    /* (Part den_acts's: wthings.c) */
void __fastcall__ den_hold (unsigned n, const struct actor* a, unsigned char f);
void den_equip (void);                          /* (Part den_things's, wlimbs.c's: body bd's things told the referee) */
extern unsigned char den_eq_all;
unsigned char __fastcall__ den_means (unsigned char ac);   /* (Part den_acts's: body bd's means for act row ac, B8) */
#pragma code-name (push, "SW_robbery_CODE")     /* (Part robbery's, every robber's robbery judged (one17b's: part den_store's
                                                **   room, the character's robbery's its own since) */
#pragma rodata-name (push, "SW_robbery_RODATA")
void __fastcall__ den_putin (unsigned n, unsigned c, unsigned char cc);   /* (Part den_acts's: wthings.c) */
#define TPRIM_ABOUT                             /* (t_about, this part's own copy: tprim.h's) */
#include "tprim.h"

/* Victim v (0 the character, else an actor plus 1) beside its robber me (0 the character, else body bd, plus 1) judged: 0
** helpless (senseless, held), 1 asleep or lying at rest, 0xFF neither (awake and free), 0xFE not beside it (gone, apart).
** The hub's header in the window */
static unsigned char __fastcall__ rob_judge (unsigned char me, unsigned char v)
{
    const struct actor* q;
    unsigned x, y;
    unsigned char i, s, h;

    hub_map (0);
    for (h = i = 0; i <= NACTORS; ++i) {        /* (Held by anyone, any holder's: gh's) */
        h |= GRIP_OF (gh[i]) == (v ? v : GH_PC);
    }
    if (v) {
        q = &HUB->actor[(v - 1) & 7];
        s = q->state && q->sn == (me ? bd.sn : HUB->pc.sn);
        x = q->x;
        y = q->y;
        h |= q->doing == DO_DOWN;
        i = q->doing == DO_SLEEP;
    } else {
        s = HUB->pc.sn == bd.sn;
        x = HUB->pc.x;
        y = HUB->pc.y;
        h |= HUB->pc.doing || (HUB->pcsum.cond & (C_STUNNED | C_UNCONSCIOUS));
        i = HUB->pc_task.kind == LT_SLEEP || (HUB->pc_task.kind == LT_WAIT && (HUB->pc.pos & ~POS_CROUCHED));
    }
    if (!s || (unsigned) (x - (me ? bd.x : HUB->pc.x) + 1) > 2 || (unsigned) (y - (me ? bd.y : HUB->pc.y) + 1) > 2) {
        return 0xFE;                            /* (Not beside it: gone, apart) */
    }
    if (h) {
        return 0;
    }
    return i ? 1 : 0xFF;
}

/* A test of who's (0 the character, else an actor plus 1) by purpose p, in the world's own slot (a denizen's turn's: the UI's
** slot the UI's, act_test's for the character's own acts): its grade */
static signed char __fastcall__ rob_test (unsigned char who, unsigned char p)
{
    struct req* r = &HUB->slot[SLOT_WORLD];
    signed char g;

    hub_map (0);
    r->kind = RS_TEST;
    r->actor = who;
    RS_TEST_PURPOSE (*r) = p;
    RS_TEST_HOW (*r) = 0;
    RS_TEST_STEPS (*r) = 0;
    r = hub_ask (SLOT_WORLD);
    g = RS_TEST_GRADE (*r);
    r->state = REQ_FREE;
    return g;
}

/* Body bd written back, actor s's (its entry plus 1) got in its place (the victim's things told the referee) */
static void __fastcall__ rob_bd (unsigned char s)
{
    hub_map (0);
    memcpy (&HUB->actor[bk], &bd, offsetof (struct actor, name));
    memcpy (&bd, &HUB->actor[bk = (s - 1) & 7], sizeof bd);
}

/* The character's robbery told it (E_TASK TE_FETCHED, b's FT_*, by body bd, its victim; thing k: a taking's kind, or
** RB_PURSE a filch's) */
#define rob_told(how, k)    (evb = E_TASK_FETCHED_B (bk + 1, (how)), event (E_TASK, 0, E_TASK_FETCHED_W1 (k)))

unsigned char __fastcall__ carry (unsigned n, unsigned char hand_first);   /* (Part things's: the character's) */
void __fastcall__ fight_told (unsigned o);     /* (Part blow_go's) */
void light_now (void);                          /* (Part serve's) */
extern unsigned char rs_ok;
void __fastcall__ s_den_rob (const struct msg* q)
{
    struct msg m;                               /* (On the C stack: the main RAM's room, 2026-10-29) */
    unsigned i, n, did, t;
    unsigned char kind, f, pur, r = 0, vic, me, j, ok;
    struct about ab;
    struct item* p;

    if (q->kind >= I_EAT) {
        feed_act (q);                           /* (The character's meal, its drink: part feed's, every eater's, one18's) */
        return;
    }
    if (q->kind != I_ROB) {
        den_fetch (q);                          /* (An ally's errand, a gift: part errands's, slice 4.8's) */
        return;
    }
    me = q->who;                                /* (The robber: 0 the character (its intent the UI's, one17b's), else body
                                                **   bd, its entry plus 1) */
    pur = I_ROB_PURSE (*q) & RB_PURSE;          /* (A filch: its coins alone, a purse cut) */
    vic = (unsigned char) I_ROB_VICTIM (*q);
    if (!me) {
        BD_GET ((vic - 1) & 7);                 /* (The character's: body bd its victim, an actor (the lid deed's way,
                                                **   den_pry's who 0; its things told the referee)) */
    }
    if ((me && !den_means (pur ? AC_FILCH : AC_ROB)) || (j = rob_judge (me, vic)) >= 0xFE) {
        if (!me) {                              /* (The character's refused, told: out of its reach; awake and free, "it
                                                **   would stop you", a filch's "it would feel your hand") */
            rob_told (j == 0xFE ? FT_ROBFAR : FT_AWAKE, pur);
            spend (0, 0);                       /* (No time: free again at once) */
            BD_PUT ();
            ++HUB->den_seq;
        }
        return;                                 /* (Refused, no time: no hands for it (a beast's, B8); its victim gone, or
                                                **   awake and free) */
    }
    hub_map (0);
    if (me) {
        bd.ready += HUB->round;                 /* (A robbery's round's work: the rob row's, the round's; the character's
                                                **   spent below, its one spend) */
    }
    if (j && !pr_end) {                         /* (Asleep or at rest: its hearing against the robber's Legerdemain, the
                                                **   better caught at it (the user's, 2026-11-23: a filch's contest); not
                                                **   again as a lock's work on its way ends, pr_end's) */
        f = rob_test (me, P_FILCH);
        if (rob_test (vic, P_NOTICE_SOUND) > (signed char) f) {
            pur |= RB_CAUGHT;
        }
    }
    hub_map (0);
    did = vic ? HUB->actor[(vic - 1) & 7].did : 0;
    if (!me && !(pur & RB_CAUGHT) && !pr_end) {
        rob_told (FT_ROBS, pur);                /* ("You go through the bandit's things.": its own deed, told first; not
                                                **   again as a lock's work on its way ends) */
    }
    ok = rs_ok;
    rs_ok = 0;                                  /* (The character's carry by its own rule, no steps of a request's) */
    for (n = 0, i = 0; !(pur & RB_CAUGHT) && (i = items (i, IN_ACTOR | IN_ITEM | IN_DEN, 0)) != 0; ) {
        kind = ip->kind;
        f = ip->flags;
        if ((vic ? t_holder (i) != did : !on_pc (i)) || (kind != KI_PENNIES && kind != KI_FARTHINGS && kind != KI_CROWNS &&
            (pur || (f & (I_HELD | I_LIT)) != I_HELD)) ||
            (r = den_pry (me, i, (pur ? PR_QUIET : 0) | PR_VIC (me ? vic : 0))) != 1) {
            if (r == 2) {
                break;                          /* (A lock's timed work begun on its way: the rest at its end, its slot's) */
            }
            continue;                           /* (Not the victim's, or not wanted; in what it can't get into: left) */
        }
        reach_from (i);                         /* (Its reach, the robber's: HOUSE.md's, every actor's) */
        p = item_at (i);
        p->flags &= ~(I_HELD | I_WORN);
        if (!me) {
            p->flags &= ~I_LOOT;
            p->owner = p->hide = 0;             /* (No longer its: the character's now, by its own carry: coins its
                                                **   purse, a hand, else its pack; no room, at its feet) */
            j = rsteps;                         /* (Its reach the robbery's, the victim's things': its own carry's none,
                                                **   as an actor robber's den_carry's, P2) */
            f = rbody;
            m.w1 = roff;
            t = rtime;
            if (!carry (i, 1)) {
                hub_map (0);
                t_down (i, HUB->pc.sn, HUB->pc.x, HUB->pc.y);
            }
            rsteps = j;
            rbody = f;
            roff = m.w1;
            rtime = t;
            hub_map (0);
            rob_told (FT_STOLEN, kind);         /* ("You take the bandit's dagger.") */
            ++n;
            continue;
        }
        f = bd.did && den_carry (i, 0);
        if (bd.did && !f) {
            t_about (bd.did, &ab);              /* (No room in its purse, its pack or its hands: hung in its belt) */
            if (ab.belt) {
                den_putin (i, ab.belt, 0);
            } else {
                den_hold (i, &bd, 0);           /* (No belt: on it in nothing still, invknown.txt's loose) */
            }
            f = 1;
        }
        if (f) {
            item_at (i)->flags |= I_LOOT;       /* (On its body, its takings: home with it) */
        } else {
            t_down (i, bd.sn, bd.x, bd.y);      /* (One with no things of its own: set down at its feet) */
        }
        ++n;
    }
    rs_ok = ok;
    kind = rsteps + rbody - (roff != 0);        /* (Its rounds: a step's each, the round's own the first; a pack taken
                                                **   off, not put on again) */
    hub_map (0);
    t = rtime;
    rtime = roff = 0;
    rsteps = rbody = 0;
    if (!me) {
        if (r != 2) {                           /* (The character's one spend: the round and its reach's (a key turned
                                                **   on the way, its owed time); a lock's timed work begun, that
                                                **   work's) */
            spend (0, t + (kind > 1 ? kind : 1) * HUB->round);
            if (!n && !(pur & RB_CAUGHT)) {
                rob_told (FT_BARE, 0);          /* ("You find nothing on the bandit worth the taking.") */
            }
        }
    } else if (kind > 1) {
        bd.ready += (kind - 1) * HUB->round;
    }
    if (!n && !(pur & RB_CAUGHT)) {
        goto done;
    }
    if (pur & RB_CAUGHT) {
        hub_map (0);
        bd.doing = DO_WATCH;                    /* (The robber watching, an actor's; the character's victim woken) */
        if (me) {
            HUB->dig_t[bk] = TW_CAUGHT;         /* (Its mind's to know: caught, its foe awake; beside it, awake now) */
            if (vic) {
                HUB->actor[(vic - 1) & 7].doing = DO_WATCH;   /* (Woken: up and watching, as one shaken awake is, K11's) */
            } else {
                pc_hit = 1;                     /* (The character caught at rest: its long task stopped, hard) */
            }
        }
        if (vic) {                              /* (Told as a blow is, the victim's mind's to take to heart (the minds'
                                                **   fought): "You are caught going through the bandit's things!", "The
                                                **   bandit is caught going through the giant rat's things!") */
            fight_told (FO_CAUGHT | (unsigned) (me ? vic : 0) << 8);
        }
    } else if (!me) {
        equip_now ();                           /* (What's to hand now, and its load: the referee's, at once, part 49's) */
        light_now ();                           /* (Its light, a torch taken; what it carries, the UI's first words') */
        den_eq_all = 1;
        den_equip ();                           /* (And the robbed one's, body bd) */
    } else {
        if (!vic) {
            equip_now ();
            light_now ();
        } else {
            rob_bd (vic);                       /* (The victim's things told the referee, body bd its for it) */
            den_eq_all = 1;
            den_equip ();
            rob_bd (me);
        }
        den_eq_all = 1;
        den_equip ();                           /* (The robber's own things, what it holds now, told the referee) */
    }
    hub_map (0);
    if (!me) {
    } else if (vic) {
        if (!(pur & RB_CAUGHT) && beat_seen (me) == 1) {   /* (Told as it's seen, the robber by the senses' own rule:
                                                **   the limbs' news; dq0w.c's, hold round 4's) */
            limb_news (WB_ROBS | (unsigned) vic << 8 | (pur ? 0x1000 : 0), me);
        }
    } else {
        m.kind = E_TASK;
        m.who = 0;
        E_TASK_ROBBED_BY (m) = me;
        m.w1 = TE_ROBBED | (pur | (HUB->pc_task.kind == LT_SLEEP ? RB_ASLEEP : 0)) << 8;   /* (How, to the UI) */
        E_TASK_ROBBED_SEEN (m) = beat_seen (me);   /* (The robber seen as it's told, the world's judgment: dq0w.c's) */
        m.t = HUB->now;
        hub_event (&m);
    }
done:
    if (!me) {
        BD_PUT ();                              /* (The character's victim, body bd, written back) */
    }
    hub_map (0);
    ++HUB->den_seq;
}
#pragma code-name (pop)
#pragma rodata-name (pop)
