/*
** hair.c - (dq0harn) the air every body breathes, the house's (../dq0/rf/air.c: rshouse.h's), overlay 11's (overlay 8's
** before: its room, step 12's every body's air), called by its stubs: the character's air_of (afflict.c's), a creature's
** air_dens and air_held (heal.c's, fight.c's); its words its own air_say's (its strings this overlay's: read with it in
** the window)
*/

#pragma code-name ("OV11CODE")
#pragma rodata-name ("OV11RODATA")

#define air_of          o_air_of
#define AIR_DENS        o_air_dens
#define AIR_HELD        o_air_held
#include "../dq0/rf/air.c"
#include <string.h>
#include <harn.h>
#include "dq0harn.h"

/* Words into the news (rshouse.h's air_say: the house's air; afflict.c's nput, this overlay's own) */
void __fastcall__ air_say (const char* s)
{
    unsigned char n = strlen (news);

    if (n + strlen (s) >= NEWS_N - 1) {
        n = 0;                                  /* (Full, its words not told yet: the latest kept) */
    }
    strcpy (news + n, s);
}
