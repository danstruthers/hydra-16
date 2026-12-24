/*
** dq0p.c - Dingus Quest Zero's senses: a task of its own, started by the UI (dq0p SEG ROLE: the hub's segment and its
** role there, hub.h), that looks about for the character as the world asks (the hub's look): the squares it sees
** now marked in the dungeon's chunks (view.c: in front of it and to its sides, a clear line in plan and in height,
** its sight's range, lit, its night vision and ultravision), and what it perceives recorded in the hub for
** the UI to word (sight.c), the things it sees among it (things.c: the item store's records read, the world's), the
** denizens it sees (dens.c: the world's bodies), the lights it sees far off (eyes.c).  The senses answer for every
** actor (DUNGEON.md: perception as layers): the light layer theirs to work out (light.c), each actor's eyes theirs to
** keep (eyes.c), each denizen's senses theirs to answer, its mind asking (sense.c: the hub's dsense); and the memory of
** what the character has seen theirs (the chunks' seen marks, the walk's squares felt, R_VISITED; each chunk's memory
** and what's drawn on its map: view.c's kept, slice 4.2's).  A look's own work is in swapped parts (bank.s,
** LIBDIR/dq0p.ovl), the answers to the denizens in the main RAM.  It waits on its doorbell (costing nothing) between
** requests.
*/

#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <hydra.h>
#include "../dq0/hub.h"
#include "../dq0w/world.h"
#include "view.h"
#include "sight.h"
#include "things.h"
#include "light.h"
#include "eyes.h"
void sense_actor (void);                        /* (sense.c's: the hub's dsense answered) */
void snd_need (void);                           /* (sound.c's: the sound layer up to date) */

static unsigned char sees;                      /* (The denizens seen changed: the look's reply's ch) */
unsigned char here_known;                       /* (Its square known before this look: sight.c's, in the dark) */
unsigned char v_way;                            /* (A look one way, the hub's LK_WAY: view.h's) */

/* A look about for the character, from what the hub has of it (its square, its facing, its light, its senses; the
** squares it walked to get there), the denizens it sees with it */
static unsigned char face, light, sight, dark, sn, own, range;
static unsigned x, y;

/* The character as the hub has it */
static void pc (void)
{
    hub_map (0);
    face = HUB->pc_face;
    own = HUB->pc_light;
    light = HUB->pc_light * (HUB->pcsum.nightvision ? HUB->pcsum.nightvision : 1);  /* (Night vision: further) */
    eye = HUB->pcsum.sight;                     /* (What it makes out at a distance: sight.c's, things.c's) */
    sight = HUB->pcsum.cond & C_BLINDED || HUB->pc_task.kind == LT_SLEEP ? 0xFF : eye;   /* (Asleep, its eyes shut: as a
                                                **   denizen's, the book's, the user's, 2026-11-03) */
    dark = HUB->pcsum.darkvision;               /* (Ultravision's reach, in squares) */
    sn = HUB->pc_stratum;
    x = HUB->pc_x;
    y = HUB->pc_y;
    range = sight == 0xFF ? 0xFF : 4 + 2 * (sight > 9 ? 9 : sight);   /* (view.c's) */
}

extern unsigned char gw;                        /* (give_way's, below) */
void give_way (void);
static void look (void)
{
    unsigned char first, wd, wn;
    unsigned wx, wy;

    gw = 0;                                     /* (Its giving way: GIVE_WAY ticks a look at most) */
    pc ();
    first = HUB->look.first;
    wx = HUB->look.wx;
    wy = HUB->look.wy;
    wd = HUB->look.wd;
    wn = HUB->look.wn;
    sync_strata ();                             /* (The strata's records, the world bank's) */
    things_lamps (sn, x, y);                    /* (The lit things lying about: a torch put down) */
    view (sn, x, y, face, light, sight, dark);
    kept ();                                    /* (What it keeps of it: each chunk's memory, part 4's) */
    glows (sn, x, y, face, range, own);         /* (Its eyes adapted, the lights it sees far off: eyes.c's) */
    give_way ();
    if (wn) {
        felt (sn, wx, wy, wd, wn);              /* (The squares walked, remembered: felt in the dark; drawn, mapping
                                                **   as it goes in the light, the view's run_d: after it, with what
                                                **   it perceives, part 2's, one copy of the part a look) */
    }
    first = perceive (sn, x, y, face, own, first);
    sees = dens_seen ();                        /* (The denizens it sees with it: the world's bodies) */
    if (v_way) {
        way_seen (sn, face);                    /* (A look one way's own: what's beyond its openings, what lies
                                                **   ahead; way.c's) */
    }
    hub_map (0);
    HUB->look.first = first;
}

/* The look giving way to the UI's command in hand at the real paces (the hub's ui_cmd: its answer, the world's, the
** UI's words; half a second a look at most; at the turns pace the game waits for the look as it is), a tick at a
** time; but not to one waiting for the world's answer that waits for the look
** (a request of the things but what's carried, the tools, a tool's wear; the world's own, wreq: dq0w.c's waiting);
** the hub's header in the window after */
#define GIVE_WAY        100
unsigned char gw;                               /* (Reset as a look begins: its ticks given) */
static unsigned char gk;
void give_way (void)
{
    hub_map (0);
    while (HUB->tpr && HUB->ui_cmd && gw < GIVE_WAY && HUB->wreq.state != REQ_POSTED && (HUB->ireq.state != REQ_POSTED ||
           (gk = HUB->ireq.kind) == IO_LIST || gk == IO_TOOLS || gk == IO_WEAR)) {
        ++gw;
        hy_sleep_ticks (1);
        hub_map (0);
    }
}

/* The swapped parts' images read into banks of its own (dir/dq0p.ovl: dq0p.cfg's OV1 ..., 8K each, as make.js packs
** them, ../dq0/ovlpack.js: each bank packed, read and unpacked in place by the unpack library, the linker's fill ($FF)
** put back after its bytes: ../dq0/ovunpack.inc): 0, or -1 */
unsigned char __fastcall__ ovl_unpack (unsigned fb);   /* (../dq0/ovunpack.inc: the file's fd, the banks at most) */
#define OVBANKS         4
extern unsigned char ovbank[OVBANKS];
extern char _SWAP_START__[];
static int __fastcall__ ovl_load (const char* dir)
{
    unsigned char* b = (unsigned char*) _SWAP_START__;  /* (Its path in the parts' area: none in it yet) */
    int fd, n;

    strcpy ((char*) b, dir);
    strcat ((char*) b, "/dq0p.ovl");
    if ((fd = open ((char*) b, O_RDONLY)) < 0 || (n = hy_banks_alloc (OVBANKS)) < 0) {
        return -1;
    }
    ovbank[0] = n;                              /* (In a run: n, n + 1 ...: ovl_unpack's) */
    n = ovl_unpack (fd | (OVBANKS << 8));
    close (fd);
    return -n;
}

/* A number, an argument's (atoi's, without the C library's ctype): part 3's, read in by then (the main RAM's room,
** 2026-11-01: the denizens' senses held) */
#pragma code-name (push, "SW3CODE")
#pragma rodata-name (push, "SW3RODATA")
unsigned char __fastcall__ s_num (const char* s)
{
    unsigned char n = 0;

    while (*s >= '0' && *s <= '9') {
        n = n * 10 + *s++ - '0';
    }
    return n;
}
#pragma code-name (pop)
#pragma rodata-name (pop)
unsigned char __fastcall__ num (const char* s);

/* A denizen's senses held (held: the ticks of it) while the UI's command is in hand at the real paces (the hub's
** ui_cmd: Enter to its answer's first news), the character's look and the world's first, so a mind's ask doesn't ride
** on the answer's priority (the senses in the foreground meanwhile, the kernel's TASKFORE); answered as the answer's
** begun, after GIVE_WAY ticks at most, or at once if the UI's asked the minds something (the sway: it waits on them).
** The mind waits on it in its hub_call, and carries on as it's answered; at the turns pace never (the minds have no
** turn while a command's given): 2026-11-01.  Held from a line's first key too (the hub's ui_keys: dq0hold's, the
** world's long jobs', 2026-11-06: the senses' part copied in and a mind's ask answered as an Enter came, 90,000 cycles
** of an answer's first letter), three seconds from it at most while the keys go on (hub.h's KEYS_OUT), then answered
** till the line's Enter (its command's GIVE_WAY its own, the parser's request's seq a new line's) or the keys let go */
static unsigned char held, hst, hsq, hcm, hks;       /* (Held; the hold's state: 0 none, 1 held (a command's
                                                **   since ht0), 2 run out; its line's, and the UI's ui_cmd as it
                                                **   began: dq0d.c's gsq, gcm) */
static unsigned ht0;

static unsigned char sense_held (void)
{
    hub_map (0);
    if (!HUB->tpr || !(HUB->ui_cmd | HUB->ui_keys) || HUB->sway.state == REQ_POSTED) {
        hst = 0;                                /* (Nothing in hand, the turns pace, or the UI's asked the minds) */
        return 0;
    }
    if (HUB->cq.seq != hsq || HUB->ui_cmd != hcm || HUB->ui_keys != hks) {
        hks = HUB->ui_keys;                     /* (A line typed again: its own hold, hub.h's ui_keys) */
        hsq = HUB->cq.seq;                      /* (A new line entered: its command's own hold; a line's keys as the
                                                **   last's answer's begun, theirs) */
        hcm = HUB->ui_cmd;
        hst = 0;
    }
    if (!hst) {
        hst = 1;
        ht0 = hy_ticks ();
    }
    if (hst == 1 && (HUB->ui_cmd ? (unsigned) (hy_ticks () - ht0) >= GIVE_WAY : KEYS_OUT)) {
        hst = 2;
    }
    return hst == 1;
}

int main (int argc, char* argv[])
{
    if (argc < 4 || ovl_load (argv[3]) || hub_attach (num (argv[1]), num (argv[2]))) {
        return 1;
    }
    chunks_init (ASK_SENSES);
    light_init ();
    for (;;) {
        hub_map (0);
        if (held) {
            hy_sem_wait (HUB->sem[T_SENSES], 8);    /* (A denizen's ask held: looked at again each eighth tick, or
                                                **   at once as the world asks a look: no tick's wake of its own
                                                **   in an answer's time, a held line's two percent of the CPU,
                                                **   2026-11-06) */
        } else {
            hy_sem_acquire (HUB->sem[T_SENSES]);    /* (Waiting costs nothing) */
        }
        if (HUB->quit) {
            break;
        }
        if (hub_posted (&HUB->look)) {
            light_events ();                    /* (The world's lights and doors changed: the light layer's out of
                                                **   date near them) */
            if (HUB->look.kind == LK_DENS) {
                sees = dens_seen ();            /* (Only the denizens seen, looked at again: their bodies changed) */
            } else if (HUB->look.kind == LK_EYES) {
                pc ();                          /* (Only its eyes, as time's gone: the lights far off; and the sound
                                                **   layer, for what it hears, a listen's end) */
                sync_strata ();
                snd_need ();
                glows (sn, x, y, face, range, own);
                hub_map (SIGHT_BANK);
                memcpy (&SIGHT->nglows, &G, sizeof G);
            } else {
                v_way = HUB->look.kind == LK_WAY;   /* (A look one way: twice as far in the quarter ahead, and
                                                **   what's beyond its openings: way.c's) */
                look ();
            }
            hub_map (0);
            HUB->look.ch = sees;
            hub_reply (&HUB->look);
            if (HUB->tpr) {
                snd_need ();                    /* (At the real paces, the sound layer for where the character is
                                                **   now, as its look's answered: not as the minds first ask, which may
                                                **   be in the next command's answer, 2026-11-01) */
            }
        }
        held = hub_posted (&HUB->dsense) && sense_held ();
        if (!held && hub_posted (&HUB->dsense)) {   /* (A denizen's senses, its mind asking: sense.c's; after the
                                                **   character's look, if both are asked: its answer first, the sound
                                                **   layer's pulse, the dearer, after it) */
            light_events ();
            sense_actor ();
            hub_reply (&HUB->dsense);
        }
    }
    return 0;
}
