/*
** wc [file ...] - each file's lines, words and characters (none: what's typed, to Ctrl-D).  A program on tinyos's ROM
** disk in C, on the base's C library (base/sdk/c).
*/

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>

static int count (FILE* f, const char* name)
{
    unsigned long lines = 0, words = 0, chars = 0;
    unsigned char in = 0;                               /* (In a word) */
    int c;

    while ((c = getc (f)) != EOF) {
        ++chars;
        if (c == '\n') {
            ++lines;
        }
        if (isspace (c)) {
            in = 0;
        } else if (!in) {
            in = 1;
            ++words;
        }
    }
    printf ("%7lu %7lu %7lu %s\n", lines, words, chars, name);
    return ferror (f) != 0;
}

int main (int argc, char* argv[])
{
    int i, failed = 0;
    FILE* f;

    if (argc < 2) {
        return count (stdin, "");
    }
    for (i = 1; i < argc; ++i) {
        f = fopen (argv[i], "r");
        if (f == 0) {
            fprintf (stderr, "wc: %s: %s\n", argv[i], _stroserror (_oserror));
            failed = 1;
            continue;
        }
        failed |= count (f, argv[i]);
        fclose (f);
    }
    return failed;
}
