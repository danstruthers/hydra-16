/*
** grep.c - grep [-chilnsv] [-e] pattern [file ...]: the lines that match a regular expression (Plan 9's grep).  The
** expression is Plan 9's regexp(6), less back references: a character matches itself, \c the character c (\. a
** dot), . any character, [abc] and [a-z] one of a set, [^abc] one not in it, ^ the line's start, $ its end; e* none
** or more of e, e+ one or more, e? none or one; e1e2 e1 then e2, e1|e2 either; (e) e.  Each file's lines (none:
** fd 0), with the file's name before each when there are several (-h: never).  -c: the count of the lines that
** match, not them; -l: the names of the files with one; -n: each line's number before it; -i: case ignored; -v:
** the lines that don't match; -s: no messages about files that can't be read; -e: the pattern next (one that
** starts with -).  Its status: none if a line matched, "no matches" if none did, 1 if a file couldn't be read;
** "bad expression"; "usage".  A line longer than 254 bytes is matched in pieces.  The expressions are lib/regexp's,
** as sed's are.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <hydra.h>
#include "../../lib/regexp/regexp.h"

#define LINE_SIZE   256         /* A line: 255 bytes at most (with its LF), and the 0 after it */

static struct regexp expr;
static unsigned char cflag, hflag, iflag, lflag, nflag, sflag, vflag;
static unsigned char matched, failed, named;

static void usage (void)
{
    fputs ("usage: grep [-chilnsv] [-e] pattern [file ...]\n", stderr);
    hy_exits ("usage");
}

static const char* why (void)
{
    return _oserror ? _stroserror (_oserror) : strerror (errno);
}

/* ---- The files */

static void grep (FILE* f, const char* name)
{
    static char line[LINE_SIZE];
    unsigned count = 0, lineno = 0;
    unsigned char len, whole = 1, end, m;

    while (fgets (line, sizeof line, f)) {
        if (whole) {
            ++lineno;
        }
        len = strlen (line);
        end = len && line[len - 1] == '\n';
        whole = end;                                    /* (Its next piece isn't a new line) */
        m = re_test (&expr, line, len - end) != vflag;
        if (!m) {
            continue;
        }
        matched = 1;
        ++count;
        if (lflag) {
            puts (name ? name : "(standard input)");
            return;
        }
        if (cflag) {
            continue;
        }
        if (named) {
            printf ("%s:", name);
        }
        if (nflag) {
            printf ("%u:", lineno);
        }
        fputs (line, stdout);
        if (!end && feof (f)) {
            putchar ('\n');
        }
    }
    if (ferror (f) && !sflag) {
        fprintf (stderr, "grep: %s: %s\n", name ? name : "read error", why ());
        failed = 1;
    }
    if (cflag) {
        if (named) {
            printf ("%s:", name);
        }
        printf ("%u\n", count);
    }
}

int main (int argc, char* argv[])
{
    const char* re = 0;
    const char* p;
    FILE* f;
    int i;

    for (i = 1; i < argc && argv[i][0] == '-' && argv[i][1] && !re; ++i) {
        if (strcmp (argv[i], "--") == 0) {
            ++i;
            break;
        }
        for (p = argv[i] + 1; *p; ++p) {
            switch (*p) {
            case 'c':   cflag = 1;  break;
            case 'h':   hflag = 1;  break;
            case 'i':   iflag = 1;  break;
            case 'l':   lflag = 1;  break;
            case 'n':   nflag = 1;  break;
            case 's':   sflag = 1;  break;
            case 'v':   vflag = 1;  break;
            case 'e':
                if (p[1] || i + 1 >= argc) {
                    usage ();
                }
                re = argv[++i];
                break;
            default:
                usage ();
            }
        }
    }
    if (re == 0) {
        if (i >= argc) {
            usage ();
        }
        re = argv[i++];
    }
    if ((p = re_comp (&expr, re, iflag, 0)) != 0) {
        fprintf (stderr, "grep: bad expression: %s\n", p);
        hy_exits ("bad expression");
    }
    named = argc - i > 1 && !hflag;
    if (i == argc) {
        grep (stdin, 0);
    }
    for (; i < argc; ++i) {
        if ((f = fopen (argv[i], "r")) == 0) {
            if (!sflag) {
                fprintf (stderr, "grep: %s: %s\n", argv[i], why ());
            }
            failed = 1;
            continue;
        }
        grep (f, argv[i]);
        fclose (f);
    }
    if (fflush (stdout) || ferror (stdout)) {
        if (_oserror != HY_E_PIPE) {        /* (A pipe whose reader has gone, as head does: not said) */
            fprintf (stderr, "grep: write error: %s\n", why ());
        }
        hy_exits ("write error");
    }
    if (failed) {
        return 1;
    }
    if (!matched) {
        hy_exits ("no matches");
    }
    return 0;
}
