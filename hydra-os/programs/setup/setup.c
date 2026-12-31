/*
** setup.c - setup: a menu of the Hydra's settings: the clock, the shell, the text's size, the colours, the font, the
** screen's output, the volume, the serial port's speed and the bar.  Up and Down (or j, k) choose one, Left and Right (or
** h, l) change it, at once; Enter: the time typed, or what's to be tried first (below).  S keeps them, and ends; q: they're
** put back as they were (but the clock), and it ends.  setup NAME VALUE: one changed, and kept; setup -l: all of them.
**   They're kept in /sd/0/lib/settings, a script init runs with rc at each boot (docs/design/plans/SETUP.md): a line each
** that isn't as the system starts.  Its other lines are left as they are.  The shell's is /sd/0/lib/shell.  A file is
** written as NAME.new, which then takes its place.  With no card nothing's kept (the shell's in /sram/lib, till the reset).
**   The serial speed and the screen's output can leave its own console with nothing to be read: the menu tries them, asks,
** and without a y in TRY seconds the old one comes back.
**   What there isn't (a Vera X) isn't shown.  Its status: none, or 1 if something couldn't be done; "usage".
*/

#include <conio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <hydra.h>

enum { CLOCK, SHELL, SIZE, COLOURS, FONT, OUTPUT, VOLUME, SPEED, BAR, SETTINGS };

#define VALUE       56          /* A value's text, and its 0 */
#define TEXT        4096        /* The settings file, at most */
#define TRY         30          /* Seconds */
#define POLL        (HY_TICK_HZ / 20)

#define CARD        "/sd/0"
#define FILE_       "/sd/0/lib/settings"
#define PCFONT      "/rom/lib/font/cp437"
#define OWNFONT     "/rom/lib/font/iso8859-15"

/* A setting's values (each a value, then what the menu calls it, 0: the same): the first as the system starts */
static const char* const shells[] = { "forth", "HyForth", "basic", "HyBASIC", "hylang", 0, "rc", 0, 0 };
static const char* const sizes[] = { "80x60", "80 x 60", "80x30", "80 x 30", "40x30", "40 x 30", 0 };
static const char* const colours[] = {
    "000A000A0A5000AA0A0AAAAA555F555F5FF555FF5F5FFFFF", "Grey on black",
    "0100700B00A00500800C03E30604A45F58F83935C59F9CFC", "Green",
    "100730A60B80520840C80FA0640B63FB3FD5963C84FD8FEB", "Amber",
    "FFFB0007085000C808077222999D00090A6022FA0A099000", "Black on white",
    "006E555D5DB566FD6D5DDDDF88CF888F8FF899FF8F8FFFFF", "Blue",
    0
};
static const char* const tints[] = { "grey", "green", "amber", "white", "blue", 0 };    /* (The command line's: colours') */
static const char* const fonts[] = { "latin", "Latin", "pc", "The PC's", 0 };
static const char* const outputs[] = { "vga", "VGA", "ntsc", "NTSC", "rgb", "RGB", 0 };
static const char* const speeds[] = {
    "9600", 0, "19200", 0, "115200", 0, "300", 0, "600", 0, "1200", 0, "2400", 0, "4800", 0, 0
};
static const char* const bars[] = { "top", "Top", "bottom", "Bottom", "off", "Off", 0 };

static const struct setting {
    const char*         name;
    const char*         label;
    const char*         file;   /* Where it's written, after word (0: its own way) */
    const char*         word;
    const char* const*  values; /* (0: any) */
} settings[SETTINGS] = {
    { "time",    "Date and time", 0, 0, 0 },
    { "shell",   "Shell",         0, 0, shells },
    { "size",    "Text size",     "#v/ctl", "mode ", sizes },
    { "colours", "Colours",       "#v/ctl", "colours ", colours },
    { "font",    "Font",          "#v/font", "", fonts },
    { "output",  "Screen output", "#v/ctl", "output ", outputs },
    { "volume",  "Volume",        "#a/sndctl", "volume ", 0 },
    { "speed",   "Serial speed",  "#c/serctl", "b", speeds },
    { "bar",     "Bar",           "#c/wctl", "bar ", bars },
};

static char now[SETTINGS][VALUE];       /* Each one's value ("": there isn't one) ... */
static char was[SETTINGS][VALUE];       /*   and as it was */
static unsigned char oldfont[2048];     /* The font as it was */
static char text[TEXT + 1];             /* The settings file ... */
static unsigned len;                    /*   its length ... */
static unsigned char toolong;           /*   <> 0: it's longer than that, so it isn't written */
static char line[128];
static unsigned char code, menu;
static char said[64];                   /* The menu's: what went wrong */

static void fail (const char* what)
{
    const char* why = _oserror ? _stroserror (_oserror) : strerror (errno);

    code = 1;
    if (menu) {
        sprintf (said, "%.24s: %.32s", what, why);
    } else {
        fprintf (stderr, "setup: %s: %s\n", what, why);
    }
}

/* The file name's bytes to p, n at most.  OUT: how many, or -1 */
static int get (const char* name, void* p, unsigned n)
{
    int fd = open (name, O_RDONLY), got;
    unsigned all = 0;

    if (fd < 0) {
        return -1;
    }
    while (all < n && (got = read (fd, (char*) p + all, n - all)) > 0) {
        all += got;
    }
    close (fd);
    return got < 0 ? -1 : (int) all;
}

/* n bytes at p written to a device's file.  OUT: 0: they can't be */
static unsigned char put (const char* name, const void* p, unsigned n)
{
    int fd = open (name, O_WRONLY);
    unsigned char ok;

    if (fd < 0) {
        return 0;
    }
    ok = write (fd, p, n) == (int) n;
    close (fd);
    return ok;
}

/* ---- What they are */

/* The value after word in a device's state (a line's start) to v */
static void state (const char* file, const char* word, char* v)
{
    static char b[160];
    unsigned char n = strlen (word), i;
    int got = get (file, b, sizeof b - 1);
    char* p;

    if (got <= 0) {
        return;
    }
    b[got] = 0;
    for (p = b; p; p = strchr (p, '\n')) {
        if (*p == '\n') {
            ++p;
        }
        if (strncmp (p, word, n) == 0) {
            for (p += n, i = 0; *p >= ' ' && i < VALUE - 1; ) {
                v[i++] = *p++;
            }
            v[i] = 0;
            return;
        }
    }
}

/* Is the line at p setting i's, in the settings file?  Its value: to v */
static unsigned char known (const char* p, unsigned char i, char* v)
{
    const struct setting* s = &settings[i];
    const char* const* t;
    const char* end = strchr (p, '\n');
    const char* at;
    unsigned char n;

    if (s->file == 0 || end == 0 || end - p >= (int) sizeof line) {
        return 0;
    }
    memcpy (line, p, end - p);
    line[end - p] = 0;
    if (i == FONT) {
        strcpy (v, "pc");
        return strncmp (line, "cat ", 4) == 0 && strstr (line, "/cp437 ") && strstr (line, "'#v/font'");
    }
    n = strlen (s->word);
    if (strncmp (line, "echo ", 5) || strncmp (line + 5, s->word, n)) {
        return 0;
    }
    at = strrchr (line, '#');                           /* '#v/ctl', its file; the bar's, either console's */
    if (at == 0 || strncmp (at + 2, s->file + 2, strlen (s->file) - 2) || strcmp (at + strlen (s->file), "'") ||
        (i != BAR && at[1] != s->file[1])) {
        return 0;
    }
    if ((at = strstr (line, " >")) == 0 || (n = at - (line + 5 + n)) >= VALUE || n == 0) {
        return 0;
    }
    memcpy (v, line + 5 + strlen (s->word), n);
    v[n] = 0;
    if (i == VOLUME || i == SPEED) {
        return isdigit (*v);
    }
    if (i == BAR) {
        for (t = bars; *t; t += 2) {
            if (strcmp (*t, v) == 0) {
                return 1;
            }
        }
        return 0;
    }
    return 1;
}

static void load (void)
{
    int n = get (FILE_, text, TEXT);

    if (n < 0) {
        n = get (FILE_ ".new", text, TEXT);             /* (Cut off as it was written: init runs that too) */
    }
    len = n < 0 ? 0 : n;
    toolong = len == TEXT;
    if (len && !toolong && text[len - 1] != '\n') {
        text[len++] = '\n';
    }
    text[len] = 0;
}

/* All of them, as they are */
static void look (void)
{
    static unsigned char b[512];
    static char v[VALUE];
    int n;
    unsigned char i;
    char* p;

    state ("/dev/time", "", now[CLOCK]);
    n = get ("/lib/shell", b, 80);
    strcpy (now[SHELL], n < 0 ? "rc" : "");
    if (n > 0) {
        b[n] = 0;
        b[strcspn ((char*) b, " \r\n")] = 0;
        p = strrchr ((char*) b, '/');
        strncpy (now[SHELL], p ? p + 1 : (char*) b, 20);
    }
    state ("#v/ctl", "mode ", now[SIZE]);
    if (now[SIZE][0]) {
        state ("#v/ctl", "output ", now[OUTPUT]);
        if (get ("#v/pal", b, 32) == 32) {
            for (i = 0; i < 16; ++i) {
                sprintf (now[COLOURS] + i * 3, "%X%02X", b[i * 2 + 1] & 15, b[i * 2]);
            }
        }
        if (get ("#v/font", oldfont, sizeof oldfont) == sizeof oldfont) {
            strcpy (now[FONT], "other");
            for (i = 0; i < 2; ++i) {
                if (get (i ? PCFONT : OWNFONT, text, 2048) == 2048 && memcmp (text, oldfont, 2048) == 0) {
                    strcpy (now[FONT], fonts[i * 2]);
                }
            }
        }
    }
    state ("#a/sndctl", "volume ", now[VOLUME]);
    state ("#c/serctl", "b", now[SPEED]);
    load ();
    strcpy (now[BAR], "top");                           /* (The console doesn't say: as it's kept) */
    for (p = text; p && *p; p = strchr (p, '\n') + 1) {
        if (known (p, BAR, v)) {
            strcpy (now[BAR], v);
        }
    }
    memcpy (was, now, sizeof was);
}

/* Value v of setting i, for people */
static const char* shown (unsigned char i, const char* v)
{
    const char* const* t = settings[i].values;

    if (t) {
        for (; *t; t += 2) {
            if (strcmp (*t, v) == 0) {
                return t[1] ? t[1] : *t;
            }
        }
        if (i == COLOURS) {
            return "Your own";
        }
    }
    return v;
}

/* ---- Changed */

/* The clock set: a date, a time or both (what's not given as it is, but the seconds: 0).  OUT: 0: it can't be */
static unsigned char settime (const char* s)
{
    static char t[VALUE];
    unsigned char n, at;

    state ("/dev/time", "", t);
    errno = EINVAL;
    _oserror = 0;
    if (strlen (t) != 19) {
        return 0;
    }
    while (*s) {
        while (*s == ' ') {
            ++s;
        }
        n = strcspn (s, " ");
        if (n == 0) {
            break;
        }
        at = n == 10 && s[4] == '-' ? 0 : (n == 5 || n == 8) && s[2] == ':' ? 11 : 99;
        if (at == 99) {
            return 0;
        }
        memcpy (t + at, s, n);
        if (n == 5) {
            strcpy (t + 16, ":00");
        }
        s += n;
    }
    return put ("/dev/time", t, 19);
}

/* Setting i made v.  OUT: 0: it can't be */
static unsigned char set (unsigned char i, const char* v)
{
    const struct setting* s = &settings[i];
    unsigned char ok = 1;

    fflush (stdout);
    if (i == CLOCK) {
        if (!settime (v)) {
            return 0;
        }
        state ("/dev/time", "", now[CLOCK]);
        return 1;
    }
    if (i == FONT) {
        if (strcmp (v, "other") == 0) {
            ok = put (s->file, oldfont, sizeof oldfont);
        } else {
            ok = get (strcmp (v, "pc") ? OWNFONT : PCFONT, text, 2048) == 2048 && put (s->file, text, 2048);
            load ();
        }
    } else if (s->file) {
        strcpy (line, s->word);
        strcat (line, v);
        if (i == BAR) {                                 /* (The screen's console, if there is one, too) */
            put ("#k/wctl", line, strlen (line));
        }
        ok = put (s->file, line, strlen (line));
        if (i == VOLUME && ok) {
            put ("#a/bell", line, 1);
        }
    }
    if (ok) {
        strcpy (now[i], v);
    }
    return ok;
}

/* ---- Kept */

/* n bytes at p the file name's (none: it's removed): written as name.new, which takes its place */
static unsigned char replace (const char* name, const char* p, unsigned n)
{
    static char new[32];
    int fd;
    unsigned char ok;

    if (n) {
        strcpy (new, name);
        strcat (new, ".new");
        if ((fd = open (new, O_WRONLY | O_CREAT | O_TRUNC)) < 0) {
            fail (new);
            return 0;
        }
        ok = write (fd, p, n) == (int) n;
        if (close (fd) != 0 || !ok) {
            fail (new);
            remove (new);
            return 0;
        }
    }
    if (remove (name) != 0 && errno != ENOENT) {
        fail (name);
        return 0;
    }
    if (n && rename (new, name) != 0) {
        fail (new);
        return 0;
    }
    return 1;
}

static void add (const char* s)
{
    unsigned n = strlen (s);

    if (len + n > TEXT) {
        toolong = 1;
        return;
    }
    memcpy (text + len, s, n + 1);
    len += n;
}

/* Settings first to last kept, as they are now */
static void keep (unsigned char first, unsigned char last)
{
    static const char header[] = "# The Hydra's settings: setup writes this, and init runs it at each boot.\n";
    static char v[VALUE];
    const struct setting* s;
    struct stat st;
    unsigned char i, k, card = stat (CARD, &st) == 0;
    char* p;
    char* q;

    if (first <= SHELL && last >= SHELL && strcmp (now[SHELL], was[SHELL])) {
        if (card) {
            mkdir (CARD "/lib", 0777);
        }
        sprintf (line, "/bin/%s -l\n", now[SHELL]);
        replace (card ? CARD "/lib/shell" : "/sram/lib/shell", line, strlen (line));
    }
    if (last <= SHELL || !card) {
        return;
    }
    mkdir (CARD "/lib", 0777);
    load ();
    for (i = first; i <= last && !toolong; ++i) {
        s = &settings[i];
        if (s->file == 0 || now[i][0] == 0 || strcmp (now[i], "other") == 0) {
            continue;
        }
        for (p = text; *p; ) {                          /* Its line, out */
            q = strchr (p, '\n') + 1;
            if (known (p, i, v)) {
                memmove (p, q, text + len + 1 - q);
                len -= q - p;
            } else {
                p = q;
            }
        }
        if (strcmp (now[i], s->values ? s->values[0] : "100") == 0) {
            continue;                                   /* (As the system starts) */
        }
        if (len == 0) {
            add (header);
        }
        if (i == FONT) {
            add ("cat " PCFONT " >[2]/dev/null >'#v/font'\n");
            continue;
        }
        for (k = i == BAR ? 0 : 1; k < 2; ++k) {
            sprintf (line, "echo %s%s >[2]/dev/null >'%s'\n", s->word, now[i], k ? s->file : "#k/wctl");
            add (line);
        }
    }
    if (toolong) {
        errno = ENOSPC;
        _oserror = 0;
        fail (FILE_);
        return;
    }
    if (strcmp (text, header) == 0) {
        len = 0;
    }
    replace (FILE_, text, len);
}

/* ---- The menu */

static unsigned char here[SETTINGS], count, at;         /* The settings there are, and the one chosen */
static unsigned char try;                               /* The chosen one's value isn't made yet: Enter tries it */
static char next[VALUE];                                /*   the value */
static unsigned char card, onscreen;

/* Would setting i's change leave this console with nothing to be read, if it went wrong? */
static unsigned char risky (unsigned char i)
{
    return onscreen ? i == OUTPUT : i == SPEED;
}

/* The row of the n-th setting */
static void row (unsigned char n)
{
    unsigned char i = here[n];

    printf ("\033[%u;1H %c %-15s ", n + 3, n == at ? '>' : ' ', settings[i].label);
    if (n == at && try) {
        printf ("%.13s?  Enter: try", shown (i, next));
    } else {
        printf ("%.20s", shown (i, now[i]));
    }
    fputs ("\033[K", stdout);
}

static void draw (void)
{
    unsigned char n;

    fputs ("\033[?25l\033[H\033[2J Hydra setup", stdout);
    for (n = 0; n < count; ++n) {
        row (n);
    }
    printf ("\033[%u;1H Up, Down: choose   Left, Right: change\n Enter: type the time\n S: %s   Q: put them back\n %s",
            count + 4, card ? "keep, and leave" : "leave (no card: not kept)", said);
    said[0] = 0;
    fflush (stdout);
}

/* A key: meanwhile the clock's row goes on */
static unsigned char key (void)
{
    static char t[VALUE];
    unsigned char n = 0;

    while (!kbhit ()) {
        hy_sleep_ticks (POLL);
        if (++n == 10) {
            n = 0;
            strcpy (t, now[CLOCK]);
            state ("/dev/time", "", now[CLOCK]);
            if (strcmp (t, now[CLOCK])) {
                row (0);
                fflush (stdout);
            }
        }
    }
    return cgetc ();
}

/* The value a step on (or back) from the chosen one's: to next */
static void step (unsigned char i, signed char by)
{
    const char* const* t = settings[i].values;
    const char* v = try ? next : now[i];
    int n;
    unsigned char k, all;

    if (i == VOLUME) {
        n = atoi (v);
        n = by > 0 ? n / 10 * 10 + 10 : (n + 9) / 10 * 10 - 10;
        sprintf (next, "%d", n < 0 ? 0 : n > 200 ? 200 : n);
        return;
    }
    for (all = 0; t[all]; all += 2) {
    }
    for (k = 0; k < all && strcmp (t[k], v); k += 2) {
    }
    k = k == all ? 0 : by > 0 ? k + 2 : k ? k - 2 : all - 2;
    strcpy (next, t[k == all ? 0 : k]);
}

static void message (const char* s)
{
    printf ("\033[%u;1H\033[J %s", count + 4, s);
    fflush (stdout);
}

/* The chosen setting's new value tried: it stays with a y, or the old one's back */
static void attempt (unsigned char i)
{
    static char old[VALUE];
    unsigned char n, c = 0;

    strcpy (old, now[i]);
    if (i == SPEED) {
        printf ("\033[%u;1H\033[J The port goes to %s now.  Set your\n terminal to it, and press Y there.\n"
                " No Y in %u seconds: %s again.", count + 4, next, TRY, old);
        fflush (stdout);
        sleep (2);
    }
    if (!set (i, next)) {
        fail (settings[i].label);
        return;
    }
    for (n = 0; n < TRY; ++n) {
        if (n % 5 == 0) {
            draw ();
            message ("Can you read this?  Press Y.");
        }
        sleep (1);
        while (kbhit ()) {
            c = cgetc ();
            if (c == 'y' || c == 'Y') {
                return;
            }
        }
    }
    set (i, old);
}

/* The time typed */
static void clock_ (void)
{
    static char s[24];
    unsigned char n = 0, c;

    message ("2026-12-30 15:04, or one of the two:\033[?25h\n ");
    for (;;) {
        fflush (stdout);
        c = cgetc ();
        if (c == '\n') {
            break;
        }
        if (c == CH_ESC) {
            return;
        }
        if ((c == 8 || c == 127) && n) {
            --n;
            fputs ("\b \b", stdout);
        } else if (c >= ' ' && c < 127 && n < sizeof s - 1) {
            s[n++] = c;
            putchar (c);
        }
    }
    s[n] = 0;
    if (n && !set (CLOCK, s)) {
        strcpy (said, "That isn't a date or a time");
    }
}

static void themenu (void)
{
    unsigned char c, i;
    struct stat st;
    const char* con = getenv ("console");

    menu = 1;
    onscreen = con && con[1] == 'k';
    card = stat (CARD, &st) == 0;
    for (i = 0; i < SETTINGS; ++i) {
        if (now[i][0]) {
            here[count++] = i;
        }
    }
    draw ();
    for (;;) {
        c = key ();
        i = here[at];
        switch (c) {
            case CH_CURS_UP:
            case 'k':
            case CH_CURS_DOWN:
            case 'j':
                try = 0;
                at = c == CH_CURS_DOWN || c == 'j' ? (at + 1) % count : (at ? at : count) - 1;
                row (at ? at - 1 : count - 1);
                row (at);
                row ((at + 1) % count);
                fflush (stdout);
                continue;
            case CH_CURS_LEFT:
            case 'h':
            case CH_CURS_RIGHT:
            case 'l':
                if (i == CLOCK) {
                    break;
                }
                step (i, c == CH_CURS_LEFT || c == 'h' ? -1 : 1);
                if (risky (i)) {
                    try = strcmp (next, now[i]) != 0;
                    row (at);
                    fflush (stdout);
                    continue;
                }
                if (!set (i, next)) {
                    fail (settings[i].label);
                } else if (i == VOLUME || i == SHELL || i == SPEED) {
                    row (at);
                    fflush (stdout);
                    continue;
                }
                break;
            case '\n':
                if (try) {
                    try = 0;
                    attempt (i);
                } else if (i == CLOCK) {
                    clock_ ();
                }
                break;
            case 's':
            case 'S':
                keep (0, SETTINGS - 1);
                if (said[0]) {
                    break;
                }
                goto done;
            case 'q':
            case 'Q':
            case 3:
                for (i = SIZE; i < SETTINGS; ++i) {
                    if (strcmp (now[i], was[i])) {
                        set (i, was[i]);
                    }
                }
                goto done;
            case CH_RESIZE:
                break;
            default:
                continue;
        }
        draw ();
    }
done:
    printf ("\033[?25h\033[H\033[2J");
}

/* ---- The command line */

static void usage (void)
{
    unsigned char i;

    fputs ("usage: setup [-l | NAME VALUE]\n  NAME:", stderr);
    for (i = 0; i < SETTINGS; ++i) {
        fprintf (stderr, " %s", settings[i].name);
    }
    fputc ('\n', stderr);
    hy_exits ("usage");
}

/* One setting changed, and kept: its value's words at a */
static void one (const char* name, char** a)
{
    static char v[VALUE];
    const char* const* t;
    unsigned char i, k;
    struct stat st;

    for (i = 0; strcmp (settings[i].name, name); ) {
        if (++i == SETTINGS) {
            usage ();
        }
    }
    for (; *a; ++a) {
        if (strlen (v) + strlen (*a) + 2 > VALUE) {
            usage ();
        }
        if (*v) {
            strcat (v, " ");
        }
        strcat (v, *a);
    }
    if (now[i][0] == 0) {
        fprintf (stderr, "setup: %s: there isn't one here\n", name);
        code = 1;
        return;
    }
    if ((t = settings[i].values) != 0) {
        for (k = 0; t[k * 2] && strcmp (i == COLOURS ? tints[k] : t[k * 2], v); ++k) {
        }
        if (t[k * 2] == 0) {
            fprintf (stderr, "setup: %s: not a value: %s\n  one of:", name, v);
            for (k = 0; t[k * 2]; ++k) {
                fprintf (stderr, " %s", i == COLOURS ? tints[k] : t[k * 2]);
            }
            fputc ('\n', stderr);
            code = 1;
            return;
        }
        strcpy (v, t[k * 2]);
    }
    if (i == VOLUME && (strlen (v) > 3 || v[strspn (v, "0123456789")] || atoi (v) > 200)) {
        fputs ("setup: volume: 0 to 200\n", stderr);
        code = 1;
        return;
    }
    if (!set (i, v)) {
        if (i == CLOCK) {
            fputs ("setup: time: not a date or a time: 2026-12-30 15:04\n", stderr);
            code = 1;
        } else {
            fail (name);
        }
        return;
    }
    if (i == CLOCK) {
        return;
    }
    if (stat (CARD, &st) != 0) {
        fputs ("setup: no card: not kept\n", stderr);
        code = 1;
    }
    keep (i, i);
}

int main (int argc, char* argv[])
{
    unsigned char i, k;

    if (argc == 2 && strcmp (argv[1], "-l") || argc > 2 && argv[1][0] == '-' || argc == 1 && !isatty (1)) {
        usage ();
    }
    look ();
    if (argc == 1) {
        themenu ();
    } else if (argc > 2) {
        one (argv[1], argv + 2);
    } else {
        for (i = 0; i < SETTINGS; ++i) {
            if (now[i][0]) {
                for (k = 0; i == COLOURS && colours[k * 2] && strcmp (colours[k * 2], now[i]); ++k) {
                }
                printf ("%s %s\n", settings[i].name, i == COLOURS && tints[k] ? tints[k] : now[i]);
            }
        }
    }
    return code;
}
