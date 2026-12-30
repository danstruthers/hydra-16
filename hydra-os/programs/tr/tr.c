/*
** tr.c - tr [-cds] set1 [set2]: fd 0's characters to fd 1, each that's in set1 made the one at the same place in set2 (set2
** the shorter: its last from there on).  -d: those in set1 left out; -s: a run of the same character of the last set given
** made one (after the rest is done); -c: set1 is all the characters that aren't in it.
**   A set is characters: a-z those from a to z; \n a new line, \t a tab, \r, \\ a \, \- a -, \NNN the character whose octal
** number it is; [:upper:], [:lower:], [:alpha:], [:digit:], [:alnum:], [:space:], [:punct:] those of a kind.
*/

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <unistd.h>
#include <hydra.h>

#define SET_MAX     256
#define BLOCK       512

static unsigned char set1[SET_MAX], set2[SET_MAX];
static unsigned char to[256], drop[256], squeeze[256];

static void usage (void)
{
    fputs ("usage: tr [-cds] set1 [set2]\n", stderr);
    hy_exits ("usage");
}

static void bad (const char* why)
{
    fprintf (stderr, "tr: %s\n", why);
    hy_exits ("bad set");
}

/* Is c of the kind whose name's first two letters are k? */
static unsigned char kind (const char* k, int c)
{
    if (c > 127) {
        return 0;
    }
    if (memcmp (k, "up", 2) == 0) {
        return isupper (c) != 0;
    }
    if (memcmp (k, "lo", 2) == 0) {
        return islower (c) != 0;
    }
    if (memcmp (k, "di", 2) == 0) {
        return isdigit (c) != 0;
    }
    if (memcmp (k, "sp", 2) == 0) {
        return isspace (c) != 0;
    }
    if (memcmp (k, "pu", 2) == 0) {
        return ispunct (c) != 0;
    }
    return k[2] == 'p' ? isalpha (c) != 0 : isalnum (c) != 0;
}

static const char* p;                                   /* The set being read */

/* Its next character, a \ and what's after it one */
static unsigned char one (void)
{
    unsigned char c = *p++, n;

    if (c != '\\' || *p == 0) {
        return c;
    }
    c = *p++;
    if (c >= '0' && c <= '7') {
        c -= '0';
        for (n = 0; n < 2 && *p >= '0' && *p <= '7'; ++n) {
            c = c * 8 + *p++ - '0';
        }
        return c;
    }
    return c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c;
}

/* The set s: its characters at set.  OUT: how many */
static unsigned take (const char* s, unsigned char* set)
{
    static const char* const kinds[] = { "upper", "lower", "alpha", "digit", "alnum", "space", "punct" };
    unsigned n = 0, c, last;
    unsigned char i, len;

    for (p = s; *p; ) {
        if (p[0] == '[' && p[1] == ':') {
            for (i = 0; ; ++i) {
                if (i == sizeof kinds / sizeof kinds[0]) {
                    bad ("no such kind of character");
                }
                len = strlen (kinds[i]);
                if (memcmp (p + 2, kinds[i], len) == 0 && p[2 + len] == ':' && p[3 + len] == ']') {
                    break;
                }
            }
            p += 4 + len;
            for (c = 0; c < 128; ++c) {
                if (kind (kinds[i], c)) {
                    if (n == SET_MAX) {
                        bad ("too long a set");
                    }
                    set[n++] = c;
                }
            }
            continue;
        }
        c = last = one ();
        if (p[0] == '-' && p[1]) {
            ++p;
            last = one ();
            if (last < c) {
                bad ("a range the wrong way round");
            }
        }
        for (; c <= last; ++c) {
            if (n == SET_MAX) {
                bad ("too long a set");
            }
            set[n++] = c;
        }
    }
    return n;
}

int main (int argc, char* argv[])
{
    static unsigned char buf[BLOCK];
    unsigned char cflag = 0, dflag = 0, sflag = 0, c;
    unsigned n1, n2 = 0, i, k;
    int last = -1, n, w;
    const char* f;

    for (++argv, --argc; argc && argv[0][0] == '-' && argv[0][1]; ++argv, --argc) {
        if (strcmp (argv[0], "--") == 0) {
            ++argv;
            --argc;
            break;
        }
        for (f = argv[0] + 1; *f; ++f) {
            if (*f == 'c') {
                cflag = 1;
            } else if (*f == 'd') {
                dflag = 1;
            } else if (*f == 's') {
                sflag = 1;
            } else {
                usage ();
            }
        }
    }
    /* What there must be: with -d one set (two with -s too), with -s alone one or two, else two */
    if (argc < 1 || argc > 2 || (argc == 1 ? !dflag && !sflag : dflag && !sflag)) {
        usage ();
    }
    n1 = take (argv[0], set1);
    if (cflag) {
        for (i = 0; i < n1; ++i) {
            drop[set1[i]] = 1;
        }
        for (n1 = i = 0; i < 256; ++i) {
            if (!drop[i]) {
                set1[n1++] = i;
            }
        }
        memset (drop, 0, sizeof drop);
    }
    if (argc == 2) {
        n2 = take (argv[1], set2);
        if (n2 == 0 && n1) {
            bad ("an empty set");
        }
    }
    for (i = 0; i < 256; ++i) {
        to[i] = i;
    }
    for (i = 0; i < n1; ++i) {
        if (dflag) {
            drop[set1[i]] = 1;
        } else if (n2) {
            to[set1[i]] = set2[i < n2 ? i : n2 - 1];
        }
    }
    if (sflag) {
        for (i = 0; i < (n2 ? n2 : n1); ++i) {
            squeeze[n2 ? set2[i] : set1[i]] = 1;
        }
    }
    while ((n = read (0, buf, BLOCK)) > 0) {
        for (i = k = 0; i < n; ++i) {
            c = buf[i];
            if (drop[c]) {
                continue;
            }
            c = to[c];
            if (squeeze[c] && last == c) {
                continue;
            }
            last = c;
            buf[k++] = c;
        }
        for (i = 0; i < k; i += w) {
            if ((w = write (1, buf + i, k - i)) <= 0) {
                if (_oserror != HY_E_PIPE) {
                    fprintf (stderr, "tr: write error: %s\n", _stroserror (_oserror));
                }
                hy_exits ("write error");
            }
        }
    }
    if (n < 0) {
        fprintf (stderr, "tr: read error: %s\n", _stroserror (_oserror));
        return 1;
    }
    return 0;
}
