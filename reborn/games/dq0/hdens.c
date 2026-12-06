/*
** hdens.c - the denizens' commands (COMMANDS-CRITIQUE.md's §5.2, step L, stage 3: the command handlers by meaning,
** cmds.h): a blow (at a denizen, or a thing broken by it), the stance; the missiles (a shot, a throw, a launcher
** loaded, the missiles gathered); away from the foes; a denizen swayed (talk, tell, persuade, threaten, an ally's
** requests, a name given), a gift and the market.  Part commands's, the commands' own: each verb's work as it was in main.c's
** s_command (part commands's) and rarer (part rare_commands's: the sway, the gift).
*/

#include <string.h>
#include "dq0.h"
#include "tell.h"
#include "hub.h"
#include "cmds.h"

#pragma local-strings (on)                      /* (A function's strings beside it: a part's in it) */
#pragma code-name (push, "SW_commands_CODE")
#pragma rodata-name (push, "SW_commands_RODATA")

/* A grapple's move g (rs.h's GM_*, | GT_TRY: blows.c's grapple, overlay 19's: HOUSE.md's grappling, 2026-11-09) sent
** (I_ATTACK, its b AIM_GRAPPLE | the move), or why not said; GT_TRY's none beside, 0, nothing said */
unsigned char __fastcall__ grip_go (unsigned char g)
{
    if ((g = grapple (g)) & GR_SEND) {
        intend (I_ATTACK, g & 0x0F);
    } else if (g) {
        msg (lb);
    }
    return g;
}

/* H_MISSILE: the missiles (part missiles's, slice 4.7's; a throw at a denizen too): shot, loaded, gathered, thrown at the
** thing said or the target (the world's throw, its words overlay 11's); thrown into a well, let fall in it */
static void do_missile (void)
{
    unsigned char d;

    if (!strcmp (cmd.other.word, "well") || (cmd.prep == PR_IN && !cmd.other.word[0])) {
        put_in ();
        return;
    }
    if (cmd.action == VB_THROW_OBJECT && grip_go (GM_THROW | GT_TRY)) {
        return;                                 /* ("Throw the goblin": a denizen beside, thrown, a grapple's) */
    }
    d = HUB->pc_light;
    if (missiles () == 2) {                     /* (Thrown at a thing: part missiles's) */
        handled ();                             /* (Its time the world's, a light thrown its look in the new light) */
    }
}

/* H_FIGHT: a blow at a denizen beside it (overlay 6's choice), or closed with first; the stance set (the referee's
** defence for the character); a blow at a thing, broken by it */
static void do_fight (void)
{
    unsigned char d;

    if ((d = fight_target (&cmd)) == FT_THING) {
        portal (PA_BREAK);                      /* (A blow at a thing: broken by it) */
        return;
    }
    if (d) {
        if (!hold_w[0] || hold_first ()) {      /* (Its thing in hand first, slice 4.1b's) */
            if (d & FT_CLOSE) {
                reach = 6;                      /* (Closed with first, its arrival's words short: its walk's first
                                                **   words fight_target's, at once, the user's D17) */
                placing = 1;
                intend (I_CLOSE, d & 0x0F);
                return;
            }
            intend (I_ATTACK, d);               /* (Beside it: d its number alone) */
        }
        return;
    }
    HUB->ireq.into[0] = 0;                      /* (A blow, no foe of that name: a thing of it to hand, refused, */
    HUB->ireq.to = 0;                           /*   said back, "You can't kick the pot."; else the fight's words, */
    if (cmd.action == VB_ATTACK_OBJECT && cmd.obj.word[0] && !cmd.obj.kind &&   /* lb's (IO_FIND's IR_NO: none */
        things (IO_FIND, cmd.obj.word) == IR_OK) {   /* such, or seen out of reach, its words in the things') */
        unknown (U_CANT);
    } else {
        msg (lb);
    }
}

/* ---- The fights' verbs not done till the plan's batch B1 (2026-11-10, DECISIONS.md's "Charge, a throw a way, engage,
** a split attack, and again"): part rare_commands's, the commands seen to less often (part commands's room), through its stub fights.  Its
** words its own, said from it (the main RAM's sayf, msg); its state the part's own (none kept from one command to the
** next, and no other part called while it's needed) */
void __fastcall__ fights (unsigned char h);
#pragma code-name (push, "SW_rare_commands_CODE")
#pragma rodata-name (push, "SW_rare_commands_RODATA")
#pragma bss-name (push, "SW_rare_commands_RODATA")

static unsigned char k, d, e, n;
static int dx, dy;

/* How far a square is, dx, dy away (squares, 0xFE at most) */
static unsigned char span (void)
{
    if (dx < 0) {
        dx = -dx;
    }
    if (dy < 0) {
        dy = -dy;
    }
    if (dy > dx) {
        dx = dy;
    }
    return dx > 0xFE ? 0xFE : dx;
}

/* H_CHARGE: a run at the nearest hostile denizen it sees ahead (ahead, or ahead to either side), a war cry ("Charge!",
** I_NOISE, 6, a yell's: the world's to hear, the noise's batch), and a blow as it gets there (I_CLOSE: its walk at a
** run, "fast charge" a sprint, its run; its engage test the walk's, as it comes into the foe's zone); one beside it
** struck at once.  None: "There's no foe ahead to charge." (the grammar's ERROR:NO_TARGET) */
static void charge (void)
{
    static struct sight* s;
    static struct actor* a;
    static struct sden* q;

    s = sight_get ();
    hub_map (0);
    for (e = k = 0, n = 0xFF, a = HUB->actor; k < NACTORS; ++k, ++a) {
        if (a->state != 1 || a->sn != HUB->pc_stratum || a->attitude != AT_HOSTILE || a->doing == DO_DOWN) {
            continue;
        }
        dx = a->x - HUB->pc_x;
        dy = a->y - HUB->pc_y;
        if (((REL8 (bearing (dx, dy), HUB->pc_face) + 1) & 7) > 2 || (d = span ()) >= n) {
            continue;                           /* (Not ahead, or no nearer) */
        }
        for (q = s->den, dx = s->ndens; dx && (q->x != a->x || q->y != a->y); --dx, ++q) {
        }
        if (dx) {                               /* (One it sees, the senses' last look's: the nearest) */
            n = d;
            e = k + 1;
        }
    }
    if (!e) {
        msg ("There's no foe ahead to charge.");
        return;
    }
    sayf (n > 1 ? "\n\"Charge!\"  You run at the %s." : "\n\"Charge!\"  You fall on the %s.", HUB->actor[e - 1].name);
    t_flush ();
    strike = SK_BEST;                           /* (With the best it holds, an attack's) */
    shand = 0;
    intend_a = 6;
    intend2 (I_NOISE, 0, 0);
    intend_a = e;
    if (n > 1) {
        reach = 6;                              /* (Closed with first, its arrival's words short) */
        intend2 (I_CLOSE, 0, cmd.aux ? GA_SPRINT : GA_RUN);   /* ("fast charge": its verb's) */
    } else {
        intend2 (I_ATTACK, 0, 0);
    }
}

/* H_ENGAGE: closed with a denizen, walked up to into its zone, no blow (I_CLOSE's walk alone: the engage test the
** walk's, as it comes into the zone; engaged by another, refused, the world's TE_ENGAGED); beside it already, said so;
** a thing, refused */
static void engage (void)
{
    if ((d = fight_target (&cmd)) == FT_THING) {
        msg ("You can engage only a creature.");
    } else if (!d) {
        msg (lb);                               /* (None of that name it sees: the fight's words) */
    } else if (!(d & FT_CLOSE)) {
        sayf ("\nYou're already engaged with the %s.", cmd.obj.word);
    } else {
        walk_says ((const char*) (W_CLOSE + (d & 0x0F)));   /* ("You close with the giant rat.": an attack's first
                                                **   words, said.txt's FIRST.close, at once) */
        intend_a = d & 0x0F;
        intend2 (I_CLOSE, 1, 0);                /* (Up to it as it moves, no blow) */
    }
}

/* H_SPLIT: two denizens beside it attacked by turns ("attack the rat and the goblin", one line, parts.c's: the parser's
** thing the first, its other the second, a list's, CF_LIST): the first struck at, the other sent with the
** blow (I_ATTACK's split), the world's fighting on turning between them while both stand; the other not beside it, the
** first's an attack alone; the first not beside it, go up to it first */
static void split (void)
{
    static struct cthing first;

    memcpy (&first, &cmd.obj, sizeof first);    /* (The first kept) */
    memcpy (&cmd.obj, &cmd.other, sizeof cmd.obj);
    e = fight_target (&cmd);                    /* (The second, the parser's other) */
    strcpy (lb + 360, cmd.obj.word);
    memcpy (&cmd.obj, &first, sizeof first);    /* (The first) */
    if ((d = fight_target (&cmd)) == FT_THING || !d) {
        if (d) {
            unknown (U_CANT);
        } else {
            msg (lb);
        }
    } else if (d & FT_CLOSE) {
        hub_mem (0, &n, &HUB->folk[((d & 0x0F) - 1) & 7], 1);
        say_no (A_FAR | (n ? A_THEY : 0), cmd.obj.word);    /* ("The rat is out of reach: go up to it first."; a
                                                **   person's "them", 2026-11-17) */
    } else {
        if (e == FT_THING || (e & FT_CLOSE) || !((e ^ d) & 0x0F)) {
            e = 0;                              /* (No other foe beside it: the first alone) */
        } else {
            hub_map (0);
            sayf ("\nYou strike at the %s and the %s by turns.", HUB->actor[d - 1].name, lb + 360);
        }
        intend_a = d;
        intend2 (I_ATTACK, e, 0);
    }
}

/* A thing thrown a way ("throw the dagger north", "throw the dagger 3 north": the parser's throw with a heading, no
** mark: H_MISSILE's, VB_THROW_DIRECTION's row): its mark that many squares along the line (none said, a dozen: as far
** as it'll go), the world's throw at a place (IO_THROW, the referee's Throwing; stopped short on its line by a wall, a
** door shut, glass, it falls where it's stopped), told: how far it went (way_thrown's) */
static void way_thrown (void);
static void throw_way (void)
{
    if (cmd.dir > H_NW) {
        cmd.dir = HUB->pc_face;                 /* (None said: ahead) */
    }
    n = cmd.n ? cmd.n : 12;
    HUB->ireq.x = HUB->pc_x + head_x[cmd.dir] * n;
    HUB->ireq.y = HUB->pc_y + head_y[cmd.dir] * n;
    HUB->ireq.to = cmd.manner;
    cmd.other.x = 0;                            /* (A way, no mark: its answer way_thrown's, told_as's by it) */
    ideed = I_THROW;
    things (IO_THROW | IO_STEPS, cmd.obj.word);   /* (A deed: its answer way_thrown's, told_as's) */
}

/* A throw a way told (the things' reply in the hub's ireq: throw_way's, or as the reach's steps before it are done,
** main.c's s_kept_end, the command its own): how far it went; else why not (none carried, not a thing to throw), or
** nothing (the reach's step first) */
static void way_thrown (void)
{
    hub_map (0);
    if ((d = HUB->ireq.result) != IR_OK) {
        throw_said (d);
        return;
    }
    n = cmd.n ? cmd.n : 12;
    dx = HUB->ireq.x - HUB->pc_x;
    dy = HUB->ireq.y - HUB->pc_y;
    d = span ();
    sayf ("\nYou throw the %s %s", cmd.obj.word[0] ? cmd.obj.word : "thing", head_name[cmd.dir]);
    if (HUB->ireq.qty == TH_STRAY) {
        sayf (".");                            /* (A body it passed struck on its way: the blow's own words after) */
    } else if (!d) {
        sayf (": it strikes the wall and falls at your feet.");
    } else {
        sayf (HUB->ireq.qty == TH_SHORT ? ", but it falls short, %u square%s off." : d < n ?
            ": it strikes the wall and falls %u square%s off." : ": it lands %u square%s off.", d, d == 1 ? "" : "s");
    }
    handled ();                                 /* (Its time the world's, a light thrown its look in the new light) */
}

/* The character's robbery, a filch (commands.verbs' rob, filch: AX_ROB, AX_FILCH; one17b's, the one-path rewrite's step 9): the
** actor named resolved as an attack's mark is (fight_target's: one it sees, by its name; out of reach the world's to
** refuse), its intent posted (I_ROB, its victim, RB_PURSE a filch), the world's to judge as any robber's
** (wfight.c's s_den_rob) and to tell */
static void rob_go (void)
{
    struct msg m;                               /* (On the C stack: the main RAM's room) */

    if ((d = fight_target (&cmd)) == FT_THING) {
        unknown (U_CANT);
        return;
    }
    if (!d) {
        msg (lb);                               /* (None of that name it sees: the fight's words) */
        return;
    }
    memset (&m, 0, sizeof m);
    m.kind = I_ROB;
    I_ROB_VICTIM (m) = d & 0x0F;
    I_ROB_PURSE (m) = cmd.aux == AX_FILCH ? RB_PURSE : 0;
    hub_map (0);
    if (hub_send (&m)) {
        busy = 1;
        t_prompt (0);
    }
}

/* The character's gift ("give the dagger to the bandit": H_GIVE's, errand.c's errand the thing found first, the sway's
** item its number, iy's high byte a count of a lot; one17c's, the one-path rewrite's step 9): the actor named resolved as
** an attack's mark is (fight_target's), its intent posted (I_GIVE, to it), the world's to judge as any giver's
** (wfetch.c's gift: the receiver's take rule, the giver's Persuasion at the receiver's welcome) and to tell */
static void gift_go (void)
{
    struct msg m;                               /* (On the C stack: the main RAM's room) */

    if ((d = fight_target (&cmd)) == FT_THING) {
        unknown (U_CANT);
        return;
    }
    if (!d) {
        msg (lb);                               /* (None of that name it sees: the fight's words) */
        return;
    }
    memset (&m, 0, sizeof m);
    m.kind = I_GIVE;
    I_GIVE_TO (m) = d & 0x0F;
    hub_map (0);
    I_GIVE_THING (m) = HUB->sway.item;
    I_GIVE_COUNT (m) = HUB->sway.iy >> 8;
    if (hub_send (&m)) {
        busy = 1;
        t_prompt (0);
    }
}

void __fastcall__ s_fights (unsigned char h)
{
    if (h == 0xFD) {
        gift_go ();
    } else if (h == 0xFE) {
        rob_go ();
    } else if (h == H_CHARGE) {
        charge ();
    } else if (h == H_ENGAGE) {
        engage ();
    } else if (h == H_SPLIT) {
        split ();
    } else if (h == 0xFF) {
        way_thrown ();                          /* (A throw a way told as the reach's steps before it were done: main.c's
                                                **   s_kept_end) */
    } else {
        throw_way ();
    }
}
#pragma code-name (pop)
#pragma rodata-name (pop)
#pragma bss-name (pop)

/* H_CHARGE (the plan's batch B1, the fights'): a run at the nearest hostile ahead, a war cry, a blow (part rare_commands's) */
static void do_charge (void)
{
    fights (H_CHARGE);
}

/* H_THROW_WAY (B1's): a thing thrown a way, its mark squares along the line (part rare_commands's) */
static void do_throw_way (void)
{
    fights (H_THROW_WAY);
}

/* H_ENGAGE (B1's): closed with a denizen, into its zone, no blow (part rare_commands's) */
static void do_engage (void)
{
    fights (H_ENGAGE);
}

/* H_SPLIT (B1's): two foes attacked in turn (part rare_commands's) */
static void do_split (void)
{
    fights (H_SPLIT);
}

/* H_SAY (the plan's batch B2, the noise's): words said aloud, heard by their loudness (I_NOISE); H_WAKE (B3's, the
** minds'): oneself woken, a sleeper woken (SW_WAKE); H_TAUNT: a denizen goaded from its post (SW_TAUNT); H_ORATE: a
** speech to all in earshot (P_ORATE).  minds.c's, part self_verbs */
static void do_say (void)
{
    minds (H_SAY);
}

static void do_wake (void)
{
    minds (H_WAKE);
}

static void do_taunt (void)
{
    minds (H_TAUNT);
}

static void do_orate (void)
{
    minds (H_ORATE);
}

/* The denizens' commands, by their handler's number (H_FIGHT ... H_ORATE) */
void __fastcall__ s_dens_do (unsigned h)
{
    switch ((unsigned char) h) {
    case H_CHARGE:
        do_charge ();
        break;
    case H_THROW_WAY:
        do_throw_way ();
        break;
    case H_ENGAGE:
        do_engage ();
        break;
    case H_SPLIT:
        do_split ();
        break;
    case H_SAY:
        do_say ();
        break;
    case H_WAKE:
        do_wake ();
        break;
    case H_TAUNT:
        do_taunt ();
        break;
    case H_ORATE:
        do_orate ();
        break;
    case H_FIGHT:
        if (cmd.action == VB_GRAPPLE_OBJECT) {
            grip_go (cmd.aux);                  /* (A grapple's move: blows.c's, HOUSE.md's grappling) */
            break;
        }
        do_fight ();
        break;
    case H_MISSILE:
        if (cmd.action == VB_THROW_OBJECT && cmd.dir <= H_NW) {
            do_throw_way ();                    /* ("Throw the dagger north": a way, not a mark, B1's) */
            break;
        }
        do_missile ();
        break;
    case H_DISENGAGE:                           /* (Away from the foes engaging it, the book's disengage; a flight at a
                                                **   run once free: the world's) */
        intend2 (I_DISENGAGE, cmd.dir, cmd.action == VB_FLEE);
        break;
    default:                                    /* (H_SWAY: a denizen swayed, an ally asked, a name given: the denizens'
                                                **   sway the verb's, SW_*; H_GIVE: a gift, the market, entertaining:
                                                **   part trade's whole, 2026-11-02) */
        if ((unsigned char) h != H_GIVE && cmd.aux >= AX_ROB) {
            fights (0xFE);                      /* (A robbery, a filch: the character's intent, the world's to judge, as
                                                **   any robber's: one17b's) */
        } else if (errand ()) {                 /* (A thing to fetch found first, a gift's: part trade's, slice 4.8's) */
            if ((unsigned char) h == H_GIVE) {
                fights (0xFD);                  /* (A gift: the character's intent, the world's to judge, as any giver's:
                                                **   one17c's) */
            } else {
                deal (cmd.aux);
            }
        }
    }
}

#pragma code-name (pop)
#pragma rodata-name (pop)
