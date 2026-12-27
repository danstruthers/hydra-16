/*
** want.c - (dq0harn, overlay 11: every body's, one19's) hunger and thirst (slice 4.9: HOUSE.md's water, hunger and
** thirst, rf/want.c's house rules), HarnMaster's way with them: the want's fatigue levels (the book's fatigue, in every test's universal
** penalty) not rested off till it eats or drinks (wantfl, sheet.c's rest), dead of it
*/

#pragma code-name ("OV11CODE")
#pragma rodata-name ("OV11RODATA")

#include <string.h>
#include <harn.h>
#include "../dq0/hub.h"
#include "../dq0/rs.h"
#include "dq0harn.h"

/* Words into the news (rshouse.h's want_say: the house's hunger and thirst, hwant.c's, this overlay's) */
void __fastcall__ want_say (const char* s)
{
    unsigned char n = strlen (news);

    if (n + strlen (s) < NEWS_N - 1) {
        strcpy (news + n, s);
    }
}

#include "../dq0/rshouse.h"

void __fastcall__ want_dens (struct req* r);   /* (tire.c's: every actor's, one19's) */

/* RS_TIME's (r a copy: dq0harn.c's main; the character's want its own, rf/want.c's want_pc, told in the reply's
** x[8-13]: step 12's), after the bodies' time (heal.c's): the character's, then
** the actors' (the world's bodies' time, or an actor's meal or drink: tire.c's, every body's by the same rules) */
void __fastcall__ o_want (struct req* r)
{
    unsigned char k = want_of (r, tnow);

    if ((k & WANT_DIES) && pc.state != HARN_DEAD) {
        pc.state = HARN_DEAD;
        RS_TIME_DIED (*r) = 1;
    }
    k &= ~WANT_DIES;
    if (k > wantfl) {
        pc.fl += k - wantfl;                    /* (Its fatigue from want: the levels more) */
    }
    wantfl = k;
    if (r->actor == 0xFF || r->other) {
        want_dens (r);
    }
}
