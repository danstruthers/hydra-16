/*
** sheet.h - what sheet's parts share: cells.c (the cells, in the task's RAM banks, and what's worked out again), eval.c
** (formulas: read into a short form, and worked out), show.c (a cell's value as text), bank.s (the quick parts), screen.c
** (the screen and its keys) and sheet.c (the files, and the program).
*/

#ifndef _SHEET_H
#define _SHEET_H

#include <hydra.h>
#include <num.h>

#define COLS        52          /* A to AZ */
#define ROWS        999
#define TEXT_MAX    200         /* A cell's text, as typed */
#define CODE_MAX    400         /* A formula's short form */
#define NUM_ROOM    255         /* The longest number a cell has, in the stored format; one longer is #big */

/* A cell's name to the program: its bank (one of sheet's, 6 bits) and its place there in 8s (10).  0: none */
typedef unsigned ref;

/* A piece of a bank: its kind, and its size in 8s; the rest by its kind.  (bank.s has these places too) */
#define K_FREE      0           /* The next free one of its size */
#define K_INDEX     1           /* 32 rows of a column: a bit for each formula (4 bytes), then their refs */
#define K_VALUE     2           /* A formula's value, when it's long */
#define K_NUM       3           /* A cell with a number typed in it ... */
#define K_TEXT      4           /*   text ... */
#define K_FORM      5           /*   a formula */

struct cell {
    unsigned char   kind, size;
    unsigned char   col;
    unsigned        row;        /* (From 0) */
    unsigned        chg;        /* The change it last changed at */
    unsigned char   tlen;       /* Its text, as typed: how long */
    unsigned char   vlen;       /* Its value: how long (a K_TEXT's: how much of its text to pass over, a ' or none) */
    unsigned char   vtype;      /* V_* */
    /* A K_NUM's or K_TEXT's text from here (HEAD), then a K_NUM's number */
    ref             next;       /* A formula: the next one ... */
    unsigned        done;       /*   the change it was last seen to at */
    unsigned char   state;      /*   S_* */
    ref             parent;     /*   the cell that's waiting for it */
    unsigned        pos;        /*   how far its own cells have been seen to: in its short form ... */
    unsigned char   bc;         /*   and in a block: the column ... */
    unsigned        br;         /*   the row */
    unsigned        clen;       /*   its short form: how long */
    unsigned char   val[8];     /*   its value, or if it's longer than this its place (a ref) */
    /* Its text from here (FHEAD), then its short form */
};
#define HEAD        10
#define FHEAD       32

/* A value */
#define V_NONE      0           /* An empty cell's */
#define V_NUM       1
#define V_TEXT      2
#define V_ERR       3           /* E_*, a byte */
#define V_BLOCK     4           /* (A block, as a function's argument: its first column and row, and its last) */

#define E_DIV0      1
#define E_CIRCLE    2
#define E_NAME      3
#define E_TEXT      4
#define E_BIG       5
#define E_NUM       6
#define E_FORMULA   7

/* A formula's short form: what's worked out in order, each what it's of before it */
#define C_NUM       1           /* A number: its length, the number */
#define C_STR       2           /* Text: its length, the text */
#define C_CELL      3           /* Its column, its row (2) */
#define C_BLOCK     4           /* The first's column and row, the last's */
#define C_CALL      5           /* A function (F_*), and how many arguments */
#define C_ERR       6           /* It can't be read: why (E_*) */
#define C_ADD       8           /* (The library's own numbers for + - * /, and 8) */
#define C_SUB       9
#define C_MUL       10
#define C_DIV       11
#define C_MOD       12
#define C_POW       13
#define C_NEG       14
#define C_EQ        16          /* (Bits: below 1, equal 2, above 4; then 16) */

/* bank.s */
extern unsigned char    banks[64];      /* Sheet's banks */
extern unsigned char    lcol;           /* look's column */
extern ref              lblk;           /*   the 32 rows its cell is in (0: none there) */
extern unsigned         lchg;           /*   when one of them last changed */
extern unsigned char    vt, vl, vb;     /* value's: its kind, its length, its bank ... */
extern unsigned char*   vp;             /*   and where */
extern num_t*           acc;            /* farop's first number, and its answer's place */

void __fastcall__ setbank (unsigned char b);
unsigned char* __fastcall__ at (ref r);     /* Its place, its bank selected */
ref __fastcall__ look (unsigned row);       /* The cell at lcol and row (0: empty) */
void __fastcall__ value (ref r);            /* Its value: vt, vl, vb and vp (its bank selected) */
int __fastcall__ farop (unsigned char op);    /* acc = acc op the number at vp (its bank vb): its length, or -1.  op 0-3:
                                            **   + - * /; 4: 0xFF, 0 or 1, as acc's below it, equal or above */

unsigned char __fastcall__ plain (const char* s);       /* An ordinary number, 12.50 (9 digits at most), to code + clen:
                                            **   its length; 0: it isn't one (num_parse's, then) */
unsigned char __fastcall__ quick (char* to);            /* And the number at vp to text, all its digits: how long it is,
                                            **   and dot; 0: it isn't one (num_display's, then) */

void nointr (void);                     /* Ctrl-C passed over from now on */

/* Work areas that start as the screen's help (screen.c), which cells_init moves to the first bank, at HELP */
#define LINE        (TEXT_MAX + 12)
#define DEPTH       100         /* How deep a formula's brackets go */
#define HELP        0x1A00      /* (Above the stamps) */
union over {
    char                text[816];
    struct {
        unsigned char   code[CODE_MAX]; /* A formula's short form (bank.s: first) */
        char            line[LINE + 1]; /* A line of a file that's read, and a saved file's new name */
        unsigned char   ops[DEPTH];     /* eval.c's */
        unsigned char   args[DEPTH];
    } b;
};
extern union over       over;
#define code        over.b.code
#define line        over.b.line

/* cells.c */
extern unsigned         gen;            /* The change this is */
extern unsigned         clen;
extern unsigned char    sbank;          /* The bank a sum's worked out in */
extern unsigned char    tmp[256];       /* What's on its way from one bank to another: a cell worked out, or shown; and a
                                        **   number that's read */
extern unsigned         ncells;
extern unsigned char    ncols;          /* The columns and the rows that have ever had a cell */
extern unsigned         nrows;

int cells_init (void);                  /* 0; or -1: no room */
int __fastcall__ put (unsigned row, const char* text);  /* lcol, row = text ("": emptied): 0; -1: no room */
void work (void);                       /* What changed worked out, and what comes of it */

/* eval.c */
extern unsigned char*   st;             /* The value worked out: V_*, its length, and it (in sbank) */

void __fastcall__ compile (const char* s);  /* code, clen = the formula s (after its =) */
const char* __fastcall__ cellname (const char* s);      /* A cell's name at s: lcol and lrow, and what's after it; 0:
                                            **   there isn't one */
extern unsigned         lrow;
void eval (void);                       /* st = code's value */
unsigned char num_wrong (void);         /* E_* for num_error */

/* show.c */
extern unsigned char    decimals[COLS]; /* A column's, 0 to 9; FREE: as many as it takes */
#define FREE        0xFF
extern unsigned         dot;            /* The digits (and a -) before a number's point */
char* __fastcall__ show (unsigned row, unsigned char width);    /* The cell at lcol and row as it's shown, in width
                                            **   characters at most (text: all of it; 0: as many as it
                                            **   takes).  A number's is in sbank */

/* sheet.c */
extern unsigned char    widths[COLS];   /* A column's, in characters */
#define WIDTH       10                  /* ... at the start */
extern int              ofd;            /* What's written goes here (1, but for a file that's saved) */
extern unsigned char    owrong;         /* <> 0: it couldn't all be */

void __fastcall__ o_ch (char c);
void __fastcall__ o_str (const char* s);
void flush (void);
char* __fastcall__ letters (char* b, unsigned char c);      /* Column c's letters, at b */
const char* __fastcall__ saying (const char* a, const char* b, const char* c);      /* "sheet: ", and them */

/* screen.c */
void __fastcall__ screen (const char* name);    /* The keys, till it's to end: the sheet's from file name ("": none) */
void busy (void);                       /* (work is at it: said, if it takes long) */

#endif
