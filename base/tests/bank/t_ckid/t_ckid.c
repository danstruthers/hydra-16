/*
** t_ckid.c - t_c's bank program (sdk/c/include/bankprog.h): called from a RAM bank of t_c's own.  It uses its caller's
** data (base_n) and library (sprintf), and has data of its own, kept from call to call.
*/

#include <stdio.h>

extern int base_n;
static int calls = 0;

int __fastcall__ sum (int n)
{
    ++calls;
    return base_n + n;
}

int say (char* to, const char* what)
{
    return sprintf (to, "%s, call %d", what, ++calls);
}
