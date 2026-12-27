/*
** regexp.h - regular expressions for the tools in C (grep, sed), Plan 9's regexp(6): a character matches itself, \c
** the character c (\. a dot; \n a new line), . any character, [abc] and [a-z] one of a set, [^abc] one not in it, ^ the
** line's start, $ its end; e* none or more of e, e+ one or more, e? none or one; e1e2 e1 then e2, e1|e2 either; (e) e.
**   An expression is compiled to a machine of states (Thompson's), and a line run through it a character at a time
** with every state it can be in at once: no backtracking, so no expression takes long, and the 6502's stack isn't used
** up.  A program #includes comp.c (re_comp), and test.c (re_test: does a line match?) or match.c (re_match: where,
** and its ( )s), in a .c file of its own.
*/

#ifndef _REGEXP_H
#define _REGEXP_H

#define RE_POST_MAX     128         /* An expression, postfix: its items at most */
#define RE_SETS_MAX     8           /* Its sets ([...]) at most */
#define RE_DEPTH_MAX    16          /* Its ( ) nested this deep at most */
#define RE_SUBS_MAX     10          /* The whole match, and its first nine ( )s */

/* The postfix items: a character (0-255), or one of these.  (A state's c is one of them too, or S_SPLIT or
** S_MATCH) */
#define P_ANY       0x100       /* . */
#define P_BOL       0x101       /* ^ */
#define P_EOL       0x102       /* $ */
#define P_CAT       0x103       /* e1 then e2 */
#define P_ALT       0x104       /* e1 or e2 */
#define P_STAR      0x105       /* e* */
#define P_PLUS      0x106       /* e+ */
#define P_QUEST     0x107       /* e? */
#define P_SET       0x110       /* + n: set n */
#define P_GROUP     0x120       /* + n: ( )s number n (1 on) */
#define S_SAVE      0x140       /* + n: where the line is, into n (2 * g: g's start; 2 * g + 1: its end) */
#define S_SPLIT     0x200       /* Both of out and out1 */
#define S_MATCH     0x201       /* The end: a match */

struct re_state {
    unsigned            c;          /* What it is (above) */
    struct re_state*    out;        /* Where it goes next ... */
    struct re_state*    out1;       /*   (S_SPLIT's other) */
    unsigned            mark;       /* The step it was last put on a list at */
};

struct regexp {
    struct re_state*    start;
    struct re_state*    states;
    unsigned char       (*sets)[32];
    unsigned char       nstates;
    unsigned char       nsubs;      /* Its ( )s (9 at most counted), if they're wanted */
    unsigned char       fold;       /* Large and small letters the same */
    unsigned char       first;      /* The character every match starts with (0: not just one; fold: a small letter) */
    unsigned            step;       /* (re_next's: a line's characters, counted) */
};

/* re compiled into *r (memory of malloc's).  fold: large and small letters the same; subs: its ( )s are wanted.
** OUT: NULL, or why it can't be */
const char* re_comp (struct regexp* r, const char* re, unsigned char fold, unsigned char subs);

/* (test.c's and match.c's: the next step of the machine, each state on a list once a step) */
void re_next (struct regexp* r);

/* (Theirs too: the first of the len characters at s that's r->first, or NULL) */
const char* re_seek (struct regexp* r, const char* s, unsigned len);

/* Does line s (len bytes) match: somewhere in it? */
unsigned char re_test (struct regexp* r, const char* s, unsigned len);

/* The first match in line s (len bytes) from from on, the longest of those that start there: re_from[0] and re_to[0]
** where it starts and ends, [1] on its ( )s' (one that isn't in it: RE_NONE, both).  OUT: 0: there's none */
unsigned char re_match (struct regexp* r, const char* s, unsigned len, unsigned from);
#define RE_NONE     0xFFFF
extern unsigned re_pos[2 * RE_SUBS_MAX];
#define re_from(n)  re_pos[2 * (n)]
#define re_to(n)    re_pos[2 * (n) + 1]

#endif
