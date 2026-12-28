/*
** t_printf.c - printf's width, precision and flags as C has them, for C's integers, text and the Hydra's numbers: the
** clib suite's (tests/suites/clib.js).  Each result that's wrong is shown, and what it should be; the last line is how
** many, its exit status too.  The build links it with the C library's copy in the paged ROM as well (obj/clib/rom),
** and the tests run both.
*/

#include <stdio.h>
#include <string.h>
#include <num.h>

/* printf's padding, as C has it: a number's zeros are between its sign (or 0x) and its digits */
static const struct { const char* format; int value; const char* want; } ints[] = {
    { "%05d", 42, "00042" },          { "%05d", -42, "-0042" },         { "%03d", -42, "-42" },
    { "%02d", -42, "-42" },           { "%04i", -7, "-007" },           { "%07d", -32767 - 1, "-032768" },
    { "%+05d", 42, "+0042" },         { "%+05d", -42, "-0042" },        { "% 05d", 42, " 0042" },
    { "%0+5d", 42, "+0042" },         { "%0 5d", 42, " 0042" },         { "%05u", 42, "00042" },
    { "%04X", 0x2A, "002A" },         { "%02x", 0xFF, "ff" },           { "%#06x", 0xFF, "0x00ff" },
    { "%#06X", 0xFF, "0X00FF" },      { "%#3x", 0xFF, "0xff" },         { "%05o", 8, "00010" },
    { "%-5d|", -42, "-42  |" },       { "%-05d|", 42, "42   |" },       { "%0-5d|", -42, "-42  |" },
    { "%5d", -42, "  -42" },          { "%+5d", 42, "  +42" },          { "%d", -42, "-42" },
    { "%.3d", 42, "042" },            { "%.3d", -42, "-042" },          { "%.1d", -42, "-42" },
    { "%6.3d", -42, "  -042" },       { "%-6.3d|", -42, "-042  |" },    { "%06.3d", -42, "  -042" },
    { "%+.3d", 42, "+042" },          { "%.4x", 0xFF, "00ff" },         { "%#8.4x", 0xFF, "  0x00ff" },
    { "%.2u", 7, "07" },              { "%#o", 8, "010" },              { "%#o", 0, "0" },
    { "%{x}05d", -42, "-002A" },      { "%{x}5d", -42, "  -2A" },       { "%{x}-05d|", -42, "-2A  |" },
    { "%{x}+05d", 42, "+002A" },      { "%{d}05d", -42, "-0042" },      { "%{}05i", 42, "00042" },
    { "%05c", 'x', "0000x" },
};

int main (void)
{
    static char n[32], s[340];
    static unsigned i, bad;

    for (i = 0; i < sizeof ints / sizeof ints[0]; ++i) {
        sprintf (s, ints[i].format, ints[i].value);
        if (strcmp (s, ints[i].want) != 0) {
            printf ("%s of %d: [%s], not [%s]\n", ints[i].format, ints[i].value, s, ints[i].want);
            ++bad;
        }
    }
    sprintf (s, "%011ld %012ld %.10ld %*d %-*d %*d| %.*d %.*d", -2147483647L - 1, -1L, -42L, 5, -42, 5, -42, -5, -42, 3, -42,
             -1, -42);
    if (strcmp (s, "-2147483648 -00000000001 -0000000042   -42 -42   -42  | -042 -42") != 0) {
        printf ("the long line: [%s]\n", s);
        ++bad;
    }
    sprintf (s, "%5s|%-5s|%.2s|%.0s|%.*s|%.*s|%5.1s", "abc", "abc", "abc", "abc", 0, "abc", -1, "abc", "abc");
    if (strcmp (s, "  abc|abc  |ab|||abc|    a") != 0) {
        printf ("text: [%s]\n", s);
        ++bad;
    }
    num_parse (n, sizeof n, "-2/3", 0, 0);
    sprintf (s, "%08N %8N %-08N|", n, n, n);
    if (strcmp (s, "-00002/3     -2/3 -2/3    |") != 0) {
        printf ("%%N: [%s]\n", s);
        ++bad;
    }
    i = sprintf (s, "%0300d", -42);                     /* (More zeros than a byte counts) */
    if (i != 300 || strlen (s) != 300 || s[0] != '-' || strspn (s + 1, "0") != 297 || strcmp (s + 298, "42") != 0) {
        printf ("%%0300d: %u characters\n", i);
        ++bad;
    }
    printf ("t_printf: %u wrong\n", bad);
    return bad;
}
