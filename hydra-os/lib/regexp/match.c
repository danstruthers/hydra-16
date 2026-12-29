/*
** match.c - where a line matches (regexp.h: re_match), and its ( )s: test.c's machine, each state with where the match
** it's part of started, and where its ( )s start and end.  Of those that start first, the longest; its ( )s as if e1 of
** e1|e2 were tried first, and as many of e* as can be.
*/

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "regexp.h"

unsigned re_pos[2 * RE_SUBS_MAX];

struct todo {
    struct re_state*    s;          /* A state still to be added; NULL: this instead: ... */
    unsigned char       slot;       /*   where the line was ... */
    unsigned            old;        /*   put back */
};

static struct re_state** lista;     /* The states it can be in at once, now and after the next character ... */
static struct re_state** listb;
static unsigned* posa;              /*   and each one's positions, slots of them */
static unsigned* posb;
static struct todo* todo;
static unsigned char room, roomslots;   /* (The states, and slots, there's memory for) */

static struct re_state** list;      /* The one being made ... */
static unsigned* poss;              /*   its positions ... */
static unsigned char n;             /*   how many are on it ... */
static unsigned step;               /*   the step it's for ... */
static unsigned cur[2 * RE_SUBS_MAX];   /*   the positions of the one being added ... */
static unsigned char slots, size;   /*   (how many, and their bytes) ... */
static unsigned char found;         /*   and <> 0: there's a match, in re_pos */

/* State s onto the list with cur, or those it goes to without a character */
static void add (register struct re_state* s, unsigned pos, unsigned len)
{
    unsigned k = 0;
    unsigned char slot;

    for (;;) {
        if (s && s->mark != step) {
            s->mark = step;
            if (s->c < P_BOL || (s->c >= P_SET && s->c < S_SAVE)) {
                list[n] = s;
                memcpy (poss + n * slots, cur, size);
                ++n;
            } else if (s->c == S_SPLIT) {
                todo[k++].s = s->out1;
                s = s->out;
                continue;
            } else if (s->c == S_MATCH) {
                if (!found || cur[0] <= re_pos[0]) {
                    found = 1;
                    memcpy (re_pos, cur, size);
                    re_pos[1] = pos;
                }
            } else if (s->c >= S_SAVE) {
                slot = s->c - S_SAVE;
                todo[k].s = 0;
                todo[k].slot = slot;
                todo[k++].old = cur[slot];
                cur[slot] = pos;
                s = s->out;
                continue;
            } else if (s->c == P_BOL ? pos == 0 : pos == len) {
                s = s->out;
                continue;
            }
        }
        do {
            if (k == 0) {
                return;
            }
            s = todo[--k].s;
            if (s == 0) {
                cur[todo[k].slot] = todo[k].old;
            }
        } while (s == 0);
    }
}

/* Memory for r's states and its slots.  OUT: 0: there isn't */
static unsigned char memory (struct regexp* r)
{
    if (r->nstates <= room && slots <= roomslots) {
        return 1;
    }
    free (lista);
    free (posa);
    free (todo);
    if (r->nstates > room) {
        room = r->nstates;
    }
    if (slots > roomslots) {
        roomslots = slots;
    }
    lista = malloc (2 * room * sizeof (struct re_state*));
    posa = malloc (2 * room * roomslots * sizeof (unsigned));
    todo = malloc ((2 * room + 1) * sizeof (struct todo));
    if (!lista || !posa || !todo) {
        return 0;
    }
    listb = lista + room;
    posb = posa + room * roomslots;
    return 1;
}

unsigned char re_match (struct regexp* r, const char* s, unsigned len, unsigned from)
{
    struct re_state** cl;
    struct re_state** t;
    unsigned* q;
    register struct re_state* st;
    const char* p;
    unsigned pos = from, sc;
    unsigned char cn = 0, i, c;

    slots = 2 * (r->nsubs + 1);
    size = slots * sizeof (unsigned);
    found = 0;
    if (!memory (r)) {
        return 0;
    }
    memset (re_pos, 0xFF, sizeof re_pos);
    n = 0;
    re_next (r);
    step = r->step;
    list = cl = lista;
    poss = posa;
    for (;;) {
        if (cn == 0) {
            if (found) {
                return 1;
            }
            if (r->first) {                             /* (None yet: on to the first that can start one) */
                if ((p = re_seek (r, s + pos, len - pos)) == 0) {
                    return 0;
                }
                pos = p - s;
            }
        }
        if (!found) {                                   /* (One may start anywhere, till there's one) */
            memset (cur, 0xFF, size);
            cur[0] = pos;
            add (r->start, pos, len);
        }
        if (pos == len) {
            return found;
        }
        c = s[pos];
        if (r->fold) {
            c = tolower (c);
        }
        ++pos;
        cn = n;
        n = 0;
        re_next (r);
        step = r->step;
        t = cl;
        q = poss;
        if (cl == lista) {
            list = cl = listb;
            poss = posb;
        } else {
            list = cl = lista;
            poss = posa;
        }
        for (i = 0; i < cn; ++i, ++t, q += slots) {
            if (found && q[0] > re_pos[0]) {            /* (One that starts after the match there is) */
                continue;
            }
            st = *t;
            sc = st->c;
            if (sc == c || sc == P_ANY || (sc >= P_SET && (r->sets[sc - P_SET][c >> 3] & (1 << (c & 7))))) {
                memcpy (cur, q, size);
                add (st->out, pos, len);
            }
        }
        cn = n;
    }
}
