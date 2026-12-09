/*
** look.c - Dingus Quest Zero's places told (the UI's): what the character perceives, in words (look: words.c's, an
** overlay, from the world's record of it in the hub, level.h's struct sight: the UI never reads the dungeon); and the
** map (the maker draws its window into the hub, on asking), with the character's state beside it.
**
** The words are the character's: only what it sees now (or, in the dark, feels), each where it lies from it as it
** faces (one of eight: ahead, ahead to its right ... ahead to its left), and how far above or below it.  A room's
** size it knows when it's seen the whole of it; a ceiling when the light reaches it.
**
** The words for the places are the theme's (theme.h: a stratum's name, a room's by its kind, a lit room's light;
** theme.c's).
**
** The map's code is a swapped part's (part map: swap.inc), called through its stub (bank.s's map): the maker draws it
** (dq0m/map.c: what the character sees now as it is, the rest as it's kept, turned as it faces for one that doesn't
** know north), each square's layer beside it, coloured here (the player's colour on: what's seen now bright, what's
** remembered dim, what's drawn on its map brown, the character bright cyan; colour off, plain letters: pace.c's), the
** facing the one it believes in (the hub's pc_skew, pc_lost); turned, a compass in its top right corner, the north
** it believes in marked N (a ? when it knows it's lost its bearings).
*/

#include <stdlib.h>
#include <string.h>
#include <hydra.h>
#include "dq0.h"
#include "hub.h"
#include "level.h"

#pragma local-strings (on)                      /* (A function's strings beside it: a swapped part's in it) */

char lb[400];                                   /* The words, as they're made (words.c's), */
char* lbe;                                      /*   their end, */
const char* const wl_said[2] = {                   /* (A well's shaft overhead, its foot's, words.c's; and a vault's: the main
                                                **   RAM's, overlay 2 full, 2026-11-06) */
    " Above you the well's shaft rises to its mouth, far overhead.",
    " A pointed vault rises high overhead, to "
};
unsigned lbn;                                   /*   and how many a look's said already (streamed: lb_stream) */
unsigned char lb_stream;                        /* A look's words said a sentence at a time as they're made (words.c's
                                                **   add): its first out while the rest is worked out */
unsigned told[TOLD];                            /* The sentences the looks have said this answer, each one's hash
                                                **   (words.c's lb_out: none said twice; none yet as a command's taken), */
unsigned char ntold;                            /*   and how many */
struct sight sight_copy;                        /* The hub's record, copied for the overlay */
unsigned char sight_light;                      /*   and the character's light, */
char sight_lamp[14];                            /*   what gives it, named */
unsigned char sight_close;                      /*   and a close look (look's first 2) */

#pragma code-name (push, "ROMCODE")    /* (The UI's code in the paged ROM, dq0rom: A1's, 2026-12-08: the
                                        **   main RAM's room, called by jsr as it was) */

/* A look's words so far said (words.c's, seen.c's and dens.c's lb_out: lbsaid.s's lb_said), a sentence at a time as the
** next begins; a look with names given its room's name put in its first sentence as that's said (names_look's: part
** names_said's, the hub in the window for it, the overlay's put back after).  Made whole, not streamed, till fix3,
** 2026-11-25, the name put in as the last of it was made: a long one ran past lb's 400 bytes into lbe (dq0sway's
** "you.O", fix2's heard sentence; the rest of it, fix3's), its every sentence now in lb alone as it's made */
static unsigned char lb_name;                   /* (Its room's name still to put in: look's) */
void lb_out (void)
{
    unsigned w;

    if (lb_name) {
        lb_name = 0;
        w = hub_here ();
        hub_map (0);
        names_look (1);
        hub_back (w);
    }
    lb_said ();
}

/* The senses' record (their bank's) copied out, into sight_copy: what reads it reads the copy */
struct sight* sight_get (void)
{
    hub_mem (SIGHT_BANK, &sight_copy, SIGHT, sizeof sight_copy);
    return &sight_copy;
}

/* The things' words (the UI bank's things_text) copied out, into lb: the world's coded sentences worded (tt_words,
** said.txt's SA rows: narration as data, stage 5, 2026-11-12) */
unsigned char tt_sa;
const char* tt (void)
{
    hub_mem (UI_BANK, lb, UIREC->things_text, sizeof lb);
    tt_words (UIREC->things_text);
    return lb;
}

/* The senses' record copied (sight_copy), summed up to the things: where it stands, how much of it's seen, its dark, its
** own light, its doors, ways and ceiling; not its seq, nor first, the UI's (sight_same's, a light's change compared
** with the last look's: the main RAM's, part where not copied in for each look's words, 2026-11-18) */
static unsigned sight_sum;
static unsigned sight_sum_of (void)
{
    unsigned char a = 0, b = 0;
    const unsigned char* p = &sight_copy.where;

    do {
        if (p != &sight_copy.first) {
            b += a += *p;
        }
    } while (++p != &sight_copy.nitems);
    return a | b << 8;
}

/* What the character perceives (first: the first time there; 2, a close look, the room's figures with it; | 4, as a
** run or a sprint ends: briefly; 8, a look one way's: what it sees that way, way.c's; 32, LOOK_NEW, only what's
** new since the command, a walk over for it just done, task.c's; 16, the traces read, the world's reply, words.c's): the senses'
** record copied, worded (overlay 2) */
void __fastcall__ look (unsigned char first)
{
    sight_close = first & 58;                   /* (The theme's words for a place's first sight: later) */
    sight_get ();
    sight_copy.first |= first & 4 ? SIGHT_HURRY : 0;
    sight_light = HUB->alight[0];
    strcpy (sight_lamp, HUB->pc_lamp);
    pc_face = HUB->pc.face;
    if (names_n) {
        names_look (0);                         /* (Its things named marked; then the room's name: names.c's) */
    }
    lb_stream = 1;                              /* (Said as it's made; with names, the room's put in its first sentence
                                                **   as that's said, lb_out's) */
    lb_name = names_n != 0;
    words ();
    lb_stream = lb_name = 0;
    sight_sum = sight_sum_of ();                /* (What it saw, kept: a light's change compared with it, main.c's E_VIEW;
                                                **   after its words, their first letter the sooner, 2026-11-18: the
                                                **   words change none of what's summed) */
}

/* A denizen the character sees has moved (the world's E_VIEW, V_STIR): the senses' record copied, worded (overlay
** 2), and told if what it sees of them has changed */
void stir (void)
{
    sight_get ();
    pc_face = HUB->pc.face;
    stir_words ();
    lb_tell ();                                 /* (Said, and kept as told: the look after, a walk stopped by it,
                                                **   tells it not again, lbsaid.s's) */
}

#pragma code-name (pop)

/* ---- The map, and beside it (under it, if the screen's too narrow) the character's state: where it is (its
** stratum, its depth, its square), the way it faces, its light, its senses as they are now (the summary's, whatever
** lowers them in them), and the ruleset's short lines (the referee's: the attributes, the penalties) */

#define PANEL       14                          /* The panel's width */
#define PLINES      18
#define panel       ((char (*)[PANEL + 1]) lb)  /* (In lb: no look's being made as the map's shown; 270 bytes of the
                                                **   main RAM) */
typedef char panel_fits[PLINES * (PANEL + 1) <= sizeof lb ? 1 : -1];
static unsigned char np;

#pragma code-name (push, "SW_map_CODE")
#pragma rodata-name (push, "SW_map_RODATA")

static void __fastcall__ pline (const char* s)
{
    if (np < PLINES) {
        strncpy (panel[np], s, PANEL);
        panel[np++][PANEL] = 0;
    }
}

/* A line of the panel: words, a number, words */
static void __fastcall__ num (const char* a, int v, const char* z)
{
    static char b[PANEL + 1];
    char n[8];

    strcpy (b, a);
    strcat (b, itoa (v, n, 10));
    strcat (b, z);
    pline (b);
}

/* The panel's lines, from the hub's header, and the referee's (rules: its lines, each ended by a new line): the
** square only for one that knows north (else its coordinates would give the true north away); the facing the one it
** believes in, a ? after it when it knows it's lost its bearings */
static void __fastcall__ make_panel (const char* rules)
{
    static char b[PANEL + 1];
    static struct { unsigned char sname, style; int z; } w;
    const char* e;
    unsigned char n;

    np = 0;
    hub_mem (SIGHT_BANK, &w, &SIGHT->sname, sizeof w);   /* (The senses' record's: the stratum's name, the depth) */
    theme_named (TN_STRATUM, w.sname);
    pline (tname);
    num ("Depth ", -w.z, " ft");
    if (HUB->pcsum.northsense) {
        num ("Sq ", (int) (HUB->pc.x - 32768U), ",");
        strcat (panel[np - 1], itoa ((int) (HUB->pc.y - 32768U), b, 10));
    }
    strcpy (b, "Facing ");
    strcat (b, head_abbr[(HUB->pc.face + HUB->pc_skew) & 7]);
    strcat (b, HUB->pc_lost ? "?" : "");
    pline (b);
    if (HUB->alight[0]) {
        num ("Light ", HUB->alight[0] * SQ_FT, " ft");
    } else {
        pline ("No light");
    }
    num ("Sight ", HUB->pcsum.sight, "");
    num ("Hearing ", HUB->pcsum.hearing, "");
    num ("Smell ", HUB->pcsum.smell, "");
    pline ("1-9 up a-i dn");
    while (*rules) {                            /* (The referee's, a line each) */
        e = strchr (rules, '\n');
        n = e ? e - rules : strlen (rules);
        strncpy (b, rules, n > PANEL ? PANEL : n);
        b[n > PANEL ? PANEL : n] = 0;
        pline (b);
        rules += e ? n + 1 : n;
    }
}

/* The layers' colours (SGR's: ML_*'s), and a row's own put back after it */
static const char* const sgr[] = { "\x1b[97m", "\x1b[90m", "\x1b[33m", "\x1b[96m", "\x1b[36m" };
#define LINE        (MAP_W + PANEL + 3 + 160)   /* (A row's line: its letters, its colours' changes, the panel's) */

/* A passage's slant drawn as a slant (the user's, 2026-10-31: ways off the compass; HOUSE.md's a passage's heading),
** on the map as the maker drew it (the UI bank's rows, as they're turned): a passage's square ('#') that's an elbow (two
** ways out of it a quarter apart, nothing else beside it but walls and rock) with an elbow turned the same way beside
** it along one of its two, a staircase of short steps, drawn '/' or '\' along it; a bend's corner alone stays '#'.  A
** row's worked out from the rows as drawn, two above it and two below, into the row shown (the same as the rows marked
** whole: a mark was a passage's square to the others; 2026-11-17, the map shown a row at a time) */
#pragma bss-name (push, "SW_map_RODATA")        /* (Its state the part's own: none kept from one map to the next) */
static unsigned char ml[MAP_H], em;
static const signed char ex[4] = { 0, 1, 0, -1 }, ey[4] = { -1, 0, 1, 0 };

static unsigned char __fastcall__ mc (signed char x, signed char y)    /* (The map's square: ' ' off it) */
{
    return (unsigned char) y < MAP_H && (unsigned char) x < ml[y] ? UIREC->map[y][x] : ' ';
}

static unsigned char __fastcall__ elbow (signed char x, signed char y)    /* (1 '/', 2 '\', its two ways in em) */
{
    unsigned char d, n = 0, c = mc (x, y);

    if (c != '#') {
        return 0;                               /* (Not a passage's square) */
    }
    for (d = em = 0; d < 4; ++d) {
        c = mc (x + ex[d], y + ey[d]);
        if (c != ' ' && c != '-' && c != '|' && c != '/' && c != '\\') {
            em |= 1 << d;
            ++n;
        }
    }
    return n != 2 ? 0 : em == 6 || em == 9 ? 1 : em == 3 || em == 12 ? 2 : 0;
}

/* Row y's slants made in r, its copy */
static void __fastcall__ slants (char* r, signed char y)
{
    static signed char x;
    static unsigned char k, m, d;

    hub_map (UI_BANK);
    for (x = 0; x < ml[y]; ++x) {
        if ((k = elbow (x, y)) != 0) {
            for (m = em, d = 0; d < 4; ++d) {
                if ((m >> d & 1) && elbow (x + ex[d], y + ey[d]) == k) {
                    r[x] = k == 1 ? '/' : '\\';
                    break;
                }
            }
        }
    }
    hub_map (0);
}

static unsigned char cq, cn, side;              /* (The compass's letter (none: north up) and its way; the panel beside) */
static unsigned char lays[MAP_W];
#pragma bss-name (pop)

/* The map's line k: row y (0xFF: none, the panel's line alone), its colours, its slants, the compass in its top three
** (turned), and the panel's line k beside it (line: room for it, LINE) */
static void __fastcall__ map_line (char* line, unsigned char y, unsigned char k)
{
    char* o = line;
    char* r = line + LINE - MAP_W - 1;          /* (A row's letters at the line's end, coloured into its start) */
    unsigned char at = 0, cur;

    if (y != 0xFF) {
        hub_mem (UI_BANK, r, UIREC->map[y], MAP_W + 1);
        hub_mem (UI_BANK, lays, UIREC->maplay[y], MAP_W);
        slants (r, y);                          /* (A passage's slant drawn as one: 2026-11-01) */
        if (cq && y < 3) {                      /* (The compass, its three rows) */
            for (at = strlen (r); at < MAP_W; ++at) {
                r[at] = ' ';
            }
            r[MAP_W] = 0;
            r[MAP_W - 3] = r[MAP_W - 1] = ' ';
            r[MAP_W - 2] = y == 1 ? '+' : ' ';
            if (1 + head_y[cn] == y) {
                r[MAP_W - 2 + head_x[cn]] = cq;
            }
            lays[MAP_W - 3] = lays[MAP_W - 2] = lays[MAP_W - 1] = ML_COMPASS;
            at = 0;
        }
        for (cur = 0xFF; (*o = r[at]) != 0; ++at) {
            if (!plain && *o != ' ' && lays[at] != cur && o < line + LINE - MAP_W - 12) {
                cur = lays[at];                 /* (Its colour as it changes, but between the letters) */
                strcpy (o, sgr[cur]);
                o += strlen (o);
                *o = r[at];
            }
            ++o;
        }
        if (cur != 0xFF) {
            strcpy (o, "\x1b[0m");              /* (Its end plain again) */
            o += 4;
        }
    }
    *o = 0;
    if (side && k < np) {
        for (; at < MAP_W + 1; ++at) {
            *o++ = ' ';
        }
        strcpy (o, panel[k]);
    }
    say_raw (line);
}

/* The map's first words, at once (the user's D17), and the maker asked to draw it (the UI bank's rows, each as it's
** drawn: its layers after it, their last 0xFF till then) as the referee's lines and the panel are made (sheet_map's) */
void s_map_begin (void)
{
    unsigned char y;

    blank ();
    sayf ("The map (you face %s%s; heights in tens of feet against yours):", head_name[(HUB->pc.face + HUB->pc_skew) & 7],
        HUB->pc_lost ? ", or so you think" : "");
    t_flush ();
    hub_map (UI_BANK);
    for (y = 0; y < MAP_H; ++y) {
        UIREC->maplay[y][MAP_W - 1] = 0xFF;
    }
    hub_map (0);
    hub_post (&HUB->mapq, T_MAKER);
}

/* The map shown a row at a time as the maker draws it (the user's, 2026-11-17: each row as it's ready, not the whole
** before its first): each row once it's drawn, and the two after it if it has a passage's squares (its slants), the
** rows said so far sent as it waits; the rows from the first seen (north up: the top row else) to the last that has
** something on it (one with nothing held back till one that has comes), the panel's lines beside them (under them, the
** screen too narrow) */
void __fastcall__ s_map (const char* rules)
{
    char line[LINE];                            /* (On the C stack: the main RAM's room) */
    unsigned char y, n, k, held, drawn, k2, fs = fored;

    make_panel (rules);
    cq = HUB->pcsum.northsense ? 0 : HUB->pc_lost ? '?' : 'N';   /* (Turned: the compass, its N where the north it
                                                **   believes in lies, as the map's turned: a quarter for every two
                                                **   eighths it faces round) */
    cn = (0 - HUB->pc_skew - ((HUB->pc.face >> 1) << 1)) & 7;
    side = tw > MAP_W + PANEL + 1;
    memset (ml, 0, sizeof ml);
    fore_set (FS_UI | FS_SENS);                 /* (The maker first as it draws, the player waiting on it: the world, the
                                                **   referee, the command parser the background meanwhile, main.c's) */
    for (y = drawn = k = held = 0, n = 0xFF; y < MAP_H; ) {
        hub_map (UI_BANK);
        while (drawn < MAP_H && UIREC->maplay[drawn][MAP_W - 1] != 0xFF) {    /* (The rows drawn since) */
            ml[drawn] = strlen (UIREC->map[drawn]);
            ++drawn;
        }
        k2 = drawn > y && strchr (UIREC->map[y], '#');
        hub_map (0);
        if (drawn <= y || (drawn < MAP_H && drawn < y + 3 && k2)) {
            t_flush ();                         /* (The rows said so far out as it waits: shown as they come) */
            hub_wait_t (&HUB->mapq, 3);         /* (A row's some ten ticks: a look every three) */
            continue;                           /* (Not drawn; or a passage's squares in it, its slants not yet known) */
        }
        if (n == 0xFF && !cq && y < MAP_H - 1 && !ml[y]) {
            ++y;                                /* (North up: from the first row with something on it) */
            continue;
        }
        if (n == 0xFF) {
            n = y;
        }
        if (y > n && !ml[y] && (held || ((!cq || y >= MAP_H / 2) && (!side || k >= np)))) {
            ++held;                             /* (A row with nothing on it said at once, nothing held before it, when
                                                **   it would be said all the same: above the character's row, turned
                                                **   (its @ the middle row's, cq); or beside a panel's line, its words
                                                **   the panel's alone.  The same words, said as the row's drawn, not
                                                **   with the next that has something: the rows of nothing to the map's
                                                **   end one pause, 2.43M at the turns pace, lock4's, 2026-11-25.  Every
                                                **   pace's since even1's: dq0lookfar's listen no longer met a chunk being
                                                **   made ahead as the map moved the maker's timing) */
        } else {
            for (; held; --held) {
                map_line (line, y - held, k++);
            }
            map_line (line, y, k++);
        }
        ++y;
    }
    hub_wait (&HUB->mapq);
    HUB->mapq.state = REQ_FREE;
    fore_set (fs);                              /* (As it was: fore_set keeps fored, cmd1's) */
    for (; side && k < np; ++k) {
        map_line (line, 0xFF, k);
    }
    if (!side) {
        blank ();
        for (k = 0; k < np; ++k) {
            say_raw (panel[k]);
        }
    }
    blank ();
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ==== Part where: where in its room the character is, and the things it sees there, in words (HOUSE.md's where you are:
** by the facing alone, the user's, never the compass; only what's known, the senses' record's copy) */

char where_w[34];

#pragma code-name (push, "SW_where_CODE")
#pragma rodata-name (push, "SW_where_RODATA")

#define SC          sight_copy

/* A light lit or put out (E_VIEW's why w: V_LIT, V_DARK) and the place seen as at the last look, by a light of the same
** name (the senses' record up to the things, summed: where it stands, how much of it's seen, its dark, its own light, its
** doors, ways and ceiling; not its seq, nor first, the UI's; not what lies about nor the denizens, which a light lit or
** put out alone doesn't change): 1, no look wanted (the user's, 2026-11-14: a torch lit from another, one of two put
** out or burnt out, a candle lit by a torch).  The last look's sum, sight_sum_of's (the main RAM's) */
unsigned char __fastcall__ s_sight_same (unsigned char w)
{
    if ((unsigned char) (w - V_LIT) >= 2 || strcmp (HUB->pc_lamp, sight_lamp)) {
        return 0;
    }
    sight_get ();
    return sight_sum == sight_sum_of ();
}

/* An actor's square (x, y) in sight, the senses' last look's (blows.c's: one closed with) */
unsigned char __fastcall__ s_den_seen (unsigned x, unsigned y)
{
    unsigned at[2];
    unsigned char n, k;

    hub_mem (SIGHT_BANK, &n, &SIGHT->ndens, 1);
    for (k = 0; k < n; ++k) {
        hub_mem (SIGHT_BANK, at, &SIGHT->den[k].x, sizeof at);
        if (at[0] == x && at[1] == y) {
            return 1;
        }
    }
    return 0;
}

/* An event's actor (b: 0 the character, else the actor plus 1) seen, the senses' last look's (heard()'s: another's
** limbs' news told only then, not in the dark or out of sight); the character always.  A fall's (b | 0x80, the world's
** WB_FALLEN: every fall told, 2026-10-30) unseen but near, on the character's stratum within FALL_HEARD squares: 2,
** heard (said.txt's BEAT.unseen: "You hear something fall.") */
#define FALL_HEARD      8
unsigned char __fastcall__ s_actor_seen (unsigned char b)
{
    const struct actor* a;
    int dx, dy;

    if (!b) {
        return 1;
    }
    a = &HUB->actor[(b - 1) & 7];
    dx = a->x - HUB->pc.x;
    dy = a->y - HUB->pc.y;
    if ((b & 0x80) && (a->sn != HUB->pc.sn || (unsigned) (dx + FALL_HEARD) > 2 * FALL_HEARD ||
        (unsigned) (dy + FALL_HEARD) > 2 * FALL_HEARD)) {
        b = 0;                                  /* (Too far to hear) */
    }
    return s_den_seen (a->x, a->y) ? 1 : b & 0x80 ? 2 : 0;
}

/* The character's place in its room (the floor in thirds each way, far, middle and near, left, middle and right) and
** the room's size and shape (its floor: small under 150 square feet, large to 2,500, vast beyond; long, twice as long
** as it's wide, narrow too if 10 feet across or less; wide, 40 feet across or more), into where_w: "You are in the far
** left corner of a large, long "; the offset just after its article's a (words.c's "an" before a vowel) */
unsigned char s_room_where (void)
{
    static const char* const at_[9] = { "in the far left corner of", "at the far end of", "in the far right corner of",
                                        "on the left side of", "in the middle of", "on the right side of",
                                        "in the near left corner of", "at the near end of", "in the near right corner of" };
    unsigned char dx, dy, q, w, d, f, r, n, mn, lng;
    unsigned area;
    char* o = lbe;                              /* (Put at lb's end: words.c's room) */

    dx = SC.x - SC.rx;
    dy = SC.y - SC.ry;
    strcpy (o, "You are ");
    if (dx >= SC.rw || dy >= SC.rh) {
        strcat (o, "in");                       /* (Not on its floor: in a doorway) */
    } else {
        q = ((pc_face + 1) & 7) >> 1;           /* (The nearest of the four it faces) */
        w = q & 1 ? SC.rh : SC.rw;              /* (Across it, as it faces; its depth) */
        d = q & 1 ? SC.rw : SC.rh;
        f = q == 0 ? dy : q == 1 ? SC.rw - 1 - dx : q == 2 ? SC.rh - 1 - dy : dx;     /* (From the far wall, the right) */
        r = q == 0 ? SC.rw - 1 - dx : q == 1 ? SC.rh - 1 - dy : q == 2 ? dx : dy;
        strcat (o, at_[(d < 3 ? 1 : f < d / 3 ? 0 : d - 1 - f < d / 3 ? 2 : 1) * 3 +
            (w < 3 ? 1 : w - 1 - r < w / 3 ? 0 : r < w / 3 ? 2 : 1)]);
    }
    strcat (o, " a");
    n = strlen (o);
    area = SC.rw * SC.rh;
    mn = SC.rw < SC.rh ? SC.rw : SC.rh;
    lng = (SC.rw ^ SC.rh ^ mn) >= 2 * mn;
    if (lng && mn <= 2) {
        strcat (o, " long, narrow ");
    } else {
        strcat (o, area < 6 ? " small" : area < 24 ? "" : area < 100 ? " large" : " vast");
        strcat (o, area >= 6 && area < 24 ? (lng ? " long " : " ") : lng ? ", long " : mn >= 8 ? ", wide " : " ");
    }
    return n;
}

/* A thing seen lying in the character's room (sight_copy's item i), not hidden nor at its feet: on the floor's edge,
** its words for seen.c into where_w (a space before them: "In the far left corner ", "Against the wall to your left "):
** 1; else 0.  A sconce (DUNGEON.md: light kept) on a wall, the way it lies (the nearest of four), the verb with it
** ("On the wall to your left is ", "On the wall beside you is "): 2 */
unsigned char __fastcall__ s_lie_words (unsigned char i)
{
    static const char* const wall_[4] = { "wall ahead ", "wall to your right ", "wall behind you ", "wall to your left " };
    unsigned char dx, dy, q, k;

    if (!strcmp (SC.item[i].name, "sconce")) {
        strcpy (where_w, " On the wall ");
        strcat (where_w, SC.item[i].rel == 0xFF ? "beside you " : wall_[((SC.item[i].rel + 1) & 7) >> 1] + 5);
        strcat (where_w, "is ");
        return 2;
    }
    dx = SC.item[i].x - SC.rx;
    dy = SC.item[i].y - SC.ry;
    if ((SC.item[i].hid & 1) || SC.item[i].rel == 0xFF || SC.where != W_ROOM || SC.size == S_PART || SC.size >= S_VAST || SC.rw < 3 || SC.rh < 3 || dx >= SC.rw || dy >= SC.rh) {
        return 0;
    }
    q = ((pc_face + 1) & 7) >> 1;
    k = !dy | (dx == SC.rw - 1) << 1 | (dy == SC.rh - 1) << 2 | !dx << 3;   /* (Against the wall to the north, east,
                                                **   south, west) */
    k = (k >> q | k << (4 - q)) & 15;           /* (As it faces: ahead, to its right, behind it, to its left) */
    if (!k) {
        return 0;
    }
    if ((k & 5) && (k & 10)) {
        strcpy (where_w, k & 1 ? " In the far " : " In the near ");
        strcat (where_w, k & 8 ? "left corner " : "right corner ");
        return 1;
    }
    strcpy (where_w, " Against the ");
    strcat (where_w, wall_[k & 1 ? 0 : k & 2 ? 1 : k & 4 ? 2 : 3]);
    return 1;
}

#pragma code-name (pop)
#pragma rodata-name (pop)
