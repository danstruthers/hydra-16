/*
** hub.c - (dq0m) the hub's code, the UI's file (games/dq0/hub.c): every task of the game's compiles the same.
*/

#define HUB_MAP_ASM                             /* (hub_map bank.s's, as the world's and the minds': the main RAM's
                                                **   room, and its U, its bank and hub_cur the look-ahead's ahead_key's,
                                                **   RT1's stage 3, 2026-12-06) */
#define HUB_ATTACHED                            /* (Attached, not made: no hub_create, no hub_spawn) */
#define HUB_NO_NEXT                             /* (Reads no events: hub_next not linked, its room, one9's) */
#define HUB_BACK                                /* (The window put back as it was: hub_get's ...) */
#include "../dq0/hub.c"
