/*
** comp.c - an expression compiled (regexp.h: re_comp): postfix first, with each "then" made an item, then the machine
** of states from that (Thompson's).
*/

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "regexp.h"

/* A piece of the machine as it's built: its start, and the out pointers still to be set (a list through them) */
typedef union outs {
    union outs*         next;
    struct re_state*    s;
} outs;
struct frag {
    struct re_state*    start;
    outs*               out;
};

static unsigned post[RE_POST_MAX];
static unsigned char npost, nsets, ngroups, folded, grouped;
static unsigned char sets[RE_SETS_MAX][32];
static struct re_state* states;
static unsigned char nstates;
static const char* wrong;           /* Why it isn't one (the first reason), or NULL */

static void bad (const char* why)
{
    if (wrong == 0) {
        wrong = why;
    }
}

static void emit (unsigned p)
{
    if (npost == RE_POST_MAX) {
        bad ("too long");
        return;
    }
    post[npost++] = p;
}

/* A set, from re (at its [) to its ]: its item.  A ] first is one of it; - between two is a range */
static unsigned set (const char** rp)
{
    const char* r = *rp + 1;
    unsigned char* s;
    unsigned char neg = 0, first = 1, i;
    unsigned c, lo, hi;

    if (nsets == RE_SETS_MAX) {
        bad ("too many sets");
        nsets = 0;
    }
    s = sets[nsets];
    memset (s, 0, 32);
    if (*r == '^') {
        neg = 1;
        ++r;
    }
    while (*r && (*r != ']' || first)) {
        first = 0;
        if (*r == '\\' && r[1]) {
            ++r;
        }
        lo = hi = (unsigned char) *r;
        if (r[1] == '-' && r[2] && r[2] != ']') {
            r += 2;
            if (*r == '\\' && r[1]) {
                ++r;
            }
            hi = (unsigned char) *r;
        }
        for (c = lo; c <= hi; ++c) {
            s[c >> 3] |= 1 << (c & 7);
        }
        ++r;
    }
    if (*r != ']') {
        bad ("no ]");
        --r;                                            /* (The caller goes on past it: at the end) */
    }
    if (folded) {                                       /* (A line's characters are folded too) */
        for (c = 'A'; c <= 'Z'; ++c) {
            if (s[c >> 3] & (1 << (c & 7))) {
                s[(c + 32) >> 3] |= 1 << ((c + 32) & 7);
            }
        }
    }
    if (neg) {
        for (i = 0; i < 32; ++i) {
            s[i] = ~s[i];
        }
    }
    *rp = r;
    return P_SET + nsets++;
}

static void topost (const char* re)
{
    static struct {
        unsigned char nalt, natom, group;
    } paren[RE_DEPTH_MAX];
    unsigned char depth = 0, nalt = 0, natom = 0;
    unsigned c;

    for (; *re && !wrong; ++re) {
        switch (*re) {
        case '(':
            if (natom > 1) {
                --natom;
                emit (P_CAT);
            }
            if (depth == RE_DEPTH_MAX) {
                bad ("too deep");
                break;
            }
            paren[depth].nalt = nalt;
            paren[depth].natom = natom;
            paren[depth].group = ngroups < RE_SUBS_MAX ? ++ngroups : RE_SUBS_MAX;
            ++depth;
            nalt = natom = 0;
            continue;
        case '|':
            if (natom == 0) {
                bad ("nothing before |");
                break;
            }
            while (--natom > 0) {
                emit (P_CAT);
            }
            ++nalt;
            continue;
        case ')':
            if (depth == 0) {
                bad ("no (");
                break;
            }
            if (natom == 0) {
                bad ("nothing in ( )");
                break;
            }
            while (--natom > 0) {
                emit (P_CAT);
            }
            for (; nalt > 0; --nalt) {
                emit (P_ALT);
            }
            --depth;
            if (grouped && paren[depth].group < RE_SUBS_MAX) {
                emit (P_GROUP + paren[depth].group);
            }
            nalt = paren[depth].nalt;
            natom = paren[depth].natom + 1;
            continue;
        case '*':
        case '+':
        case '?':
            if (natom == 0) {
                bad ("nothing before *, + or ?");
                break;
            }
            emit (*re == '*' ? P_STAR : *re == '+' ? P_PLUS : P_QUEST);
            continue;
        case '.':
            c = P_ANY;
            break;
        case '^':
            c = P_BOL;
            break;
        case '$':
            c = P_EOL;
            break;
        case '[':
            c = set (&re);
            break;
        case '\\':
            if (re[1]) {
                ++re;
                if (*re == 'n') {
                    c = '\n';
                    break;
                }
            }
            /* Fall through */
        default:
            c = (unsigned char) *re;
            if (folded) {
                c = tolower (c);
            }
            break;
        }
        if (wrong) {
            return;
        }
        if (natom > 1) {
            --natom;
            emit (P_CAT);
        }
        emit (c);
        ++natom;
    }
    if (wrong) {
        return;
    }
    if (depth) {
        bad ("no )");
    }
    if (nalt && natom == 0) {
        bad ("nothing after |");
    }
    if (natom) {
        while (--natom > 0) {
            emit (P_CAT);
        }
    }
    for (; nalt > 0; --nalt) {
        emit (P_ALT);
    }
}

/* ---- The machine, from the postfix */

static struct re_state* state (unsigned c, struct re_state* out, struct re_state* out1)
{
    register struct re_state* s = &states[nstates++];

    s->c = c;
    s->out = out;
    s->out1 = out1;
    s->mark = 0;
    return s;
}

static outs* one (struct re_state** p)
{
    outs* l = (outs*) p;

    l->next = 0;
    return l;
}

static void patch (outs* l, struct re_state* s)
{
    outs* next;

    for (; l; l = next) {
        next = l->next;
        l->s = s;
    }
}

static outs* append (outs* l1, outs* l2)
{
    outs* l = l1;

    while (l->next) {
        l = l->next;
    }
    l->next = l2;
    return l1;
}

static struct re_state* build (void)
{
    struct frag* stack;
    register struct frag* sp;
    struct frag e1, e2;
    struct re_state* s;
    unsigned char i;
    unsigned p;

    if (npost == 0) {                                   /* (An empty expression: every line) */
        return state (S_MATCH, 0, 0);
    }
    if ((sp = stack = malloc (npost * sizeof (struct frag))) == 0) {
        bad ("out of memory");
        return 0;
    }
    for (i = 0; i < npost; ++i) {
        p = post[i];
        switch (p) {
        case P_CAT:
            e2 = *--sp;
            e1 = *--sp;
            patch (e1.out, e2.start);
            sp->start = e1.start;
            sp->out = e2.out;
            break;
        case P_ALT:
            e2 = *--sp;
            e1 = *--sp;
            sp->start = state (S_SPLIT, e1.start, e2.start);
            sp->out = append (e1.out, e2.out);
            break;
        case P_QUEST:
            e1 = *--sp;
            s = state (S_SPLIT, e1.start, 0);
            sp->start = s;
            sp->out = append (e1.out, one (&s->out1));
            break;
        case P_STAR:
            e1 = *--sp;
            s = state (S_SPLIT, e1.start, 0);
            patch (e1.out, s);
            sp->start = s;
            sp->out = one (&s->out1);
            break;
        case P_PLUS:
            e1 = *--sp;
            s = state (S_SPLIT, e1.start, 0);
            patch (e1.out, s);
            sp->start = e1.start;
            sp->out = one (&s->out1);
            break;
        default:
            if (p > P_GROUP && p < S_SAVE) {            /* A ( )'s: where it starts saved, then it, then its end */
                e1 = *--sp;
                p = S_SAVE + 2 * (p - P_GROUP);
                sp->start = state (p, e1.start, 0);
                s = state (p + 1, 0, 0);
                patch (e1.out, s);
            } else {
                s = state (p, 0, 0);
                sp->start = s;
            }
            sp->out = one (&s->out);
            break;
        }
        ++sp;
    }
    e1 = *--sp;
    patch (e1.out, state (S_MATCH, 0, 0));
    free (stack);
    return e1.start;
}

const char* re_comp (register struct regexp* r, const char* re, unsigned char fold, unsigned char subs)
{
    unsigned char i, n = 1;

    npost = nsets = ngroups = nstates = 0;
    wrong = 0;
    folded = fold;
    grouped = subs;
    topost (re);
    if (wrong) {
        return wrong;
    }
    for (i = 0; i < npost; ++i) {                       /* (Its states: one each, but two a ( ), none for "then") */
        if (post[i] != P_CAT) {
            ++n;
            if (post[i] > P_GROUP && post[i] < S_SAVE) {
                ++n;
            }
        }
    }
    r->sets = 0;
    if ((states = malloc (n * sizeof (struct re_state))) == 0 || (nsets && (r->sets = malloc (nsets * 32)) == 0)) {
        return "out of memory";
    }
    memcpy (r->sets, sets, nsets * 32);
    r->states = states;
    r->start = build ();
    r->nstates = nstates;
    r->nsubs = subs ? (ngroups < RE_SUBS_MAX ? ngroups : RE_SUBS_MAX - 1) : 0;
    r->fold = fold;
    r->step = 0;
    r->first = 0;
    if (!wrong && r->start->c < 0x100) {
        r->first = r->start->c;
    }
    return wrong;
}

void re_next (register struct regexp* r)
{
    unsigned char i;

    if (++r->step == 0) {
        for (i = 0; i < r->nstates; ++i) {
            r->states[i].mark = 0;
        }
        r->step = 1;
    }
}

const char* re_seek (struct regexp* r, register const char* s, unsigned len)
{
    unsigned char c = r->first;
    const char* end;

    if (!r->fold || !isalpha (c)) {
        return memchr (s, c, len);
    }
    for (end = s + len; s != end; ++s) {
        if ((*s | 0x20) == c) {                         /* (A letter, large or small: nothing else is that | $20) */
            return s;
        }
    }
    return 0;
}
