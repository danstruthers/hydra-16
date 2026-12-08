/*
** afflict.c - (dq0harn, overlay 8) the character's afflictions (2026-10-31: HOUSE.md's poison, bad air and disease):
** the book's way with them (Physician 4: a poison an infection whose intervals are shortened to the toxin, a disease a
** Contagion Index and a healing rate, its recovery rolled daily on the Infection table, gone at H6, dead at H0; the
** HarnWorld Bestiary's venoms, its grave-wight's grave rot), one course for each, two at once: a toxin (a venom, a
** poison: pv) and a disease (pd); and the air it breathes (rf/air.c's, every ruleset's).  Its symptoms the book's special
** penalty to physical skills, as fatigue levels held (afffl: in the universal penalty, every test's; not rested off
** till it's over, as the want's aren't).  Moved from heal.c's overlay 7 (its venoms, the status's words, the save's line)
** with the venom's course and dice as they were.
**
** The house's (HOUSE.md, for the user's review): the kinds, their rates, intervals and symptoms below; a disease
** caught told only as it shows (its incubation's hours on); the dose of a poison its rate (1 slight H5 ... 3 strong
** H3); spoiled food never kills (held at H1); the poisons' cure an antidote's (a remedy's hook: aff_cure).
*/

#pragma code-name ("OV8CODE")
#pragma rodata-name ("OV8RODATA")
#pragma local-strings (on)

#include <stdlib.h>
#include <string.h>
#include <harn.h>
#include "../dq0/hub.h"
#include "../dq0/rs.h"
#include "dq0harn.h"

extern unsigned long xs_seed;
extern unsigned long vseed;

static void vdice5 (void)                       /* (heal.c's vdice, overlay 8's own: the body's own dice) */
{
    unsigned long t = xs_seed;

    xs_seed = vseed ? vseed : t ^ 0x56454E4FUL;
    vseed = t;
}

static void __fastcall__ nput (const char* s)  /* (heal.c's nput, overlay 8's own) */
{
    unsigned char n = strlen (news);

    if (n + strlen (s) >= NEWS_N - 1) {
        n = 0;                                  /* (Full, its words not told yet: the latest kept) */
    }
    strcpy (news + n, s);
}

#include "course.h"

static const unsigned char aff_of[NAK] = { 0, VK_DART, VK_CONTACT, VK_FOOD, VK_FLUX };   /* (AK_*'s kinds) */

struct venom pv;                                /* (The character's toxin: dq0harn.h's) */
struct sick pd;                                 /* (Its disease) */
unsigned char afffl;                            /* (Its symptoms' and its breath's fatigue levels, held) */
unsigned char aff_breath;                       /* (Its breath's, rf/air.c's: among them) */

#include "../dq0/rshouse.h"                   /* (The air: rshouse.h's air_of, hair.c's, this overlay's) */

/* A disease's exposure (kind k, its index less d steps the worse: a dose): the book's test, its Contagion Index times
** the Endurance (95 at most), failed caught; nothing told (it shows on its incubation's end) */
static void __fastcall__ expose (unsigned char k, unsigned char d)
{
    int t = (int) (venoms[k].ci > d ? venoms[k].ci - d : 1) * harn_end (&pc);

    if (pd.hr || HARN_SUCCESS (harn_test (t > 95 ? 95 : t))) {
        return;
    }
    pd.kind = k;
    pd.hr = venoms[k].hr;
    pd.inc = venoms[k].inc * 60;
    pd.left = 0;
}

/* A toxin taken (kind k, its rate hr): the worse kept if it's poisoned already (its course as it was, the house's);
** else its first roll at once, its words */
static unsigned char __fastcall__ take (unsigned char k, unsigned char hr, unsigned char loc, unsigned char sw)
{
    static const char* const took[] = {
        " The bite burns: there's venom in it.", " The dart's poison burns in the wound.",
        " Your skin burns and tingles: there was poison on it.", " Your belly cramps: the food was bad."
    };

    if (pv.hr) {
        if (hr < pv.hr) {
            pv.hr = hr;
            pv.kind = k;
        }
        return 0;
    }
    pv.hr = hr;
    pv.kind = k;
    pv.left = 0;
    pv.loc = loc;
    out_t = 0;
    nput (took[k < VK_DART ? 0 : k - VK_DART + 1]);
    if (sw) {
        vdice5 ();                              /* (Its first roll the body's own dice, as the venom's was) */
    }
    venom_roll ();
    if (sw) {
        vdice5 ();
    }
    levels ();
    return 1;
}

/* A venomous or sickly creature's bite or claws at the character (fight.c's strike: key its kind's, the bestiary's;
** at loc, its effective impact): a venom in it, unless a minor bite's too weak to carry it (its rate a point more for
** each point of impact under 5, over 5 none: the bestiary's option), and its first roll at once, 1 if it's told
** (news); a disease's exposure (a rat's, a ghoul's: drawing blood), nothing told */
unsigned char __fastcall__ o_envenom (const char* key, unsigned char loc, int impact)
{
    unsigned char k, hr, t = 0;

    for (k = 0; k < NVENOMS && strcmp (venoms[k].key, key); ++k) {
    }
    if (k == NVENOMS || pc.state == HARN_DEAD) {
        return 0;
    }
    if (venoms[k].how & V_SICK) {
        if (!pd.hr) {
            vdice5 ();                          /* (The body's own dice: a fight's roll as they did) */
            expose (k, 0);
            vdice5 ();
        }
    } else {
        hr = venoms[k].hr + (impact < 5 ? 5 - impact : 0);
        if (hr <= 5) {
            if ((venoms[k].how & V_BLEED) && pc.ninj) {
                pc.inj[pc.ninj - 1].flags |= HARN_IF_BLEEDER;  /* (The adder's: its bite a B1 bleeder) */
            }
            t = take (k, hr, loc, 1);
        }
    }
    return t;
}

/* RS_TIME's for the character (heal.c's body_time, r a copy): what it's exposed to now (x[18], its dose x[19]), the
** air it breathes (x[20], its flame x[21]: rf/air.c's), its toxin's course for w1 minutes at what it's about (a: its
** interval at rest, half that about, a quarter at vigorous work, the bestiary's), its disease's (shown after its
** incubation, then daily); the grade's bits (2 news, 4 worse: a hard stop) */
signed char __fastcall__ test_sk (harn_char* c, unsigned char sk, signed char steps);    /* (Overlay 5's stub) */
static void __fastcall__ remedy (unsigned char k);
unsigned char __fastcall__ o_aff_cure (unsigned char power);
unsigned char __fastcall__ o_aff_time (struct req* r)
{
    unsigned m = RS_TIME_MINUTES (*r);
    unsigned char k = 0, d = 1, o = 0, n = strlen (news), q = 0, f = 0;

    if (r->actor == 0xFF) {                     /* (The world's: what it's exposed to, the air; the UI's, a drink) */
        k = RS_TIME_AFF (*r);
        d = RS_TIME_DOSE (*r);
        q = RS_TIME_AIR (*r);
        f = RS_TIME_FLAME (*r);
    } else if (RS_TIME_FOUL (*r)) {               /* (Still water drunk where it stands: foul, the flux's; a sip of it,
                                                **   no pints, the taste's: a tenth of the dose, so the Contagion test
                                                **   only one time in ten, d100 at 10 or under, the user's, 2026-11-11) */
        k = (RS_TIME_DRINK (*r) & 0x3F) || HARN_SUCCESS (harn_test (10)) ? AK_FLUX : 0;
        RS_TIME_DRINK (*r) &= 0x7F;
    } else if (RS_TIME_TAKEN (*r)) {           /* (A remedy taken, 2026-11-02: HOUSE.md's remedies) */
        remedy (RS_TIME_DRINK (*r) & 3);
        RS_TIME_DRINK (*r) = 0;
    }
    if (q || f || air_lv || air_st[0]) {
        o = air_of (q, f, m);                   /* (The air: rshouse.h's; its breath's levels its air_lv) */
        aff_breath = air_lv;
        if (o & 1) {
            pc.state = HARN_DEAD;
        }
        o &= 6;
    }
    o |= aff_course (m, RS_TIME_ABOUT (*r));   /* (The m minutes passed first: what it's exposed to is now, at their
                                                **   end, its course from now on, not over the minutes before it was
                                                **   taken (the null ruleset's way): one16d's) */
    if (k && k < NAK && pc.state != HARN_DEAD) {   /* (Exposed: a poison taken at once, a disease caught or not) */
        k = aff_of[k];
        if (venoms[k].how & V_SICK) {
            expose (k, d ? d - 1 : 0);
        } else {
            take (k, venoms[k].hr + 2 - (d > 2 ? 2 : d), 0, 0);
        }
    }
    levels ();
    return o | (strlen (news) != n ? 2 : 0);
}

/* The character's afflictions put aside in fb (back 0) or back (1): its sheet, its toxin and disease, their levels, a
** venom's ache's time out, what dealt its injuries, its news (aff_den's) */
static void* const kept_p[] = { &pc, &pv, &pd, &afffl, &aff_breath, &out_t, pc_by, news };
static const unsigned char kept_n[] = { 0, sizeof pv, sizeof pd, 1, 1, 2, HARN_INJMAX, NEWS_N };
typedef char pcsave_fits[BBODIES + 0x100 + KOSZ + sizeof pc + sizeof pv + sizeof pd + 4 + HARN_INJMAX + NEWS_N <= 0x2000 ?
    1 : -1];                                    /* (fb whole: the bodies 16 bytes each since one19's want) */
static void __fastcall__ aside (unsigned char back)
{
    unsigned char* p = PCSAVE;
    unsigned char i;
    unsigned n;

    for (i = 0; i < sizeof kept_n; ++i) {
        n = i ? kept_n[i] : sizeof pc;
        if (back) {
            bread (fb, p, kept_p[i], n);
        } else {
            bwrite (fb, p, kept_p[i], n);
        }
        p += n;
    }
}

/* A creature's toxin (one15b, 2026-12-01: B4, poison wounds every body by the same rules; P2, by the same code):
** creature n's (its sheet's number, under NTOX), its sheet unpacked in cr (heal.c's body_time), its body b (TB_*: what
** it's exposed to now, its dose, what it's about), m minutes passed.  The creature put in the character's place for it
** (the character's put aside), its toxin pv, no disease, its symptoms' levels afffl: what it's exposed to taken (a
** poison's, as the character's; a disease never caught by a creature, the house's: heal.c's), its course run (aff_course,
** the character's: its interval by what it's about, its rolls by its own Endurance, gone at H6, dead at H0), its
** symptoms' levels kept (held, added to its fatigue as it's unpacked: fight.c's); no words (the character's news put
** back: a creature's death the world's to tell, by what's seen).  1 dead of it now, 2 a toxin in it still */
unsigned char __fastcall__ o_aff_den (unsigned char n, unsigned char b, unsigned m)
{
    static struct ctox t;
    static unsigned char o;

    o = cr.state;
    bread (sb, TOX + n * 4, &t, 4);
    if (o != HARN_DEAD) {
        aside (0);
        memcpy (&pc, &cr, sizeof pc);
        memset (pc_by, 0, HARN_INJMAX);
        pv.hr = t.hr;
        pv.loc = t.loc;
        pv.kind = t.kind & 15;
        pv.left = t.left;
        pd.hr = aff_breath = 0;
        afffl = t.kind >> 4;
        aff_course (m, TB_ABOUT (b));          /* (The m minutes passed first, then what it's exposed to now, as the
                                                **   character's: one16d's) */
        if ((o = TB_AFF (b)) != 0 && !(venoms[o = aff_of[o]].how & V_SICK) && pc.state != HARN_DEAD) {
            take (o, venoms[o].hr + 2 - (TB_DOSE (b) > 2 ? 2 : TB_DOSE (b)), 0, 0);
        }
        levels ();
        t.hr = pv.hr;
        t.loc = pv.loc;
        t.kind = pv.kind | afffl << 4;
        t.left = pv.left;
        memcpy (&cr, &pc, sizeof cr);
        aside (1);
        o = cr.state == HARN_DEAD;              /* (Dead of it now) */
    } else {
        o = 0;
    }
    if (cr.state == HARN_DEAD || !t.hr) {
        t.hr = t.kind = 0;                      /* (Over, or dead with it: none) */
    }
    bwrite (sb, TOX + n * 4, &t, 4);
    return o | (t.hr ? 2 : 0);
}

/* A remedy taken (RS_TIME's RT_TAKEN, the UI's: k 1 an antidote, against the toxin, its power 2; 2 a remedy, against
** the disease, its power 1), dosed by the taker's Physician (the book's, Physician 4: medicine combats an infection;
** the house's: a critical success a point the more, a critical failure a point the less), the rate the better by it;
** nothing for it, told so (HOUSE.md's remedies, 2026-11-02) */
static void __fastcall__ remedy (unsigned char k)
{
    signed char g = test_sk (&pc, HARN_PHY, 2);
    unsigned char p = (k == 1 ? 2 : 1) + (g == G_WELL) - (g == G_BADLY);

    if (k == 1 ? !o_aff_cure (p) : !pd.hr || !p) {
        nput (k == 1 ? " It does nothing for you: there's no poison in you that it can reach." :
            " It does nothing for you.");
        return;
    }
    if (k == 2) {
        if ((pd.hr += p) >= 6) {
            pd.hr = 0;
            nput (" The remedy works: the sickness leaves you.");
        } else {
            nput (" The remedy eases the fever a little.");
        }
        levels ();
    }
}

/* A remedy's hook (remedy's: an antidote): the toxin's rate the better by its power (a theriac's 2), its words; 1 if it
** did anything */
unsigned char __fastcall__ o_aff_cure (unsigned char power)
{
    if (!pv.hr || pv.kind < VK_DART && venoms[pv.kind].how & V_NUMB && power < 2) {
        return 0;
    }
    pv.hr += power;
    if (pv.hr >= 6) {
        pv.hr = 0;
        nput (" The remedy works: the poison's hold on you passes.");
    } else {
        nput (" The remedy eases you a little.");
    }
    levels ();
    return 1;
}

/* Its tongues and scripts (tongues, dq0harn.h's: the plan for the game between dungeons, its step 8): its file's line l,
** "language NAME=ML" or "script NAME[=ML]", into it (a script's " *NAME=ML", a tongue's " NAME=ML"; any other line
** passed over); or its next line made in l from it, past its own tongue (tw: where; l[0] 0, no more, and from the
** first again).  Overlay 6's, beside heal.c, called by their stubs (overlay 8's room for a creature's toxin, aff_den:
** one15b, 2026-12-01) */
unsigned char tw;

#pragma code-name (push, "OV6CODE")
#pragma rodata-name (push, "OV6RODATA")
void __fastcall__ o_tongue_in (char* l)
{
    unsigned char n = 0;
    const char* p;

    if (!strncmp (l, "language ", 9) || !strncmp (l, "script ", 7)) {
        l = *l == 's' ? (l[5] = ' ', l[6] = '*', l + 5) : l + 8;
        for (p = tongues + 1; (p = strchr (p, ' ')) != 0; ++p) {
            ++n;                                /* (Those past its own so far) */
        }
        if (n < TONGUE_LINES && strlen (tongues) + strlen (l) < sizeof tongues) {
            strcat (tongues, l);
        } else {
            tongues[0] = '!';                   /* (More than it can hold: the sheet refused, loudly, not cut short) */
        }
    }
}

void __fastcall__ o_tongue_out (char* l)
{
    const char* p = tongues + (tw ? tw : 7);
    const char* e;
    unsigned char g;

    if (!*p) {
        tw = l[0] = 0;
        return;
    }
    e = strchr (p + 1, ' ');
    e = e ? e : p + strlen (p);
    g = p[1] == '*' ? 2 : 0;
    strcpy (l, g ? "script " : "language");
    strncat (l, p + g, e - p - g);
    tw = e - tongues;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

void __fastcall__ tongue_in (char* l);          /* (Their stubs) */
void __fastcall__ tongue_out (char* l);

/* The save's line of the body (the character's file's "body": its venom, its rest toward its healing in minutes, its
** disease, its breath; and senseless, its fall, the shock rolls made since and its time out, each long in two halves,
** low first (sheet.c's ko_at[0], ko_n[0], pc_out: a game kept mid black-out goes on where it was, the user's K16,
** 2026-11-21); and its hunger and thirst, their minutes, their levels as last told, its meals left of a ration begun and
** its fatigue from them (rf/want.c's want_pc, wantfl: the referee's own, step 12's), "body 3 14 0 25 1200 0 0 0 0 0
** 0 0 0 0 0 0 480 120 1 2 0"), into l (rd 0); or read back from l (rd 1: after "body ").
** And its skills' growth, "body u..." lines (skills.c's: rd 2 the next made, rd 3 cleared, rd 1 its u read), and after
** them its tongues' and scripts' lines (rd 2 on; rd 3 cleared, its own alone; rd 4 a line of the file's, l whole) */
void __fastcall__ o_body_line (char* l, unsigned char rd)
{
    char b[8];
    unsigned v[21];
    unsigned char k;

    if (rd == 4) {
        tongue_in (l);
        return;
    }
    if (rd == 2 && tw) {
        tongue_out (l);
        return;
    }
    if (rd >= 2 || (rd && *l == 'u')) {
        if (rd == 3) {
            tongues[7] = tw = 0;
            tongues[0] = ' ';                   /* (Not refused: tongue_in's) */
        }
        skill_line (l, rd);
        if (rd == 2 && !l[0]) {
            tongue_out (l);
        }
        return;
    }
    if (!rd) {
        v[0] = pv.hr;
        v[1] = pv.loc;
        v[2] = pv.kind;
        v[3] = pv.left;
        v[4] = rest_m;
        v[5] = pd.hr;
        v[6] = pd.kind;
        v[7] = pd.left;
        v[8] = pd.inc;
        v[9] = air_st[0];
        v[10] = afffl;
        *(unsigned long*) (v + 11) = ko_at[0];
        v[13] = ko_n[0];
        *(unsigned long*) (v + 14) = pc_out;
        v[16] = want_pc.hunger;
        v[17] = want_pc.thirst;
        v[18] = want_pc.levels;
        v[19] = want_pc.meals;
        v[20] = wantfl;
        strcpy (l, "body");
        for (k = 0; k < 21; ++k) {
            strcat (l, " ");
            strcat (l, utoa (v[k], b, 10));
        }
        return;
    }
    memset (v, 0, sizeof v);
    for (k = 0; l && k < 21; ++k) {
        v[k] = atoi (l);
        if ((l = strchr (l, ' ')) != 0) {
            ++l;
        }
    }
    pv.hr = v[0];
    pv.loc = v[1];
    pv.kind = v[2] < NVENOMS ? v[2] : 0;
    pv.left = v[3];
    rest_m = v[4];
    pd.hr = v[5];
    pd.kind = v[6] < NVENOMS && (venoms[v[6]].how & V_SICK) ? v[6] : VK_FLUX;
    pd.left = v[7];
    pd.inc = v[8];
    air_st[0] = v[9] > 255 ? 255 : v[9];    /* (Its whitedamp's doses: its blackdamp's none, as before) */
    air_st[1] = 0;
    afffl = v[10];                              /* (In its fatigue already, the sheet's) */
    ko_at[0] = *(unsigned long*) (v + 11);      /* (Senseless as it was kept: an old file's none, 0) */
    ko_n[0] = v[13];
    pc_out = *(unsigned long*) (v + 14);
    want_pc.hunger = v[16];                     /* (Its want as it was kept: an old file's none) */
    want_pc.thirst = v[17];
    want_pc.levels = v[18];
    want_pc.meals = v[19];
    wantfl = v[20];
    aff_breath = air_lv = 0;
}

/* The status's (sheet.c's o_state's): the venom or poison in it, its sickness (shown), its breath, the blood it's lost,
** a wound treated (HOUSE.md's wounds over time) */
void o_body_state (void)
{
    unsigned char k, n = 0;

    for (k = 0; k < pc.ninj; ++k) {
        n += (pc.inj[k].flags & HARN_IF_TREATED) != 0;
    }
    if (n) {
        put (n == pc.ninj ? "; all tended" : "; some tended");
    }
    if (pv.hr && pv.kind < VK_DART) {
        put ("; poisoned, the venom in your ");
        put (place (pv.loc));
    } else if (pv.hr) {
        put ("; poisoned");
    }
    if (pd.hr && !pd.inc) {
        put ("; feverish");
    }
    if (aff_breath) {
        put (aff_breath >= 6 ? "; overcome by the foul air" : "; short of breath");
    } else if (air_st[0] >= 30) {
        put ("; your head aching");
    }
    if (pc.bl) {
        put (2 * pc.bl > harn_end (&pc) ? "; faint from the loss of blood" : "; weak from the loss of blood");
    }
}
