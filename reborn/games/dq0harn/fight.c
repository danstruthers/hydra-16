/*
** fight.c - (overlay 2, the referee's: called through bank.s's stubs) fights, by HarnMaster's melee (Combat 7-14,
** 18): the creatures' sheets, a blow struck and its defence, morale, bleeding, two actors' tests (the engage
** initiative test's: a creature's by its sheet).  A request's read and answered in a
** copy of it in the main RAM (the hub's not in the window while the overlay is), its words put into its text.
**
** A creature's sheet comes from its kind's key (the denizens' kinds', kinds.txt's) in the referee's bestiary: the
** HarnWorld Bestiary's averages for the like creature (each entry's page given; where it has none, its nearest kin's),
** or for folk HarnMaster's for men (about 10 to 12, their skills by their trade).  Each attribute varied as the book suggests (less 7, and 2d6: at least 1, at most twice), by a die
** of its own (the game's seed and the record's number: the same creature each time, and no die of the referee's
** spent on it); its sheet kept in the referee's bank (dq0harn.c's sheet_get), its injuries, its state, its
** bloodloss, the time it's senseless till.
**
** A blow (RS_ATTACK): the attacker's weapon (the character's: the best it holds, by its attack mastery, its skill's
** EML and the weapon's attack class, Combat 3; its fists if it holds none; a creature's own, the first it has most
** often), the defender's defence (the character's by its stance, or the better of its block, with a weapon or a
** shield held, and its dodge; a creature dodges, or counterstrikes if it's the better at that, as the book advises
** for animals), each tested (the aim off the middle ten less, a prone defender twenty more to strike, the
** outnumbered defender ten less for each enemy more), the melee attack table's result: a miss, a block (a claw or a
** bite blocked by a weapon struck by it, a bare arm blocking a weapon struck: H2, Combat 12), a strike (the dice,
** the weapon's impact for its aspect, the sizes' difference a point a die, the book's bestiary's; the location by the
** aim; the armour there off it: the character's worn pieces, Combat 4-5, a poor piece a point less, a fine one a point
** more; a creature's hide), the wound (sheet.c's wound: harn_wound, Combat 13-14, and the shock roll of one in shock;
** worded by what dealt it, a creature's own part by what it is: a bite, claws' rake), fumbles and stumbles (a fallen
** one's next turn spent getting up: the world's bodies' positions, the request's), the defender's tactical
** advantage.  One senseless is finished where it lies (the book's dispatch, a grope): a creature by the character,
** and the character by a killer (the request's RS_KILLER, its kind's nature: a mortal wound to its neck, or its
** skull by a blunt weapon; any other holds its blow).  Bones that move (BF_MINDLESS) feel no shock, bleed nothing,
** fear nothing, and fall apart as their injuries reach their endurance (the game's).
*/

#pragma code-name ("OV2CODE")
#pragma rodata-name ("OV2RODATA")

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <dice.h>
#include <harn.h>
#include "../dq0/hub.h"
#include "../dq0/rs.h"
#include "dq0harn.h"

/* ---- The bestiary (beasts.c's, in overlay 5: dq0harn.h's struct bkind), an entry at a time copied out (bk) by bread,
** its bank put in (build.js's partsChecked, bankcheck: banked bestiary) */

static struct bkind bk;

static const struct bkind* __fastcall__ beast (unsigned char j)
{
    bread (ovbank[5 - 1], &bestiary[j < NBEASTS ? j : 0], &bk, sizeof bk);    /* (Overlay 5's: the 6th heal.c's) */
    return &bk;
}

/* A creature's own parts that word its wounds by what they are (sheet.c's wound_words: BY_*, in order; talons
** claws'): a weapon's word one of these */
#pragma rodata-name (push, "OV10RODATA")       /* (dealt's alone: overlay 10's, 2026-11-19) */
static const char natural[][8] = { "", "bite", "claws", "sting", "horns", "talons" };
#pragma rodata-name (pop)

/* ---- A creature's sheet, unpacked (into a HarnMaster character, for the book's functions) and packed again */

harn_char cr;                                   /* (The creature in the fight; heal.c's too) */
static unsigned char crn;                       /*   and its sheet's number, */
unsigned char crw;                              /*   and its actor's entry plus 1 (sheet.c's rouse, knocked_out) */
unsigned long pc_out;                           /* (The character senseless till then: it can't defend; dq0harn.h's) */
unsigned char prones;                           /* (The request's: the attacker prone, RS_PRONE_A; the defender,
                                                **   RS_PRONE_D: their bodies' positions, the world's) */

/* (A creature's body, its fatigue: tire.c's, overlay 7's) */
static unsigned char tup;                       /* (The creature in the blow a level more tired by its round: left's) */

/* Creature n's toxin (afflict.c's aff_den: its course the character's) into ct: none, its hr 0 */
static struct ctox ct;
static void __fastcall__ tox_get (unsigned char n)
{
    ct.hr = ct.kind = 0;
    if (n < NTOX) {
        bread (sb, TOX + n * 4, &ct, 4);
    }
}

static const struct bkind* __fastcall__ unpack (unsigned char who)
{
    const struct bkind* b;

    tire (aden[(who - 1) & 7], 0);              /* (Its fatigue now, rested since: not kept, only read) */
    sheet_get (crn = aden[(who - 1) & 7]);
    memset (&cr, 0, sizeof cr);
    cr.att[HARN_STR] = bs.att[0];
    cr.att[HARN_STA] = bs.att[1];
    cr.att[HARN_DEX] = bs.att[2];
    cr.att[HARN_AGL] = bs.att[3];
    cr.att[HARN_WIL] = bs.att[4];
    cr.att[HARN_WT] = bs.wt * 4;
    cr.state = bs.state & 3;
    cr.bl = bs.bl;
    tox_get (crn);
    cr.fl = bb.fl + (ct.kind >> 4) + ((bb.air[0] | bb.air[1]) ? air_held (bb.air) : 0);   /* (Its fatigue, a
                                                **   toxin's symptoms' levels and its breath's held: in the universal
                                                **   penalty, every test of its) */
    cr.ninj = bs.ninj;
    memcpy (cr.inj, bs.inj, sizeof bs.inj);
    crw = who;
    if (cr.state == HARN_UNCONSCIOUS && tnow >= bs.out) {
        rouse (&cr, &bs.out, who);              /* (Senseless: its shock rolls due by now, sheet.c's, a round each as its
                                                **   time comes, the user's, 2026-11-21) */
        if (cr.state != HARN_UNCONSCIOUS) {
            bs.out = 5;                         /* (Come round: in shock, H5: Physician 4) */
        }
        bs.state = cr.state | (bs.state & BS_DISARMED);
        sheet_put (crn);                        /* (Its rolls kept, whatever's asked of it) */
    }
    cr.shockhr = cr.state == HARN_SHOCK ? (unsigned char) bs.out : 0;
    b = beast (bs.kind ? bs.kind - 1 : 0);
    cplan = b->flags;                           /* (Its body: on two legs, on four, its limbs' rules, gear.c's) */
    return b;
}

static void pack (void)
{
    unsigned char k;

    for (k = 3; k < cr.ninj; ++k) {             /* (More than it keeps: the last takes their levels) */
        cr.inj[2].il += cr.inj[k].il;
        cr.inj[2].flags |= cr.inj[k].flags;
    }
    bs.state = cr.state | (bs.state & (BS_DISARMED | BS_SHOCKED));
    if (cr.state == HARN_SHOCK) {
        bs.out = cr.shockhr;                    /* (Its shock's healing rate, heal.c's watches) */
    }
    bs.bl = cr.bl;
    bs.ninj = cr.ninj > 3 ? 3 : cr.ninj;
    memcpy (bs.inj, cr.inj, sizeof bs.inj);
    sheet_put (crn);
}

/* Side s's sheet the one in cr (a creature's: two in a blow between actors, one16's, one at a time, the other packed
** first; the character's its own, pc).  Every read or write of a creature side's c, its bs, after both sides are made */
void __fastcall__ o_on_side (const struct side* s)
{
    if (s->b && crw != s->who) {
        pack ();
        unpack (s->who);
    }
}

struct side A, D;                               /* (These four missile.c's too: a missile's attack, overlay 7's) */
struct req* R;                                  /* The request (a copy) */
unsigned char nfx;                              /* Its effects so far */
char line[2][72];                               /* What the attacker's strike did, and the defender's */

static const struct nweapon fists = { "fists", 0, 0, HARN_BLUNT, HARN_HAND };

static void __fastcall__ beast_side (struct side* s, unsigned char who)
{
    const struct bkind* b = unpack (who);
    const struct nweapon* w = &b->w[b->w[1].word[0] && !random (3)];
    unsigned char pp = 5 * harn_get_pp (&cr);

    s->c = &cr;
    s->b = b;
    s->size = b->size;
    s->aml = w->ml - pp;
    s->dodge = b->dge - pp;
    s->dml = 0;
    s->bare = 0;
    s->dslot = 0;                               /* (No shield held: den_side's, its things told) */
    s->imp[0] = s->imp[1] = s->imp[2] = -1;
    strcpy (s->word, w->word);
    if (w->part == 0xFF && dwr[(who - 1) & 7] != 0xFF) {
        den_side (s, (who - 1) & 7);              /* (Its things told: the weapon it holds, gear.c's; the outfits'
                                                **   gear) */
        return;
    }
    if ((bs.state & BS_DISARMED) && w->part == 0xFF) {
        w = &fists;                             /* (Its weapon let fall: its fists, its weapon's mastery less 10, the
                                                **   house's; slice 4.1b's) */
        s->aml -= 10;
    }
    s->imp[w->aspect] = w->imp;
    s->part = w->part;
    strcpy (s->word, w->word);
}

/* ---- Overlay 10 (2026-11-19, overlay 2's room for fights between any two): what guards a side, the effects told,
** what a strike deals and with what aspect, a fall, and the strike itself; overlay 2 calls them through their stubs */
#pragma code-name (push, "OV10CODE")
#pragma rodata-name (push, "OV10RODATA")

/* (Overlay 10's own words: cc65 puts a file's string literals in the read-only data named at its end, overlay 2's) */
static const char hide[] = "hide", your[] = "your ", their[] = "their ", its[] = "its ";

/* What guards side t at loc against aspect: the character's armour, a creature's hide; an actor's things told (the
** outfits' gear), the pieces it wears (folk: no hide but them, DECISIONS.md's answer 7; the dead their own besides,
** the better) */
static unsigned char __fastcall__ guard (const struct side* t, unsigned char loc, unsigned char aspect)
{
    unsigned char h, v;

    if (t->b) {
        h = t->b->arm[aspect & 3];
        if (dwr[(t->who - 1) & 7] != 0xFF) {
            v = den_armour ((t->who - 1) & 7, loc, aspect);
            if (t->b->flags & BF_FOLK) {
                h = 0;
            }
            if (v >= h) {
                return v;
            }
        }
        strcpy (arm, h ? hide : hide + 4);
        return h;
    }
    return pc_armour (loc, aspect);
}

/* ---- A blow's effects and words */

void __fastcall__ o_effect (unsigned char target, unsigned char kind, unsigned cond, unsigned char band,
    unsigned char loc, unsigned char aspect)
{
    struct rs_effect* e = (struct rs_effect*) RS_ATTACK_EFFECTS (*R) + nfx;

    if (kind == X_DROP && target && aspect != 2) {
        bs.state |= BS_DISARMED;                /* (A creature's weapon let fall: its fists till it takes it up again,
                                                **   the world's RS_REARM; slice 4.1b's) */
    }
    if (nfx < RS_EFFECTS) {
        e->target = target;
        e->kind = kind;
        e->cond = cond;
        e->band = band;
        e->x[0] = loc;
        e->x[1] = aspect;
        ++nfx;
    }
}

/* What side s's strike deals (BY_*, sheet.c's wound_words): a creature's own part by its word (a bite, claws); a
** weapon, the character's fists and feet, by the aspect */
unsigned char __fastcall__ o_dealt (const struct side* s)
{
    unsigned char k = sizeof natural / sizeof natural[0];

    if (s->b && s->part != 0xFF) {
        while (--k && strcmp (s->word, natural[k])) {
        }
    } else {
        k = 0;
    }
    return k > BY_HORNS ? BY_CLAWS : k;
}

/* The best aspect side s strikes with (its weapon's greatest impact), or want if it can */
unsigned char __fastcall__ o_aspect_of (const struct side* s, unsigned char want)
{
    unsigned char k;

    if (want > HARN_POINT || s->imp[want] < 0) {
        for (want = HARN_BLUNT, k = 1; k < 3; ++k) {
            want = s->imp[k] > s->imp[want] ? k : want;
        }
    }
    return want;
}

/* Side s fallen (a stumble: an effect, the world's to lay it down), or got up (O_RISE's: the world's to stand it up) */
static void __fastcall__ prone (const struct side* s, unsigned char on)
{
    if (on) {
        o_effect (s->who, X_COND_ON, C_PRONE, 0, 0, 0);
    }
}

#pragma code-name (pop)
#pragma rodata-name (pop)

unsigned char __fastcall__ dealt (const struct side* s);   /* (Overlay 10's, through their stubs) */
unsigned char __fastcall__ aspect_of (const struct side* s, unsigned char want);

static unsigned char __fastcall__ is_prone (const struct side* s)
{
    return (prones & (s == &A ? RS_PRONE_A : RS_PRONE_D)) != 0;
}

#pragma code-name (push, "OV10CODE")
#pragma rodata-name (push, "OV10RODATA")

/* Side t wounded at loc by aspect, impact the more past its armour (by: what dealt it, BY_*; s the striker's side, or 0
** none, a harm's): the wound, its words into w, its effects (a stumble, a fumble, knocked senseless); a blow's and a
** harm's alike (o_strike's, o_hbeast's: the one path's step, 2026-11-23) */
static void __fastcall__ wounded (struct side* s, struct side* t, unsigned char loc, unsigned char aspect, int impact,
    unsigned char by, char* w)
{
    unsigned char th = t->they ? BY_THEIR : 0;  /* (A person's "their", 2026-11-17: the hub's folk, the world's flag in
                                                **   the request, one source: the side's, either a creature, one16's) */
    harn_char* c = t->c;
    harn_injury* j;
    unsigned char f, p, sev, il;

    if (!(f = wound (c, loc, aspect, impact, by))) {
        return;
    }
    if (f & HARN_W_DEAD) {                      /* (A mortal wound's kill roll: dead, no injury kept) */
        sev = HARN_KILL;
        il = 0;
    } else {
        j = &c->inj[c->ninj - 1];               /* (Its own: the record's room made first, wound's) */
        sev = j->sev;
        il = j->il;
        if (t->b && (t->b->flags & BF_MINDLESS)) {  /* (Bones: no blood, no shock; apart at its endurance) */
            j->flags &= ~HARN_IF_BLEEDER;
            f &= ~HARN_W_DOWN;
            c->state = harn_get_ip (c) >= harn_end (c) ? HARN_DEAD : HARN_CONSCIOUS;
            f |= c->state == HARN_DEAD ? HARN_W_DEAD : 0;
        }
    }
    wound_words (w, sev, loc, aspect, il, t->who ? by | BY_ITS | th : by);
    if (f & HARN_W_DEAD) {
        o_effect (t->who, X_DEATH, C_DEAD, HARN_KILL, loc, aspect);
        return;
    }
    if (s && s->b && !t->who && (by == BY_BITE || by == BY_CLAWS)) {    /* (A venom, a disease: afflict.c's) */
        strcpy (bkey, s->b->key);               /* (Its kind's key into the main RAM: the bestiary's the window's) */
        if (envenom (bkey, loc, impact)) {
            RS_ATTACK_AF (*R) |= AF_NEWS;                    /* (A venomous bite: its venom's course, heal.c's, told after) */
            if (out_t) {
                RS_ATTACK_OUT (*R) = out_t;                  /* (Its ache's shock: senseless) */
            }
        }
    }
    o_effect (t->who, X_WOUND, cond_of (c), sev, loc, aspect);
    if ((f & HARN_W_STUMBLE) && ((f & HARN_W_LIMB) || harn_stumble_roll (c, 0))) {
        prone (t, 1);                           /* (A leg's: fallen) */
    }
    if ((f & HARN_W_FUMBLE) && ((f & HARN_W_LIMB) || harn_fumble_roll (c, 0)) && (p = wound_drops (t, loc)) != 0) {
        o_effect (t->who, X_DROP, 0, 0, p, 0);    /* (An arm's: what it held in that hand dropped, the world's) */
    }
    if (f & HARN_W_DOWN) {
        RS_ATTACK_OUT (*R) = knocked_out (c, t->who ? &bs.out : &pc_out, &RS_ATTACK_AF (*R));    /* (Senseless: the tenths till it comes
                                                **   round, sheet.c's) */
        o_effect (t->who, X_COND_ON, C_UNCONSCIOUS, 0, 0, 0);
    }
}

/* Side s strikes side t with n dice at zone z (or part, not 0xFF: a block's strike on what struck or blocked): the
** impact, the armour there off it, the wound (wounded's); its words into w (or the armour that stopped it: stop, AF_*, in
** the reply's c) */
void __fastcall__ o_strike (struct side* s, struct side* t, unsigned char n, unsigned char z, unsigned char part,
    char* w, unsigned char stop)
{
    unsigned char aspect = o_aspect_of (s, s == &A ? RS_ATTACK_ASPECT (*R) : AS_BEST), by = o_dealt (s), loc, p;
    int impact;

    impact = dice (n, 6) + (int) n * ((int) s->size - (int) t->size) + s->imp[aspect];
    loc = part != 0xFF ? (harn_is_limb (part) && random (2) ? part | HARN_RIGHT : part) : harn_strike_location (z);
    p = guard (t, loc, aspect);
    if (impact - p < 1) {                       /* (Stopped by its armour, or no harm) */
        if (impact >= 1 && arm[0]) {
            strcpy (w, !t->who ? your : t->they ? their : its);
            strcat (w, arm);
            RS_ATTACK_AF (*R) |= stop;
        }
        return;
    }
    wounded (s, t, loc, aspect, impact - p, by, w);
}

/* A creature's harm (RS_HARM at an actor, the world's: a fall, a trap's strike, a burn; the one path's step,
** 2026-11-23), D its side (unpacked: o_fight's): the character's own rule (sheet.c's harm) by its sheet: a fall's
** impact the book's (harn_fall), a strike's or a burn's its dice and more, its hide or what it wears off it; the wound
** a blow's (hurt's: its shock, a stumble, a fumble, knocked senseless as a blow's, its rolls a round each: the user's
** K14); its words in line[0], the worst wound's band in the reply's b, the bleeding's AF_BLEEDING in its c */
void o_hbeast (void)
{
    const struct rs_effect* e = (const struct rs_effect*) RS_HARM_EFFECTS (*R);
    unsigned char how = 0, aspect = HARN_BLUNT, zone = HARN_MID, loc, k, c = RS_HARM_CAUSE (*R);
    int impact;

    line[0][0] = 0;
    if (c == HC_FALL) {
        impact = harn_fall (&cr, RS_HARM_FEET (*R), RS_HARM_GROUND (*R), (RS_HARM_HOW (*R) & HF_CLEAR ? HARN_FALL_CLEAR :
            0) | (RS_HARM_HOW (*R) & HF_HOLDS ? HARN_FALL_HOLDS : 0), &how);
        if (how & HARN_FALL_FEET) {
            zone = HARN_LOW;
        }
    } else {
        impact = dice (RS_HARM_DICE (*R), 6) + (int) RS_HARM_IMPACT (*R);
        aspect = c == HC_FIRE ? HARN_FIRE : RS_HARM_ASPECT (*R) & 3;
        k = RS_HARM_ZONE (*R) & 3;
        zone = k == Z_HIGH ? HARN_HIGH : k == Z_LOW ? HARN_LOW : HARN_MID;
    }
    memset (RS_HARM_EFFECTS (*R), 0, sizeof RS_HARM_EFFECTS (*R));
    RS_HARM_BAND (*R) = 0;
    RS_HARM_OUT (*R) = 0;
    RS_ATTACK_AF (*R) = 0;
    R->result = (how & HARN_FALL_CAUGHT) != 0;
    loc = harn_strike_location (zone);
    if (c != HC_FALL) {
        impact -= guard (&D, loc, aspect);      /* (Its hide, or what it wears there) */
    }
    if (impact >= 1) {
        wounded (0, &D, loc, aspect, impact, BY_ASPECT, line[0]);
    }
    for (k = 0; k < nfx; ++k, ++e) {
        if (e->kind == X_WOUND || e->kind == X_DEATH) {
            RS_HARM_BAND (*R) = e->band;
        }
    }
    if (cond_of (&cr) & C_BLEEDING) {
        RS_ATTACK_AF (*R) |= AF_BLEEDING;
    }
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* A fumble roll, or a stumble roll, for side s (which: its bit in the reply's a) */
static void __fastcall__ mishap (struct side* s, unsigned char stumble, unsigned char which)
{
    o_on_side (s);
    RS_ATTACK_WHOSE (*R) |= which;
    if (stumble ? harn_stumble_roll (s->c, 0) : harn_fumble_roll (s->c, 0)) {
        if (stumble) {
            effect (s->who, X_COND_ON, C_PRONE, 0, 0, 0);   /* (prone's: overlay 10's, its effect through its stub) */
        } else if ((s == &A || !(RS_ATTACK_AF (*R) & AF_SHIELD)) && (stumble = fumbled (s, s == &A)) != 0) {
                                                /* (A shield's block fumbled: it's strapped on, nothing let go
                                                **   of: the book's fumble roll the easier for it, Skills 21; the
                                                **   house's none) */
            effect (s->who, X_DROP, 0, 0, stumble, 0);  /* (What it struck with, or blocked with, its hand's) */
        }
    }
}

/* Side s strikes side t (strike's: n dice at zone z, or part), t's sheet in cr first: its words the attacker's line, or
** the defender's (a counterstrike's, a block's), the armour that stopped it its AF_* */
static void __fastcall__ hit (struct side* s, struct side* t, unsigned char n, unsigned char z, unsigned char part)
{
    o_on_side (t);
    strike (s, t, n, z, part, line[s != &A], s == &A ? AF_STOPPED : AF_STOPPED_D);
}

/* The defender's defence (HARN_BLOCK ...), every body's by one rule (one16's, step 8: the user's, 2026-10-20, the
** character's, HOUSE.md's): its stance (the character's its typed word's, RS_ATTACK's; a creature's its nature's, a
** counterstrike if it's the better at it, as the book advises for animals; else its best; folk's as the character may
** choose it, by their skill, the user's Ac4, 2026-12-07: the stance their best of the three favours, counter, block or
** dodge, then the character's rule, gear.c's pc_defence: its first choice, then the better of a block and the dodge
** left, a block's the dodge, a dodge's a block, never a counterstrike but by its stance), each of its defences once a
** round, to one foe, a foe met this round meeting the same again: a counterstrike its weapon's for the round, a block
** its shield's (a creature's: the book's Block, Combat 9, its words the shield's, AF_SHIELD), the dodge; none left, none.
** The character's gear.c's pc_defence; a creature's here, its round's in overlay 2's bank (dfoe: to whom each went, its
** actor plus 1: the counterstrike's, the shield's, the dodge's).  In shock, senseless, asleep or unaware, none */
#define ROUND_T         100                     /* (A round's tenths: RS_HELLO's) */
#pragma bss-name (push, "OV2RODATA")            /* (Its bank's, kept: the main RAM's room) */
static unsigned long drnd[NACTORS];             /* (Each creature's round from then) */
static unsigned char dfoe[NACTORS][3];
#pragma bss-name (pop)
static unsigned char defence (void)
{
    unsigned char k = (D.who - 1) & 7, s, f = A.who + 1;
    unsigned char* u = dfoe[k];

    if (D.c->state != HARN_CONSCIOUS || (!D.who && pc_out > tnow) || (prones & RS_ASLEEP)) {
        return HARN_IGNORE;                     /* (Senseless, in shock, asleep, or not seeing it coming: the book's Ignore) */
    }
    if (!D.who) {
        return pc_defence (&D, A.who, A.part == 0xFF);
    }
    if (tnow >= drnd[k] + ROUND_T) {
        drnd[k] = tnow;                         /* (A round on: its defences all free again) */
        u[0] = u[1] = u[2] = 0;
    }
    for (s = 0; s < 3 && u[s] != f; ++s) {
    }
    if (s == 3) {                               /* (A foe not met yet this round) */
        s = D.dslot && !u[1] && D.dml >= D.aml && D.dml >= D.dodge ? 1 : D.aml >= D.dodge && !u[0] &&
            !(D.they && D.dslot && D.dml >= D.aml) ? 0 : D.dslot && !u[1] && D.dml >= D.dodge ? 1 : !u[2] ? 2 :
            D.dslot && !u[1] ? 1 : 3;           /* (Its block if it's the best of the three; its counterstrike; the
                                                **   better of a block and the dodge left.  Folk's the same, their
                                                **   stance their best's, but a block's stance never a counterstrike
                                                **   after it: the character's D_BLOCK, the dodge left; a counter's
                                                **   stance and a dodge's as the beasts' already are) */
        if (s == 3) {
            return HARN_IGNORE;                 /* (Every defence spent this round) */
        }
        u[s] = f;
    }
    if (s == 1) {
        strcpy (D.word, dshw);
        memcpy (D.imp, dshi, sizeof D.imp);    /* (A fist that meets it struck by the shield, not its sword) */
        RS_ATTACK_AF (*R) |= AF_SHIELD;
        return HARN_BLOCK;
    }
    return s ? HARN_DODGE : HARN_COUNTER;
}

/* A blow (RS_ATTACK's melee), in two halves: up to its strike's being sure (the attacker able, standing, armed, the
** defender not one held from), then the rest (attack_on).  A creature's blow at the character (one19d) stops between
** them (fbegun): the main RAM's rf_answer marks the request begun (O_BEGUN, the UI's to tell its first words before
** the rest is worked out, blows.c's fight_begin) and calls again; the rest's the same work, the same dice */
unsigned char fbegun;                           /* (dq0harn.h's: a creature's blow at the character begun, its rest to come) */
static unsigned char z, ks;                     /* (Its aim, the defender's skill; its steps, the outnumbered's: */
static int mod, dmod;                           /*   attack's, kept for attack_on: the main RAM's, written as
                                                **   the game starts, not the overlay's bank, dq0starttime's check) */
static void attack_on (void);
static void attack (void)
{
    unsigned char n, k;

    z = RS_ATTACK_AIM (*R) == Z_HIGH ? HARN_HIGH : RS_ATTACK_AIM (*R) == Z_LOW ? HARN_LOW : HARN_MID;
    ks = D.sk;
    mod = STEP_PCT * (signed char) RS_ATTACK_STEPS (*R);
    dmod = -2 * STEP_PCT * (int) RS_ATTACK_OUTNUMBERED (*R);   /* (Outnumbered: two steps worse each one more) */
    RS_ATTACK_WHOSE (*R) = 0;
    RS_ATTACK_AF (*R) = 0;
    if (!D.who) {
        D.sk = 0xFF;                            /* (The character's skill used defending: none till it defends, below) */
    }
    o_on_side (&A);
    if (A.c->state != HARN_CONSCIOUS || (!A.who && pc_out > tnow)) {
        RS_ATTACK_OUTCOME (*R) = 0xFF;                       /* (It can't) */
        return;
    }
    if (is_prone (&A)) {                        /* (Fallen: it gets up, its turn spent; or tries to and stays down,
                                                **   a: the house's test, gear.c's rise_of, slice 4.1b's; up first,
                                                **   then its weapon taken up, 2026-10-29) */
        RS_ATTACK_DOWN (*R) = !G_OK (rise_of (A.c));
        RS_ATTACK_OUTCOME (*R) = O_RISE;
        return;
    }
    if (prones & RS_REARM) {                    /* (Its weapon let fall taken up again, its turn spent: the world's,
                                                **   slice 4.1b's) */
        bs.state &= ~BS_DISARMED;
        RS_ATTACK_OUTCOME (*R) = O_REARM;
        return;
    }
    o_on_side (&D);
    n = D.c->state == HARN_UNCONSCIOUS || (RS_ATTACK_FLAGS (*R) & RS_DOWN_D) || (!D.who && pc_out > tnow);
    if ((n || D.c->state == HARN_SHOCK) && A.who && !(prones & RS_KILLER)) {
        RS_ATTACK_OUTCOME (*R) = 0xFF;          /* (One helpless, senseless or in shock, by any cause (the world's
                                                **   RS_DOWN_D: a gas's, B3): a blow from any but a killer (RS_KILLER: its
                                                **   kind's nature) held, the minds' to say: nobody engages one
                                                **   helpless, slice 4.3's; the character's, the player's, struck.  Every
                                                **   defender's one rule, one16's) */
        return;
    }
    if (n && D.who) {
        D.c->state = HARN_DEAD;                 /* (Senseless: finished where it lies) */
        effect (D.who, X_DEATH, C_DEAD, HARN_KILL, 0, 0);
        RS_ATTACK_OUTCOME (*R) = O_DISPATCH;
        RS_ATTACK_DEFENCE (*R) = D_NONE;
        return;
    }
    if (n) {                                    /* (The character senseless: a killer finishes it where it lies, a
                                                **   mortal wound, its words a blow's: "The ghoul bites at you: a
                                                **   mortal deep bite to your neck.") */
        k = aspect_of (&A, AS_BEST);
        z = k == HARN_BLUNT ? HARN_SKULL : HARN_NECK;
        pc.state = HARN_DEAD;
        pc_out = 0;
        effect (0, X_DEATH, C_DEAD, HARN_KILL, z, k);
        wound_words (line[0], HARN_KILL, z, k, 0, dealt (&A));
        RS_ATTACK_OUTCOME (*R) = O_HIT;
        RS_ATTACK_DEFENCE (*R) = D_NONE;
        return;
    }
    if (A.who && !D.who) {
        fbegun = 1;                             /* (A creature's blow at the character, sure to strike: begun, its rest
                                                **   after rf_answer's mark) */
        return;
    }
    attack_on ();
}

static void attack_on (void)
{
    unsigned char def, al, dl, res, n, k, ab;

    def = defence ();
    if (!D.who) {                               /* (The character's skill used, the defence it made: its dodge's, the
                                                **   thing that blocked; not the weapon it holds, dodging: "You've begun
                                                **   to learn Club" as it dodged, a torch in hand, till 2026-11-24) */
        D.sk = def == HARN_DODGE ? HARN_DGE : def == HARN_COUNTER ? ks : D.sk;
    }
    if (z != HARN_MID && def != HARN_IGNORE) {
        mod -= 2 * STEP_PCT;                    /* (Aimed high or low, two steps: Ignore's free) */
    }
    if (is_prone (&D)) {
        mod += 4 * STEP_PCT;                    /* (Prone, four steps the easier) */
    }
    al = harn_test (A.aml + mod);
    dl = def == HARN_IGNORE ? 0 : harn_test ((def == HARN_COUNTER ? D.aml : def == HARN_DODGE ? D.dodge : D.dml) +
        dmod);
    res = harn_melee_result (def, al, dl);
    n = HARN_R_DICE (res);
    k = HARN_R_KIND (res);
    if (k == HARN_R_DTA && (D.c->state != HARN_CONSCIOUS || (!D.who && pc_out > tnow))) {
        k = HARN_R_MISS;                        /* (Senseless, or in shock: no advantage it can take, a miss) */
    }
    switch (k) {
    case HARN_R_BLOCK:
        RS_ATTACK_OUTCOME (*R) = O_BLOCKED;
        if (D.bare && A.part == 0xFF) {         /* (A bare arm against a weapon: struck, H2) */
            hit (&A, &D, 2, 0, HARN_FOREARM);
        } else if (A.part != 0xFF && !D.bare) { /* (A claw or a bite against a weapon: struck by it) */
            hit (&D, &A, 2, 0, A.part);
        } else if ((n = w_damage ()) != 0) {    /* (Weapon against weapon: broken, gear.c's: an X_DROP with its x[1],
                                                **   1 a weapon, 2 a creature's shield, the world's to word and to make its
                                                **   pieces) */
            o_on_side (n == 1 ? &A : &D);       /* (Its own sheet's: a creature's weapon let fall, its bs) */
            effect (n == 1 ? A.who : D.who, X_DROP, 0, 0, fumbled (n == 1 ? &A : &D, n == 1) | 0x80,
                n == 2 && D.b && (RS_ATTACK_AF (*R) & AF_SHIELD) ? 2 : 1);
        }
        break;
    case HARN_R_AH:
        RS_ATTACK_OUTCOME (*R) = O_HIT;
        hit (&A, &D, n, z, 0xFF);
        break;
    case HARN_R_DH:
        RS_ATTACK_OUTCOME (*R) = O_COUNTER_HIT;
        hit (&D, &A, n, HARN_MID, 0xFF);
        break;
    case HARN_R_BH:
        RS_ATTACK_OUTCOME (*R) = O_BOTH_HIT;
        hit (&A, &D, n, z, 0xFF);
        hit (&D, &A, n, HARN_MID, 0xFF);
        break;
    case HARN_R_AF:
    case HARN_R_DF:
    case HARN_R_BF:
    case HARN_R_AS:
    case HARN_R_DS:
    case HARN_R_BS:
        ab = k == HARN_R_AF || k == HARN_R_AS ? 1 : k == HARN_R_DF || k == HARN_R_DS ? 2 : 3;
        RS_ATTACK_OUTCOME (*R) = k >= HARN_R_AS ? O_STUMBLE : O_FUMBLE;
        if (ab & 1) {
            mishap (&A, k >= HARN_R_AS, 1);
        }
        if (ab & 2) {
            mishap (&D, k >= HARN_R_AS, 2);
        }
        break;
    case HARN_R_DTA:
        RS_ATTACK_OUTCOME (*R) = O_ADVANTAGE;
        RS_ATTACK_AF (*R) |= AF_TA;
        break;
    default:
        RS_ATTACK_OUTCOME (*R) = def == HARN_DODGE && al >= HARN_MS ? O_DODGED : O_MISS;    /* (Dodged: a blow that was good) */
        break;
    }
    RS_ATTACK_DEFENCE (*R) = def == HARN_BLOCK ? D_BLOCK : def == HARN_COUNTER ? D_OWN : def == HARN_DODGE ? D_DODGE : D_NONE;
}

/* ---- The requests */

/* A creature's sheet (RS_NEW_ACTOR): made from the bestiary the first time (an unknown key: the first entry's, and
** result 1), kept after; its summary in the reply */
static unsigned hs;                             /* (Its own die) */

static unsigned char hd6 (void)
{
    hs = hs * 31421U + 6927U;
    return (unsigned char) ((hs >> 8) % 6 + 1);
}

static void new_beast (void)
{
    struct rs_summary* s = (struct rs_summary*) RS_NEW_ACTOR_SUMMARY (*R);
    const struct bkind* b;
    unsigned char k = R->actor - 1, n = RS_NEW_ACTOR_RECORD (*R), j;
    int v, a;

    if (k >= NACTORS) {
        RS_NEW_ACTOR_BAD (*R) = 1;
        return;
    }
    aden[k] = n;
    bread (fb, KOS + n * 6, &ko_at[k + 1], 4);  /* (Its fall and rolls as its sheet keeps them, the save's too: the
                                                **   user's K16, 2026-11-21; none, 0, from its next, rouse's) */
    bread (fb, KOS + n * 6 + 4, &ko_n[k + 1], 2);
    dwr[k] = 0xFF;                              /* (Its things untold yet: the world's RS_EQUIP, as it comes near) */
    for (j = 0; j < NBEASTS && strcmp (beast (j)->key, bkey); ++j) {
    }
    if (j == NBEASTS) {
        j = 0;
        RS_NEW_ACTOR_BAD (*R) = 1;
    }
    b = beast (j);
    sheet_get (n);
    want_new (n | (bs.kind != j + 1) << 8, R);  /* (Its want, its record's, the ruleset's (one19's), and its fatigue; a new creature
                                                **   rested: tire.c's) */
    if (bs.kind != j + 1) {
        memset (&bs, 0, sizeof bs);
        if (n < NTOX) {
            memset (&ct, 0, sizeof ct);         /* (A new one: no toxin in it) */
            bwrite (sb, TOX + n * 4, &ct, 4);
        }
        bs.kind = j + 1;
        hs = (unsigned) gseed ^ (unsigned) n * 40503U;
        for (k = 0; k < 5; ++k) {               /* (The book's: less 7, and 2d6; at least 1, at most twice) */
            a = b->att[k];
            v = a - 7 + hd6 () + hd6 ();
            bs.att[k] = v < 1 ? 1 : v > 2 * a ? 2 * a : v;
        }
        bs.wt = b->wt;
        sheet_put (n);
    }
    unpack (R->actor);
    memset (s, 0, sizeof *s);
    s->cond = cond_of (&cr);
    tox_get (n);
    if (ct.hr) {
        s->cond |= C_POISONED;                  /* (A toxin in it: the world to ask its course each minute, I_ENTER's) */
    }
    s->health = health_of (&cr);
    s->attacks = 1;
    s->morale = b->ini;
    s->power = 3 * b->size * b->size + b->w[0].ml / 10;    /* (The game's: by its size, its weapon's skill) */
    s->lead = b->flags & BF_MINDLESS ? 0 : 3 * cr.att[HARN_WIL];   /* (Its Rhetoric, the house's: the skill base's
                                                **   three times, the bestiary keeping Will alone of Voice, Intelligence
                                                **   and Will: HOUSE.md's morale) */
}

/* A creature's courage tested (Combat 18's Initiative test: its injuries its penalty, steps its situation): steady,
** cautious this turn (a marginal failure), or a critical failure's breakdown (berserk, desperate, broken, cautious:
** the book's table's odds); its grade in the reply.  The creature's sheet unpacked (cr), b its entry */
static unsigned char __fastcall__ courage (const struct bkind* b, signed char steps)
{
    unsigned char lv;

    RS_MORALE_GRADE (*R) = G_PASS;
    if (b->flags & BF_MINDLESS) {
        return M_STEADY;                        /* (Bones fear nothing) */
    }
    lv = harn_test (b->ini - 5 * harn_get_pp (&cr) + STEP_PCT * steps);
    RS_MORALE_GRADE (*R) = lv == HARN_CF ? G_BADLY : lv == HARN_MF ? G_FAIL : lv == HARN_MS ? G_PASS : G_WELL;
    if (lv == HARN_MF) {
        return M_CAUTIOUS;
    }
    if (lv != HARN_CF) {
        return M_STEADY;
    }
    lv = d100 ();
    if (b->flags & BF_BERSERK) {               /* (Sooner berserk than fled: the black orc's, Gargun 6) */
        return lv <= 60 ? M_BERSERK : lv <= 85 ? M_DESPERATE : M_CAUTIOUS;
    }
    return lv <= 25 ? M_BERSERK : lv <= 50 ? M_DESPERATE : lv <= 75 ? M_BROKEN : M_CAUTIOUS;
}

/* Morale (RS_MORALE): an actor's courage, the result its state (the character's the player's own: steady) */
static void morale (void)
{
    RS_MORALE_STATE (*R) = M_STEADY;
    RS_MORALE_GRADE (*R) = G_PASS;
    if (R->actor) {
        RS_MORALE_STATE (*R) = courage (unpack (R->actor), (signed char) RS_MORALE_STEPS (*R));
    }
}

/* A sheet's kind's flags (BF_*: heal.c's, a folk creature binding its bleeding) */
unsigned char __fastcall__ o_beast_flags (unsigned char kind)
{
    return beast (kind ? kind - 1 : 0)->flags;
}

/* A creature's side of two actors' tests (RS_CONTEST's, dq0harn.c's: the actor's test of purpose a, at the steps): by
** its sheet, Initiative its bestiary's, Stealth its Agility times 5 (the house's: the bestiary has no Stealth of its
** own; the book's Stealth is Agility, Hearing and Will, Skills 9), a dig its Strength times 5 (a tunneller's, the
** house's: the bestiary has no Mining), anything else its Dexterity times 5 (a grope's; a filch's, P_FILCH, the book's
** Legerdemain its Dexterity's, the bestiary having none), its injuries' penalty off it
** (one senseless, or in shock, tests nothing: a critical failure); the grade in the reply.  A swim's (P_SWIM, the
** world's water rule, every actor's: one13b's) its minute's squares and its breath as the character's are (dq0harn.c's
** swim: the grade's yards times its skill index, its Dexterity times 5 a tenth; its Endurance times 10 seconds), in
** w1 and w2 (RS_TEST's swim_reply's: dq0harn.c's s_dig_answer copies them) */
static void tested (void)
{
    const struct bkind* b = unpack (R->actor);
    signed char g;

    g = RS_CONTEST_GRADE (*R) = cr.state != HARN_CONSCIOUS ? G_BADLY : grade (harn_test ((RS_CONTEST_PURPOSE (*R) == P_INITIATIVE ? b->ini :
        5 * cr.att[RS_CONTEST_PURPOSE (*R) == P_STEALTH ? HARN_AGL : RS_CONTEST_PURPOSE (*R) == P_NOTICE_SIGHT ? HARN_EYE : RS_CONTEST_PURPOSE (*R) == P_DIG ? HARN_STR : HARN_DEX]) - 5 * harn_get_pp (&cr) +
        STEP_PCT * (signed char) RS_CONTEST_STEPS (*R)));
    if (RS_CONTEST_PURPOSE (*R) == P_SWIM) {
        R->w1 = (g == G_WELL ? 9 : g == G_PASS ? 7 : g == G_FAIL ? 2 : 0) * (cr.att[HARN_DEX] < 2 ? 1 : cr.att[HARN_DEX] >> 1) * 3 / SQ_FT;
        R->w2 = harn_end (&cr) * 10;
    }
}

/* What a blow left them in, for the world (rs.h's AF_*: the reply's grade as hub.h's FF_*: it keeps it), and the
** creature's courage if it was wounded and stands (shy, w2's bit 0 in the request: a cautious one flees too), its
** heart the steps (RS_HEART's: the denizens' field and bonds, HOUSE.md's morale) */
static unsigned char tupa;                      /* (The attacker, a creature, a level more tired by its round: tup's beside) */

/* Creature side s's courage if it was wounded (hurt) and stands (shy: a cautious one flees too; heart its steps), and a
** beast's a level more tired by its round (t: short of steady, or berserk, it breaks off, HOUSE.md's): 1 it flees, 2 it
** holds back a round; | 4 it bleeds.  Its sheet put in cr first: every creature in a blow its own, one16's */
static unsigned char __fastcall__ nerve (const struct side* s, unsigned char shy, signed char heart, unsigned char hurt,
    unsigned char t)
{
    unsigned char m, f = 0;

    o_on_side (s);
    if (hurt && cr.state == HARN_CONSCIOUS) {
        m = courage (s->b, heart);
        f = m == M_BROKEN || (m == M_CAUTIOUS && shy) ? 1 : m == M_CAUTIOUS ? 2 : 0;
    }
    if (t && !(f & 1) && cr.state == HARN_CONSCIOUS && !(s->b->flags & (BF_FOLK | BF_BIPED | BF_MINDLESS))) {
        m = courage (s->b, heart);              /* (Its fatigue in it) */
        if (m != M_STEADY && m != M_BERSERK) {
            f |= 1;
        }
    }
    return f | (cond_of (&cr) & C_BLEEDING ? 4 : 0);
}

static void __fastcall__ left (unsigned char shy, signed char heart, unsigned char shya, signed char hearta)
{
    const struct rs_effect* e = (const struct rs_effect*) RS_ATTACK_EFFECTS (*R);
    const struct side* s = D.who ? &D : &A;     /* (The creature's: the defender's if it's one, a stray's at one) */
    unsigned char k, f = RS_ATTACK_AF (*R) & (AF_STOPPED | AF_STOPPED_D) ? FF_STOPPED : 0, ha = 0, hd = 0, m;

    for (k = 0; k < RS_EFFECTS && e->kind; ++k, ++e) {
        if (e->kind == X_DEATH) {
            f |= e->target == A.who ? FF_A_DEAD : FF_D_DEAD;
        } else if (e->kind == X_COND_ON) {
            f |= e->cond & C_UNCONSCIOUS ? (e->target == A.who ? FF_A_DOWN : FF_D_DOWN) : FF_PRONE;
        } else if (e->kind == X_DROP) {
            f |= FF_FUMBLE;
        }
        if (e->kind == X_WOUND) {
            ha |= e->target == A.who;
            hd |= e->target == D.who;
        }
    }
    m = nerve (s, shy, heart, s == &D ? hd : ha, s == &D ? tup : tupa);
    f |= m & 1 ? FF_FLEES : 0;
    RS_ATTACK_AF (*R) |= (m & 2 ? AF_CAUTIOUS : 0) | (m & 4 ? AF_BLEEDING : 0);
    if (A.who && D.who && !(RS_ATTACK_FLAGS (*R) & MS_STRAY)) {
        RS_ATTACK_WHOSE (*R) |= nerve (&A, shya, hearta, ha, tupa) << 2;   /* (The attacker's too, both creatures:
                                                **   AW_FLEES, AW_CAUTIOUS, AW_BLEEDING) */
    }
    RS_ATTACK_LEFT (*R) = f;
}

/* r a copy of the request, in the main RAM (but its text: its words put into it) */
static unsigned char shy;                       /* (o_fight's, kept through a blow begun: fbegun's) */
static signed char heart, hearta;
void __fastcall__ o_fight (struct req* r)
{
    unsigned char sb, mi;
    unsigned sw;

    if (fbegun) {
        fbegun = 0;                             /* (A blow begun, its rest: attack's second half, then its words) */
        attack_on ();
        goto told;
    }
    shy = RS_ATTACK_SHY (*r);
    heart = RS_HEART (r);                       /* (Read before the reply's effects take their place) */
    hearta = RS_HEART_A (r);
    prones = RS_ATTACK_FLAGS (*r);
    R = r;
    nfx = 0;
    stress_lv = 1;                              /* (A fight: a foe near) */
    switch (r->kind) {
    case RS_NEW_ACTOR:
        new_beast ();
        return;
    case RS_MORALE:
        morale ();
        return;
    case RS_CONTEST:
        tested ();
        return;
    case RS_WIELD:
        pc_wield (r);
        return;
    case RS_ROUSE:                              /* (A senseless one's shock rolls due by now, the world's as its time
                                                **   comes: w2 the tenths it's senseless still, 0 come round;
                                                **   dead as it lay, never: 0xFFFF, no round of its own after) */
        if (r->actor) {
            unpack (r->actor);
            r->w2 = cr.state == HARN_UNCONSCIOUS ? (unsigned) (bs.out - tnow) : cr.state == HARN_DEAD ? 0xFFFF : 0;
        } else {
            rouse (&pc, &pc_out, 0);
            r->w2 = pc.state == HARN_DEAD ? 0xFFFF : pc_out > tnow ? (unsigned) (pc_out - tnow) : 0;   /* (Its time out ahead:
                                                **   senseless, its next roll's; or out till then, whatever its state) */
        }
        return;
    case RS_HARM:                               /* (A creature's harm, the world's: a fall, a trap's strike, a burn, by its
                                                **   sheet as the character's is by its own; the one path's step, 2026-11-23) */
        D.b = unpack (r->actor);
        D.c = &cr;
        D.who = r->actor;
        if (cr.state == HARN_DEAD || RS_HARM_CAUSE (*r) == HC_STRUCK) {
            r->result = 1;                      /* (Dead already; a blow at a thing's own hurt, gear.c's) */
            return;
        }
        sb = RS_HARM_SHY (*r) & 1;              /* (Shy, read before its effects take its place) */
        D.they = prones & RS_THEY;
        A.who = 0;
        hbeast ();
        tup = tupa = 0;
        left (sb, heart, 0, 0);                 /* (Its courage tested as it's wounded, as a blow's is: its heart the
                                                **   steps, the reply's grade FF_FLEES, AF_CAUTIOUS in its c; the
                                                **   user's, 2026-11-23) */
        put (line[0]);
        pack ();
        return;
    }
    if (r->other == RS_THING) {
        if (r->actor) {
            beast_side (&A, r->actor);          /* (A creature's blow at a door: its sheet's, read, not kept; Phase
                                                **   3C's one path) */
        }
        hit_thing (r, &A);                      /* (Gear.c's: overlay 3's) */
        return;
    }
    memset (RS_ATTACK_EFFECTS (*r), 0, sizeof RS_ATTACK_EFFECTS (*r));              /* (RS_ATTACK) */
    line[0][0] = line[1][0] = 0;
    mi = RS_ATTACK_FLAGS (*r) & RS_MISSILE;
    A.who = r->actor;                           /* (A blow between any two, one16's: the character and an actor either
                                                **   way, or two actors (a missile's stray's before), each creature's
                                                **   sheet its own, one in cr at a time, on_side's) */
    D.who = r->other;
    A.they = r->actor && (RS_ATTACK_FLAGS (*r) & (r->other ? RS_THEY_A : RS_THEY));
    D.they = r->other && (prones & RS_THEY);
    if (r->actor) {
        beast_side (&A, r->actor);
        if (mi) {
            A.aml = A.b->w[0].ml - 5 * harn_get_pp (&cr) - 10;    /* (A missile's: a creature's skill at it its own
                                                **   weapon's, ten less, the house's) */
        }
    } else {
        pc_side (&A);
    }
    if (!mi) {
        heft (&A);                              /* (Its weapon's version: D13's, by its own sheet, as it's made) */
    }
    if (r->other) {
        beast_side (&D, r->other);
    } else {
        pc_side (&D);
    }
    if (mi) {                                   /* (A missile's: overlay 7's, missile.c) */
        if ((sw = shot ()) & SHOT_DROP) {        /* (Its strike, its fumble's drop: overlay 2's, here) */
            o_on_side (&A);
            effect (A.who, X_DROP, 0, 0, A.who ? DH_RIGHT : pc_hand & IH_BOTH, 0);
        } else if (sw) {
            sb = RS_ATTACK_ASPECT (*R);
            RS_ATTACK_ASPECT (*R) = sw >> 12 & 3;                 /* (strike's: the attacker's aspect, its request's b) */
            hit (&A, &D, sw >> 8 & 3, sw >> 10 & 3, sw);
            RS_ATTACK_ASPECT (*R) = sb;
        }
    } else {
        heft (&D);
        if (RS_ATTACK_FLAGS (*r) & RS_GRAPPLE) {
            grip ();                            /* (A grapple: grapple.c's, overlay 9's, 2026-11-09) */
        } else {
            attack ();
            if (fbegun) {
                return;                         /* (Begun: rf_answer's mark, then the rest) */
            }
        }
        if (RS_ATTACK_OUTCOME (*r) != 0xFF && (unsigned char) (RS_ATTACK_OUTCOME (*r) - O_RISE) > O_REARM - O_RISE && !r->actor) {
                                                /* (The character's skill used in it, for its development rolls,
                                                **   opened its first time, the book's, Combat 19: its weapon striking;
                                                **   skills.c's, slice 4.4's; not a turn spent getting up or taking
                                                **   its weapon up again: "You've begun to learn Club" as it rose, a
                                                **   torch in hand, till 2026-11-24) */
            skill_used (A.sk);
        }
    }
told:
    if (RS_ATTACK_OUTCOME (*r) != 0xFF && r->actor && !r->other) {   /* (Or the thing that blocked, its dodge: at it, a shot too) */
        skill_used (RS_ATTACK_DEFENCE (*r) != D_NONE ? D.sk : 0xFF);
    }
    tup = tupa = 0;
    if (RS_ATTACK_OUTCOME (*r) != 0xFF && !(RS_ATTACK_FLAGS (*r) & MS_STRAY)) {
        tupa = r->actor && worked (r->actor);   /* (Its round of the fight, each creature's in it: strenuous work) */
        tup = r->other && worked (r->other);
    }
    put (A.word);
    put ("\n");
    put (D.word);
    put ("\n");
    put (line[0]);
    put ("\n");
    put (line[1]);
    o_on_side (&A);
    sw = health_of (A.c);
    o_on_side (&D);
    RS_ATTACK_HEALTH (*r) = sw | health_of (D.c) << 8;
    if (RS_ATTACK_OUTCOME (*r) != 0xFF) {
        left (shy, heart, (RS_ATTACK_FLAGS (*r) & RS_SHY_A) != 0, hearta);
    }
    pack ();
}
