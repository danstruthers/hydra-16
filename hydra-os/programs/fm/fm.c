/*
** fm.c - fm [folder [folder]]: a file manager: two folders side by side (one, in a window under 70 columns), and their
** files copied, moved, renamed, removed, looked at and run by a key each (H: them).  The first's folder is this one, and
** the second's the card's, or /ram, if none are given.
**   What's done to files is done by the commands (cp -rv, mv -v, rm -r, fat -wv), started from the folder on their own with
** the names as their arguments, so no name needs quoting.  What they write comes through a pipe: a line said while they
** work, and the first of what went wrong at the end.  A file keeps its mark if it wasn't done.  Ctrl-C (or Esc) stops one.
**   A folder's entries are kept in the task's RAM banks, ENTS a bank, and their order in one more: each entry's bank (the
** pane's) and its number there.  A folder with no room left for all of it is shown as far as it goes, and says so.
**   What's drawn goes out in one write; a row at a time, for a slow line's sake: the chosen row's moves draw two.
** Its status: none; "usage".
*/

#include <conio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <sys/stat.h>
#include <hydra.h>

#define BANK        ((unsigned char*) HY_BANK_WINDOW)
#define ENTS        170         /* Entries a bank */
#define BANKS_MAX   24          /* A pane's, at most (4,080 entries: their order fills a bank) */
#define OBUF        250
#define MAXW        160         /* The widest screen used */
#define NAME_MAX    31
#define BATCH       1000        /* A command's arguments, in bytes, at most ... */
#define ARGS        72          /*   and how many */
#define RECS        8           /* Records read at a time */
#define LINE        160         /* A command's line of output */

/* An entry (48 bytes: bank.s's ENT) */
struct ent {
    char            name[NAME_MAX + 1];
    unsigned long   len, time;  /* Its length; when it changed, in seconds since 2000 */
    unsigned char   flags;      /* F_* */
    char            dev;        /* Its device's letter */
    unsigned char   spare[6];
};

#define F_DIR       0x01
#define F_UP        0x02        /* .. */
#define F_MARK      0x04
#define F_THERE     0x08        /* There's one of its name where it's to go */
#define F_GONE      0x10        /* It isn't there any more */

struct pane {
    char            path[HY_PATH_MAX + 1];
    unsigned        n, at, top; /* Its entries, the chosen one, and the first shown */
    unsigned        files, dirs, marked;
    unsigned long   sum, msum;  /* The files' bytes, and the marked ones' */
    unsigned char   order;      /* O_* */
    unsigned char   part;       /* <> 0: there are more than there's room for */
    char            dev, inst;  /* The folder's device */
    char            free[10];   /* What's free on its disk ("": not known) */
    const char*     wrong;      /* Why it can't be read (0: it can) */
    unsigned char   index;      /* The order's bank ... */
    unsigned char   nb, b[BANKS_MAX];   /* ... and the entries' */
};

enum { O_NAME, O_DATE, O_SIZE };

void __fastcall__ setbank (unsigned char b);
void __fastcall__ entout (void* to, const void* from);
signed char __fastcall__ ncmp (const char* a, const char* b);

static struct pane panes[2];
static struct pane* P = panes;          /* The one the keys are for ... */
static struct pane* Q = panes + 1;      /*   and the other */
static struct ent E;                    /* The entry looked at last */
static unsigned char W, H, two, pw;     /* The screen; <> 0: two panes; a pane's width */
static unsigned char rows;              /* Files shown in one */
static unsigned char obuf[OBUF], on;
static char said[128];                  /* The message */
static char path[HY_PATH_MAX + 1];
static char text[HY_PATH_MAX + 1];      /* What's typed */
static int ctl;                         /* The console's mode */
static unsigned char ahead[16], aheads; /* Keys typed while a command worked */

/* ---- Output */

static void flush (void)
{
    if (on) {
        write (1, obuf, on);
        on = 0;
    }
}

static void __fastcall__ o_ch (char c)
{
    if (on == OBUF) {
        flush ();
    }
    obuf[on++] = c;
}

static void __fastcall__ o_str (const char* s)
{
    while (*s) {
        o_ch (*s++);
    }
}

static void o_num (unsigned n)
{
    char b[6];

    o_str (utoa (n, b, 10));
}

/* The cursor to row r, column c (from 0) */
static void o_at (unsigned char r, unsigned char c)
{
    o_str ("\033[");
    o_num (r + 1);
    o_ch (';');
    o_num (c + 1);
    o_ch ('H');
}

#define o_rev()     o_str ("\033[7m")
#define o_norm()    o_str ("\033[27m")
#define o_eol()     o_str ("\033[K")

/* ---- Text for people */

/* n to s, its thousands apart: 18,020 */
static char* commas (char* s, unsigned long n)
{
    char b[12];
    unsigned char k, len;
    char* p = s;

    ultoa (n, b, 10);
    len = strlen (b);
    for (k = 0; k < len; ++k) {
        if (k && (len - k) % 3 == 0) {
            *p++ = ',';
        }
        *p++ = b[k];
    }
    *p = 0;
    return s;
}

/* A sum of bytes to s, shortly: 812, 20K, 14.2M */
static char* brief (char* s, unsigned long n)
{
    unsigned char len;

    if (n < 1000) {
        utoa ((unsigned) n, s, 10);
        return s;
    }
    n = (n + 1023) >> 10;
    if (n < 10000) {
        utoa ((unsigned) n, s, 10);
        strcat (s, "K");
        return s;
    }
    n = n * 10 >> 10;
    ultoa (n, s, 10);
    len = strlen (s);
    s[len + 1] = s[len - 1] == 0 ? '0' : s[len - 1];
    s[len] = s[len + 1];
    s[len - 1] = '.';
    s[len + 1] = 'M';
    s[len + 2] = 0;
    return s;
}

static void two_ (char* s, unsigned char n)
{
    s[0] = '0' + n / 10;
    s[1] = '0' + n % 10;
}

/* The date of t (seconds since 2000) to s: 10 characters, and no 0 after them */
static void date (char* s, unsigned long t)
{
    static const unsigned char months[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    unsigned days = t / 86400UL, y = 0, n;
    unsigned char m;

    while (days >= (n = y & 3 ? 365 : 366)) {
        days -= n;
        ++y;
    }
    for (m = 0; days >= (n = months[m] + (m == 1 && (y & 3) == 0)); ++m) {
        days -= n;
    }
    two_ (s, 20 + y / 100);
    two_ (s + 2, y % 100);
    s[4] = s[7] = '-';
    two_ (s + 5, m + 1);
    two_ (s + 8, days + 1);
}

static const char* why (void)
{
    return _oserror ? _stroserror (_oserror) : strerror (errno);
}

/* What's to be said: s, and what (if any) after it */
static void say (const char* s, const char* what)
{
    strncpy (said, s, sizeof said - 1);
    if (what) {
        strncat (said, what, sizeof said - 1 - strlen (said));
    }
}

static void failed (const char* what)
{
    static char w[40];

    strcpy (w, ": ");
    strncat (w, why (), sizeof w - 3);
    say (what, w);
}

/* n of what, to the end of s: "3 files" */
static void count (char* s, unsigned n, const char* what)
{
    utoa (n, s + strlen (s), 10);
    strcat (s, what);
    if (n != 1) {
        strcat (s, "s");
    }
}

/* ---- The entries */

/* Entry i's place (its bank selected) */
static struct ent* place (struct pane* p, unsigned i)
{
    unsigned v;

    setbank (p->index);
    v = ((unsigned*) BANK)[i];
    setbank (p->b[v >> 8]);
    return (struct ent*) BANK + (unsigned char) v;
}

/* Entry i, to E */
static void get (struct pane* p, unsigned i)
{
    entout (&E, place (p, i));
}

/* Is the entry at e to be before E? */
static unsigned char later (struct pane* p, struct ent* e)
{
    signed char c;

    if ((e->flags ^ E.flags) & (F_UP | F_DIR)) {
        return (E.flags & (F_UP | F_DIR)) > (e->flags & (F_UP | F_DIR));
    }
    if (p->order == O_DATE && e->time != E.time) {
        return e->time < E.time;
    }
    if (p->order == O_SIZE && e->len != E.len) {
        return e->len < E.len;
    }
    c = ncmp (e->name, E.name);
    return c > 0;
}

/* The entries put in order (a shell sort of their numbers) */
static void sort (struct pane* p)
{
    static const unsigned gaps[] = { 1750, 701, 301, 132, 57, 23, 10, 4, 1 };
    unsigned* idx = (unsigned*) BANK;
    unsigned char g;
    unsigned gap, i, j, t, v;

    for (g = 0; g < sizeof gaps / sizeof gaps[0]; ++g) {
        gap = gaps[g];
        for (i = gap; i < p->n; ++i) {
            setbank (p->index);
            t = idx[i];
            setbank (p->b[t >> 8]);
            entout (&E, (struct ent*) BANK + (unsigned char) t);
            for (j = i; j >= gap; j -= gap) {
                setbank (p->index);
                v = idx[j - gap];
                setbank (p->b[v >> 8]);
                if (!later (p, (struct ent*) BANK + (unsigned char) v)) {
                    break;
                }
                setbank (p->index);
                idx[j] = v;
            }
            setbank (p->index);
            idx[j] = t;
        }
    }
}

/* E added.  OUT: 0: no room */
static unsigned char add (struct pane* p)
{
    unsigned char slot = p->n / ENTS, k = p->n % ENTS;
    int b;

    if (slot == p->nb) {
        if (slot == BANKS_MAX || (b = hy_banks_alloc (1)) < 0) {
            p->part = 1;
            return 0;
        }
        p->b[p->nb++] = b;
    }
    setbank (p->b[slot]);
    entout ((struct ent*) BANK + k, &E);
    setbank (p->index);
    ((unsigned*) BANK)[p->n++] = (slot << 8) | k;
    return 1;
}

/* What's free on the pane's disk, from its ctl ("free 192 KB of 252 KB") */
static void space (struct pane* p)
{
    static char b[200];
    static char ctlname[] = "#d/0/ctl";
    char* s;
    int fd, n;

    p->free[0] = 0;
    if (p->dev != 'f') {
        return;
    }
    ctlname[3] = p->inst;
    if ((fd = open (ctlname, O_RDONLY)) < 0) {
        return;
    }
    n = read (fd, b, sizeof b - 1);
    close (fd);
    if (n > 0) {
        b[n] = 0;
        if ((s = strstr (b, "free ")) != 0) {
            brief (p->free, strtoul (s + 5, 0, 10) << 10);
        }
    }
}

/* The entry named name chosen (none: the one at the same place) */
static void choose (struct pane* p, const char* name)
{
    unsigned i;

    if (*name) {
        for (i = 0; i < p->n; ++i) {
            if (strcmp (place (p, i)->name, name) == 0) {
                p->at = i;
                break;
            }
        }
    }
    if (p->at >= p->n) {
        p->at = p->n ? p->n - 1 : 0;
    }
}

/* The last / of path's folder's end: the folder path is in, but for "/".  OUT: path's own name */
static char* up (char* path)
{
    char* s = strrchr (path, '/');

    if (s == path) {
        ++s;
        memmove (s + 1, s, strlen (s) + 1);
    }
    *s = 0;
    return s + 1;
}

static void o_msg (void);

/* The pane's folder read (again), its entry named name chosen.  A folder that's gone: the one it was in */
static void load (struct pane* p, const char* name)
{
    static unsigned char recs[HY_SR_SIZE * RECS];
    static char was[NAME_MAX + 1];
    unsigned char* r;
    struct stat st;
    int fd, got = 0;

    strcpy (was, name);
    while ((fd = open (p->path, O_RDONLY)) < 0 && errno == ENOENT && p->path[1]) {
        strncpy (was, up (p->path), NAME_MAX);
    }
    p->n = p->files = p->dirs = p->marked = 0;
    p->sum = p->msum = 0;
    p->part = 0;
    p->wrong = 0;
    p->dev = p->inst = 0;
    if (p->path[1]) {
        memset (&E, 0, sizeof E);
        strcpy (E.name, "..");
        E.flags = F_DIR | F_UP;
        add (p);
    }
    if (fd < 0) {
        p->wrong = why ();
    } else if (fstat (fd, &st) == 0 && !S_ISDIR (st.st_mode)) {
        p->wrong = "not a folder";
    } else {
        p->dev = (char) st.st_dev;
        p->inst = (char) (st.st_dev >> 8);
        while (!p->part && (got = read (fd, recs, sizeof recs)) > 0) {
            for (r = recs; got >= HY_SR_SIZE && !p->part; got -= HY_SR_SIZE, r += HY_SR_SIZE) {
                memset (&E, 0, sizeof E);
                memcpy (E.name, r + HY_SR_NAME, NAME_MAX);
                E.dev = r[HY_SR_DEV];
                E.time = *(unsigned long*) (r + HY_SR_MTIME);
                if (r[HY_SR_QTYPE] & HY_QT_DIR) {
                    E.flags = F_DIR;
                } else {
                    E.len = *(unsigned long*) (r + HY_SR_LENGTH);
                }
                if (add (p)) {
                    if (E.flags & F_DIR) {
                        ++p->dirs;
                    } else {
                        ++p->files;
                        p->sum += E.len;
                    }
                }
            }
        }
        if (got < 0) {
            p->wrong = why ();
            p->part = p->n > 1;
        }
    }
    if (fd >= 0) {
        close (fd);
    }
    space (p);
    sort (p);
    choose (p, was);
}

/* The marks and sums counted again, and the entries that are gone taken out */
static void tidy (struct pane* p)
{
    unsigned i, k = 0, v;
    unsigned* idx = (unsigned*) BANK;

    p->files = p->dirs = p->marked = 0;
    p->sum = p->msum = 0;
    for (i = 0; i < p->n; ++i) {
        get (p, i);
        if (E.flags & F_GONE) {
            continue;
        }
        if (k != i) {
            setbank (p->index);
            v = idx[i];
            idx[k] = v;
        }
        ++k;
        if (E.flags & F_UP) {
            continue;
        }
        if (E.flags & F_DIR) {
            ++p->dirs;
        } else {
            ++p->files;
            p->sum += E.len;
        }
        if (E.flags & F_MARK) {
            ++p->marked;
            p->msum += E.len;
        }
    }
    p->n = k;
    choose (p, "");
}

/* ---- The screen */

static unsigned char left (struct pane* p)
{
    return two && p == panes + 1 ? pw + 1 : 0;
}

/* The row of p's entry i */
static void row (struct pane* p, unsigned i)
{
    static char b[MAXW + 1];
    char s[16];
    unsigned char k, c, len, namew = pw - 23, chosen = i == p->at && p->n;

    memset (b, ' ', pw);
    if (i < p->n) {
        get (p, i);
        if (E.flags & F_MARK) {
            b[1] = '*';
        }
        for (k = 0; k < NAME_MAX && (c = E.name[k]) != 0; ++k) {
            if (k == namew) {
                b[1 + k] = '~';
                break;
            }
            b[2 + k] = c < ' ' || c == 127 ? '?' : c;
        }
        if (E.flags & F_DIR) {
            if (k < namew && !(E.flags & F_UP)) {
                b[2 + k] = '/';
            }
        } else {
            commas (s, E.len);
            if ((len = strlen (s)) > 9) {
                commas (s, E.len >> 10);
                strcat (s, "K");
                len = strlen (s);
            }
            memcpy (b + pw - 11 - len, s, len);
        }
        if (E.time) {
            date (b + pw - 10, E.time);
        }
        if (chosen) {
            b[0] = '>';
        }
    } else if (i == p->top + (p->path[1] != 0) && p->n < 2) {
        c = strlen (p->wrong ? p->wrong : "nothing in it");
        memcpy (b + 2, p->wrong ? p->wrong : "nothing in it", c < pw - 2 ? c : pw - 2);
    }
    b[pw] = 0;
    o_at (i - p->top + 1, left (p));
    if (chosen && p == P) {
        o_rev ();
        o_str (b);
        o_norm ();
    } else if (two && p == panes) {
        o_str (b);
    } else {                                            /* (Blanks to the row's end: cleared) */
        for (k = pw; k && b[k - 1] == ' '; --k) {
        }
        b[k] = 0;
        o_str (b);
        if (k < pw) {
            o_eol ();
        }
    }
}

/* Its folder's name, on top */
static void head (struct pane* p)
{
    unsigned char len = strlen (p->path), k;

    o_at (0, left (p));
    if (p == P) {
        o_rev ();
    }
    o_ch (' ');
    if (len > pw - 2) {
        o_ch ('~');
        o_str (p->path + len - (pw - 3));
        len = pw - 2;
    } else {
        o_str (p->path);
    }
    for (k = len + 1; k < pw; ++k) {
        o_ch (' ');
    }
    if (p == P) {
        o_norm ();
    }
}

/* What's in it, or marked; and the free room */
static void sums (struct pane* p)
{
    char s[64];
    char b[12];
    unsigned char k, len;

    s[0] = ' ';
    s[1] = 0;
    if (p->marked) {
        utoa (p->marked, s + 1, 10);
        strcat (s, " marked, ");
        strcat (s, brief (b, p->msum));
    } else {
        if (p->files || !p->dirs) {
            count (s, p->files, " file");
            strcat (s, ", ");
            strcat (s, brief (b, p->sum));
        } else {
            count (s, p->dirs, " folder");
        }
        if (p->part) {
            strcat (s, " (not all)");
        }
    }
    o_at (rows + 1, left (p));
    o_str (s);
    len = strlen (s);
    k = strlen (p->free);
    if (k && len + k + 7 <= pw) {
        for (; len < pw - k - 6; ++len) {
            o_ch (' ');
        }
        o_str (p->free);
        o_str (" free");
        ++len;
        len = pw - 1;
    }
    if (two && p == panes) {
        for (; len < pw; ++len) {
            o_ch (' ');
        }
    } else {
        o_eol ();
    }
}

/* The message, or the chosen one's whole name if its row hasn't room for it */
static void o_msg (void)
{
    unsigned char k;

    o_at (H - 2, 0);
    o_ch (' ');
    if (!said[0] && P->n) {
        get (P, P->at);
        if (strlen (E.name) > pw - 23) {
            strcpy (said, E.name);
        }
    }
    for (k = 0; said[k] && k < W - 2; ++k) {
        o_ch (said[k] < ' ' ? ' ' : said[k]);
    }
    o_eol ();
    said[0] = 0;
}

/* The pane, whole */
static void pane (struct pane* p)
{
    unsigned char k;

    if (!two && p != P) {
        return;
    }
    if (p->at < p->top || p->at >= p->top + rows) {
        p->top = p->at < rows ? 0 : p->at - rows / 2;
    }
    head (p);
    for (k = 0; k < rows; ++k) {
        row (p, p->top + k);
    }
    sums (p);
}

static void draw (void)
{
    unsigned char k;

    screensize (&W, &H);
    if (W > MAXW) {
        W = MAXW;
    }
    if (H < 8) {
        H = 8;
    }
    two = W >= 70;
    pw = two ? (W - 1) / 2 : W - 1;
    rows = H - 4;
    o_str ("\033[?25l\033[2J");
    pane (panes);
    if (two) {
        for (k = 0; k < H - 2; ++k) {
            o_at (k, pw);
            o_ch ('|');
        }
    }
    pane (panes + 1);
    o_at (H - 1, 0);
    o_str (W < 80 ? " H: the keys   Q: leave" : " Copy  Move  Rename  New folder  Delete  View  Edit  Go to  PC card  Help  Quit");
    o_msg ();
    flush ();
}

/* The chosen one moved to entry i: its two rows drawn, or the pane, half a screen on */
static void moveto (unsigned i)
{
    unsigned was = P->at;

    if (P->n == 0) {
        return;
    }
    P->at = i;
    if (i < P->top) {
        P->top = i + 1 < rows / 2 ? 0 : i + 1 - rows / 2;
    } else if (i >= P->top + rows) {
        P->top = i - rows / 2;
    } else {
        if (was != i) {
            row (P, was);
            row (P, i);
        }
        return;
    }
    pane (P);
}

/* ---- What's asked */

static unsigned char nextkey (void)
{
    unsigned char c;

    if (aheads == 0) {
        return cgetc ();
    }
    c = ahead[0];
    memmove (ahead, ahead + 1, --aheads);
    return c;
}

/* A key.  CH_RESIZE: the screen's been drawn again */
static unsigned char key (void)
{
    unsigned char c;

    flush ();
    if ((c = nextkey ()) == CH_RESIZE) {
        draw ();
    }
    return c;
}

/* q asked: a line typed, text as it starts.  OUT: 0: Esc, or nothing typed */
static unsigned char prompt (const char* q)
{
    unsigned char len = strlen (text), room, c;

    for (;;) {
        o_at (H - 2, 0);
        o_ch (' ');
        o_str (q);
        room = W - 3 - strlen (q);
        o_str (text + (len > room ? len - room : 0));
        o_str ("\033[K\033[?25h");
        c = key ();
        if (c == '\n' || c == CH_ESC || c == 3) {
            o_str ("\033[?25l");
            text[c == '\n' ? len : 0] = 0;
            return text[0];
        }
        if ((c == 8 || c == 127) && len) {
            --len;
        } else if (c == 'U' - 64) {
            len = 0;
        } else if ((c >= ' ' && c < 127 || c >= 0xA0) && len < HY_PATH_MAX) {
            text[len++] = c;
        }
        text[len] = 0;
    }
}

/* s asked, and one of keys pressed (small letters): it; anything else: 0 */
static unsigned char ask (const char* s, const char* keys)
{
    unsigned char c;

    do {
        strncpy (said, s, sizeof said - 1);
        o_msg ();
    } while ((c = key ()) == CH_RESIZE);
    if (c >= 'A' && c <= 'Z') {
        c |= 0x20;
    }
    return c && c < 0x80 && strchr (keys, c) ? c : 0;
}

static void working (const char* s)
{
    say (s, " ...");
    o_msg ();
    flush ();
}

/* ---- The commands */

static char* args[ARGS + 6];            /* A command's arguments ... */
static unsigned char nargs;
static char batch[BATCH + NAME_MAX + 4];        /*   and its files' names */
static char wrong[100];                 /* What the first that went wrong said ... */
static unsigned wrongs;                 /*   and how many did */
static unsigned char stopped;
static unsigned char lost;              /* <> 0: something went wrong, and it isn't known with which file */
static char line[LINE + 1];
static unsigned char linelen;

/* A line of the command's: what went wrong, or what's been done */
static void heard (void)
{
    unsigned char n = strlen (args[0]);
    char* s;
    unsigned i;

    line[linelen] = 0;
    linelen = 0;
    if (strncmp (line, args[0], n) || line[n] != ':') {
        if (line[0]) {
            say (line, 0);
            o_msg ();
            flush ();
        }
        return;
    }
    if (wrongs++ == 0) {
        strncpy (wrong, line, sizeof wrong - 1);
    }
    s = line + n + 2;                                   /* Its file (or what it's in) keeps its mark */
    if (strncmp (s, "./", 2) == 0) {
        s += 2;
    }
    n = strlen (Q->path);
    if (*s == '/' && strncmp (s, Q->path, n) == 0) {    /* (Said by the name it was to have) */
        s += n;
        if (*s == '/') {
            ++s;
        }
    }
    s[strcspn (s, "/")] = 0;
    for (i = 0; i < P->n; ++i) {
        get (P, i);
        n = strlen (E.name);
        if (strncmp (E.name, s, n) == 0 && (s[n] == 0 || s[n] == ':')) {
            place (P, i)->flags |= F_MARK;
            return;
        }
    }
    lost = 1;
}

static int dup (int fd)
{
    static struct hy_regs r;

    r.a = fd;
    return hy_call (HY_DUP, &r) ? -1 : r.a;
}

/* to made fd's file, and fd closed */
static void moved (int fd, int to)
{
    static struct hy_regs r;

    r.a = fd;
    r.x = to;
    hy_call (HY_DUP2, &r);
    close (fd);
}

/* The command args run, in P's folder: its lines heard.  OUT: 0, its code, or -1: it couldn't be */
static int run (void)
{
    static struct hy_regs r;
    static char msg[HY_EXIT_MSG_MAX + 1], prog[12];
    char b[64];
    int in, task, n, k, was1, was2;
    unsigned char c;

    args[nargs] = 0;
    linelen = 0;
    if (hy_call (HY_PIPE, &r)) {
        return -1;
    }
    in = r.a;
    k = r.x;
    was1 = dup (1);
    was2 = dup (2);
    moved (dup (k), 1);
    moved (k, 2);
    strcpy (prog, "/bin/");
    strcat (prog, args[0]);
    task = hy_spawn (prog, args, 0);
    k = _oserror;
    moved (was1, 1);
    moved (was2, 2);
    if (task < 0) {
        close (in);
        _oserror = k;
        return -1;
    }
    for (;;) {
        n = hy_read_now (in, b, sizeof b);
        if (n == 0) {
            break;
        }
        for (k = 0; k < n; ++k) {
            if (b[k] == '\n') {
                heard ();
            } else if (linelen < LINE) {
                line[linelen++] = b[k];
            }
        }
        if (n < 0) {
            if (errno != EAGAIN && errno != EINTR) {
                break;
            }
            hy_sleep_ticks (2);
            if (kbhit ()) {
                c = cgetc ();
                if (c == 3 || c == CH_ESC) {
                    stopped = 1;
                    aheads = 0;
                    hy_note (task, HY_NOTE_INTERRUPT);
                } else if (aheads < sizeof ahead) {
                    ahead[aheads++] = c;
                }
            }
        }
    }
    if (linelen) {
        heard ();
    }
    close (in);
    do {
        n = hy_wait (task, msg);
    } while (n < 0 && errno == EINTR);
    return n;
}

/* P's marked entries (none marked: the chosen one, marked).  OUT: 0: there aren't any */
static unsigned char some (void)
{
    if (P->marked) {
        return 1;
    }
    if (P->n) {
        get (P, P->at);
        if (!(E.flags & F_UP)) {
            place (P, P->at)->flags |= F_MARK;
            ++P->marked;
            P->msum = E.len;
            return 1;
        }
    }
    say ("Choose a file first", 0);
    return 0;
}

/* What's marked, for people: "2 files and 1 folder", or the one's name */
static const char* what (void)
{
    static char s[48];
    unsigned i, files = 0, dirs = 0, one;

    for (i = 0; i < P->n; ++i) {
        if (place (P, i)->flags & F_MARK) {
            one = i;
            if (place (P, i)->flags & F_DIR) {
                ++dirs;
            } else {
                ++files;
            }
        }
    }
    s[0] = 0;
    if (files + dirs == 1) {
        get (P, one);
        strcpy (s, E.name);
        if (dirs) {
            strcat (s, "/");
        }
        return s;
    }
    if (files) {
        count (s, files, " file");
    }
    if (dirs) {
        if (files) {
            strcat (s, " and ");
        }
        count (s, dirs, " folder");
    }
    return s;
}

/* The marked entries given to command name with options (and first, if any, before them; and last, after), a batch at a
** time.  gone: they're taken out of the list when they're done.  skip: those that are there already are left */
static void job (const char* name, const char* options, const char* first, const char* last, unsigned char gone,
    unsigned char skip)
{
    unsigned i = 0, from, j, done = 0, len;
    unsigned char k, start;
    int code;

    wrongs = 0;
    wrong[0] = 0;
    stopped = 0;
    if (chdir (P->path) != 0) {
        failed (P->path);
        return;
    }
    args[0] = (char*) name;
    args[1] = (char*) options;
    args[2] = (char*) first;
    start = first ? 3 : 2;
    while (i < P->n && !stopped) {
        from = i;
        len = 0;
        nargs = start;
        for (; i < P->n && len < BATCH && nargs < ARGS; ++i) {
            get (P, i);
            if (!(E.flags & F_MARK) || skip && (E.flags & F_THERE)) {
                continue;
            }
            args[nargs++] = batch + len;
            if (E.name[0] == '-') {
                strcpy (batch + len, "./");
                len += 2;
            }
            strcpy (batch + len, E.name);
            len += strlen (E.name) + 1;
        }
        k = nargs - start;
        if (k == 0) {
            break;
        }
        if (last) {
            args[nargs++] = (char*) last;
        }
        for (j = from; j < i; ++j) {                    /* (Their marks off: those that fail get them back) */
            get (P, j);
            if (E.flags & F_MARK && !(skip && E.flags & F_THERE)) {
                place (P, j)->flags = E.flags & ~F_MARK | F_GONE;
            }
        }
        len = wrongs;
        lost = 0;
        code = run ();
        for (j = from; j < i; ++j) {
            get (P, j);
            if (E.flags & F_GONE) {
                if (code && (code < 0 || stopped || lost || wrongs == len)) {
                    E.flags |= F_MARK;                  /* (Not known which: all of them) */
                }
                if (E.flags & F_MARK || !gone) {
                    E.flags &= ~F_GONE;
                }
                if (!(E.flags & F_MARK)) {
                    ++done;
                }
                place (P, j)->flags = E.flags;
            }
        }
        if (code < 0) {
            failed (name);
            tidy (P);
            return;
        }
        if (code && wrongs == len && !stopped) {
            strcpy (wrong, name);
            strcat (wrong, ": it failed");
            ++wrongs;
        }
    }
    said[0] = 0;
    if (stopped) {
        say ("Stopped: what's still marked may not be done", 0);
    } else if (wrongs) {
        say (wrong, 0);
        if (wrongs > 1) {
            strcpy (line, " (and ");
            utoa (wrongs - 1, line + 6, 10);
            strcat (line, " more)");
            said[sizeof said - 1 - strlen (line)] = 0;
            strcat (said, line);
        }
    } else {
        utoa (done, said, 10);
        strcat (said, " done");
    }
    if (skip || gone) {                                 /* (Those left: not marked) */
        for (i = 0; i < P->n; ++i) {
            if (place (P, i)->flags & F_THERE) {
                if (skip) {
                    place (P, i)->flags &= ~(F_MARK | F_THERE);
                } else {
                    place (P, i)->flags &= ~F_THERE;
                }
            }
        }
    }
    tidy (P);
}

/* Q's folder read again (its chosen one's name kept), and both drawn; P's free room asked again */
static void after (void)
{
    static char name[NAME_MAX + 1];

    name[0] = 0;
    if (Q->n) {
        get (Q, Q->at);
        strcpy (name, E.name);
    }
    load (Q, name);
    space (P);
    pane (panes);
    pane (panes + 1);
}

/* Which of the marked are in Q's folder already?  OUT: how many */
static unsigned there (void)
{
    static struct stat st;
    unsigned i, n = 0;
    unsigned char len = strlen (Q->path);

    working ("Looking");
    strcpy (path, Q->path);
    if (len > 1) {
        path[len++] = '/';
    }
    for (i = 0; i < P->n; ++i) {
        get (P, i);
        E.flags &= ~F_THERE;
        if (E.flags & F_MARK && len + strlen (E.name) <= HY_PATH_MAX) {
            strcpy (path + len, E.name);
            if (stat (path, &st) == 0) {
                E.flags |= F_THERE;
                ++n;
            }
        }
        place (P, i)->flags = E.flags;
    }
    return n;
}

/* C and M: the marked ones copied, or moved, to Q's folder */
static void copy (unsigned char move)
{
    unsigned n;
    unsigned char c = 'r';
    char* s = text;

    if (Q->dev == 'h' || move && P->dev == 'h') {
        say ("A database's folder: HyBase changes it, not fm", 0);
        return;
    }
    if (strcmp (P->path, Q->path) == 0) {
        say ("Both sides show this folder: Tab, then go to another", 0);
        return;
    }
    if (!some ()) {
        return;
    }
    if (!two) {
        strcpy (s, move ? "Move " : "Copy ");
        strcat (s, what ());
        strcat (s, " to ");
        strncat (s, Q->path, HY_PATH_MAX - strlen (s) - 8);
        strcat (s, "? (y, n)");
        if (ask (s, "y") == 0) {
            return;
        }
    }
    if ((n = there ()) != 0) {
        utoa (n, s, 10);
        strcat (s, n == 1 ? " is there already: Replace, Skip, or Esc" : " are there already: Replace, Skip, or Esc");
        if ((c = ask (s, "rs")) == 0) {
            return;
        }
    }
    working (move ? "Moving" : "Copying");
    if (move) {
        job ("mv", "-v", 0, Q->path, 1, c == 's');
    } else {
        job ("cp", "-rv", 0, Q->path, 0, c == 's');
    }
    after ();
}

static void delete (void)
{
    if (P->dev == 'h') {
        say ("A database's folder: HyBase changes it, not fm", 0);
        return;
    }
    if (!some ()) {
        return;
    }
    strcpy (text, "Delete ");
    strcat (text, what ());
    if (strstr (text, "folder") || text[strlen (text) - 1] == '/') {
        strcat (text, ", with all that's in it");
    }
    strcat (text, "? (y, n)");
    if (ask (text, "y") == 0) {
        return;
    }
    working ("Deleting");
    job ("rm", "-r", 0, 0, 1, 0);
    after ();
}

/* P: the marked ones to a PC's card, in a disk of /dev/sd (v: the Vera X's own socket) */
static void pccard (void)
{
    static char disk[2];

    if (!some () || (disk[0] = ask ("Which card is the PC's? (/sd/1 is 1 ..., the Vera X's v)", "0123456789abcdefv")) == 0) {
        return;
    }
    strcpy (text, ":");
    if (prompt ("Its folder (a file there is replaced): ") == 0) {
        return;
    }
    if (text[0] != ':') {
        memmove (text + 1, text, strlen (text) + 1);
        text[0] = ':';
    }
    strcpy (path, text);
    working ("Copying");
    job ("fat", "-wv", disk, path[1] ? path : 0, 0, 0);
    pane (P);
}

/* ---- The names */

static void newfolder (void)
{
    text[0] = 0;
    if (prompt ("The new folder's name: ") == 0) {
        return;
    }
    if (chdir (P->path) != 0 || mkdir (text, 0777) != 0) {
        failed (text);
        return;
    }
    text[NAME_MAX] = 0;
    load (P, text);
    after ();
}

static void rename_ (void)
{
    static char old[NAME_MAX + 1];
    static struct stat st;

    get (P, P->at);
    if (P->n == 0 || E.flags & F_UP) {
        say ("Choose a file first", 0);
        return;
    }
    strcpy (old, E.name);
    strcpy (text, old);
    if (prompt ("Its new name: ") == 0 || strcmp (text, old) == 0) {
        return;
    }
    if (strchr (text, '/')) {
        say ("A name has no / in it (M moves it)", 0);
        return;
    }
    if (chdir (P->path) == 0 && stat (text, &st) == 0 && ncmp (text, old)) {
        say (text, ": there's one of that name already");
        return;
    }
    if (rename (old, text) != 0) {
        failed (old);
        return;
    }
    load (P, text);
    after ();
}

/* ---- Programs with the screen */

static void cooked (void)
{
    o_str ("\033[?25h\033[2J\033[H");
    flush ();
    write (ctl, "rawoff", 6);
}

static void again (void)
{
    write (ctl, "rawon", 5);
}

static void anykey (void)
{
    again ();
    o_str ("\n-- press a key --");
    flush ();
    while (nextkey () == CH_RESIZE) {
    }
}

/* s's end: name, in quotes for rc */
static void quoted (char* s, const char* name)
{
    s += strlen (s);
    *s++ = '\'';
    if (*name == '-') {
        *s++ = '.';
        *s++ = '/';
    }
    for (; *name; ++name) {
        if (*name == '\'') {
            *s++ = '\'';
        }
        *s++ = *name;
    }
    *s++ = '\'';
    *s = 0;
}

/* Both folders read again (the chosen ones kept), and the screen drawn */
static void anew (void)
{
    static char name[NAME_MAX + 1];
    unsigned char k;

    for (k = 0; k < 2; ++k) {
        name[0] = 0;
        if (panes[k].n) {
            get (panes + k, panes[k].at);
            strcpy (name, E.name);
        }
        load (panes + k, name);
    }
    draw ();
}

/* A command line run by rc in P's folder: with a key waited for, after it */
static void shell (const char* s, unsigned char wait)
{
    if (chdir (P->path) != 0) {
        failed (P->path);
        return;
    }
    cooked ();
    if (system (s) < 0) {
        o_str ("rc: ");
        o_str (why ());
    }
    if (wait) {
        anykey ();
    } else {
        again ();
    }
    anew ();
}

/* The chosen file's first bytes, to line.  OUT: how many, or -1 */
static int peek (void)
{
    int fd, n;

    if (chdir (P->path) != 0 || (fd = open (E.name, O_RDONLY)) < 0) {
        return -1;
    }
    n = read (fd, line, LINE);
    close (fd);
    if (n >= 0) {
        line[n] = 0;
    }
    return n;
}

static unsigned char istext (int n)
{
    unsigned char c;
    int k;

    for (k = 0; k < n; ++k) {
        c = line[k];
        if (c < ' ' && (c < 8 || c > 13) && c != 27) {
            return 0;
        }
    }
    return 1;
}

enum { VIEW, EDIT, OPEN };

/* V, E and Enter: the chosen file looked at, edited, or what's done with one of its kind */
static void open_ (unsigned char how)
{
    static const char* const kinds[] = {
        ".bas", "basic ", ".fs", "forth ", ".hl", "hylang ", ".zsm", "play ", ".mml", "play ", ".idml", "textsurf ",
        ".sht", "sheet ", ".csv", "sheet "
    };
    static char cmd[100];
    unsigned char k, isdev;
    char* dot;
    char c;
    int n;

    get (P, P->at);
    if (P->n == 0 || E.flags & F_DIR) {
        if (how != OPEN) {
            say ("Choose a file first", 0);
        }
        return;
    }
    isdev = E.dev != 'f' && E.dev != 'P' && E.dev != 'm' && E.dev != 'h';
    if (isdev) {
        say (E.name, ": a device's file");
        return;
    }
    if ((n = peek ()) < 0) {
        failed (E.name);
        return;
    }
    if (how == OPEN) {
        if (n >= 4 && memcmp (line, "HYX2", 4) == 0) {
            if (n > HY_HX_TYPE && line[HY_HX_TYPE] == HY_HT_DRIVER) {
                say (E.name, ": a driver: start runs it");
                return;
            }
            cmd[0] = 0;
            quoted (cmd, E.name);                       /* (By its place: a name alone would be looked for in /bin) */
            memmove (cmd + 3, cmd + 1, strlen (cmd));
            cmd[1] = '.';
            cmd[2] = '/';
            shell (cmd, 1);
            return;
        }
        if ((dot = strrchr (E.name, '.')) != 0) {
            for (k = 0; k < sizeof kinds / sizeof kinds[0]; k += 2) {
                if (ncmp (dot, kinds[k]) == 0) {
                    if (k < 6) {
                        c = ask ("Run it, or Edit it? (r, e)", "re");
                        if (c == 0) {
                            return;
                        }
                        if (c == 'e') {
                            how = EDIT;
                            break;
                        }
                    }
                    strcpy (cmd, kinds[k + 1]);
                    quoted (cmd, E.name);
                    shell (cmd, k < 10);                    /* (The rest have a screen of their own) */
                    return;
                }
            }
        }
        if (how == OPEN && line[0] == '#' && line[1] == '!') {
            c = ask ("A script: Run it, or Edit it? (r, e)", "re");
            if (c == 0) {
                return;
            }
            if (c == 'r') {
                strcpy (cmd, "./");
                quoted (cmd, E.name);
                shell (cmd, 1);
                return;
            }
            how = EDIT;
        }
    }
    if (how == EDIT) {
        if (!istext (n) && ask ("That isn't text: edit it all the same? (y, n)", "y") == 0) {
            return;
        }
        strcpy (cmd, "edit ");
        quoted (cmd, E.name);
        shell (cmd, 0);
        return;
    }
    strcpy (cmd, istext (n) ? "more " : "xd ");
    quoted (cmd, E.name);
    if (cmd[0] == 'x') {
        strcat (cmd, " | more");
    }
    shell (cmd, 1);
}

/* ---- Places */

/* P's folder now dir, its entry named name chosen */
static void go (const char* name)
{
    P->at = P->top = 0;
    load (P, name);
    pane (P);
}

static void enter (void)
{
    static char name[NAME_MAX + 1];
    unsigned char len;

    if (P->n == 0) {
        return;
    }
    get (P, P->at);
    if (E.flags & F_UP) {
        strncpy (name, up (P->path), NAME_MAX);
        go (name);
        return;
    }
    if (!(E.flags & F_DIR)) {
        open_ (OPEN);
        return;
    }
    len = strlen (P->path);
    if (len + strlen (E.name) + 1 > HY_PATH_MAX) {
        say ("Its path would be too long", 0);
        return;
    }
    if (len > 1) {
        P->path[len++] = '/';
    }
    strcpy (P->path + len, E.name);
    go ("");
}

static void above (void)
{
    static char name[NAME_MAX + 1];

    if (P->path[1]) {
        strncpy (name, up (P->path), NAME_MAX);
        go (name);
    }
}

/* G: another place, chosen by its number, or typed */
static void place_ (void)
{
    static const char* const places[] = { "/sd/0", "/sd/1", "/ram", "/rom", "/pc", "/" };
    unsigned char c;

    do {
        say (W < 64 ? "1 /sd/0 2 /sd/1 3 /ram 4 /rom 5 /pc 6 /" : "1 /sd/0  2 /sd/1  3 /ram  4 /rom  5 /pc  6 /  or type a path", 0);
        o_msg ();
    } while ((c = key ()) == CH_RESIZE);
    if (c >= '1' && c <= '6') {
        strcpy (text, places[c - '1']);
    } else if (c > ' ' && c < 127) {
        text[0] = c;
        text[1] = 0;
        if (prompt ("Go to: ") == 0) {
            return;
        }
    } else {
        return;
    }
    working (text);
    if (chdir (P->path) != 0) {
        chdir ("/");
    }
    if (chdir (text) != 0 || getcwd (path, sizeof path) == 0) {
        failed (text);
        return;
    }
    strcpy (P->path, path);
    go ("");
}

/* /: the next file whose name starts so, as it's typed */
static void find (void)
{
    static char s[NAME_MAX + 1];
    unsigned char len = 0, k, c;
    unsigned i;

    s[0] = 0;
    for (;;) {
        say ("Find: ", s);
        o_msg ();
        c = key ();
        if (c == 8 || c == 127) {
            if (len) {
                s[--len] = 0;
            }
            continue;
        }
        if (c == CH_RESIZE) {
            continue;
        }
        if (c < ' ' || c >= 0x80 && c < 0xA0) {
            return;
        }
        if (len == NAME_MAX) {
            continue;
        }
        s[len++] = c;
        s[len] = 0;
        for (i = 0; i < P->n; ++i) {
            get (P, i);
            E.name[len] = 0;
            if (ncmp (E.name, s) == 0) {
                moveto (i);
                break;
            }
        }
        if (i == P->n) {
            s[--len] = 0;
        }
    }
}

/* ---- The keys */

static void mark (unsigned i, unsigned char on)
{
    get (P, i);
    if (E.flags & F_UP || (E.flags & F_MARK) == on) {
        return;
    }
    place (P, i)->flags = E.flags ^ F_MARK;
    if (on) {
        ++P->marked;
        P->msum += E.len;
    } else {
        --P->marked;
        P->msum -= E.len;
    }
}

static void help (void)
{
    o_str ("\033[2J\033[H Up, Down, PgUp, PgDn, Home, End: choose\n"
        " Enter    a folder: into it; a file: run or show\n"
        " Bksp     the folder above\n"
        " Tab      the other side\n"
        " Space    mark, and go on     *  all, or none\n\n"
        " What's marked (or the chosen one):\n"
        " C copy   M move   to the other side's folder\n"
        " D delete          P copy to a PC's card\n\n"
        " The chosen one:\n"
        " V view   E edit   R rename\n\n"
        " N new folder      G go to a place\n"
        " / find by name    S order: name, date, size\n"
        " L look again      ! a command, here\n"
        " Q quit            Esc stops a copy\n\n"
        " F3 view, F4 edit, F5 copy, F6 move,\n"
        " F7 new folder, F8 delete, F10 quit");
    flush ();
    while (nextkey () == CH_RESIZE) {
    }
    draw ();
}

static void order (void)
{
    static const char* const by[] = { "By name", "By date, the newest first", "By size, the largest first" };
    static char name[NAME_MAX + 1];

    P->order = P->order == O_SIZE ? O_NAME : P->order + 1;
    working ("Sorting");
    if (P->n) {
        get (P, P->at);
        strcpy (name, E.name);
    }
    sort (P);
    choose (P, name);
    pane (P);
    say (by[P->order], 0);
}

int main (int argc, char* argv[])
{
    static struct stat st;
    unsigned i;
    unsigned char c, k;
    int b;

    if (argc > 3 || argc > 1 && argv[1][0] == '-') {
        write (2, "usage: fm [folder [folder]]\n", 28);
        hy_exits ("usage");
    }
    for (k = 0; k < 2; ++k) {
        if (argc > k + 1) {
            getcwd (path, sizeof path);
            if (chdir (argv[k + 1]) != 0) {
                failed (argv[k + 1]);
                write (2, "fm: ", 4);
                write (2, said, strlen (said));
                write (2, "\n", 1);
                return 1;
            }
            getcwd (panes[k].path, HY_PATH_MAX + 1);
            chdir (path);
        } else if (k == 0) {
            getcwd (P->path, HY_PATH_MAX + 1);
        } else {
            strcpy (Q->path, stat ("/sd/0", &st) == 0 && strcmp (P->path, "/sd/0") ? "/sd/0" : "/ram");
        }
        if ((b = hy_banks_alloc (1)) < 0) {
            write (2, "fm: no memory\n", 14);
            return 1;
        }
        panes[k].index = b;
    }
    signal (SIGINT, SIG_IGN);
    kbhit ();                                           /* (The keys raw from now on) */
    ctl = open ("/dev/consctl", O_WRONLY);
    load (P, "");
    load (Q, "");
    draw ();
    for (;;) {
        c = key ();
        switch (c) {
            case CH_CURS_UP:
                if (P->at) {
                    moveto (P->at - 1);
                }
                break;
            case CH_CURS_DOWN:
                if (P->at + 1 < P->n) {
                    moveto (P->at + 1);
                }
                break;
            case CH_PAGE_UP:
                moveto (P->at < rows ? 0 : P->at - rows + 1);
                break;
            case CH_PAGE_DOWN:
                i = P->at + rows - 1;
                moveto (i < P->n ? i : P->n - 1);
                break;
            case CH_HOME:
                moveto (0);
                break;
            case CH_END:
                moveto (P->n - 1);
                break;
            case '\t':
                Q = P;
                P = P == panes ? panes + 1 : panes;
                if (two) {
                    for (k = 0; k < 2; ++k) {
                        head (panes + k);
                        row (panes + k, panes[k].at);
                    }
                } else {
                    pane (P);
                }
                break;
            case '\n':
                enter ();
                break;
            case 8:
            case 127:
                above ();
                break;
            case ' ':
            case CH_INS:
                if (P->n) {
                    mark (P->at, place (P, P->at)->flags & F_MARK ? 0 : F_MARK);
                    if (P->at + 1 < P->n) {
                        moveto (P->at + 1);
                    } else {
                        row (P, P->at);
                    }
                    sums (P);
                }
                break;
            case '*':
                k = P->marked ? 0 : F_MARK;
                for (i = 0; i < P->n; ++i) {
                    mark (i, k);
                }
                pane (P);
                break;
            case 'c':
            case 'C':
            case CH_F5:
                copy (0);
                break;
            case 'm':
            case 'M':
            case CH_F6:
                copy (1);
                break;
            case 'r':
            case 'R':
                rename_ ();
                break;
            case 'n':
            case 'N':
            case CH_F7:
                newfolder ();
                break;
            case 'd':
            case 'D':
            case CH_DEL:
            case CH_F8:
                delete ();
                break;
            case 'v':
            case 'V':
            case CH_F3:
                open_ (VIEW);
                break;
            case 'e':
            case 'E':
            case CH_F4:
                open_ (EDIT);
                break;
            case 'g':
            case 'G':
                place_ ();
                break;
            case 'p':
            case 'P':
                pccard ();
                break;
            case 's':
            case 'S':
                order ();
                break;
            case '/':
                find ();
                break;
            case '!':
                text[0] = 0;
                if (prompt ("% ")) {
                    shell (text, 1);
                }
                break;
            case 'l':
            case 'L':
            case 'L' - 64:
                anew ();
                break;
            case 'h':
            case 'H':
            case '?':
            case CH_F1:
                help ();
                break;
            case 'q':
            case 'Q':
            case 3:
            case CH_F10:
                o_str ("\033[?25h\033[2J\033[H");
                flush ();
                return 0;
        }
        o_msg ();
        flush ();
    }
}
