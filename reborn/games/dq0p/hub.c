/*
** hub.c - (dq0p) the hub's code, the UI's file (games/dq0/hub.c): every task of the game's compiles the same.
*/

#define HUB_ATTACHED                            /* (Attached, not made: no hub_create, no hub_spawn) */
#define HUB_UX                                  /* (Its banks' U and $00 the sound layer's too: sound.c's) */
#define HUB_MAP_ASM                             /* (hub_map bank.s's, as the world's: farlook's, 2026-12-17) */
#define HUB_NO_QUEUES                           /* (Nor the queues: the senses are asked in the hub's header) */
#define HUB_ATTACH_IN   "SW_way_record_"        /* (hub_attach in part way_record, as it starts: dq0p.c's main, its stub) */
#include "../dq0/hub.c"
