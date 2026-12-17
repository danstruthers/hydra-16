/*
** hub.c - hub.h's shared segment: made (the UI) or attached (the others), put at $8000, its queues, its doorbells and
** its requests (hub.h's protocol: hub_post, hub_wait, hub_reply).
** Each program of the game's compiles this file with its own (games/dq0w ... include it, HUB_ATTACHED defined: they
** attach to the hub, so they take neither its making nor the spawning of tasks, which takes in stdio).  The UI's
** making and spawning are its swapped part start_end's (the start's and the end's: swap.inc), out of its main RAM.
*/

#include <stdlib.h>
#include <string.h>
#include <hydra.h>
#include "hub.h"

static unsigned char seg;
#if !defined (HUB_ATTACHED) || defined (HUB_MAP_ASM)
#define HUB_ASM_MAP                             /* (hub_map in the task's assembly, bank.s's: the UI's, and a task that
                                                **   defines HUB_MAP_ASM, the world's; its C pushed and popped its byte,
                                                **   some 65 cycles a call to some 25: cmd1's, 2026-11-26) */
#endif
#if !defined (HUB_UX) && !defined (HUB_ASM_MAP)
static
#endif
unsigned char hub_u[HUB_BANKS], hub_x[HUB_BANKS];  /* Each bank's U and $00 (SEG_MAP's), found once (HUB_UX: a task's
                                                **   own code switching banks itself, the senses' sound layer's) */
#ifndef HUB_ASM_MAP
static
#endif
unsigned char hub_cur;                          /* The bank hub_map put in the window last */
#define cur hub_cur
static unsigned char self;                      /* This task's role (T_*: its doorbell) */
unsigned char smask = MAXSTRATA - 1;            /* (world.h's SLOT: the strata's slots, less one) */
static unsigned char seq;                       /* Its requests, counted (each one's seq) */
static unsigned char pend;                      /* A ring taken while it waited for a reply, not the reply's */

/* Each bank's U and $00, kept, and bank 0 put at $8000 */
#ifndef HUB_ATTACHED                            /* (The UI's: its part reach_steps's, the main RAM's room, 2026-11-02; */
#pragma code-name (push, "SW_reach_steps_CODE") /*   only as it starts: part start_end's hub_create, through its stub) */
#pragma rodata-name (push, "SW_reach_steps_RODATA")
int s_find_banks (void)
#else
#ifdef HUB_ATTACH_IN                            /* (Another task's: the part with hub_attach, as it starts, its hub.c's
                                                **   HUB_ATTACH_IN "SW_name_": the world's hub_attach, the senses'
                                                **   way_record, 2026-11-06, the referee's read_tongues, 2026-11-18,
                                                **   the minds' start, room8, 2026-11-24: the main RAM's room) */
#pragma code-name (push, HUB_ATTACH_IN "CODE")
#pragma rodata-name (push, HUB_ATTACH_IN "RODATA")
#endif
static int find_banks (void)
#endif
{
    static struct hy_regs r;
    unsigned char b;

    for (b = HUB_BANKS; b--; ) {
        r.a = seg;
        r.x = b;
        if (hy_call (HY_SEG_MAP, &r)) {
            return -1;
        }
        hub_u[b] = r.a;
        hub_x[b] = r.x;
    }
    hub_map (0);
    return 0;
}
#if !defined (HUB_ATTACHED) || defined (HUB_ATTACH_IN)
#pragma code-name (pop)
#pragma rodata-name (pop)
#endif
#ifndef HUB_ATTACHED
int find_banks (void);                          /* (Its stub: bank.s's) */
#endif

#ifndef HUB_ASM_MAP
void __fastcall__ hub_map (unsigned char bank)
{
    cur = bank;
    *(volatile unsigned char*) 0xFFF1 = hub_u[bank];    /* U, then the bank (hydra.h's hy_seg_map, without the call) */
    *(volatile unsigned char*) 0 = hub_x[bank];
}
#endif

#if defined (HUB_ZERO) || !defined (HUB_ATTACHED)
void hub0 (void)                                /* (hub_map (0), two bytes less at each call and a little quicker: hub0.h's,
                                                **   the world's room) */
{
    cur = 0;
    *(volatile unsigned char*) 0xFFF1 = hub_u[0];
    *(volatile unsigned char*) 0 = hub_x[0];
}
#endif

#if !defined (HUB_ATTACHED) || defined (HUB_BACK)  /* (The UI's and the maker's: the others' room) */
/* Where the window is (the hub's bank hub_map put there last, and the bank register), and the window put back there:
** U as that bank of the hub's had it, then the bank register (the hub's banks may be in more than one of the shared
** RAM's macro-pages: the bank register alone, under another's U, would give another bank; an overlay's bank, the
** task's own, isn't U's, but the stub that put it in puts the hub's bank back by the bank register alone) */
unsigned hub_here (void)
{
    return (unsigned) cur << 8 | *(volatile unsigned char*) 0;
}

void __fastcall__ hub_back (unsigned w)
{
    cur = w >> 8;
    *(volatile unsigned char*) 0xFFF1 = hub_u[cur];
    *(volatile unsigned char*) 0 = w;
}
#endif

#ifndef HUB_ATTACHED
#pragma code-name (push, "SW_start_end_CODE")   /* (The UI's part start_end, the start's and the end's) */
#pragma rodata-name (push, "SW_start_end_RODATA")
void __fastcall__ consctl (const char* what);   /* (main.c's, overlay 13's) */
static const char wake_w[] = "wake ";
int __fastcall__ hub_create (unsigned char banks)
{
    int s = hy_seg_create (banks);
    unsigned char t;
    char w[8];

    if (s < 0) {
        return -1;
    }
    seg = s;
    if (find_banks ()) {
        return -1;
    }
    for (t = DEN_BANK; t <= WORLD_BANK; ++t) {  /* (The shared records' banks, cleared: the denizens' events', the
                                                **   sounds', the fights', the traces' journal's, the places kept lit's;
                                                **   the senses' look's grid; the theme's; the sight's, the UI's, the
                                                **   world's.  The board's RAM is anything at power-up, and a game
                                                **   after another in a session has its banks: trailclr's, 2026-12-17) */
        hub_map (t);
        memset (HUB_WINDOW, 0, 0x2000);
    }
    hub_map (0);
    memset (HUB, 0, sizeof (struct hub));
    HUB->magic = HUB_MAGIC;
    HUB->version = HUB_VERSION;
    HUB->seg = seg;
    HUB->ui_want = 1;                           /* (The lockstep's: nothing done yet, the world's w_idle 0) */
    for (t = 0; t < NTASKS; ++t) {
        if ((s = hy_sem_new (0, 0)) < 0) {
            return -1;
        }
        HUB->sem[t] = s;
    }
    if ((s = hy_sem_new (1, 0)) < 0) {          /* (The change records' lock) */
        return -1;
    }
    HUB->change_lock = s;
    HUB->task[T_UI] = hy_task ();
    HUB->cq.bank = CMD_BANK;                    /* (Where the command parser finds the commands' text) */
    self = T_UI;
    utoa (HUB->sem[T_UI], strcpy (w, wake_w) + 5, 10);
    consctl (w);                                /* (The window's keys ring the UI's doorbell, the console's wake: a key
                                                **   seen as it comes, its holds begun with it, not at the nap's end, a
                                                **   one-key line's Enter not up to 4 ticks late; the console asks a task
                                                **   switch for it, so a few thousand cycles, not a tick: rt1's,
                                                **   2026-11-27) */
    hub_map (0);
    return 0;
}
#pragma code-name (pop)
#pragma rodata-name (pop)
#endif

#ifdef HUB_ATTACHED                             /* (The UI's room: what it never does left out, here and below) */
#ifdef HUB_ATTACH_IN
#pragma code-name (push, HUB_ATTACH_IN "CODE")  /* (The task's part as it starts, its hub.c's: the main RAM's room) */
#pragma rodata-name (push, HUB_ATTACH_IN "RODATA")
int __fastcall__ s_hub_attach (unsigned char s, unsigned char me)
#else
int __fastcall__ hub_attach (unsigned char s, unsigned char me)
#endif
{
    seg = s;
    if (hy_seg_attach (s) < 0 || find_banks () || HUB->magic != HUB_MAGIC || HUB->version != HUB_VERSION) {
        return -1;
    }
    HUB->task[me] = hy_task ();
    self = me;
    smask = HUB->small ? 1 : MAXSTRATA - 1;     /* (dq0 -C: two of the strata's slots) */
    return 0;
}
#ifdef HUB_ATTACH_IN
#pragma code-name (pop)
#pragma rodata-name (pop)
#endif
#endif

/* The clock, read whole: tick is bumped before now is written and after (the world's), so a read between two
** equal even ticks saw it whole (HUB_NO_NOW: a task that never reads it, the world, its own clock's keeper: its
** room) */
#ifndef HUB_NO_NOW
unsigned long hub_now (void)
{
    unsigned char t;
    unsigned long n;

    do {
        t = HUB->tick;
        n = HUB->now;
    } while ((t & 1) || t != HUB->tick);
    return n;
}
#endif

void __fastcall__ hub_ring (unsigned char t)
{
    hy_sem_release (HUB->sem[t]);
}

#ifndef HUB_NO_QUEUES                           /* (A task that neither sends nor takes intents and events: its room) */
/* ---- The UI's intents, to the world */

#if !defined (HUB_NO_SEND) && !defined (HUB_NO_ISEND)  /* (A task that only reads the queues: the denizens'
                                                **   room; one that takes the intents, sending none: the world's) */
unsigned char __fastcall__ hub_send (const struct msg* m)
{
    unsigned char h = HUB->iq_head, n = (h + 1) % IQ_SIZE;

    if (n == HUB->iq_tail) {
        return 0;
    }
    memcpy (&HUB->iq[h], m, sizeof *m);
    HUB->iq_head = n;                           /* (Written whole, then shown) */
#ifndef HUB_ATTACHED
    ++HUB->ui_want;                             /* (The lockstep's: set going, after it's in the ring, so a quiet the
                                                **   world saw before it is the last count's) */
#endif
    hub_ring (T_WORLD);
    return 1;
}
#endif

#if defined (HUB_ATTACHED) && !defined (HUB_NO_SEND)    /* (The world's) */
unsigned char __fastcall__ hub_take (struct msg* m)
{
    unsigned char t = HUB->iq_tail;

    if (t == HUB->iq_head) {
        return 0;
    }
    memcpy (m, &HUB->iq[t], sizeof *m);
    HUB->iq_tail = (t + 1) % IQ_SIZE;
    return 1;
}
#endif

/* ---- The world's events, to everyone (a reader that falls EQ_SIZE behind loses the oldest) */

#if defined (HUB_ATTACHED) && !defined (HUB_NO_SEND)    /* (The world's, the maker's) */
/* An event m, in the ring at the head (its 16 bytes at eq[head % EQ_SIZE]), the head moved on with no switch between
** its two bytes (a reader never has half of it, hub_next's, one9's); the UI rung (its loop's nap, hub_nap), and those
** that wait for them (the minds, the sound, the senses, the command parser: not the referee); the maker only while it
** asks (the hub's mk_nap 0), and at the real paces once: mk_nap set again as it's rung, the maker's to clear as it
** sleeps with nothing to do (dq0m.c's main).  Rung at every event as it waited for the CPU in the background, a fight
** round's dozens, it let them go one at a time as it napped, some 1,200 cycles each: 60,000 cycles of a line's first
** letter held behind the round (dq0fightcmd's "wait", one14's).  In assembly: the main RAM's room (its C 60 bytes
** more, one14's) */
static unsigned char et;                        /* (The task rung next) */
typedef char EQ_16[sizeof (struct msg) == 16 && EQ_SIZE == 128 && sizeof HUB->task[0] == 1 ? 1 : -1];
void __fastcall__ hub_event (const struct msg* m)
{
    __asm__ ("ldy #1");                         /* (m: pushed as it began) */
    __asm__ ("lda (c_sp),y");
    __asm__ ("sta ptr1+1");
    __asm__ ("lda (c_sp)");
    __asm__ ("sta ptr1");
    __asm__ ("lda %w", (unsigned) &HUB->eq_head);   /* (Its place: eq + (head % 128) * 16) */
    __asm__ ("lsr a");
    __asm__ ("lsr a");
    __asm__ ("lsr a");
    __asm__ ("lsr a");
    __asm__ ("and #7");
    __asm__ ("sta ptr2+1");
    __asm__ ("lda %w", (unsigned) &HUB->eq_head);
    __asm__ ("asl a");
    __asm__ ("asl a");
    __asm__ ("asl a");
    __asm__ ("asl a");
    __asm__ ("clc");
    __asm__ ("adc #<%w", (unsigned) HUB->eq);
    __asm__ ("sta ptr2");
    __asm__ ("lda ptr2+1");
    __asm__ ("adc #>%w", (unsigned) HUB->eq);
    __asm__ ("sta ptr2+1");
    __asm__ ("ldy #15");
copy:
    __asm__ ("lda (ptr1),y");
    __asm__ ("sta (ptr2),y");
    __asm__ ("dey");
    __asm__ ("bpl %g", copy);
    __asm__ ("php");
    __asm__ ("sei");
    __asm__ ("inc %w", (unsigned) &HUB->eq_head);
    __asm__ ("bne %g", whole);
    __asm__ ("inc %w", (unsigned) &HUB->eq_head + 1);
whole:
    __asm__ ("plp");
    hub_ring (T_UI);
    __asm__ ("lda #%b", T_DENIZENS);
next:
    __asm__ ("sta %v", et);
    __asm__ ("cmp #%b", T_REFEREE);
    __asm__ ("beq %g", past);
    __asm__ ("tax");
    __asm__ ("lda %w,x", (unsigned) HUB->task);
    __asm__ ("beq %g", past);
    __asm__ ("cpx #%b", T_MAKER);
    __asm__ ("bne %g", ring);
    __asm__ ("lda %w", (unsigned) &HUB->mk_nap);
    __asm__ ("bne %g", past);
ring:
    __asm__ ("txa");
    __asm__ ("jsr _hub_ring");
past:
    __asm__ ("lda %v", et);
    __asm__ ("ina");
    __asm__ ("cmp #%b", NTASKS);
    __asm__ ("bcc %g", next);
    __asm__ ("lda %w", (unsigned) &HUB->tpr);
    __asm__ ("ora %w", (unsigned) &HUB->tpr + 1);
    __asm__ ("beq %g", done);
    __asm__ ("lda #1");
    __asm__ ("sta %w", (unsigned) &HUB->mk_nap);
done:
    ;
}
#endif

#ifndef HUB_NO_NEXT                             /* (A task that writes the events, reading none: the world's room) */
unsigned char __fastcall__ hub_next (unsigned* place, struct msg* m)
{
    unsigned h, p = *place;

    __asm__ ("php");                            /* (The head's two bytes read with no switch between, the interrupts
                                                **   off for its two loads: not its low byte before the world's store of
                                                **   it and its high one after) */
    __asm__ ("sei");
    h = HUB->eq_head;
    __asm__ ("plp");
    if (h == p) {
        return 0;                               /* (None new: the head's whole, its writer's store of it as whole: its
                                                **   low byte and its high one read across the world's carry before, the
                                                **   head seen 65,000 ahead, the last 128 told again: dq0buildact's "Your
                                                **   torch is burning low." twice, one8's 7.4, 2026-11-28; one9's) */
    }
    if (h - p > EQ_SIZE) {
        p = h - EQ_SIZE;                        /* (Too far behind: the oldest are gone) */
    }
    memcpy (m, &HUB->eq[p % EQ_SIZE], sizeof *m);
    *place = p + 1;
    return 1;
}
#endif

/* ---- The denizens' events (DENIZENS.md: events), in their own bank: an entry copied in or out whole, between the
** main RAM and the bank (m is the main RAM's), the header in the window after (a reader that falls DQ_SIZE behind
** loses the oldest) */

#ifdef HUB_DWRITE                               /* (Their writer's alone) */
void __fastcall__ hub_devent (const struct msg* m)
{
    unsigned h = HUB->dq_head;

    hub_map (DEN_BANK);
    memcpy (DQ_AT + h % DQ_SIZE, m, sizeof *m);
    hub_map (0);
    HUB->dq_head = h + 1;                       /* (Written whole, then shown: nobody's rung, nobody waits) */
}
#endif

#if !defined (HUB_ATTACHED) || defined (HUB_DENQ)  /* (Their readers': the UI's, the denizens', the sound task's) */
unsigned char __fastcall__ hub_dnext (unsigned* place, struct msg* m)
{
    unsigned h = HUB->dq_head;

    if (*place == h) {
        return 0;
    }
    if (h - *place > DQ_SIZE) {
        *place = h - DQ_SIZE;
    }
    hub_map (DEN_BANK);
    memcpy (m, DQ_AT + *place % DQ_SIZE, sizeof *m);
    hub_map (0);
    ++*place;
    return 1;
}
#endif
#endif

#ifndef HUB_ATTACHED
#pragma code-name (push, "SW_start_end_CODE")   /* (The UI's part start_end, the start's and the end's) */
#pragma rodata-name (push, "SW_start_end_RODATA")
/* ---- A task of the game's: path, given the segment and its role (and more, a word or none) */

/* A program started (hub_run: its task, or -1) and waited for (hub_join: its exit status, or -1): the meta programs' launcher
** (meta/meta.c's: the system's SPAWN and WAIT themselves, without the stdio hy_spawn takes in: the UI has none) */
#define META_LINK
#define META_SPAWN      hub_run
#define META_JOIN       hub_join
#define META_LAUNCH
#include "meta/meta.c"
#undef META_LAUNCH

int __fastcall__ hub_spawn (const char* path, unsigned char t, const char* more)
{
#pragma bss-name (push, "SW_start_end_RODATA")  /* (The part's own: the main RAM's room, 2026-11-11) */
    static char args[64];
#pragma bss-name (pop)
    unsigned char n;
    int s;

    utoa (seg, args, 10);
    n = strlen (args) + 1;
    utoa (t, args + n, 10);
    n += strlen (args + n) + 1;
    if (more) {
        strcpy (args + n, more);
        n += strlen (more) + 1;
    }
    args[n] = 0;
    s = hub_run (path, args);
    hub_map (0);                                /* (A spawn leaves the window on another bank) */
    return s;
}
#pragma code-name (pop)
#pragma rodata-name (pop)
#endif

/* ---- The requests (hub.h's protocol): each in bank 0, its header first */

static struct rqh* rq;                          /* (The request at hand: static, cc65's code the less) */

/* A request (written already) posted to task t: who asks, its number, then the state that shows it; t rung */
#ifndef HUB_POST_UI
void __fastcall__ hub_post (void* q, unsigned char t)
{
    static unsigned char to;

    to = t;
    hub_map (0);
    rq = q;
    rq->from = self;
    rq->seq = ++seq;
    rq->state = REQ_POSTED;
    hub_ring (to);
}
#else
/* (The world's, HUB_POST_UI: in assembly, the main RAM's room, one14's.  And the referee asked as a command's in hand at
** the real paces (the hub's ui_cmd, tpr): the UI rung too, so its fore_sync puts the referee in the foreground as the
** world waits on it, and a round's blow a line's held behind (its RS_ATTACK) has its first words at once, not at the
** UI's next nap's end, 4 ticks: 60,000-110,000 cycles of dq0fightcmd's "wait" at each of the round's asks, one14's) */
typedef char RQH_AT[offsetof (struct rqh, state) == 0 && offsetof (struct rqh, from) == 2 &&
    offsetof (struct rqh, seq) == 3 ? 1 : -1];
void __fastcall__ hub_post (void* q, unsigned char t)
{
    hub_map (0);                                /* (t: pushed as it began, q under it) */
    __asm__ ("ldy #2");
    __asm__ ("lda (c_sp),y");
    __asm__ ("sta %v+1", rq);
    __asm__ ("sta ptr1+1");
    __asm__ ("dey");
    __asm__ ("lda (c_sp),y");
    __asm__ ("sta %v", rq);
    __asm__ ("sta ptr1");
    __asm__ ("lda %v", self);                   /* (rq->from, rq->seq, then rq->state: RQH_AT) */
    __asm__ ("iny");
    __asm__ ("sta (ptr1),y");
    __asm__ ("inc %v", seq);
    __asm__ ("lda %v", seq);
    __asm__ ("iny");
    __asm__ ("sta (ptr1),y");
    __asm__ ("lda #%b", REQ_POSTED);
    __asm__ ("sta (ptr1)");
    __asm__ ("lda (c_sp)");
    __asm__ ("jsr _hub_ring");
    __asm__ ("lda (c_sp)");
    __asm__ ("cmp #%b", T_REFEREE);
    __asm__ ("bne %g", done);
    __asm__ ("lda %w", (unsigned) &HUB->ui_cmd);
    __asm__ ("beq %g", done);
    __asm__ ("lda %w", (unsigned) &HUB->tpr);
    __asm__ ("ora %w", (unsigned) &HUB->tpr + 1);
    __asm__ ("beq %g", done);
    hub_ring (T_UI);
done:
    ;
}
#endif

/* Its reply waited for: this task asleep on its own doorbell, ticks at most (0: till the reply's there, or the game's
** ending: 255 ticks at a time, the end looked for between), the header in the window after: 1 if the reply's there,
** else 0.  A ring that wasn't the reply's (an intent, an event, another's request) is this task's to see to: it's
** rung again once the reply's taken */
unsigned char __fastcall__ hub_wait_t (void* q, unsigned char ticks)
{
    static unsigned char t, rung;

    t = ticks;
    rq = q;
    while (hub_map (0), rq->state != REQ_DONE) {
        if (HUB->quit) {
            return 0;                           /* (Its owner may be gone) */
        }
        rung = !hy_sem_wait (HUB->sem[self], t ? t : 255);
        hub_map (0);
        if (rq->state != REQ_DONE) {
            pend |= rung;
            if (t) {
                return 0;
            }
        }
    }
    if (pend) {
        pend = 0;
        hub_ring (self);
    }
    return 1;
}

#ifndef HUB_ATTACHED
/* The UI asleep on its doorbell, ticks at most: woken at once by the world's events (hub_event rings it), a reply's
** ring, or one put back (hub_wait_t's); those that came with it taken, its loop seeing to them all at once */
void __fastcall__ hub_nap (unsigned char ticks)
{
    hub_map (0);
    if (!hy_sem_wait (HUB->sem[T_UI], ticks)) {
        while (!hy_sem_try (HUB->sem[T_UI])) {
        }
    }
}
#endif

#ifdef HUB_ATTACHED                             /* (Not the UI's: it answers no requests; its own loop's naps) */
/* A request answered (its owner's): the state that shows the reply, then the asker rung */
void __fastcall__ hub_reply (void* q)
{
    rq = q;
    hub_map (0);
    rq->state = REQ_DONE;
    hub_ring (rq->from);
}

/* This task asleep on its doorbell, ticks at most: woken at once by a ring (a ring that came meanwhile: at once) */
void __fastcall__ hub_sleep (unsigned char ticks)
{
    static unsigned char t;

    t = ticks;
    hub_map (0);
    hy_sem_wait (HUB->sem[self], t);
}
#endif

/* A request (written already) posted to task t, its reply waited for (hub_post, hub_wait): the request */
void* __fastcall__ hub_call (void* q, unsigned char t)
{
    hub_post (q, t);
    hub_wait_t (rq, 0);
    return rq;
}
