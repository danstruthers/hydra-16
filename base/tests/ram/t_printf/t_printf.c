/*
** t_printf.c - printf's width, precision and flags as C has them (sdk/c/lib/printf.inc): integers and text.  Each result
** that's wrong is shown, and what it should be; the last line is how many, its exit status too.
** The test cbase runs it on the base alone (samples/tinyos).  HydraOS's t_printf is this file and its own numbers
** (../../../../hydra-os/tests/ram/t_printf: PRINTF_NUMBERS), for its tests cprintf and cprintfrom.
*/

#include <stdio.h>
#include <string.h>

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
    { "%o", -42, "177726" },          { "%05c", 'x', "0000x" },
    { "%#x", 0, "0" },                { "%#X", 0, "0" },                { "%#06x", 0, "000000" },
    { "%#4x", 0, "   0" },            { "%#.4x", 0, "0000" },           { "%#.0x|", 0, "|" },
    { "%#x", 256, "0x100" },          { "%p", 0, "0x0" },               { "%p", 0x7F00, "0x7f00" },
};
static char s[340];
static unsigned bad;

/* A result, in s: is it want? */
static void is (const char* format, int value, const char* want)
{
    if (strcmp (s, want) != 0) {
        printf ("%s of %d: [%s], not [%s]\n", format, value, s, want);
        ++bad;
    }
}

#ifdef PRINTF_NUMBERS
static void numbers (void);                             /* (HydraOS's) */
#endif

int main (void)
{
    static unsigned i;

    for (i = 0; i < sizeof ints / sizeof ints[0]; ++i) {
        sprintf (s, ints[i].format, ints[i].value);
        is (ints[i].format, ints[i].value, ints[i].want);
    }
    sprintf (s, "%011ld %012ld %.10ld %*d %-*d %*d| %.*d %.*d", -2147483647L - 1, -1L, -42L, 5, -42, 5, -42, -5, -42,
             3, -42, -1, -42);
    is ("longs, and * for a width or a precision", -42,
        "-2147483648 -00000000001 -0000000042   -42 -42   -42  | -042 -42");
    sprintf (s, "%#lx %#lx %#lX", 0L, 0x10000L, 0xAB000000L);
    is ("longs, %#lx", 0, "0 0x10000 0XAB000000");
    sprintf (s, "%5s|%-5s|%.2s|%.0s|%.*s|%.*s|%5.1s", "abc", "abc", "abc", "abc", 0, "abc", -1, "abc", "abc");
    is ("text", 0, "  abc|abc  |ab|||abc|    a");
    i = sprintf (s, "%0300d", -42);                     /* (More zeros than a byte counts) */
    if (i != 300 || strlen (s) != 300 || s[0] != '-' || strspn (s + 1, "0") != 297 || strcmp (s + 298, "42") != 0) {
        printf ("%%0300d: %u characters\n", i);
        ++bad;
    }
#ifdef PRINTF_NUMBERS
    numbers ();
#endif
    printf ("t_printf: %u wrong\n", bad);
    return bad;
}
