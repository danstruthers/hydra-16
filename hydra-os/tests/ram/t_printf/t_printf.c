/*
** t_printf.c - printf's width, precision and flags as C has them: the base's test (integers and text), with the
** Hydra's numbers.  The clib suite's (tests/suites/clib.js): the build links it with the C library's copy in the paged
** ROM as well (obj/clib/rom), and the tests run both.
*/

#include <num.h>

#define PRINTF_NUMBERS                                  /* (The base's calls numbers, below) */
#include "../../../../base/tests/ram/t_printf/t_printf.c"

/* An integer in a base, and a number in the stored format: 0's zeros after a minus sign, as an integer's */
static const struct { const char* format; int value; const char* want; } based[] = {
    { "%{x}05d", -42, "-002A" },      { "%{x}5d", -42, "  -2A" },       { "%{x}-05d|", -42, "-2A  |" },
    { "%{x}+05d", 42, "+002A" },      { "%{d}05d", -42, "-0042" },      { "%{}05i", 42, "00042" },
};

static void numbers (void)
{
    static char n[32];
    static unsigned i;

    for (i = 0; i < sizeof based / sizeof based[0]; ++i) {
        sprintf (s, based[i].format, based[i].value);
        is (based[i].format, based[i].value, based[i].want);
    }
    num_parse (n, sizeof n, "-2/3", 0, 0);
    sprintf (s, "%08N %8N %-08N|", n, n, n);
    is ("%N", 0, "-00002/3     -2/3 -2/3    |");
}
