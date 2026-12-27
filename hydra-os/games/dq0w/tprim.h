/*
** tprim.h - the things' primitives (the one-path plan's envelope, one-path.md's 3.4: tprim.c): who holds a thing, a thing
** let lie on a square, what an actor wears about it.  The two ways a thing is filed as an actor's (items.h's IW_ACTOR, the
** character's, x 0; IW_DEN, a denizen's own, its did in owner and hide) are known here alone.  Each actor is named by its
** holder's key: T_PC the character, a denizen its did (struct actor's: bd.did), T_NONE nobody
*/

#ifndef TPRIM_H
#define TPRIM_H

#define T_PC            0xFFFE                  /* (The character's key: no did's, nor a beast's 0) */
#define T_NONE          0xFFFF                  /* (Nobody's: it lies on a square, or in a portal) */

unsigned __fastcall__ t_holder (unsigned i);    /* (thold.s's, the main RAM's) Who holds thing i at the last (in a hand,
                                                **   worn, in what it carries, however deep): T_PC the character (its pack
                                                **   off for a handling, at its feet, its still: rs_pack), a denizen's did,
                                                **   else T_NONE.  Item i's bank in the window after */
unsigned char __fastcall__ on_pc (unsigned i);   /* (thold.s's, the main RAM's) The character's: t_holder's T_PC */
#define TO_KEY(who)     ((who) ? bd.did : T_PC) /* (Actor who's key: 0 the character, else body bd) */

void __fastcall__ t_down (unsigned i, unsigned char sn, unsigned x, unsigned y);   /* (Part shaft's: tprim.c) Thing i
                                                **   let lie on square x, y of stratum sn, out of whoever's hands it was
                                                **   in (nobody's then, a denizen's number gone), seen lying there, not
                                                **   hidden, tended or anyone's takings; on a shaft's head it falls
                                                **   (sky_ask's) */

struct about {                                  /* What an actor has about it (t_about's) */
    unsigned        belt, pack;                 /*   the belt it wears, the pack on its back (0 none) */
    unsigned char   hands;                      /*   the things it holds */
};

#endif

#if defined (TPRIM_ABOUT) && !defined (TPRIM_ABOUT_DONE)
#define TPRIM_ABOUT_DONE
/* What actor h (its key: T_PC, or a denizen's did) has about it (a): the belt it wears, the pack on its back (a worn
** container of the back's form: a bandolier's no pack), the things it holds, counted.  A part's own copy (TPRIM_ABOUT
** defined before tprim.h's included, under its pragmas: its callers' parts each, s_about's and s_den_home's, no part
** copied in for it); the hub's header in the window after */
static void __fastcall__ t_about (unsigned h, struct about* a)
{
    unsigned i = 0;
    unsigned char k, f;

    a->belt = a->pack = 0;
    a->hands = 0;
    while (h && (i = items (i, h == T_PC ? IN_X | IN_ACTOR : IN_DEN, 0)) != 0) {   /* (A beast's 0: none of its own) */
        if (h != T_PC && (ip->owner | ip->hide << 8) != h) {
            continue;
        }
        f = ip->flags;
        k = ip->kind;
        if (f & I_HELD) {
            ++a->hands;
        }
        if (f & I_WORN) {
            hub_map (KIND_BANK);
            if ((CATALOGUE[k].flags & K_CONTAINER) && (CATALOGUE[k].form & KF_BACK) && !a->pack) {
                a->pack = i;
            }
            if ((CATALOGUE[k].flags & K_BELT) && !a->belt) {
                a->belt = i;
            }
        }
    }
    hub_map (0);
}
#endif
