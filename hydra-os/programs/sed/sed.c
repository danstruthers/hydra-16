/*
** sed.c - sed [-in] [-e script] [-f file] [script] [file ...]: the stream editor (Plan 9's and Unix's).  Each line of the
** files (none: fd 0) is taken in turn, the script's commands are done to it, and it's written (-n: only what a command
** writes).  -i: each file is changed itself, on its own (its lines counted from 1, $ its last): what would be written goes
** into a new file (sed.tmp, where it is), which takes its name, its marks and its place at the end, in one request: if the
** power goes, the file's the old one or the new, whole.  Nothing goes to fd 1.  The script is the first argument, unless it's given by -e
** (a piece of it: several are joined as lines) or by -f (a file of it); its commands are apart by new lines or ;s.
**   A command has an address or two before it, or none (every line): N, line N (the files' lines counted on); $, the
** last line; /re/, those that match (\cREc: with c for the /s); a,b from a line that a is to the next that b is.  A !
** after it: the other lines.  re: lib/regexp's, as grep's; an empty one is the last that was used.
**   s/re/text/flags     what matches replaced by text (& what matched, \1 to \9 its ( )s, \n a new line; \& a &): the
**                       first; flags g every one, a number that one (with g: and those after it), p write the line if
**                       there was one, i large and small letters the same.  Any character may be the /
**   y/abc/xyz/          each a made x, b y, c z
**   d, p, q, =          don't write the line (on to the next); write it now; write it and end; write its number
**   a text, i text      text written after the line; before it.  c text: instead of it (of a,b's lines, once)
**   n, N                on to the next line, this one written; the next line added to this, a new line between
**   D, P                up to its first new line: taken off (and the script again); written
**   h, H, g, G, x       the line kept aside; added to what is; what's kept back in its place; added; the two exchanged
**   { ... }, :label, b label, t label       several, for one address; a place; on to it (none: the script's end); the same if an
**                       s has replaced something since the line was read, or the last t.  # is a remark
** A line (or several, joined) is 2,047 characters at most: a longer one is taken in pieces.  Its status: none, or 1 if
** a file couldn't be read; "bad script"; "usage".
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <hydra.h>
#include "../../lib/regexp/regexp.h"

#define ROOM        2048        /* A line's: its characters, and the 0 after them.  The three lines and the script are in
                                ** a RAM bank of the task's own, a quarter of it each: there's no room beside the code */
#define CMDS_MAX    64          /* The script's commands */
#define DEPTH_MAX   8           /* Its { }s, one in another */
#define LATER_MAX   16          /* The texts waiting for the line's end (a) */

struct addr {
    unsigned char   type;       /* A_* */
    union {
        unsigned long   line;
        struct regexp*  re;     /* (NULL: the last used) */
    } u;
};
#define A_NONE      0
#define A_LINE      1
#define A_LAST      2
#define A_RE        3

struct cmd {
    unsigned char   c;          /* Its letter */
    unsigned char   not;        /* ! */
    unsigned char   in;         /* Between its two addresses' lines now */
    struct addr     a, b;
    char*           text;       /* a, i, c: the text; s: what replaces it; y: its table; :, b, t: the label */
    struct regexp*  re;         /* s's */
    unsigned char   all, print; /* s's g and p ... */
    unsigned        nth;        /*   and number */
    unsigned char   to;         /* b, t, {: the command it goes on at (past its }) */
};

static struct cmd cmds[CMDS_MAX + 1];
static unsigned char ncmds;
static unsigned char iflag, nflag, failed;

static char* script;            /* The script as it's read (ROOM bytes) */
static unsigned scriptlen;
static unsigned char given;     /* <> 0: there's been a -e or a -f */

static char* files_none[] = { "-", 0 };
static char** files;            /* The files still to come */
static FILE* in;
static const char* inname;

static char* line;              /* The line ... */
static char* made;              /*   the one s makes of it (then the other way round) ... */
static char* held;              /*   and what's kept aside */
static unsigned linelen, madelen, heldlen;
static unsigned long lineno;
static struct regexp* lastre;
static char* later[LATER_MAX];
static unsigned char nlater;

static void usage (void)
{
    fputs ("usage: sed [-in] [-e script] [-f file] [script] [file ...]\n", stderr);
    hy_exits ("usage");
}

/* "sed: a: b" on fd 2 (without printf, which the program would grow by a tenth for) */
static void say (const char* a, const char* b)
{
    fputs ("sed: ", stderr);
    fputs (a, stderr);
    fputs (": ", stderr);
    fputs (b, stderr);
    fputc ('\n', stderr);
}

/* The same about a file: why it can't be read */
static void cant (const char* name)
{
    say (name, _oserror ? _stroserror (_oserror) : strerror (errno));
    failed = 1;
}

/* The script's wrong: said, and the end */
static void bad (const char* what)
{
    say ("bad script", what);
    hy_exits ("bad script");
}

static void* need (unsigned n)
{
    void* p = malloc (n);

    if (p == 0) {
        fputs ("sed: out of memory\n", stderr);
        hy_exits ("out of memory");
    }
    return p;
}

/* ---- The script, read and compiled */

/* A piece of the script, n characters at s: a line (or several) more */
static void more (const char* s, unsigned n)
{
    given = 1;
    if (n > ROOM - 2 - scriptlen) {
        bad ("too long");
    }
    memcpy (script + scriptlen, s, n);
    scriptlen += n;
    script[scriptlen++] = '\n';
    script[scriptlen] = 0;
}

static void morefile (const char* name)
{
    static char buf[128];
    FILE* f = fopen (name, "r");
    unsigned n;

    if (f == 0) {
        cant (name);
        hy_exits ("bad script");
    }
    while ((n = fread (buf, 1, sizeof buf, f)) != 0) {
        more (buf, n);
        --scriptlen;                                    /* (Its new line: the next piece goes there) */
    }
    more ("", 0);
    fclose (f);
}

/* The text from *pp to the next d (a \d is a d; in an expression, not one inside [ ]), ended there; *pp past it */
static char* upto (char** pp, char d, unsigned char re)
{
    char* p = *pp;
    char* s = p;
    char* q = p;
    unsigned char set = 0;

    for (; *p != d || set; ++p) {
        if (*p == 0 || (*p == '\n' && re)) {
            bad ("an ending missing");
        }
        if (*p == '\\' && p[1]) {
            ++p;
            if (*p != d || set) {
                *q++ = '\\';
            }
        } else if (re && *p == '[' && !set) {
            set = 1;
            *q++ = *p++;
            if (*p == '^') {
                *q++ = *p++;
            }
            if (*p == 0) {
                --p;
                continue;
            }
        } else if (*p == ']') {
            set = 0;
        }
        *q++ = *p;
    }
    *q = 0;
    *pp = p + 1;
    return s;
}

/* An expression compiled (empty: NULL, the last used) */
static struct regexp* expr (const char* re, unsigned char fold, unsigned char subs)
{
    struct regexp* r;
    const char* w;

    if (*re == 0) {
        return 0;
    }
    r = need (sizeof (struct regexp));
    if ((w = re_comp (r, re, fold, subs)) != 0) {
        bad (w);
    }
    return r;
}

/* An address at *pp, if there's one */
static void address (char** pp, struct addr* a)
{
    char* p = *pp;
    char* re;
    char d;

    if (isdigit (*p)) {
        a->type = A_LINE;
        a->u.line = strtoul (p, &p, 10);
    } else if (*p == '$') {
        a->type = A_LAST;
        ++p;
    } else if (*p == '/' || (*p == '\\' && p[1])) {
        if (*p == '\\') {
            ++p;
        }
        d = *p++;
        re = upto (&p, d, 1);
        a->type = A_RE;
        a->u.re = expr (re, 0, 0);
    }
    *pp = p;
}

/* a's, i's and c's text at p, to the line's end: \ and a new line, and the text on the next line, is as good; a \ at a
** line's end: it goes on.  OUT: past it */
static char* text (char* p, struct cmd* c)
{
    char* q;

    while (*p == ' ' || *p == '\t') {
        ++p;
    }
    if (*p == '\\' && p[1] == '\n') {
        p += 2;
    }
    c->text = q = p;
    while (*p && *p != '\n') {
        if (*p == '\\' && p[1]) {
            ++p;
        }
        *q++ = *p++;
    }
    if (*p) {
        ++p;
    }
    *q = 0;
    return p;
}

/* y's table: the first list at p, up to d, and the second */
static char* table (char* p, struct cmd* c)
{
    char d = *p++;
    char* s = upto (&p, d, 0);
    char* t = upto (&p, d, 0);
    unsigned i = 0;

    c->text = need (256);
    do {
        c->text[i] = i;
    } while (++i != 256);
    while (*s && *t) {
        if (*s == '\\') {
            ++s;
            if (*s == 'n') {
                *s = '\n';
            }
        }
        if (*t == '\\') {
            ++t;
            if (*t == 'n') {
                *t = '\n';
            }
        }
        c->text[(unsigned char) *s++] = *t++;
    }
    if (*s || *t) {
        bad ("y's lists aren't of one length");
    }
    return p;
}

/* s's expression, text and flags, at p */
static char* subst (char* p, struct cmd* c)
{
    char d = *p++;
    char* re;
    char* q;
    unsigned char fold = 0, subs = 0;

    if (d == 0 || d == '\n' || d == '\\') {
        bad ("s has no expression");
    }
    re = upto (&p, d, 1);
    c->text = upto (&p, d, 0);
    for (;; ++p) {
        if (*p == 'g') {
            c->all = 1;
        } else if (*p == 'p') {
            c->print = 1;
        } else if (*p == 'i' || *p == 'I') {
            fold = 1;
        } else if (isdigit (*p)) {
            c->nth = (unsigned) strtoul (p, &p, 10);
            --p;
        } else {
            break;
        }
    }
    for (q = c->text; *q; ++q) {                        /* (Its ( )s wanted: if the text has one) */
        if (*q == '\\' && *++q >= '1' && *q <= '9') {
            subs = 1;
        }
    }
    c->re = expr (re, fold, subs);
    return p;
}

static void compile (void)
{
    static unsigned char open[DEPTH_MAX];
    unsigned char depth = 0, i, j;
    register struct cmd* c = cmds;
    char* p = script;
    char* q;
    char end;

    for (;;) {
        while (isspace (*p) || *p == ';') {
            ++p;
        }
        if (*p == 0) {
            break;
        }
        if (*p == '#') {
            while (*p != '\n') {
                ++p;
            }
            continue;
        }
        if (ncmds == CMDS_MAX) {
            bad ("too many commands");
        }
        address (&p, &c->a);
        if (*p == ',') {
            ++p;
            address (&p, &c->b);
            if (c->a.type == A_NONE || c->b.type == A_NONE) {
                bad ("an address missing");
            }
        }
        while (*p == ' ' || *p == '!') {
            if (*p++ == '!') {
                c->not = 1;
            }
        }
        c->c = *p++;
        switch (c->c) {
        case '{':
            if (depth == DEPTH_MAX) {
                bad ("too deep");
            }
            open[depth++] = ncmds;
            break;
        case '}':
            if (depth == 0 || c->a.type != A_NONE) {
                bad ("a } without its {");
            }
            cmds[open[--depth]].to = ncmds;
            break;
        case 'a':
        case 'i':
        case 'c':
            p = text (p, c);
            break;
        case 's':
            p = subst (p, c);
            break;
        case 'y':
            p = table (p, c);
            break;
        case ':':
        case 'b':
        case 't':
            while (*p == ' ') {
                ++p;
            }
            c->text = p;
            while (*p && *p != '\n' && *p != ';' && *p != '}') {
                ++p;
            }
            for (q = p; q > c->text && q[-1] == ' '; --q) {
            }
            end = *p;
            *q = 0;
            ++ncmds;
            ++c;
            if (end == '}') {                           /* (Its } is a command still) */
                if (depth == 0) {
                    bad ("a } without its {");
                }
                cmds[open[--depth]].to = ncmds;
                c->c = '}';
                ++ncmds;
                ++c;
            }
            if (end) {
                ++p;
            }
            continue;
        case 'd': case 'D': case 'g': case 'G': case 'h': case 'H': case 'n': case 'N': case 'p': case 'P': case 'q':
        case 'x': case '=':
            break;
        default:
            bad (c->c == '\n' || c->c == 0 ? "an address with no command" : "no such command");
        }
        ++ncmds;
        ++c;
        while (*p == ' ') {
            ++p;
        }
        if (*p && *p != '\n' && *p != ';' && *p != '}' && *p != '#' && c[-1].c != '{' && c[-1].c != '}' && !strchr ("aic", c[-1].c)) {
            bad ("something after a command");
        }
    }
    if (depth) {
        bad ("a { without its }");
    }
    for (i = 0; i < ncmds; ++i) {                       /* b's and t's labels */
        c = &cmds[i];
        if (c->c == 'b' || c->c == 't') {
            c->to = ncmds;
            if (*c->text) {
                for (j = 0; j < ncmds; ++j) {
                    if (cmds[j].c == ':' && strcmp (cmds[j].text, c->text) == 0) {
                        break;
                    }
                }
                if (j == ncmds) {
                    bad ("no such label");
                }
                c->to = j;
            }
        }
    }
}

/* ---- The lines */

/* The next file open, if the one there was has ended.  OUT: 0: no more */
static unsigned char input (void)
{
    int ch;

    for (;;) {
        if (in == 0) {
            if ((inname = *files) == 0) {
                return 0;
            }
            ++files;
            if (strcmp (inname, "-") == 0) {
                in = stdin;
            } else if ((in = fopen (inname, "r")) == 0) {
                cant (inname);
                continue;
            }
        }
        if ((ch = getc (in)) != EOF) {
            ungetc (ch, in);
            return 1;
        }
        if (ferror (in)) {
            cant (inname);
        }
        if (in != stdin) {
            fclose (in);
        }
        in = 0;
    }
}

/* The next line, at line + at (its new line taken off).  OUT: 0: there's none */
static unsigned char next (unsigned at)
{
    if (at >= ROOM - 2 || !input ()) {
        return 0;
    }
    if (fgets (line + at, ROOM - at, in) == 0) {
        return 0;
    }
    linelen = at + strlen (line + at);
    if (linelen > at && line[linelen - 1] == '\n') {
        line[--linelen] = 0;
    }
    ++lineno;
    return 1;
}

static void put (const char* s)
{
    fputs (s, stdout);
    putchar ('\n');
}

/* The texts that waited for the line's end */
static void flush (void)
{
    unsigned char i;

    for (i = 0; i < nlater; ++i) {
        put (later[i]);
    }
    nlater = 0;
}

static unsigned char matches (struct regexp* r, unsigned from)
{
    if (r == 0) {
        if ((r = lastre) == 0) {
            bad ("no expression before an empty one");
        }
    }
    lastre = r;
    return re_match (r, line, linelen, from);
}

static unsigned char at (struct addr* a)
{
    switch (a->type) {
    case A_LINE:
        return a->u.line == lineno;
    case A_LAST:
        return !input ();
    default:
        return matches (a->u.re, 0);
    }
}

/* Is the line one of c's? */
static unsigned char chosen (register struct cmd* c)
{
    unsigned char yes;

    if (c->a.type == A_NONE) {
        return !c->not;
    }
    if (c->b.type == A_NONE) {
        yes = at (&c->a);
    } else if (c->in) {
        yes = 1;
        if (c->b.type == A_LINE ? lineno >= c->b.u.line : at (&c->b)) {
            c->in = 0;
            if (c->b.type == A_LINE && lineno > c->b.u.line) {  /* (Lines taken by an n went past it) */
                yes = at (&c->a);
            }
        }
    } else {
        yes = at (&c->a);
        if (yes && (c->b.type != A_LINE || c->b.u.line > lineno)) {
            c->in = 1;
        }
    }
    return yes != c->not;
}

/* n characters at s added to the line being made */
static void add (const char* s, unsigned n)
{
    if (n > ROOM - 1 - madelen) {                       /* (Longer than a line is: cut) */
        n = ROOM - 1 - madelen;
    }
    memcpy (made + madelen, s, n);
    madelen += n;
}

/* s: OUT: <> 0 if it replaced anything */
static unsigned char replace (register struct cmd* c)
{
    unsigned from = 0, copied = 0, count = 0, a, b;
    unsigned char done = 0, i;
    const char* t;
    char* p;

    madelen = 0;
    while (from <= linelen && matches (c->re, from)) {
        a = re_from (0);
        b = re_to (0);
        if (a == b && a == copied && count) {           /* (None between two: ab with b* is -a-, not -a--) */
            if (a == linelen) {
                break;
            }
            from = a + 1;
            if (matches (c->re, from) == 0) {
                break;
            }
            a = re_from (0);
            b = re_to (0);
        }
        ++count;
        add (line + copied, a - copied);
        copied = a;
        if (count < c->nth) {
            add (line + a, b - a);
        } else {
            done = 1;
            for (t = c->text; *t; ++t) {
                if (*t == '&') {
                    add (line + a, b - a);
                } else if (*t != '\\') {
                    add (t, 1);
                } else if (*++t >= '1' && *t <= '9') {
                    i = *t - '0';
                    if (re_from (i) != RE_NONE && re_to (i) != RE_NONE) {
                        add (line + re_from (i), re_to (i) - re_from (i));
                    }
                } else {
                    add (*t == 'n' ? "\n" : t, 1);
                }
            }
        }
        copied = b;
        if (done && !c->all) {
            break;
        }
        from = b;
    }
    if (!done) {
        return 0;
    }
    add (line + copied, linelen - copied);
    made[madelen] = 0;
    p = line;
    line = made;
    made = p;
    linelen = madelen;
    return 1;
}

/* s added to buf (len characters in it), a new line between; its length back */
static unsigned join (char* buf, unsigned len, const char* s, unsigned n)
{
    if (len < ROOM - 1) {
        buf[len++] = '\n';
    }
    if (n > ROOM - 1 - len) {
        n = ROOM - 1 - len;
    }
    memcpy (buf + len, s, n);
    len += n;
    buf[len] = 0;
    return len;
}

/* The script done to each line */
static void edit (void)
{
    register struct cmd* c;
    unsigned char i, replaced = 0, again = 0;
    unsigned n;
    char* p;
    char number[11];

    while (again || next (0)) {
        if (!again) {
            replaced = 0;
        }
        again = 0;
        for (i = 0; i < ncmds; ++i) {
            c = &cmds[i];
            if (!chosen (c)) {
                if (c->c == '{') {
                    i = c->to;
                }
                continue;
            }
            switch (c->c) {
            case 's':
                if (replace (c)) {
                    replaced = 1;
                    if (c->print) {
                        put (line);
                    }
                }
                break;
            case 'y':
                for (p = line; *p; ++p) {
                    *p = c->text[(unsigned char) *p];
                }
                break;
            case 'c':
                if (!c->in || c->not) {                 /* (a,b's: once, at its last) */
                    put (c->text);
                }
                goto dropped;
            case 'd':
                goto dropped;
            case 'D':
                if ((p = strchr (line, '\n')) == 0) {
                    goto dropped;
                }
                linelen -= ++p - line;
                memmove (line, p, linelen + 1);
                again = 1;
                goto dropped;
            case 'p':
                put (line);
                break;
            case 'P':
                p = strchr (line, '\n');
                n = p ? p - line : linelen;
                fwrite (line, 1, n, stdout);
                putchar ('\n');
                break;
            case '=':
                put (ultoa (lineno, number, 10));
                break;
            case 'a':
                if (nlater < LATER_MAX) {
                    later[nlater++] = c->text;
                }
                break;
            case 'i':
                put (c->text);
                break;
            case 'q':
                if (!nflag) {
                    put (line);
                }
                flush ();
                return;
            case 'n':
                if (!input ()) {                        /* (None: as if the script had ended) */
                    i = ncmds;
                    break;
                }
                if (!nflag) {
                    put (line);
                }
                flush ();
                next (0);
                break;
            case 'N':
                if (!input ()) {
                    i = ncmds;
                    break;
                }
                flush ();
                n = linelen;
                line[n] = '\n';
                if (!next (n + 1)) {                    /* (No room for more: taken in pieces) */
                    line[n] = 0;
                }
                break;
            case 'h':
                memcpy (held, line, linelen + 1);
                heldlen = linelen;
                break;
            case 'H':
                heldlen = join (held, heldlen, line, linelen);
                break;
            case 'g':
                memcpy (line, held, heldlen + 1);
                linelen = heldlen;
                break;
            case 'G':
                linelen = join (line, linelen, held, heldlen);
                break;
            case 'x':
                p = line;
                line = held;
                held = p;
                n = linelen;
                linelen = heldlen;
                heldlen = n;
                break;
            case 't':
                if (!replaced) {
                    break;
                }
                replaced = 0;
                /* Fall through */
            case 'b':
                i = c->to;
                break;
            }
            if (i >= ncmds) {
                break;
            }
        }
        if (!nflag) {
            put (line);
        }
dropped:
        flush ();
        if (ferror (stdout)) {
            return;
        }
    }
}

static unsigned char rec[HY_SR_SIZE];   /* -i: the file's stat record */

/* STAT or WSTAT, of name, with rec.  0, or the error */
static unsigned char record (unsigned call, const char* name)
{
    static struct hy_regs r;

    r.r[0] = (unsigned) name;
    r.r[1] = (unsigned) rec;
    return hy_call (call, &r);
}

/* temp takes the place of the file that rec's of, in the same folder: that one goes only as this one has its name
   (WSTAT_REPLACE), so if the power goes, the name's is the one or the other, whole.  0, or the error */
static unsigned char become (const char* temp)
{
    rec[HY_SR_QTYPE] = HY_WSTAT_REPLACE;
    memset (rec + HY_SR_LENGTH, 0xFF, HY_SR_DEV - HY_SR_LENGTH);    /* (Its length, its time: temp's) */
    return record (HY_WSTAT, temp);
}

/* name's text made temp's, in the file itself.  0, or 1 (_oserror) */
static unsigned char over (const char* temp, const char* name, int z)
{
    int n = -1, to, from = open (temp, O_RDONLY | z);

    if (from < 0) {
        return 1;
    }
    if ((to = open (name, O_WRONLY | O_TRUNC)) >= 0) {
        while ((n = read (from, made, ROOM)) > 0 && write (to, made, n) == n) {
        }
        if (close (to)) {
            n = -1;
        }
    }
    close (from);
    return n != 0;
}

/* -i: a file changed itself */
static void inplace (char* name)
{
    static char* one[2];
    static char temp[HY_PATH_MAX + 1];
    char* p = strrchr (name, '/');
    unsigned n = p ? p + 1 - name : 0;
    unsigned char i;
    int z = 0;

    if (n + 8 > HY_PATH_MAX) {
        say (name, "name too long");
        failed = 1;
        return;
    }
    memcpy (temp, name, n);
    strcpy (temp + n, strcmp (name + n, "sed.tmp") ? "sed.tmp" : "sed.tm2");
    if (record (HY_STAT, name) == 0) {
        if (rec[HY_SR_QTYPE] & HY_QT_DIR) {
            say (name, "a directory");
            failed = 1;
            return;
        }
        if (rec[HY_SR_QTYPE] & HY_QT_COMPRESS) {        /* (Compressed: the new one too) */
            z = O_COMPRESS;
        }
    }
    if ((in = fopen (name, "r")) == 0) {                /* (Not there: nothing made) */
        cant (name);
        return;
    }
    inname = name;
    if (freopen (temp, z ? "wz" : "w", stdout) == 0) {
        cant (temp);
        fclose (in);
        in = 0;
        return;
    }
    one[0] = 0;
    files = one;
    lineno = 0;
    heldlen = 0;
    held[0] = 0;
    for (i = 0; i < ncmds; ++i) {
        cmds[i].in = 0;
    }
    i = failed;
    failed = 0;
    edit ();
    if (in) {                                           /* (A q: what's after it is left out) */
        fclose (in);
        in = 0;
    }
    if (fflush (stdout) || ferror (stdout)) {
        cant (temp);
    }
    if (close (fileno (stdout)) && !failed) {           /* (The last of it can fail as late as this) */
        cant (temp);
    }
    freopen ("#n/null", "w", stdout);                   /* (Open still, for the next file's freopen) */
    if (!failed && (_oserror = become (temp)) != 0) {
        if (_oserror != HY_E_EXIST) {
            cant (name);
        } else if (over (temp, name, z)) {              /* (A server that can't, or a union's file, in another folder than */
            cant (name);                                /*   temp) */
            i = 1;
            failed = 0;                                 /* (All there is of it: temp stays) */
        } else {
            remove (temp);
        }
    }
    if (failed) {                                       /* (The file as it was) */
        remove (temp);
    }
    failed |= i;
}

int main (int argc, char* argv[])
{
    const char* p;
    int i;
    char c;

    if ((i = hy_banks_alloc (1)) < 0) {
        need (0xFFFF);
    }
    hy_bank (i);                                        /* (The one it uses, from here on) */
    line = (char*) HY_BANK_WINDOW;
    made = line + ROOM;
    held = made + ROOM;
    script = held + ROOM;
    held[0] = 0;
    for (i = 1; i < argc && argv[i][0] == '-' && argv[i][1]; ++i) {
        if (strcmp (argv[i], "--") == 0) {
            ++i;
            break;
        }
        for (p = argv[i] + 1; *p; ++p) {
            if (*p == 'n') {
                nflag = 1;
            } else if (*p == 'i') {
                iflag = 1;
            } else if (*p == 'e' || *p == 'f') {
                c = *p;
                if (p[1] || ++i >= argc) {
                    usage ();
                }
                if (c == 'e') {
                    more (argv[i], strlen (argv[i]));
                } else {
                    morefile (argv[i]);
                }
                break;
            } else {
                usage ();
            }
        }
    }
    if (!given) {
        if (i >= argc) {
            usage ();
        }
        more (argv[i], strlen (argv[i]));
        ++i;
    }
    compile ();
    if (iflag) {
        if (i >= argc) {
            usage ();
        }
        for (; i < argc; ++i) {
            inplace (argv[i]);
        }
        return failed;
    }
    files = i < argc ? &argv[i] : files_none;
    edit ();
    if (fflush (stdout) || ferror (stdout)) {
        if (_oserror != HY_E_PIPE) {        /* (A pipe whose reader has gone, as head does: not said) */
            cant ("write error");
        }
        hy_exits ("write error");
    }
    return failed;
}
