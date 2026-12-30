/*
** sum.c - sum [file ...]: each file's checksum (its CRC-32, eight hex digits, the same as zip's and 7-Zip's), its length and
** its name, a line each; none: fd 0's.  Two files with the same sum and length are, but for a chance in four thousand
** million, the same.  sum -c [list ...]: the files in a list that sum made looked at again: each "ok", or "differs", or
** why it can't be read; its status is 1 unless all are ok.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <zlib.h>
#include <hydra.h>

#define BLOCK       512

static unsigned long crc, size;
static unsigned char failed;

static const char* why (void)
{
    return _oserror ? _stroserror (_oserror) : strerror (errno);
}

/* The sum of what's at fd: crc and size.  OUT: 0: it can't be read */
static unsigned char sum (int fd)
{
    static unsigned char buf[BLOCK];
    int n;

    crc = size = 0;
    while ((n = read (fd, buf, BLOCK)) > 0) {
        crc = crc32 (crc, buf, n);
        size += n;
    }
    return n == 0;
}

/* name's.  OUT: 0: it can't be read (said) */
static unsigned char named (const char* name)
{
    struct stat st;
    int fd;
    unsigned char ok;

    if (stat (name, &st) == 0 && S_ISDIR (st.st_mode)) {
        fprintf (stderr, "sum: %s: a directory\n", name);
        return 0;
    }
    if ((fd = open (name, O_RDONLY)) < 0) {
        fprintf (stderr, "sum: %s: %s\n", name, why ());
        return 0;
    }
    ok = sum (fd);
    if (!ok) {
        fprintf (stderr, "sum: %s: %s\n", name, why ());
    }
    close (fd);
    return ok;
}

/* The files in list f looked at again */
static void check (FILE* f, const char* list)
{
    static char line[HY_PATH_MAX + 32];
    char* p;
    unsigned long c, n;

    while (fgets (line, sizeof line, f)) {
        if ((p = strpbrk (line, "\r\n")) != 0) {
            *p = 0;
        }
        c = strtoul (line, &p, 16);
        if (p != line + 8 || (n = strtoul (p, &p, 10), *p != ' ') || p[1] == 0) {
            fprintf (stderr, "sum: %s: not a list of sums: %s\n", list, line);
            failed = 1;
            return;
        }
        ++p;
        if (!named (p)) {
            failed = 1;
        } else if (crc == c && size == n) {
            printf ("%s: ok\n", p);
        } else {
            printf ("%s: differs\n", p);
            failed = 1;
        }
    }
}

int main (int argc, char* argv[])
{
    unsigned char cflag = 0;
    FILE* f;
    int i = 1;

    if (argc > 1 && argv[1][0] == '-' && argv[1][1]) {
        if (strcmp (argv[1], "-c") == 0) {
            cflag = 1;
        } else if (strcmp (argv[1], "--")) {
            fputs ("usage: sum [-c] [file ...]\n", stderr);
            hy_exits ("usage");
        }
        i = 2;
    }
    if (i == argc) {
        if (cflag) {
            check (stdin, "stdin");
        } else if (sum (0)) {
            printf ("%08lx %9lu\n", crc, size);
        } else {
            fprintf (stderr, "sum: read error: %s\n", why ());
            failed = 1;
        }
    }
    for (; i < argc; ++i) {
        if (!cflag) {
            if (named (argv[i])) {
                printf ("%08lx %9lu %s\n", crc, size, argv[i]);
            } else {
                failed = 1;
            }
        } else if ((f = fopen (argv[i], "r")) == 0) {
            fprintf (stderr, "sum: %s: %s\n", argv[i], why ());
            failed = 1;
        } else {
            check (f, argv[i]);
            fclose (f);
        }
    }
    return failed;
}
