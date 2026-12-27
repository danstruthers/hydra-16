/*
** test.c - does a line match (regexp.h: re_test)?  Its ( )s and where it matches aren't kept, so it's the quicker one.
*/

#include <string.h>
#include <ctype.h>
#include "regexp.h"

static struct re_state* lista[RE_POST_MAX + 1];     /* The states it can be in at once: now ... */
static struct re_state* listb[RE_POST_MAX + 1];     /*   and after the next character (then the other way round) */
static struct re_state** list;      /* The one being made ... */
static unsigned char n;             /*   how many are on it ... */
static unsigned step;               /*   the step it's for ... */
static unsigned char matched;       /*   and <> 0: S_MATCH is one of them */

/* State s onto the list, or those it goes to without a character (S_SPLIT's, ^ at the start, $ at the end) */
static void add (register struct re_state* s, unsigned char bol, unsigned char eol)
{
    static struct re_state* todo[2 * (RE_POST_MAX + 1)];
    unsigned k = 0;

    for (;;) {
        if (s && s->mark != step) {
            s->mark = step;
            if (s->c < P_BOL || (s->c >= P_SET && s->c < S_SPLIT)) {
                list[n++] = s;
            } else if (s->c == S_SPLIT) {
                todo[k++] = s->out1;
                s = s->out;
                continue;
            } else if (s->c == S_MATCH) {
                matched = 1;
                return;
            } else if (s->c == P_BOL ? bol : eol) {
                s = s->out;
                continue;
            }
        }
        if (k == 0) {
            return;
        }
        s = todo[--k];
    }
}

unsigned char re_test (struct regexp* r, const char* s, unsigned len)
{
    struct re_state** cl = lista;
    struct re_state** t;
    register struct re_state* st;
    const char* p;
    unsigned pos = 0, sc;
    unsigned char cn = 0, i, c;

    matched = 0;
    n = 0;
    re_next (r);
    step = r->step;
    list = lista;
    for (;;) {
        if (cn == 0 && r->first) {                      /* (None yet: on to the first that can start one) */
            if ((p = re_seek (r, s + pos, len - pos)) == 0) {
                return 0;
            }
            pos = p - s;
        }
        add (r->start, pos == 0, pos == len);           /* (A match may start anywhere) */
        if (matched) {
            return 1;
        }
        if (pos == len) {
            return 0;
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
        list = cl = (cl == lista ? listb : lista);
        for (i = 0; i < cn; ++i, ++t) {
            st = *t;
            sc = st->c;
            if (sc == c || sc == P_ANY || (sc >= P_SET && (r->sets[sc - P_SET][c >> 3] & (1 << (c & 7))))) {
                add (st->out, 0, pos == len);
                if (matched) {
                    return 1;
                }
            }
        }
        cn = n;
    }
}
