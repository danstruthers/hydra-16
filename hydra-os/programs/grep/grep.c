/*
** grep.c - grep [-chilnrsv] [-e] pattern [file ...]: the lines that match a regular expression (Plan 9's grep).  The
** expression is Plan 9's regexp(6), less back references: a character matches itself, \c the character c (\. a
** dot), . any character, [abc] and [a-z] one of a set, [^abc] one not in it, ^ the line's start, $ its end; e* none
** or more of e, e+ one or more, e? none or one; e1e2 e1 then e2, e1|e2 either; (e) e.  Each file's lines (none:
** fd 0), with the file's name before each when there are several (-h: never).  -c: the count of the lines that
** match, not them; -l: the names of the files with one; -n: each line's number before it; -i: case ignored; -v:
** the lines that don't match; -s: no messages about files that can't be read; -e: the pattern next (one that
** starts with -).  Its status: none if a line matched, "no matches" if none did, 1 if a file couldn't be read;
** "bad expression"; "usage".  -r: a directory's files, and those in the directories in it (none named: the current
** one), but not another disk's mounted or bound there; without it a directory is said not to be a file.  A file that isn't
** text, with a match in it, is named, its lines not shown.  A line longer than 254 bytes is matched in pieces.  The expressions are lib/regexp's,
** as sed's are.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <hydra.h>
#include "../../lib/regexp/regexp.h"

#define LINE_SIZE   256         /* A line: 255 bytes at most (with its LF), and the 0 after it */
#define DEPTH_MAX   12          /* -r: directories in one another (one open for each) */

static struct regexp expr;
static unsigned char cflag, hflag, iflag, lflag, nflag, rflag, sflag, vflag;
static unsigned char matched, failed, named;

static void usage (void)
{
    fputs ("usage: grep [-chilnrsv] [-e] pattern [file ...]\n", stderr);
    hy_exits ("usage");
}

static const char* why (void)
{
    return _oserror ? _stroserror (_oserror) : strerror (errno);
}

static void say (const char* name, const char* what)
{
    if (!sflag) {
        fflush (stdout);
        fprintf (stderr, "grep: %s: %s\n", name, what);
    }
}

/* ---- The files */

/* Is this line not text: has it a control character a text hasn't? */
static unsigned char binary (register const char* s)
{
    register unsigned char c;

    while ((c = *s) != 0) {
        if (c < ' ' && (c < 8 || c > 13) && c != 27) {
            return 1;
        }
        ++s;
    }
    return 0;
}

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
        if (binary (line)) {
            printf ("%s: not text, but it matches\n", name ? name : "(standard input)");
            return;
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
    if (ferror (f)) {
        say (name ? name : "read error", why ());
        failed = 1;
    }
    if (cflag) {
        if (named) {
            printf ("%s:", name);
        }
        printf ("%u\n", count);
    }
}

static void onefile (const char* name)
{
    FILE* f = fopen (name, "r");

    if (f == 0) {
        say (name, why ());
        failed = 1;
        return;
    }
    grep (f, name);
    fclose (f);
}

static char path[HY_PATH_MAX + 1];
static struct stat st;
static dev_t disk;                                      /* The tree's: its device and instance */

/* -r: the files in the directory path (empty: the current one), and in those in it */
static void tree (unsigned char depth)
{
    unsigned char len = strlen (path), n;
    DIR* dir;
    struct dirent* e;

    if (depth == DEPTH_MAX) {
        say (path, "too deep");
        failed = 1;
        return;
    }
    if ((dir = opendir (len ? path : ".")) == 0) {
        say (path, why ());
        failed = 1;
        return;
    }
    while ((e = readdir (dir)) != 0) {
        n = len;
        if (n + strlen (e->d_name) + 1 > HY_PATH_MAX) {
            say (e->d_name, "name too long");
            failed = 1;
            continue;
        }
        if (n && path[n - 1] != '/') {
            path[n++] = '/';
        }
        strcpy (path + n, e->d_name);
        if (stat (path, &st) != 0) {
            say (path, why ());
            failed = 1;
        } else if (st.st_dev != disk) {                 /* (A device's files aren't text to look in: nothing said) */
            if (S_ISDIR (st.st_mode)) {
                say (path, "another disk: not looked in");
            }
        } else if (S_ISDIR (st.st_mode)) {
            tree (depth + 1);
        } else {
            onefile (path);
        }
        path[len] = 0;
    }
    closedir (dir);
}

int main (int argc, char* argv[])
{
    const char* re = 0;
    const char* p;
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
            case 'r':   rflag = 1;  break;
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
    named = (argc - i > 1 || rflag) && !hflag;
    if (i == argc) {
        if (rflag) {
            stat (".", &st);
            disk = st.st_dev;
            tree (0);
        } else {
            grep (stdin, 0);
        }
    }
    for (; i < argc; ++i) {
        if (stat (argv[i], &st) != 0 || !S_ISDIR (st.st_mode)) {
            onefile (argv[i]);
        } else if (rflag) {
            disk = st.st_dev;
            strcpy (path, argv[i]);
            tree (0);
        } else {
            say (argv[i], "a directory (-r: what's in it)");
        }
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
