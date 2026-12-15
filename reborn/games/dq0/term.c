/*
** term.c - Dingus Quest Zero's screen, on the console as an ANSI terminal: the status line at the top (reverse
** video), the story under it scrolling in a region of its own (DECSTBM: rows 2 to the next to last), its words
** wrapped to the screen's width, and the line being typed on the bottom row, outside the region, so whatever the
** dungeon does while the player types scrolls past above it and the line stays whole.
**
** Everything goes out through a buffer of this file's, written to fd 1 at t_done (and when it's full, as a line's
** entered, as a look's sentences are made, and an answer's first words: t_flush, so they're out while the rest is
** worked out): no stdio, no printf (sayf is this file's own, with %s %d %u %c).  The keys are this file's too
** (conio's kbhit and cgetc, and its screensize, without the stdio they take in): read raw from the window's console.
** Its main code is in the paged ROM (ROMCODE, dq0rom: games/dq0/OPEN.md's A1), its parts' and overlays' as they were.
*/

#include <fcntl.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <hydra.h>
#include "dq0.h"
#include "hub.h"

unsigned char tw, th;                           /* The screen */
unsigned char t_ready;                          /* The character can act: the line typed's prompt "> " (else "  ") */
char inl[INMAX + 1];                            /* The line being typed, */
unsigned char inn;                              /*   its length */

static char ob[128];                            /* What's to go out, */
static unsigned char on;                        /*   how much */
static unsigned char col;                       /* The story's column: where its next word goes */
static unsigned char gap;                       /* A space is owed before the next word */
static unsigned char blanked;                   /* The story's last line is empty */
static unsigned char away;                      /* The cursor isn't at the end of the line typed */
static unsigned char shown;                     /* How much of the line typed is shown */
static unsigned char soon;                      /* The next words said the first since t_done (1: their first few out at
                                                **   once, if more follow), or a line entered (2: an answer's, however few;
                                                **   the console's a letter at a time) */
char queue[QMAX];                               /* Lines entered and not yet taken (typed ahead), each ends with a 0 */
unsigned qlen;                                  /*   (parts.c's too), so many bytes of them */
char t_last[INMAX + 1];                         /* The last line entered (cursor up brings it back; "again" runs it
                                                **   again: hself.c's again_go), but one that says "again" */
unsigned char t_parts;                          /* (The parts parts_in queued for the line: parts.c's) */
unsigned char t_owed;                           /* The queue's last parts whose lines are told as they come up, the turns
                                                **   pace's (their words the UI bank's echo_q: t_enter's, echo_due's) */
static char taken[INMAX + 1];                   /* (The line t_line took; a line's words told as it's taken, echo_due's) */

#pragma code-name (push, "ROMCODE")    /* (The UI's code in the paged ROM, dq0rom: A1's, 2026-12-08: the
                                        **   main RAM's room, called by jsr as it was) */

/* ---- Output */

unsigned char t_wrote;                          /* (Something out since the keys were looked for: main's nap) */

void t_flush (void)
{
    if (on) {
        write (1, ob, on);                      /* (Back once it's all in the send ring, its last out at the line's
                                                **   rate after it) */
        t_sent (on);                            /* (When they're out by: the turns pace's quiet from then, hush.s's) */
        on = 0;
        t_wrote = 1;
    }
}

static void __fastcall__ out (char c)
{
    if (on == sizeof ob) {
        t_flush ();
    }
    ob[on++] = c;
}

static void __fastcall__ outs (const char* s)
{
    while (*s) {
        out (*s++);
    }
}

static void __fastcall__ outn (unsigned n)
{
    char b[6];

    outs (utoa (n, b, 10));
}

static void csi (void)
{
    out (0x1B);
    out ('[');
}

/* The cursor to row r, column c (from 1) */
static void __fastcall__ go (unsigned char r, unsigned char c)
{
    csi ();
    outn (r);
    out (';');
    outn (c);
    out ('H');
}

/* The line typed's row cleared, the cursor at its start (the main RAM's room: one copy, 2026-10-30) */
static void clear_line (void)
{
    go (th, 1);
    csi ();
    out ('K');
}

/* The cursor hidden while it's away from the line typed (ESC [ ? 25 l: the console's, and its terminals'), and
** shown again as it's back (t_done, inl_show) */
static unsigned char hid;

static void hide (void)
{
    if (!hid) {
        csi ();
        outs ("?25l");
        hid = 1;
    }
}

static void unhide (void)
{
    if (hid) {
        csi ();
        outs ("?25h");
        hid = 0;
    }
}

/* The cursor to the story's next place (its last row, at col), if it isn't there */
static void to_story (void)
{
    if (away != 2) {
        hide ();
        go (th - 1, col + 1);
        away = 2;
    }
}

static void newline (void)
{
    to_story ();
    out ('\r');
    out ('\n');
    blanked = col == 0;
    col = 0;
    gap = 0;
}

/* ---- The keys: the window's console read raw (main.c's consctl: rawon), each key one code (hydra.h's CH_*), on
** an fd of its own, and looked for without waiting on another */

int __fastcall__ _hy_open (const char* name, unsigned char mode);     /* (The C library's) */
static int kfd = -1, nbfd = -1;
static unsigned char kb[8], kn, ki;             /* The keys t_haskey read, how many, the next (all there are, up to
                                                **   8, a read each: a line typed ahead, or pasted, not a call of
                                                **   the console's for each key, some 9,000 cycles, its Enter seen
                                                **   the later, 2026-10-30) */

static void keys (void)
{
    if (kfd < 0) {
        consctl ("rawon");
        kfd = _hy_open ("/dev/cons", HY_O_READ);
        nbfd = _hy_open ("/dev/cons", HY_O_READ | HY_O_NONBLOCK);
    }
}

unsigned char t_haskey (void)
{
    int n;

    keys ();
    t_wrote = 0;
    if (ki == kn) {
        n = read (nbfd, kb, sizeof kb);
        kn = n > 0 ? n : 0;
        ki = 0;
    }
    return ki < kn;
}

unsigned char t_getkey (void)
{
    unsigned char c;

    keys ();
    if (ki < kn) {
        c = kb[ki++];
    } else {
        while (read (kfd, &c, 1) != 1) {
            hy_yield ();
        }
    }
    return c == '\r' ? '\n' : c;
}

/* The window's size: its consctl's size line (C R), else $COLUMNS and $LINES, else 80 by 24; and whether the console
** shows its terminals both (the serial port's and the Vera X's screen: "terminal both"), and whether the screen has a
** keyboard someone's typed at ("keyboard screen": the console's, the Vera X's) */
void size (void);                               /* (Part start_end's: its stub, bank.s) */
static unsigned char both, kbd, whole;          /* (Both; the keyboard; the screen alone made so by the game, put
                                                **   back as it ends) */
#pragma code-name (push, "SW_start_end_CODE")   /* (The UI's part start_end: as the terminal's set up) */
#pragma rodata-name (push, "SW_start_end_RODATA")

static const char serctl[] = "/dev/serctl";     /* (In the part, not the main RAM's RODATA, as a string's) */

void s_size (void)
{
    char b[100];                                /* (On the C stack: called from the main loop and the start alone, not
                                                **   deep; the main RAM's room, 2026-11-11) */
    char* p;
    char eb[8];
    int fd, n = 0;
    unsigned r;

    tw = 80;
    th = 24;
    if ((fd = _hy_open ("/dev/consctl", HY_O_READ)) >= 0) {
        n = read (fd, b, sizeof b - 1);
        close (fd);
    }
    b[n > 0 ? n : 0] = 0;
    for (p = b; p; p = strchr (p, '\n')) {
        if (*p == '\n') {
            ++p;
        }
        if (!strncmp (p, "terminal both", 13)) {
            both = 1;
        }
        if (!strncmp (p, "keyboard screen", 15)) {
            kbd = 1;
        }
        if (!strncmp (p, "size ", 5)) {
            tw = dnum (p + 5);
            if ((p = strchr (p + 5, ' ')) != 0) {
                th = dnum (p + 1);
            }
        }
    }
    if (!t_rate) {                              /* (A byte's time on the line, the turns pace's quiet's, hush.s's,
                                                **   as the game starts: 256ths of a tick, rounded up, its 10 bits and
                                                **   the driver's idle one, serial.inc's (two at 115200: the R65C51's);
                                                **   9600's, the bring-up console's, else serctl's "bN"; 1 the Vera X's
                                                **   screen alone, s_t_init's) */
        t_begin ();                             /* (Its words out by now, the ticks' differences taken round
                                                **   from here: hush.s's) */
        t_rate = 61;
        if ((fd = _hy_open (serctl, HY_O_READ)) >= 0) {
            n = read (fd, b, sizeof b - 1);
            close (fd);
            if (n > 1 && *b == 'b') {
                b[n] = 0;
                if ((r = dnum (b + 1) / 300) > 64) {
                    t_rate = 6;                 /* (115200's: past dnum's 16 bits) */
                } else {
                    for (t_rate = 1934; r > 1; r >>= 1) {
                        t_rate = (t_rate + 1) >> 1;     /* (300's, halved for each doubling, rounded up) */
                    }
                }
            }
        }
    }
    if (tw != 80 || th != 24) {
        return;                                 /* (The console's) */
    }
    if ((p = env ("COLUMNS", eb, sizeof eb)) != 0 && dnum (p) > 0) {
        tw = dnum (p);
    }
    if ((p = env ("LINES", eb, sizeof eb)) != 0 && dnum (p) > 0) {
        th = dnum (p);
    }
}

#pragma code-name (pop)
#pragma rodata-name (pop)

/* ---- The screen */

#pragma code-name (push, "SW_start_end_CODE")   /* (Its stub t_init, bank.s's: the main RAM's room) */
#pragma rodata-name (push, "SW_start_end_RODATA")

void s_t_init (void)
{
    static unsigned char once;

    size ();
    if (!once) {                                /* (With a Vera X the game takes its whole screen, the user's: the
                                                **   console's terminals both, as it starts, would make the window
                                                **   the serial port's 80 by 24; put back as the game ends, t_end, not
                                                **   before: hmchar's on it too.  Only if its keyboard's been typed
                                                **   at: else the serial terminal's the only one, and stays on) */
        once = 1;
        if (both && kbd) {
            consctl ("terminal screen");
            whole = 1;
            size ();
            t_rate = 1;                         /* (The serial port's not the player's: the words out as they're
                                                **   written, near enough, the turns pace's quiet from then) */
        }
    }
    if (tw < 40) {
        tw = 40;
    }
    if (th < 8) {
        th = 8;
    }
    csi ();
    outs ("2J");                                /* Cleared, */
    csi ();
    out ('2');                                  /*   the story's region rows 2 to th - 1 */
    out (';');
    outn (th - 1);
    out ('r');
    col = gap = 0;
    blanked = 1;
    away = 1;
    t_status (0, 0);                            /* (The status line drawn whole) */
    status ();
    inl_show ();
    t_done ();
}

#pragma code-name (pop)
#pragma rodata-name (pop)

void t_away (void)
{
    csi ();
    out ('r');                                  /* The whole screen scrolls again */
    clear_line ();
    unhide ();
    t_flush ();
}

void t_end (void)
{
    t_away ();
    if (whole) {
        consctl ("terminal both");              /* (The console's terminals as they were) */
        whole = 0;
    }
}

/* The status line: only what's changed since it was last drawn (the clock's last digit, mostly), the cursor hidden
** while it's away from the line typed (the user: the cursor flickered, the line drawn whole each game second); nothing
** at all, the cursor left where it is, if nothing has */

#pragma code-name (push, "OV19CODE")            /* (Overlay 16's, through its stub, 2026-11-03: the main RAM's room,
                                                **   for the parts' quicker copies; nothing of the hub's in it.  Overlay
                                                **   27's on 2026-11-11, with main.c's o_status, and the line's two
                                                **   copies in its bank: the main RAM's room; overlay 19's since, the
                                                **   room dig_words left there, 27 the outcome events' words') */
#pragma rodata-name (push, "OV19RODATA")
#pragma bss-name (push, "OV19BSS")
static char sl[128], sn[128];                   /* The status line as it's shown, and as it's to be */
#pragma bss-name (pop)

/* (left 0: what's shown forgotten, the line drawn whole the next time: s_t_init's) */
void __fastcall__ o_t_status (const char* left, const char* right)
{
    unsigned char n, m, k, a, b;

    if (!left) {
        memset (sl, 0, sizeof sl);
        return;
    }
    n = strlen (left);
    m = strlen (right);
    memset (sn, ' ', tw);
    memcpy (sn + 1, left, n < tw - 2 ? n : tw - 2);
    if (m + n + 3 <= tw) {
        memcpy (sn + tw - 1 - m, right, m);
    }
    for (a = 0; a < tw && sn[a] == sl[a]; ++a) {
    }
    if (a == tw) {
        return;
    }
    for (b = tw - 1; sn[b] == sl[b]; --b) {
    }
    hide ();
    go (1, a + 1);
    csi ();
    outs ("7m");
    for (k = a; k <= b; ++k) {
        out (sl[k] = sn[k]);
    }
    csi ();
    outs ("0m");
    away = 1;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* ---- The story */

#pragma register-vars (push, on)                /* (Its pointers in the zero page: a look's hundreds of letters) */
unsigned char saidc;                            /* (Each say's: a count, main.c's events, words told or not) */
void __fastcall__ say (const char* s)
{
    register const char* p;
    register const char* w;
    static unsigned char n, c, lim;

    ++saidc;
    if (names_n && (w = strchr (s, '#')) != 0 && w[1] >= '0' && w[1] <= '9') {
        s = names_say (s);                      /* (A thing the character's named, the things' mark of it: its name,
                                                **   names.c's) */
    }
    to_story ();
    lim = tw - 1;
    for (p = s; *p; ) {
        if (*p == '\n') {
            newline ();
            ++p;
            continue;
        }
        if (*p == ' ') {
            ++p;
            gap = col != 0;
            continue;
        }
        for (w = p, n = 0; *p && *p != ' ' && *p != '\n'; ++p) {
            ++n;
        }
        if (col && col + gap + n >= tw) {       /* (The word doesn't fit: the next line) */
            newline ();
        }
        if (gap) {
            out (' ');
            ++col;
            gap = 0;
        }
        while (w < p) {
            if (col >= lim) {                   /* (A word longer than the line) */
                newline ();
            }
            if (on == sizeof ob) {              /* (out's, in line) */
                t_flush ();
            }
            c = *w;
            ob[on] = c == '\t' ? ' ' : c;       /* (A hard space: the inventory's list's indent, 2026-11-06) */
            ++on;
            ++w;
            ++col;
        }
        blanked = 0;
        if (soon && (on >= 24 || (soon & 2 && !*p))) {   /* (The first words of more, out now; an
                                                **   answer's however few (2026-11-04: "You sit down." waited for the
                                                **   rest of the world's news): the console takes some 900 cycles a
                                                **   letter, the line 311) */
            soon = 0;
            t_flush ();
        }
    }
}
#pragma register-vars (pop)

/* A line of the story as it is (the map's): not wrapped, cut at the screen's width */
#pragma code-name (push, "OV16CODE")            /* (Overlay 16's, through its stub: the main RAM's room, 2026-10-31) */
#pragma rodata-name (push, "OV16RODATA")
void __fastcall__ o_say_raw (const char* s)
{
    if (col) {
        newline ();
    }
    to_story ();
    for (; *s; ++s) {                           /* (A colour's escape taking no room, and out whole, the line cut or
                                                **   not: the map's) */
        if (*s == 0x1B) {
            while (out (*s), *s >= 0x1B && *s < 'a' && s[1]) {
                ++s;
            }
        } else if (col < tw - 1) {
            out (*s);
            ++col;
        }
    }
    blanked = 0;
    newline ();
}

/* The line typed (inl) one that says "again" or "repeat" (a word of it begun so, the verbs plan's B7, 2026-11-10), or
** "g" as a part's first word (the user's, 2026-11-11: again's, Infocom's; not a letter after a verb, "drop g"): 1, not
** kept as the last line (t_last) to run again */
unsigned char o_said_again (void)
{
    static const char* const w[3] = { "again", "repeat", "g" };
    const char* p;
    const char* q;
    unsigned char k;

    for (k = 0; k < 3; ++k) {
        for (p = inl; (p = strstr (p, w[k])) != 0; ++p) {
            if (p == inl || p[-1] == ' ' || p[-1] == ',' || p[-1] == ';') {
                if (k < 2) {
                    return 1;
                }
                if (!p[1] || p[1] == ' ' || p[1] == ',' || p[1] == ';' || p[1] == '.') {
                    for (q = p; q > inl && q[-1] == ' '; --q) {
                    }
                    if (q == inl || q[-1] == ',' || q[-1] == ';' || q[-1] == '.' ||
                        (q - inl >= 4 && !strncmp (q - 4, "then", 4))) {
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

void __fastcall__ msg (const char* s)
{
    if (col) {
        newline ();
    }
    say (s);
}

void blank (void)
{
    if (col) {
        newline ();
    }
    if (!blanked) {
        newline ();
    }
}

/* The story's printf: %s, %d, %u, %c and %% */
void sayf (const char* f, ...)
{
    static char b[200];
    char n[8];
    va_list ap;
    unsigned char k = 0;
    const char* s;

    va_start (ap, f);
    for (; *f && k < sizeof b - 8; ++f) {
        if (*f != '%') {
            b[k++] = *f;
            continue;
        }
        switch (*++f) {
        case 's':
            s = va_arg (ap, const char*);
            break;
        case 'd':
            s = itoa (va_arg (ap, int), n, 10);
            break;
        case 'u':
            s = utoa (va_arg (ap, unsigned), n, 10);
            break;
        case 'c':
            n[0] = va_arg (ap, int);
            n[1] = 0;
            s = n;
            break;
        default:
            n[0] = *f;
            n[1] = 0;
            s = n;
            break;
        }
        while (*s && k < sizeof b - 1) {
            b[k++] = *s++;
        }
    }
    va_end (ap);
    b[k] = 0;
    say (b);
}

/* ---- The line being typed (t_prompt: the main RAM's, below) */

void inl_show (void)
{
    unsigned char from = inn > tw - 4 ? inn - (tw - 4) : 0;

    clear_line ();                              /* (Cleared first: with nothing typed, "> " is the last thing out,
                                                **   a prompt for a test to wait for) */
    unhide ();
    outs (t_ready && !qlen ? "> " : "  ");   /* (A line entered, not yet taken: no prompt, 2026-10-28) */
    outs (inl + from);
    shown = inn - from;
    away = 0;
}

void t_done (void)
{
    if (away && !begun) {                       /* (Not with a blow begun: the story's line its sentence's still,
                                                **   the keys not read meanwhile, blows.c's fight_begin) */
        if (shown) {
            go (th, 3 + shown);
            unhide ();
        } else {
            clear_line ();                      /* (Nothing typed: "> " again, the last thing out, a prompt) */
            unhide ();
            outs (t_ready && !qlen ? "> " : "  ");    /* (A line entered and not yet taken up, the
                                                **   world's or a stir's words out before it: not a prompt, a test's
                                                **   next line not typed on it, 2026-10-28) */
        }
        away = 0;
    }
    t_flush ();
    soon |= 1;                                  /* (An answer's still owed, 2: its first words, whenever they come) */
}

/* A line entered: into the story as the player typed it, then queued for t_line, a line for each of its parts
** (parts.c's: "north then east"; no room: the line stays on the line typed, and Enter must be pressed again).  At
** the turns pace into the story as it's taken (t_enter's, echo_due's) */
unsigned char said_again (void);                /* (Overlay 16's: its stub) */
void __fastcall__ t_enter (unsigned char ag);   /* (Overlay 16's: its stub) */
void echo_due (void);                           /* (Overlay 16's: its stub) */
static void enter (void)
{
    unsigned char ag = 0;

    if (inn && !(ag = said_again ())) {         /* (A line that
                                                **   says "again" not kept: the one before it is run again, hself.c's
                                                **   H_AGAIN, the verbs plan's B7, 2026-11-10; its parts looked at only
                                                **   if it may, a line's time as it was) */
        strcpy (t_last, inl);
        if (aliases_n && alias_hit (inl)) {
            alias_expand ();                    /* (A shortcut's word first: its line, the rest after it: from the main
                                                **   RAM, the part mapping the hub) */
        }
    }
    t_enter (ag);
}

/* (enter's, its line queued: overlay 16's, the main RAM's room.)  At the real paces its words into the story at once.
** At the turns pace, a line typed ahead (entered as another waits in the queue), they're kept (the UI bank's echo_q, its
** parts' count with them: t_owed the queue's last parts whose lines' words are kept so) and told as it comes up, free
** to be taken or held for the character (main.c's line_free, or t_line's: echo_due's): where it comes in the story the game's, not
** how fast it was typed (WORLD-MODEL.md's Ti4; a line typed ahead of one a test's scene held, its echo before the
** other's "Time passes." or after it by the tasks' timing, dq0handy's games parted by the layout: rt2's).  No room
** there, as none in the queue: the line left as typed */
#pragma code-name (push, "OV16CODE")
#pragma rodata-name (push, "OV16RODATA")
void __fastcall__ o_t_enter (unsigned char ag)
{
    const char* w = inn && !ag ? t_last : inl;
    unsigned len = 0, n = strlen (w) + 2;
    unsigned char o = pace == PACE_TURNS && qlen;   /* (A line queued before it, not yet taken: this one typed ahead) */

    if (o && t_owed) {
        hub_mem (UI_BANK, &len, &UIREC->echo_len, 2);
    }
    if ((o && len + n > ECHO_Q) || !parts_in (PO_LINE)) {
        if (inn && !ag) {
            strcpy (inl, t_last);               /* (The line as it was typed, left there) */
        }
        return;
    }
    if (o) {
        hub_mem (UI_BANK, UIREC->echo_q + len, &t_parts, 1);
        hub_mem (UI_BANK, UIREC->echo_q + len + 1, w, n - 1);
        len += n;
        hub_mem (UI_BANK, &UIREC->echo_len, &len, 2);
        t_owed += t_parts;
    } else {
        blank ();
        say ("> ");
        say (w);
    }
    inn = 0;
    inl[0] = 0;
    shown = 0;                                  /* (The line typed drawn again by t_done, once the command's done:
                                                **   its "> " a prompt only when the game's ready; away 2, say's: the
                                                **   cursor where the answer's first words go, not sent there again,
                                                **   eight letters at the console's pace before them, 2026-11-12) */
    t_flush ();                                 /* (Out at once: the answer's words, when they come, the first out) */
    soon = 2;
}

/* A line about to be taken (t_line's, t_owed some): the oldest kept line's words told, if its first part's the
** queue's first (the queue's parts past t_owed's none); a kept line whose parts are gone from it (let go, parts.c's:
** a list's rest, a line that breaks off typed after it) let go untold */
void o_echo_due (void)
{
    unsigned i, len, n, m;
    unsigned char e = 0, k;

    for (i = 0; i < qlen; ++i) {
        e += !queue[i];
    }
    while (t_owed && t_owed >= e) {
        hub_mem (UI_BANK, &len, &UIREC->echo_len, 2);
        hub_mem (UI_BANK, &k, UIREC->echo_q, 1);
        hub_mem (UI_BANK, taken, UIREC->echo_q + 1, INMAX + 1);
        n = strlen (taken) + 2;
        if (t_owed == e) {
            blank ();
            say ("> ");
            say (taken);
            t_flush ();
        }
        t_owed = k < t_owed ? t_owed - k : 0;
        len = len > n ? len - n : 0;
        for (i = 0; i < len; i += m) {          /* (The rest moved down, through taken) */
            m = len - i > INMAX + 1 ? INMAX + 1 : len - i;
            hub_mem (UI_BANK, taken, UIREC->echo_q + n + i, m);
            hub_mem (UI_BANK, UIREC->echo_q + i, taken, m);
        }
        hub_mem (UI_BANK, &UIREC->echo_len, &len, 2);
    }
}
#pragma code-name (pop)
#pragma rodata-name (pop)

void __fastcall__ t_key (unsigned char k)
{
    if (k == '\n' || k == '\r') {
        enter ();
    } else if (k == 8 || k == 0x7F) {           /* Backspace, Delete */
        if (inn) {
            inl[--inn] = 0;
            if (!away && inn < shown) {
                outs ("\b \b");
                --shown;
            } else {
                inl_show ();
            }
        }
    } else if (k == 0x15) {                     /* Ctrl-U: the line cleared */
        inn = 0;
        inl[0] = 0;
        inl_show ();
    } else if (k == CH_CURS_UP) {               /* The last line again */
        strcpy (inl, t_last);
        inn = strlen (inl);
        inl_show ();
    } else if (k >= ' ' && k < 0x7F && inn < INMAX) {
        inl[inn++] = k;
        inl[inn] = 0;
        if (!away && shown < tw - 4) {
            out (k);
            ++shown;
        } else {
            inl_show ();
        }
    }
}

unsigned char t_taken;                          /* (The lines taken out of the queue, t_line's: a line's letters' things kept
                                                **   while it's posted again, not for the next line the same, letters.c's sum) */
const char* t_next (void)
{
    return qlen ? queue : 0;
}

char* t_line (void)
{
    unsigned n;

    if (!qlen) {
        return 0;
    }
    if (t_owed) {
        echo_due ();                            /* (Its words told as it's taken, the turns pace's: t_enter's) */
    }
    n = strlen (queue) + 1;                     /* (The first line, out of the queue) */
    memcpy (taken, queue, n);
    qlen -= n;
    ++t_taken;
    if (!away) {
        away = 1;                               /* (The line typed drawn again at t_done: its prompt as the game
                                                **   stands, none shown while the line waited, 2026-10-28; the cursor
                                                **   at the story's place left there, 2026-11-12) */
    }
    soon = 1;                                   /* (Its answer's first words out as they're said, whatever went out
                                                **   since t_done: a stir's words, told as it was typed, 2026-10-30) */
    memmove (queue, queue + n, qlen);
    return taken;
}

/* ---- Questions, while the world waits (the title, the character made) */

unsigned char __fastcall__ ask (const char* keys)
{
    const char* p;
    char k;

    t_done ();
    for (;;) {
        k = t_getkey ();
        if (k >= 'A' && k <= 'Z') {
            k += 'a' - 'A';
        }
        for (p = keys; *p; ++p) {
            if (*p == k) {
                return p - keys;
            }
        }
    }
}
#pragma code-name (pop)

/* The prompt (the line typed's row, nothing typed on it): "> " as the character can act (ready, its callers': 1 free,
** or asked) and the world is quiet for a line (open, main's kgate each pass: at the turns pace every event read and
** the world's lockstep quiet, the line's keys drawn and echoed only then, after the news before the line, Ti4's; a
** test's next line not typed at a prompt drawn before that, its keys left to wait: hold round 3's, 2026-12-15); else
** "  ".  Drawn again at t_done as either changes (the cursor at the story's place left there, away 2: not sent there
** again for the next words, 2026-11-12).  In the main RAM (dq0rom's room) */
static unsigned char t_want, t_open = 1;
void __fastcall__ t_prompt (unsigned char ready)
{
    t_want = ready;
    if ((ready = ready && t_open) != t_ready) {
        t_ready = ready;
        if (!away) {
            away = 1;
        }
    }
}

void __fastcall__ t_gate (unsigned char open)
{
    t_open = open;
    t_prompt (t_want);
}
