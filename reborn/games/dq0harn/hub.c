/*
** hub.c - (dq0harn) the hub's code, the UI's file (games/dq0/hub.c): every task of the game's compiles the same.
*/

#define HUB_ATTACHED                            /* (Attached, not made: no hub_create, no hub_spawn) */
#define HUB_ATTACH_IN   "SW_read_tongues_"      /* (hub_attach in part read_tongues, as it starts: rf.c's main, its stub) */
#define HUB_NO_QUEUES                           /* (Neither sends nor takes intents and events: hub_send, hub_take,
                                                **   hub_event and hub_next out of the main RAM, one19d) */
#include "../dq0/hub.c"
