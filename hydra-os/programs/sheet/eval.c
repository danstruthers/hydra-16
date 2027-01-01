/*
** eval.c - sheet's formulas.  compile reads one into a short form, in which what a sum's of comes before it, so working it
** out needs no going back; its operators wait in a list, not in calls, so brackets can go as deep as a cell is long.  They
** are calc's expressions, with cells, blocks of them, text, and what's compared: the lowest first, = <> < > <= >=, + -,
** * / %, - (before one: -2^2 is -4), ^.
**   eval works one out in sbank, value after value: a value's kind, its length, and it (sheet.h's V_*).  What goes wrong
** is a value too (V_ERR), so an if passes over the one it doesn't choose.
*/

#include <string.h>
#include "sheet.h"

#pragma static-locals (on)

/* The functions: of one number (calc's, the library's), and the others */
enum {
    F_SQRT, F_EXP, F_LOG, F_SIN, F_COS, F_TAN, F_ATAN, F_ABS, F_FLOOR, F_TRUNCATE, F_FIB, F_NUMERATOR, F_DENOMINATOR,
    F_RATIONAL, F_RANDOM, F_RE, F_IM, F_NOT, F_ROUND, F_GCD, F_POW, F_COMPLEX, F_FIXED, F_IF, F_AND, F_OR,
    F_SUM, F_AVERAGE, F_MIN, F_MAX, F_COUNT,                /* (Those that take blocks: F_SUM on) */
    F_PI, F_E, F_I, F_NONE
};
static const char names[] =
    "sqrt\0exp\0log\0sin\0cos\0tan\0atan\0abs\0floor\0truncate\0fib\0numerator\0denominator\0"
    "rational\0random\0re\0im\0not\0round\0gcd\0pow\0complex\0fixed\0if\0and\0or\0"
    "sum\0average\0min\0max\0count\0"
    "pi\0e\0i\0";
typedef int __fastcall__ (*fn1) (num_t* dst, unsigned room, const num_t* a);
static const fn1 fns[] = {
    num_sqrt, num_exp, num_log, num_sin, num_cos, num_tan, num_atan, num_abs, num_floor, num_truncate, num_fib,
    num_numerator, num_denominator, num_to_rational, num_random
};

/* What waits in compile's list: an operator (C_ADD ...), or */
#define O_PAREN     0x40        /* ( ... */
#define O_CALL      0x80        /*   a function and its (: F_* */
#define O_BEFORE    0xC0        /* A function with none (sqrt 2): F_* */

#define DATA        2           /* A value: its kind, its length, then it */
#define BOTTOM      (HY_BANK_WINDOW + 0x100)    /* (Below: show's) */
#define LIMIT       (HY_BANK_WINDOW + 0x2000 - 600)

unsigned lrow;
unsigned char* st;

#define DEPTH       100         /* How deep a formula's brackets go */
static unsigned char ops[DEPTH];
static unsigned char args[DEPTH];
static unsigned char on;
static unsigned char* sp[DEPTH];
static unsigned char sn;
static unsigned char* tp;               /* Where the next value goes */
static const num_t ten[1] = { 10 };
#define word        ((char*) tmp)

/* ---- Reading one */

static unsigned char __fastcall__ alnum (char c)
{
    return (c >= '0' && c <= '9') || ((c | 0x20) >= 'a' && (c | 0x20) <= 'z');
}

#define digit(c)    ((unsigned char) ((c) - '0') < 10)
#define letter(c)   ((unsigned char) (((c) | 0x20) - 'a') < 26)

const char* __fastcall__ cellname (const char* s)
{
    static unsigned char c, n;
    static unsigned r;

    if (*s == '$') {
        ++s;
    }
    if (!letter (*s)) {
        return 0;
    }
    c = (*s++ | 0x20) - 'a';
    if (letter (*s)) {
        c = (c + 1) * 26 + ((*s++ | 0x20) - 'a');
    }
    if (*s == '$') {
        ++s;
    }
    r = 0;
    for (n = 0; digit (*s); ++n) {
        if (n == 3) {
            return 0;
        }
        r = r * 10 + (*s++ - '0');
    }
    if (r == 0 || c >= COLS || alnum (*s) || *s == '_' || *s == '(') {
        return 0;
    }
    lcol = c;
    lrow = r - 1;
    return s;
}

static void __fastcall__ emit (unsigned char c)
{
    if (clen < CODE_MAX) {
        code[clen] = c;
    }
    ++clen;
}

static void emitword (unsigned w)
{
    emit (w);
    emit (w >> 8);
}

/* An operator's rank */
static unsigned char __fastcall__ rank (unsigned char op)
{
    if (op >= O_BEFORE) {
        return 4;
    }
    if (op >= O_PAREN) {
        return 0;
    }
    if (op >= C_EQ) {
        return 1;
    }
    if (op == C_NEG) {
        return 4;
    }
    return op < C_MUL ? 2 : op < C_POW ? 3 : 5;
}

/* What waits with a rank of r or more, written */
static void __fastcall__ unwind (unsigned char r)
{
    static unsigned char op;

    while (on && rank (ops[on - 1]) >= r) {
        op = ops[--on];
        if (op >= O_BEFORE) {
            emit (C_CALL);
            emit (op - O_BEFORE);
            emit (1);
        } else {
            emit (op);
        }
    }
}

static unsigned char __fastcall__ wait (unsigned char op)
{
    if (on == DEPTH) {
        return 0;
    }
    args[on] = 1;
    ops[on++] = op;
    return 1;
}

/* A number at s: what's after it; 0: there isn't one */
static const char* __fastcall__ number (register const char* s)
{
    static char* end;
    static unsigned char n, own;
    static int len;

    own = *s == '#';
    n = 0;
    if (own) {                                              /* (A base of its own: as far as it goes) */
        while (s[n] && strchr (" (),*^%", s[n]) == 0) {
            word[n] = s[n];
            ++n;
        }
    } else {
        while (digit (s[n]) || s[n] == '.' || s[n] == '_') {
            word[n] = s[n];
            ++n;
        }
        if (s[n] == 'i') {
            word[n++] = 'i';
        }
    }
    word[n] = 0;
    emit (C_NUM);
    emit (0);
    if (clen > CODE_MAX - NUM_ROOM) {
        return 0;
    }
    len = own ? 0 : plain (word);
    if (len == 0) {
        len = num_parse (code + clen, NUM_ROOM, word, "d", own ? &end : 0);
        if (len < 0) {
            return 0;
        }
    }
    code[clen - 1] = len;
    clen += len;
    return s + (own ? (unsigned char) (end - word) : n);
}

/* A name at s: its F_*, and *end after it */
static unsigned char __fastcall__ name (register const char* s, const char** end)
{
    static unsigned char f, n;
    register const char* p = names;

    for (f = 0; f < F_NONE; ++f) {
        for (n = 0; p[n] && (s[n] | 0x20) == p[n]; ++n) {
        }
        if (p[n] == 0 && !alnum (s[n]) && s[n] != '_') {
            *end = s + n;
            return f;
        }
        p += strlen (p) + 1;
    }
    return F_NONE;
}

/* Has function f this many arguments? */
static unsigned char __fastcall__ right (unsigned char f, unsigned char n)
{
    if (f >= F_AND) {
        return 1;
    }
    if (f == F_IF) {
        return n == 3;
    }
    if (f == F_ROUND) {
        return n < 3;
    }
    return n == (f > F_ROUND ? 2 : 1);
}

void __fastcall__ compile (register const char* s)
{
    static unsigned char f, op, c1, e, block;
    static unsigned r1;
    const char* q;

    clen = on = 0;
    e = E_FORMULA;
    block = 0;

operand:
    while (*s == ' ') {
        ++s;
    }
    if (*s == '+') {
        ++s;
        goto operand;
    }
    if (*s == '-' || *s == '(') {
        if (!wait (*s == '-' ? C_NEG : O_PAREN)) {
            goto wrong;
        }
        ++s;
        goto operand;
    }
    if (*s == '#' && (s[1] | 0x20) == 'r' && (s[2] | 0x20) == 'e' && (s[3] | 0x20) == 'f') {
        e = E_REF;
        goto wrong;
    }
    if (digit (*s) || *s == '.' || *s == '#') {
        if ((s = number (s)) == 0) {
            goto wrong;
        }
        goto operator;
    }
    if (*s == '"') {
        emit (C_STR);
        r1 = clen;
        emit (0);
        op = 0;
        for (;;) {
            if (*++s == 0) {
                goto wrong;
            }
            if (*s == '"' && *++s != '"') {                 /* (Two: one of them) */
                break;
            }
            emit (*s);
            ++op;
        }
        if (clen > CODE_MAX) {
            goto wrong;
        }
        code[r1] = op;
        goto operator;
    }
    if ((q = cellname (s)) != 0) {
        c1 = lcol;
        r1 = lrow;
        s = q;
        while (*s == ' ') {
            ++s;
        }
        if (*s != ':') {
            emit (C_CELL);
            emit (c1);
            emitword (r1);
            goto operator;
        }
        do {
            ++s;
        } while (*s == ' ');
        if ((s = cellname (s)) == 0 || on == 0 || ops[on - 1] < O_CALL + F_SUM || ops[on - 1] >= O_BEFORE) {
            goto wrong;
        }
        emit (C_BLOCK);
        emit (c1 < lcol ? c1 : lcol);
        emitword (r1 < lrow ? r1 : lrow);
        emit (c1 < lcol ? lcol : c1);
        emitword (r1 < lrow ? lrow : r1);
        block = 1;
        goto operator;
    }
    if (!letter (*s) && *s != '$') {
        goto wrong;
    }
    if ((f = name (s, &q)) == F_NONE) {
        e = E_NAME;
        goto wrong;
    }
    s = q;
    if (f >= F_PI) {
        emit (C_NUM);
        emit (0);
        if (clen > CODE_MAX - NUM_ROOM) {
            goto wrong;
        }
        q = f == F_I ? "1i" : "1";
        r1 = f == F_PI ? num_pi (code + clen, NUM_ROOM) : num_parse (code + clen, NUM_ROOM, q, "d", 0);
        if (f == F_E) {
            r1 = num_exp (code + clen, NUM_ROOM, code + clen);
        }
        code[clen - 1] = r1;
        clen += r1;
        goto operator;
    }
    while (*s == ' ') {
        ++s;
    }
    if (*s == '(') {
        ++s;
        f += O_CALL;
    } else {
        if (!right (f, 1) || f > F_ROUND) {
            goto wrong;
        }
        f += O_BEFORE;
    }
    if (!wait (f)) {
        goto wrong;
    }
    goto operand;

operator:
    while (*s == ' ') {
        ++s;
    }
    op = *s;
    if (op == ')' || op == ',') {
        ++s;
        unwind (1);
        block = 0;
        if (on == 0) {
            goto wrong;
        }
        f = ops[on - 1];
        if (op == ',') {
            if (f == O_PAREN) {
                goto wrong;
            }
            ++args[on - 1];
            goto operand;
        }
        --on;
        if (f != O_PAREN) {
            f -= O_CALL;
            if (!right (f, args[on])) {
                goto wrong;
            }
            emit (C_CALL);
            emit (f);
            emit (args[on]);
        }
        goto operator;
    }
    if (block) {
        goto wrong;
    }
    if (op == 0) {
        unwind (1);
        if (on || clen > CODE_MAX) {
            goto wrong;
        }
        return;
    }
    ++s;
    switch (op) {
        case '+':   op = C_ADD; break;
        case '-':   op = C_SUB; break;
        case '*':   op = C_MUL; break;
        case '/':   op = C_DIV; break;
        case '%':   op = C_MOD; break;
        case '^':   op = C_POW; break;
        case '=':   op = C_EQ + 2; break;
        case '<':
            op = C_EQ + 1;
            if (*s == '=') {
                ++s;
                op = C_EQ + 3;
            } else if (*s == '>') {
                ++s;
                op = C_EQ + 5;
            }
            break;
        case '>':
            op = C_EQ + 4;
            if (*s == '=') {
                ++s;
                op = C_EQ + 6;
            }
            break;
        default:
            goto wrong;
    }
    unwind (op == C_POW ? 6 : rank (op));                   /* (2^3^2 is 2^9) */
    if (!wait (op)) {
        goto wrong;
    }
    goto operand;

wrong:
    code[0] = C_ERR;
    code[1] = e;
    clen = 2;
}

/* ---- Working one out */

unsigned char num_wrong (void)
{
    return num_error == NE_DIV0 ? E_DIV0 : num_error == NE_BIG || num_error == NE_ROOM ? E_BIG : E_NUM;
}

/* The value at p: what's wrong ... */
static void __fastcall__ fault (unsigned char* p, unsigned char e)
{
    p[0] = V_ERR;
    p[1] = 1;
    p[DATA] = e;
    tp = p + DATA + 1;
}

/*   or a number, its length n (-1: what's wrong with it) */
static void __fastcall__ result (unsigned char* p, int n)
{
    if (n < 0) {
        fault (p, num_wrong ());
        return;
    }
    p[0] = V_NUM;
    p[1] = n;
    tp = p + DATA + n;
}

/*   or a small one */
static void __fastcall__ small (unsigned char* p, unsigned char n)
{
    p[DATA] = n;
    result (p, 1);
}

/* The value at p, a number's (an empty cell's: 0)?  Else it's what's wrong */
static unsigned char __fastcall__ isnum (register unsigned char* p)
{
    if (p[0] == V_TEXT) {
        fault (p, E_TEXT);
        return 0;
    }
    return p[0] != V_ERR;
}

/* value's value to p */
static void __fastcall__ bring (register unsigned char* p)
{
    memcpy (tmp, vp, vl);
    setbank (sbank);
    p[0] = vt;
    p[1] = vl;
    memcpy (p + DATA, tmp, vl);
}

/* The values at a and b compared: 1, 2 or 4: a's below it, equal, above */
static unsigned char __fastcall__ compare (register unsigned char* a, register unsigned char* b)
{
    static unsigned char n, i, x, y;

    if (a[0] == V_TEXT || b[0] == V_TEXT) {
        if (a[0] == V_NONE) {                               /* (An empty cell: no text) */
            a[1] = 0;
        } else if (a[0] == V_NUM) {
            return 1;
        }
        if (b[0] == V_NONE) {
            b[1] = 0;
        } else if (b[0] == V_NUM) {
            return 4;
        }
        x = a[1];
        y = b[1];
        n = x < y ? x : y;
        for (i = 0; i < n; ++i) {
            x = a[i + DATA];
            y = b[i + DATA];
            if (x >= 'a' && x <= 'z') {
                x -= 0x20;
            }
            if (y >= 'a' && y <= 'z') {
                y -= 0x20;
            }
            if (x != y) {
                return x < y ? 1 : 4;
            }
        }
        x = a[1];
        y = b[1];
        return x < y ? 1 : x == y ? 2 : 4;
    }
    x = num_cmp (a + DATA, b + DATA) + 1;
    return x ? x << 1 : 1;
}

/* sum, average, min, max, count: of sp[at] to sp[sn - 1], their answer at p, over the first */
static unsigned char agg;               /* F_* */
static unsigned count;

/* One more number (value's) */
static unsigned char one (void)
{
    static unsigned char c;

    if (vt != V_NUM) {
        return vt == V_ERR && agg != F_COUNT;
    }
    ++count;
    if (agg == F_COUNT) {
        return 0;
    }
    if (count == 1) {
        bring (acc - DATA);
        return 0;
    }
    setbank (sbank);
    if (agg <= F_AVERAGE) {
        return farop (0) < 0;
    }
    c = farop (4);
    if (c == (agg == F_MIN ? 1 : 0xFF)) {
        setbank (vb);
        bring (acc - DATA);
    }
    return 0;
}

static void __fastcall__ several (unsigned char first)
{
    static unsigned char k, c, c2;
    static unsigned r, r1, r2;
    static ref f;
    register unsigned char* p;

    count = 0;
    acc = tp + DATA;
    for (k = first; k < sn; ++k) {
        p = sp[k];
        if (p[0] != V_BLOCK) {
            vt = p[0];
            vl = p[1];
            vp = p + DATA;
            vb = sbank;
            if (one ()) {
                goto wrong;
            }
            setbank (sbank);
            continue;
        }
        c = p[2];
        r1 = *(unsigned*) (p + 3);
        c2 = p[5];
        r2 = *(unsigned*) (p + 6);
        for (; c <= c2; ++c) {
            for (r = r1; r <= r2; ++r) {
                lcol = c;
                if ((f = look (r)) != 0) {
                    value (f);
                    if (one ()) {
                        goto wrong;
                    }
                } else if (lblk == 0) {
                    r |= 31;                                /* (None in its 32 rows) */
                }
            }
        }
        setbank (sbank);
    }
    p = sp[first];
    if (agg == F_COUNT) {
        result (p, num_from_uint (p + DATA, NUM_ROOM, count));
        return;
    }
    if (count == 0) {
        if (agg == F_AVERAGE) {
            fault (p, E_DIV0);
        } else {
            small (p, 0);
        }
        return;
    }
    if (agg == F_AVERAGE) {
        num_from_uint (tmp, sizeof tmp, count);
        result (p, num_div (p + DATA, NUM_ROOM, acc, tmp));
        return;
    }
    vl = num_size (acc);
    memmove (p + DATA, acc, vl);
    result (p, vl);
    return;

wrong:
    p = sp[first];
    if (vt == V_ERR) {
        k = *vp;
        setbank (sbank);
        fault (p, k);
    } else {
        fault (p, num_wrong ());
    }
}

/* A number of places (at most 60 either way) from p: 0x80: it isn't one */
static signed char __fastcall__ places (unsigned char* p)
{
    long v;

    if (num_to_int (p + DATA, &v) != 0 || v > 60 || v < -60) {
        return -128;
    }
    return v;
}

static void __fastcall__ round (register unsigned char* p, signed char d)
{
    register num_t* x = p + DATA;
    num_t* s = x + 260;                                     /* (10 ^ d, past where the number can come) */
    int n;

    if (d == 0) {
        result (p, num_round (x, NUM_ROOM, x));
        return;
    }
    tmp[0] = d < 0 ? -d : d;
    n = num_pow (s, NUM_ROOM, ten, tmp);
    if (n > 0) {
        n = d < 0 ? num_div (x, NUM_ROOM, x, s) : num_mul (x, NUM_ROOM, x, s);
    }
    if (n > 0) {
        n = num_round (x, NUM_ROOM, x);
    }
    if (n > 0) {
        if (d < 0) {
            n = num_mul (x, NUM_ROOM, x, s);
        } else {
            n = num_div (x, NUM_ROOM, x, s);
            if (n > 0) {
                n = num_to_fixed (x, NUM_ROOM, x, d);
            }
        }
    }
    result (p, n);
}

/* Function f, of the last n values */
static void __fastcall__ call (unsigned char f, unsigned char n)
{
    static unsigned char k, on1, end1;
    register unsigned char* p;
    register unsigned char* q;
    signed char d;

    k = sn - n;
    end1 = k + 1;
    p = sp[k];
    q = sp[k + 1];                                          /* (The second, if there is one) */
    if (f >= F_SUM) {
        agg = f;
        several (k);
        goto end;
    }
    if (f == F_AND || f == F_OR) {
        on1 = f == F_AND;
        for (; k < sn; ++k) {
            q = sp[k];
            if (!isnum (q)) {
                k = q[DATA];
                fault (p, k);
                goto end;
            }
            if ((num_sign (q + DATA) != 0) != (f == F_AND)) {
                on1 = f == F_OR;
            }
        }
        small (p, on1);
        goto end;
    }
    if (!isnum (p)) {
        goto end;
    }
    if (f == F_IF) {
        if (num_sign (p + DATA) == 0) {
            q = sp[k + 2];
        }
        n = q[1] + DATA;
        memmove (p, q, n);
        tp = p + n;
        goto end;
    }
    if (n == 2 && !isnum (q)) {
        fault (p, q[DATA]);
        goto end;
    }
    switch (f) {
        case F_NOT:
            small (p, num_sign (p + DATA) == 0);
            break;
        case F_RE:
        case F_IM:
            result (p, num_part (p + DATA, NUM_ROOM, p + DATA, f == F_IM));
            break;
        case F_ROUND:
            d = 0;
            if (n == 2 && (d = places (q)) == -128) {
                fault (p, E_NUM);
            } else {
                round (p, d);
            }
            break;
        case F_FIXED:
            if ((d = places (q)) < 0) {
                fault (p, E_NUM);
            } else {
                result (p, num_to_fixed (p + DATA, NUM_ROOM, p + DATA, d));
            }
            break;
        case F_GCD:
            result (p, num_gcd (p + DATA, NUM_ROOM, p + DATA, q + DATA));
            break;
        case F_POW:
            result (p, num_pow (p + DATA, NUM_ROOM, p + DATA, q + DATA));
            break;
        case F_COMPLEX:
            result (p, num_complex (p + DATA, NUM_ROOM, p + DATA, q + DATA));
            break;
        default:
            result (p, fns[f] (p + DATA, NUM_ROOM, p + DATA));
    }
end:
    sn = end1;
}

void eval (void)
{
    static unsigned pos;
    static unsigned char op, n;
    static ref r;
    register unsigned char* p;
    register unsigned char* q;

    sn = 0;
    tp = BOTTOM;
    st = BOTTOM;
    setbank (sbank);
    for (pos = 0; pos < clen; ) {
        q = code + pos;
        op = *q;
        if (op < C_CALL) {                                  /* A value */
            if (sn == DEPTH || tp > LIMIT) {
                goto big;
            }
            p = tp;
            sp[sn++] = p;
            if (op <= C_STR) {
                n = q[1] + DATA;
                memcpy (p, q, n);                           /* (C_NUM, C_STR: V_NUM, V_TEXT) */
            } else if (op == C_BLOCK) {
                p[0] = V_BLOCK;
                memcpy (p + DATA, q + 1, 6);
                n = 6 + DATA;
                --pos;
            } else {
                lcol = q[1];
                r = look (*(unsigned*) (q + 2));
                if (r) {
                    value (r);
                    bring (p);
                } else {
                    setbank (sbank);
                    p[0] = V_NONE;
                    p[1] = 1;
                    p[2] = 0;
                }
                n = p[1] + DATA;
                tp = p + n;
                pos += 4;
                continue;
            }
            tp = p + n;
            pos += n;
            continue;
        }
        if (op == C_CALL) {
            if (tp > LIMIT) {
                goto big;
            }
            call (q[1], q[2]);
            pos += 3;
            continue;
        }
        if (op == C_ERR) {
            fault (st, q[1]);
            return;
        }
        ++pos;
        q = sp[sn - 1];
        if (op == C_NEG) {
            if (isnum (q)) {
                result (q, num_neg (q + DATA, NUM_ROOM, q + DATA));
            }
            continue;
        }
        --sn;
        p = sp[sn - 1];
        if (p[0] == V_ERR) {
            tp = p + DATA + 1;
            continue;
        }
        if (q[0] == V_ERR) {
            fault (p, q[DATA]);
            continue;
        }
        if (op >= C_EQ) {
            small (p, (compare (p, q) & op) != 0);
            continue;
        }
        if (p[0] == V_TEXT || q[0] == V_TEXT) {
            fault (p, E_TEXT);
            continue;
        }
        if (op == C_POW) {
            result (p, num_pow (p + DATA, NUM_ROOM, p + DATA, q + DATA));
        } else if (op == C_MOD) {
            if (num_idiv (tp, NUM_ROOM, p + DATA, NUM_ROOM, p + DATA, q + DATA) < 0) {
                result (p, -1);
            } else {
                result (p, num_size (p + DATA));
            }
        } else {
            acc = p + DATA;
            vp = q + DATA;
            vb = sbank;
            result (p, farop (op - C_ADD));
        }
    }
    if (st[0] == V_NONE) {
        st[0] = V_NUM;
    }
    return;

big:
    fault (st, E_BIG);
}
