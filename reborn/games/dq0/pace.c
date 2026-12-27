/*
** pace.c - (swapped part pace) the character's pace, its watchfulness, its state and its small moves, from the line typed
** (DUNGEON.md: moving; the user's, 2026-10-16), before the parser's command: a pace ("walk", "walk slowly", "creep",
** "sneak", "jog", "run", "sprint"; "set pace to jog"; "run north" sets it and goes, the move the command's; and the
** way its legs go, "crawl", "hop", "walk": slice 4.1b's), a
** watchfulness ("search for traps as I go", "watch for traps", "move carefully", "listen as I go", "map as I go";
** "stop searching", "stop listening", "stop mapping", "stop running"), "status", the map's colours ("colour off",
** "colour on": dq0.h's plain), and a small move ("move left one
** space", "step forward", "go north 20 feet", "back up two squares", "sidestep right": a square is 5 feet, a yard 3).
** The pace and the watchfulness are the world's to set (the hub's gait and watch: its request, WQ_SET), the
** referee's to word (RS_DESCRIBE b 3), the small move the world's (I_STEP).  Its own words matched here; the direction
** the parser's (a relative one made the compass's).
*/

#include <stdlib.h>
#include <string.h>
#include "dq0.h"
#include "hub.h"
#include "rs.h"
#include "level.h"

#pragma local-strings (on)
#pragma code-name (push, "CODE")       /* (A pace's command: the UI's main RAM, part pace's till rt3's, 2026-12-09:
                                        **   its copy in a small move's window gone, RT1's stage 3; the paged ROM full) */
#pragma rodata-name (push, "RODATA")

#define NW      12
unsigned char paced;
static char b[INMAX + 1];
static char* w[NW];
static unsigned char nw;

/* The line's words (lower case), in b */
static void split (void)
{
    char* l = b;

    nw = 0;
    while (*l && nw < NW) {
        while (*l == ' ' || *l == ',' || *l == '.' || *l == '!') {
            *l++ = 0;
        }
        if (!*l) {
            break;
        }
        w[nw++] = l;
        while (*l && *l != ' ' && *l != ',' && *l != '.' && *l != '!') {
            if (*l >= 'A' && *l <= 'Z') {
                *l += 'a' - 'A';
            }
            ++l;
        }
    }
}

/* Which of the words (0-ended, then an empty one) is among the line's: its place in the line plus 1, or 0 (each
** compared only where its first letter's a word's: a step's dozen lists, some 160 compares, 2026-11-17) */
static unsigned char __fastcall__ any (const char* list)
{
    unsigned char i;
    const char* p;

    for (p = list; *p; p += strlen (p) + 1) {
        for (i = 0; i < nw; ++i) {
            if (*w[i] == *p && !strcmp (w[i], p)) {
                return i + 1;
            }
        }
    }
    return 0;
}

/* The paces' words (the last said goes: "walk slowly"); GA_SAID, a pace said outright, a faster one than feeling
** the way: in the dark, gone at there (the world's, its dangers: HOUSE.md's walking in the dark), as a jog, a run and a
** sprint are; "walk" alone, there, the cautious walk.  The words a list, each one's pace in its place in paceg (a
** table of 12-byte rows till 2026-11-17: a row's place a multiplication each compare) */
static const char pacew[] = "creep\0creeping\0sneak\0sneaking\0tiptoe\0crawl\0hop\0quietly\0stealthily\0slowly\0slow\0walk\0"
    "walking\0normal\0normally\0quickly\0jog\0jogging\0trot\0briskly\0run\0running\0hurry\0sprint\0sprinting\0dash\0";
static const unsigned char paceg[] = {
    GA_CREEP, GA_CREEP, GA_CREEP, GA_CREEP, GA_CREEP, GA_CREEP | GA_CRAWL, GA_WALK | GA_HOP, GA_CREEP, GA_CREEP,
    GA_SLOW, GA_SLOW, GA_WALK, GA_WALK, GA_WALK | GA_SAID, GA_WALK | GA_SAID, GA_WALK | GA_SAID,
    GA_JOG, GA_JOG, GA_JOG, GA_JOG, GA_RUN, GA_RUN, GA_RUN, GA_SPRINT, GA_SPRINT, GA_SPRINT
};

/* A count's words: one ... ten (a, an: one), or figures; 0 none */
static const char counts[] = "a\0one\0two\0three\0four\0five\0six\0seven\0eight\0nine\0ten\0";

static unsigned char __fastcall__ count_of (const char* s)
{
    const char* p;
    unsigned char k;

    if (*s >= '0' && *s <= '9') {
        k = dnum (s);
        return k ? k : 1;
    }
    for (p = counts, k = 1; *p; p += strlen (p) + 1, ++k) {
        if (*s == *p && !strcmp (s, p)) {
            return k == 1 ? 1 : k - 1;
        }
    }
    return 0;
}

/* The referee's words of the character's state, its pace and watchfulness changed first as a says (0: all of it, and
** the way it believes it faces after them: slice 4.2's bearings) */
static void __fastcall__ described (unsigned char a)
{
    struct req* r = ask_b (RS_DESCRIBE, a, 3);

    if (a) {
        msg (r->text);
    } else {
        blank ();
        say (r->text);
        facing_words ();                        /* (The way it believes it faces: overlay 7's) */
        blank ();
    }
    r->state = REQ_FREE;
}

/* The line typed, if it's the pace's, the watchfulness's, the state's or a small move's: carried out, 1; else 0 (the
** command's; but its pace, said with a move, set first: "run north") */
unsigned char __fastcall__ s_pace_cmd (const char* l)
{
    unsigned char i, k, g = 0xFF, wa, st, n = 0, keep, d, said;
    unsigned mw;
    const char* p;

    strncpy (b, l, INMAX);
    split ();
    if (!nw) {
        return 0;
    }
    if (nw == 1 && !strcmp (w[0], "status")) {
        described (0);
        return 1;
    }
    if (nw <= 3 && any ("colour\0color\0colours\0colors\0")) {     /* (The map's colours on or off: "colour off",
                                                **   "no colours", "colours on", slice 4.2's) */
        plain = any ("off\0no\0plain\0none\0") != 0;
        msg (plain ? "The map in plain letters, no colours." : "The map in colours: what you see now bright, what you "
            "remember dim, what's on your map brown.");
        return 1;
    }
    if (any ("autotarget\0auto-target\0autoengage\0auto-engage\0autofire\0autoshoot\0") ||
        (any ("auto\0") && any ("target\0engage\0fire\0shoot\0"))) {   /* (The auto-target range, the user's: "autotarget
                                                **   with bow at medium range", "set autotarget off"; the world's, WQ_SET's
                                                **   WS_AUTO, fighting on with missiles: 2026-10-30) */
        g = any ("off\0none\0no\0never\0stop\0") ? 0 : any ("short\0close\0near\0") ? 1 : any ("medium\0middle\0mid\0") ? 2 :
            any ("long\0") ? 3 : any ("extreme\0far\0any\0") ? 4 : 0xFF;
        if (g != 0xFF) {
            wset (WS_AUTO, g, 0);
        }
        if ((g = HUB->pc_auto) != 0) {
            sayf ("\nYou shoot at hostiles within %s range on your own.", g == 1 ? "short" : g == 2 ? "medium" : g == 3 ?
                "long" : "extreme");
        } else {
            msg ("You don't shoot at hostiles on your own.");
        }
        return 1;
    }
    for (i = 0; i < nw; ++i) {
        for (p = pacew, k = 0; *p; p += strlen (p) + 1, ++k) {
            if (*p == *w[i] && !strcmp (w[i], p)) {
                g = paceg[k];
            }
        }
        if ((d = count_of (w[i])) == 0) {
            continue;
        }
        if (i + 1 == nw) {                      /* (Figures at the end, after a way: squares; alone, a choice's) */
            n = i && *w[i] >= '0' && *w[i] <= '9' ? d : n;
        } else if (any ("space\0spaces\0square\0squares\0step\0steps\0pace\0paces\0") == i + 2) {
            n = d;                              /* (A count and its unit: squares) */
        } else if (any ("foot\0feet\0ft\0") == i + 2) {
            n = (d + 2) / 5 ? (d + 2) / 5 : 1;
        } else if (any ("yard\0yards\0") == i + 2) {
            n = (3 * d + 2) / 5;
        }
    }
    said = g != 0xFF && ((g & 7) > GA_WALK || (g & GA_SAID)) ? GA_SAID : 0;  /* (Outright, GA_SAID's or faster than a walk: for the dark;
                                                **   the legs' way, crawling or hopping, the world's: slice 4.1b's) */
    if (g != 0xFF) {
        paced = said || (g & (GA_CRAWL | GA_HOP));   /* (Not plainly walking, the world's bold_ and pmode: main.c's) */
    }
    g = g == 0xFF ? g : g & ~GA_SAID;
    wa = HUB->watch;
    if (any ("stop\0")) {                       /* (Stopped: what it names; a pace's, back to a walk) */
        if (g == GA_WALK) {
            g = 0xFF;                           /* ("stop walking": the long task's, the parser's: slice 4.0) */
        }
        if (HUB->pc_task.kind == LT_SEARCH && any ("searching\0search\0")) {
            return 0;                           /* ("stop searching" as a search goes: the long task's too) */
        }
        k = wa;
        wa &= any ("searching\0search\0watching\0looking\0") ? ~WA_TRAPS : 0xFF;
        wa &= any ("listening\0listen\0") ? ~WA_LISTEN : 0xFF;
        wa &= any ("mapping\0map\0") ? ~WA_MAP : 0xFF;
        if (wa == k && g == 0xFF) {
            return 0;
        }
        g = g == 0xFF ? 0xFF : GA_WALK;
        said = 0;
    } else {
        k = any ("go\0move\0moving\0walk\0walking\0going\0travel\0as\0while\0proceed\0");
        if ((any ("trap\0traps\0") && any ("for\0") && (k || !any ("search\0examine\0disarm\0check\0x\0inspect\0study\0"))) ||
            any ("carefully\0careful\0warily\0")) {
            wa |= WA_TRAPS;
        }
        if (any ("listen\0listening\0") && (k || any ("listening\0"))) {
            wa |= WA_LISTEN;                    /* ("Listen as I go", "keep listening"; "listen" alone, "listen at the
                                                **   door", a listen, the command's: way.c's) */
        }
        if (any ("mapping\0") || (any ("map\0") && k)) {
            wa |= WA_MAP;                       /* (The map's side, its materials, the orientation's) */
        }
    }
    st = g != 0xFF || wa != HUB->watch;          /* (A pace said, or the watchfulness changed) */
    if (any ("step\0sidestep\0shuffle\0") == 1 || (nw > 1 && !strcmp (w[0], "back") && !strcmp (w[1], "up"))) {
        n = n ? n : 0xFF;                       /* (A small move: by the pace, if no count, below) */
    }
    if (!st && !n) {
        return 0;                               /* (None of its words: the command's) */
    }
    switch (cmd.action) {                       /* (A command of another kind, said with a manner: the command's,
                                                **   the pace as it was: "open the chest carefully", "close the door
                                                **   quietly", "run away" a flight) */
    case VB_NONE:
    case VB_MOVE_DIRECTION:
    case VB_MOVE_TOWARD:
    case VB_ENTER:
    case VB_APPROACH_OBJECT:
    case VB_STEP_DIRECTION:
    case VB_SET_PACE:
    case VB_SNEAK:
    case VB_PUT_OBJECT:                         /* ("set pace to jog") */
    case VB_SEARCH:
    case VB_LISTEN:
    case VB_META_MAP:
    case VB_STOP:
        break;
    default:
        return 0;
    }
    k = (cmd.action == VB_MOVE_DIRECTION || cmd.action == VB_MOVE_TOWARD || cmd.action == VB_ENTER ||
        cmd.action == VB_APPROACH_OBJECT || cmd.action == VB_SNEAK) && (cmd.dir != 0xFF || cmd.obj.kind || cmd.how);
                                                /* ("walk to the pot"; "sneak north", the pace a creep, then the move:
                                                **   the command's, H_GO's, 2026-11-09) */
    st = st && (!k || n || g != HUB->pc.gait || wa != HUB->watch);    /* (Said, unless it goes on as it was) */
    mw = HUB->pc_map;
    if (g != 0xFF || wa != HUB->watch) {
        wset (WS_PACE, g == 0xFF ? g : g | said, wa);   /* (The world's, set: its request; none to set, a step's, none) */
    }
    if (st) {
        described (1);
    }
    if (!mw && HUB->pc_map) {
        msg ("You begin a map.");               /* (Mapping on paper: its first sheet the map, the world's) */
    }
    d = cmd.dir;
    if (nw > 1 && !strcmp (w[0], "back") && !strcmp (w[1], "up")) {
        d = (HUB->pc.face + 4) & 7;             /* ("Back up": behind it, still facing the way it does) */
    } else if (d == 0xFF && n) {
        d = HUB->pc.face;                       /* ("Step": ahead) */
    }
    if (n && d <= H_NW && !cmd.obj.kind && !cmd.how) {   /* (A small move: its facing kept backing up, or a step aside) */
        keep = any ("left\0right\0l\0r\0back\0backward\0backwards\0behind\0b\0aside\0sideways\0sidestep\0") &&
            !any ("forward\0forwards\0fwd\0ahead\0front\0f\0");
        if (n == 0xFF) {                        /* (By the pace: a square at a walk or slower, two at a jog, three
                                                **   at a run, four at a sprint; as a search or a map holds it, one) */
            n = HUB->pc.gait <= GA_WALK || (HUB->watch & (WA_TRAPS | WA_MAP)) ? 1 : HUB->pc.gait - GA_WALK + 1;
        }
        intend2 (I_STEP, I_STEP_W1 (d, keep), n);
        return 1;
    }
    return !k;
}

#pragma code-name (pop)
#pragma rodata-name (pop)
#pragma code-name (push, "SW_pace_CODE")        /* (Travel's: part pace's) */
#pragma rodata-name (push, "SW_pace_RODATA")

/* The words p (one or more, a space between) among the line's, one after another: 1 if so (split's) */
static unsigned char __fastcall__ said (const char* p)
{
    unsigned char i, j, n;
    const char* q;

    for (i = 0; i < nw; ++i) {
        for (q = p, j = i; j < nw; ++j, q += n + 1) {
            n = strlen (w[j]);
            if (strnicmp (q, w[j], n) || (q[n] && q[n] != ' ')) {
                break;
            }
            if (!q[n]) {
                return 1;
            }
        }
    }
    return 0;
}

/* A journey to a place the character knows (HOUSE.md's travel, slice 4.2's; the user's, 2026-10-16: "I want to go
** back to the mausoleum"): the parser's move to a thing (main.c's command: "go to", "go back to", "walk back to",
** "head back to", "return to", "travel to", "make my way back to", the aliases' and the grammar's), whose thing is a
** room named (names.c's room_named: "the Mausoleum"), the way in ("the entrance", "the way in", "where I started",
** "the start"; "the way out", said going back), or a kind of room the theme names, the last of them it was in ("the
** kitchen"; said going back, the room words the parser knows: "the hall", "the cell").  The world's (I_TRAVEL): 1 if
** it's one, sent; else 0, the move as it was */
unsigned char __fastcall__ s_travel_go (const char* l)
{
    struct msg m;                               /* (On the C stack: the main RAM's none) */
    char k[16];
    unsigned char e, o = cmd.obj.kind, back, n, best = 0;

    strncpy (b, l, INMAX);                      /* (Not a thing it sees, nor across the room it's in: s_command's) */
    split ();
    back = any ("back\0return\0travel\0way\0returning\0") != 0;
    memset (&m, 0, sizeof m);
    m.kind = I_TRAVEL;
    if (!o && (e = room_named (l)) != 0xFF) {
        I_TRAVEL_PLACE (m) = e;                 /* (A room named: where it is, the names') */
        I_TRAVEL_X (m) = named_room.x;
        I_TRAVEL_Y (m) = named_room.y;
        I_TRAVEL_W (m) = named_room.w;
        I_TRAVEL_H (m) = named_room.h;
        I_TRAVEL_SN (m) = named_room.sn;
    } else if ((!o && (any ("entrance\0start\0started\0began\0beginning\0") || said ("way in") ||
               said ("came in"))) || (o == OB_WAY_OUT && back)) {
        I_TRAVEL_PLACE (m) = TRV_IN;
    } else if (!o || back) {
        for (e = 0; e < 8 + TUSES; ++e) {       /* (A kind of room, its words the theme's: the longest said) */
            hub_mem (THEME_BANK, k, e < 8 ? THEME->room[e] : THEME->uses[e - 8], sizeof k);
            k[sizeof k - 1] = 0;
            if (*k && (n = strlen (k)) > best && said (k)) {
                best = n;
                I_TRAVEL_PLACE (m) = TRV_KIND | e;
            }
        }
        if (!best) {
            return 0;
        }
    } else {
        return 0;
    }
    msg ("You think back.");                    /* (Its first words at once, the way its to find: the user's, 2026-11-04) */
    t_flush ();
    if (hub_send (&m)) {
        busy = 1;
        t_prompt (0);
    }
    return 1;
}

#pragma code-name (pop)
#pragma rodata-name (pop)
#pragma code-name (push, "OV16CODE")           /* (Overlay 16's since 2026-11-02, 3's room for part positions; */
#pragma rodata-name (push, "OV16RODATA")       /*   overlay 3's since 2026-10-29: overlay 9's room for the look) */

/* ---- A line's first look (main.c's, in the overlay's bank: the part's copied in only for a line that may be its):
** 0 if line l has none of the words s_pace_cmd acts on (split's words, the case aside), nor ends with one begun with a
** figure (a figure before its unit: the unit's word is here; before any other word, a thing's count, "drop 2 rations",
** not s_pace_cmd's: the pace's part and the commands' not swapped for it, some 100,000 cycles, 2026-11-06).
** s_pace_cmd's words that matter: a pace's (paces), "status", the colours', the watchfulness's (without one, wa is the
** hub's), a small move's, a count's unit (a count is only a square's with one, or a figure at the end); so a word it comes
** to match must be here too.  "Listen" alone, 0: the listen's, never s_pace_cmd's (its watchfulness only with a move's
** word or "listening"; the pace's part and the commands' swapped for it each time, some 70,000 cycles of its first
** words, 2026-11-16) */
static const char pace_words[] =                /* (Each word after its length: no strlen of each, each time, those of
                                                **   a first letter together, in its order, po[]'s: room8, 2026-11-24) */
    "\012autotarget\013auto-target\012autoengage\013auto-engage\010autofire\011autoshoot\004auto"
    "\007briskly\004back\005creep\010creeping\005crawl\011carefully\007careful\006colour\005color"
    "\007colours\006colors\004dash\004foot\004feet\002ft\003hop\005hurry\003jog\007jogging\006listen"
    "\011listening\007mapping\003map\006normal\010normally\004pace\005paces\007quietly\007quickly\003run"
    "\007running\005sneak\010sneaking\012stealthily\006slowly\004slow\006sprint\011sprinting\006status"
    "\004stop\004step\010sidestep\007shuffle\005space\006spaces\006square\007squares\005steps\006tiptoe"
    "\004trot\004trap\005traps\004walk\007walking\006warily\004yard\005yards";

static const unsigned po[32] = {               /* Where each first letter's (its low five bits') words begin in
                                                **   pace_words (the build's to hold to them: make.js's paceTable), so a
                                                **   word of the line is looked for among its letter's alone, not all 64
                                                **   (some 15,000 cycles of a command's first letter with three such
                                                **   words, "take the sack from the backpack": room8, 2026-11-24) */
    0, 0, 70, 83, 150, 0, 155, 0, 168, 0, 178, 0, 190, 207, 219, 0, 235, 246, 262, 274, 397, 0, 0, 420, 0, 440, 0, 0,
    0, 0, 0, 0
};

static const unsigned pl[32] = {               /* Each first letter's (its low five bits') words' lengths, a bit each:
                                                **   pace_words', the build's to hold to them (make.js's paceTable;
                                                **   made at the first line till speed12, some 12,000 cycles of a
                                                **   game's first "d"); a word whose letter and length none has not
                                                **   looked for in them (the list's 66 words compared with each word
                                                **   of the line, some 35,000 cycles of a command's first letter,
                                                **   2026-11-12) */
    0x0000, 0x0F10, 0x0090, 0x03E0, 0x0010, 0x0000, 0x0014, 0x0000, 0x0028, 0x0000, 0x0088, 0x0000, 0x0240, 0x0088,
    0x0140, 0x0000, 0x0030, 0x0080, 0x0088, 0x07F0, 0x0070, 0x0000, 0x0000, 0x00D0, 0x0000, 0x0030, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000
};

unsigned char __fastcall__ o_pacing (const char* l)
{
    static const char* s;                       /* (The line, its letter c: statics, not the C stack's argument read again
                                                **   at each letter: room8, 2026-11-24) */
    static const char* p;
    static unsigned char n, k, w, words, ls, c;

    s = l;
    w = ls = 0;
    for (words = 0; ; ++words) {
        while ((c = *s) == ' ' || c == ',' || c == '.' || c == '!') {
            ++s;
        }
        if (!c) {
            if (ls) {
                return words > 1 ? 2 : 0;       /* ("Listen" alone: the command's) */
            }
            return !w || words > 1 ? w : 2;     /* ("Walk" first and the only one of them, more said after it, "walk to the
                                                **   door": 1, none of its work to do if it's walking plainly (main.c's: its
                                                **   parts' swaps and a word with the world, all a walk's first words were
                                                **   waiting on); else 2) */
        }
        for (n = 0; (k = s[n]) != 0 && k != ' ' && k != ',' && k != '.' && k != '!'; ++n) {
        }
        if (c >= '0' && c <= '9') {
            for (p = s + n; *p == ' ' || *p == ',' || *p == '.' || *p == '!'; ++p) {
            }
            if (!*p) {
                return 2;                       /* (A figure at the end: squares, s_pace_cmd's) */
            }
            s += n;
            continue;
        }
        if (!words && n == 4 && !strnicmp (s, "walk", 4)) {
            w = 1;
            s += n;
            continue;
        }
        if (n < 16 && (pl[c & 31] & (1u << n))) {     /* (A word of its letter and its length among them) */
            for (p = pace_words + po[c & 31], c |= 0x20; (k = *p) != 0 && p[1] == c; p += k + 1) {   /* (Each word's
                                                **   length, then its first letter: its letter's words, then none) */
                if (k == n && !strnicmp (s, p + 1, n)) {
                    if (n != 6 || c != 'l' || (s[1] | 0x20) != 'i') {
                        return 2;
                    }
                    ls = 1;                     /* ("Listen": one of them only with more said) */
                    break;
                }
            }
        }
        s += n;
    }
}

#pragma code-name (pop)
#pragma rodata-name (pop)
