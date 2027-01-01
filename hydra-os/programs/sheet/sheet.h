/*
** sheet.h - what sheet's parts share: cells.c (the cells, in the task's RAM banks, and what's worked out again), eval.c
** (formulas: read into a short form, and worked out), show.c (a cell's value as text), bank.s (the quick parts) and sheet.c
** (the files, and the program), in main RAM; and its bank programs (the C kit's bankprog.h), loaded for the screen:
** bank/sheetscr (the screen, its keys and its menu), bank/sheetops (the changes, undone too) and bank/sheetio (a file saved).
**   A bank program is at $8000, where the cells come too.  So it has what's in a bank by way of functions in main RAM, which
** give it its own bank back: b_look (), for look ().  What they're given and give is in main RAM.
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
#define K_DEAD      6           /* A formula given up, still in their list (sweep's) */
#define K_UNDO      7           /* What there was before a change (sheetops's) */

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
#define E_REF       8           /* (#ref in a formula: a cell that has been taken out) */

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

/* cells.c */
extern unsigned         gen;            /* The change this is */
extern unsigned char    code[CODE_MAX]; /* A formula's short form, its length ... */
extern unsigned         clen;
extern ref              forms;          /* The formulas, the newest first */
extern unsigned char    urgent;         /* <> 0: a change is put back, and may have the bank that's kept for it */
extern unsigned char    worth;          /* <> 0: a formula that's put over another comes to the same: its value is kept */
extern unsigned char    sbank;          /* The bank a sum's worked out in */
extern unsigned char    tmp[256];       /* What's on its way from one bank to another: a cell worked out, or shown; and a
                                        **   number that's read */
extern unsigned         ncells;
extern unsigned char    ncols;          /* The columns and the rows that have ever had a cell */
extern unsigned         nrows;

int cells_init (void);                  /* 0; or -1: no room */
void cells_clear (void);                /* The sheet emptied */
void keepspare (void);                  /* A bank kept for urgent */
ref __fastcall__ take (unsigned n);     /* A piece for n bytes (its kind is to be written): 0: no room */
void __fastcall__ give (ref r);         /* A piece given up */
int __fastcall__ put (unsigned row, const char* text);  /* lcol, row = text ("": emptied): 0; -1: no room */
ref __fastcall__ block (unsigned row);  /* The index of lcol and row, made if there's none: 0: no room */
void __fastcall__ move (unsigned row, unsigned char col, unsigned to);  /* The cell at lcol and row to col and to, which is
                                        **   empty, and has its index */
void sweep (void);                      /* The formulas given up out of forms */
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
void __fastcall__ o_num (unsigned n);
void __fastcall__ o_letters (unsigned char c);              /* Column c's */
void flush (void);
char* __fastcall__ letters (char* b, unsigned char c);      /*   at b */
const char* __fastcall__ saying (const char* a, const char* b, const char* c);      /* "sheet: ", and them */
void busy (void);                       /* (Something's at work: said, if it takes long) */

/* ---- What the bank programs share, in main RAM */

extern char             text[TEXT_MAX + 1];     /* What's typed, or put in a cell */
extern char             has[TEXT_MAX + 1];      /* What a cell has (typed's) */
extern char             path[HY_PATH_MAX + 1];  /* The file ("": it has no name yet) */
extern char             last1[10];      /* The terminal's move to its last line, for busy */
extern unsigned         told;           /* When the work started; 0: it's been said */
extern const char*      said;           /* The message (0: none) */
extern unsigned char    cc;             /* The chosen cell */
extern unsigned         cr;
extern unsigned char    lc, rc;         /* The first and the last column that are shown */
extern unsigned char    bc1, bc2;       /* A block: its columns ... */
extern unsigned         br1, br2;       /*   and its rows */
extern unsigned         amount;          /* How many lines, or a column's width or decimals */
extern unsigned         ver, saved;     /* Which version the sheet is, and the one that's in the file */
extern ref              undone[2];      /* What's kept of the changes (sheetops's lists): to undo, to redo */

/* A file that's read: buf has bufn bytes of it, bufat of them taken */
extern unsigned char    buf[256];
extern unsigned         bufn, bufat;
extern unsigned char    ended;          /* <> 0: there are no more */
unsigned char byte (void);              /* The next (0: none) */
unsigned char __fastcall__ iscsv (const char* name);    /* Is a file of this name CSV? */
char* __fastcall__ newname (const char* name);          /* The name a file's written under, till it's whole */

/* What act does (its answer is R_*, and the cell to go to goc and gor) */
#define A_PUT       0           /* text in the chosen cell */
#define A_EMPTY     1           /* The block emptied */
#define A_COPY      2           /*   copied to the chosen cell on */
#define A_DOWN      3           /*   its first row copied to the rest */
#define A_RIGHT     4           /*   its first column */
#define A_INSROW    5           /* amount rows put in above the chosen cell */
#define A_INSCOL    6           /*   columns, before it */
#define A_DELROW    7           /*   rows taken out, from it on */
#define A_DELCOL    8
#define A_WIDTH     9           /* The chosen cell's column: its width is amount */
#define A_PLACES    10          /*   its decimals */
#define A_UNDO      11
#define A_REDO      12
#define A_OPEN      13          /* The file text read, in this sheet's place: relaid <> 0: it's that one, or none at all */
#define A_SAVE      14          /* The file text written; the sheet's from now on (path), if it isn't a copy: a CSV file made
                                **   of one that's a sheet.  amount <> 0: a CSV file has formulas, not what they come to */
#define A_HELP      15          /* The help's text on the screen */
#define A_KIND      16          /* Is the file text CSV, and the sheet one with formulas? (1, 0) */
#define A_READ      17          /* A CSV file that's open read into the sheet: 0, or what's wrong (L_*) in line amount */
#define A_PRINT     18          /* The sheet written to ofd as CSV, as amount says */

#define R_OK        0
#define R_ROOM      1           /* No room: as it was before */
#define R_EDGE      2           /* It'd go past the last row or column */
#define R_LONG      3           /* A formula would be too long */
#define R_NONE      4           /* There's nothing to undo */
#define R_NAME      5           /* Done, but it has no such function ... */
#define R_READ      6           /*   it can't be read */
#define R_SAID      7           /* said says why it isn't done */
#define R_LOST      8           /* Undone, but for want of room some cells are lost */
#define R_COPY      9           /* Saved, as a copy */

#define L_CELL      1           /* A line that isn't a cell */
#define L_ROOM      2           /* No room for it */
#define L_LONG      3           /* Text of over TEXT_MAX */
#define L_EDGE      4           /* A cell past the last column or row */

unsigned char __fastcall__ act (unsigned char what);
#define KIN         ((unsigned) act + (unsigned) path)      /* (Where things are in this sheet) */
extern unsigned char    goc;
extern unsigned         gor;
extern unsigned         first, final;   /* The rows it changed cells in */
extern unsigned char    relaid;         /* <> 0: the columns too */

/* A bank program's way to what uses a bank (bank.s) */
void __fastcall__ b_typed (unsigned char c, unsigned r);        /* has = the cell's text, as typed */
unsigned char __fastcall__ b_altered (unsigned r);              /* Did one of row r's that's shown change at gen? */
const char* __fastcall__ b_shown (unsigned r, unsigned char width);     /* show's, in main RAM */
void __fastcall__ b_fetch (unsigned char* to, ref r, unsigned n);       /* n bytes from a piece ... */
void __fastcall__ b_store (ref r, const unsigned char* from, unsigned n);   /*   and to one */
ref __fastcall__ b_take (unsigned n);
void __fastcall__ b_give (ref r);
void b_sweep (void);
ref __fastcall__ b_block (unsigned row);
void __fastcall__ b_move (unsigned row, unsigned char col, unsigned to);
int __fastcall__ b_put (unsigned row, const char* text);
void b_work (void);
ref __fastcall__ b_look (unsigned row);

#endif
