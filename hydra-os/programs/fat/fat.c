/*
** fat.c - fat [-l] disk [path ...], fat -c disk path ... to: what's on a card (or its image) that a PC wrote: FAT12, FAT16
** and FAT32, as cards of up to 32 GB come.  And written: fat -w[v] disk path ... [:folder], fat -m disk folder ...,
** fat -d[r] disk path ... (below: Changes).
**   disk is a disk's name in /dev/sd (1: /dev/sd/1/data), or a file that's the image of one.  A path in it goes from its
** root (with a / first, or not), and large and small letters are the same; a file has its long name, and its short one
** (LETTER~1.TXT) is as good.
**   No -c: each path that's a directory is listed (none: the root's), a name a line, a / after a directory's (-l: the
** length and the time too); one that's a file is written.  -c: copied to the last name, as cp -r does it: into it, if it's a
** directory, or to a file or a directory of that name.  A name longer than the Hydra's own can be (31 characters) is
** copied by its short one, and said.
**   What's in the card's first 2 GB can be read (SEEK goes no further): a file that isn't is said ("past the first 2 GB").
** Its status: none, or 1 if something couldn't be read or copied; "not a FAT disk"; "usage".
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <hydra.h>

#define SECTOR      512
#define BUF         2048        /* What's copied at a time */
#define NAME_LONG   256         /* A long name's most, and its 0 */
#define NAME_OWN    31          /* The Hydra's own */
#define DEPTH_MAX   16          /* Directories in one another, copied */
#define DEPTH_IN    10          /* ... to the card (each one open: an fd) */
#define TAILS       2048        /* LETTER~N's Ns */
#define END         0x400000UL  /* The sector past those SEEK can get to: 2 GB */

#define A_READONLY  0x01        /* An entry's attributes: read-only ... */
#define A_LABEL     0x08        /*   the disk's name ... */
#define A_DIR       0x10        /*   a directory ... */
#define A_FILE      0x20        /*   a file (changed since it was backed up) ... */
#define A_LONG      0x0F        /*   and a piece of a long name */

typedef unsigned long num;

/* A place in one: the sector it's at, and what comes after it */
struct place {
    num             cluster;    /* The cluster being read (0: that root) ... */
    unsigned        left;       /*   and its sectors still to read */
    num             sector;     /* The next one */
};

/* An entry's place in a directory */
struct reader {
    struct place    p;
    unsigned char   entry;      /* The next one, in dirsec (16: none left there) */
};

/* A file, or a directory: where it is */
struct node {
    num             first;      /* Its first cluster (0: none; for a directory, FAT12's and FAT16's root) */
    num             size;
    unsigned        date, time;
    unsigned char   dir;
    unsigned char   attr;       /* Its entry's attributes ... */
    num             at;         /*   the sector it's in ... */
    unsigned char   entry;      /*   which one there ... */
    struct reader   from;       /*   and the first of its long name's pieces (none: itself) */
};

static int disk;
static const char* diskname;
static unsigned char bits;      /* A FAT's: 12, 16 or 32 */
static unsigned char per;       /* Sectors in a cluster */
static num fat;                 /* The FAT's first sector ... */
static num root;                /*   the root's (FAT32: its first cluster) ... */
static unsigned rootlen;        /*   how many (FAT32: 0) ... */
static num data;                /*   the first cluster's ... */
static num last;                /*   and the number past the last one's */
static num fatlen;              /* A FAT's sectors ... */
static unsigned char fats;      /*   how many of them there are ... */
static num info;                /*   and FAT32's sector of what's free (0: none) */

static unsigned char sec[SECTOR];       /* The FAT's sector read last ... */
static num insec = 0xFFFFFFFF;          /*   (which it is) */
static unsigned char dirsec[SECTOR];    /*   a directory's ... */
static num indir = 0xFFFFFFFF;
static unsigned char buf[BUF];          /*   and a file's bytes */

static char name[NAME_LONG];    /* An entry's name, as it's shown ... */
static char shortname[13];      /*   and its short one */
static char to[HY_PATH_MAX + 1];
static unsigned char lflag, cflag, wflag, mflag, dflag, rflag, vflag, failed;
static unsigned char changes;   /* <> 0: the card's to be written */

static void usage (void)
{
    fputs ("usage: fat [-l] disk [path ...]\n       fat -c disk path ... to\n"
           "       fat -w[v] disk path ... [:folder]\n       fat -m disk folder ...\n       fat -d[r] disk path ...\n", stderr);
    hy_exits ("usage");
}

static void say (const char* a, const char* b)
{
    fflush (stdout);
    fputs ("fat: ", stderr);
    fputs (a, stderr);
    fputs (": ", stderr);
    fputs (b, stderr);
    fputc ('\n', stderr);
    failed = 1;
}

static const char* why (void)
{
    return _oserror ? _stroserror (_oserror) : strerror (errno);
}

/* The disk can't be used: said, and the end */
static void stop (const char* what)
{
    say (diskname, what);
    hy_exits (strlen (what) > 31 ? "not written" : what);
}

/* ---- The disk */

static const char* wrong;       /* Why what was asked for last couldn't be */

/* n bytes (whole sectors) from sector s to p.  OUT: 0: they can't be read (wrong) */
static unsigned char sectors (num s, unsigned char* p, unsigned n)
{
    int got;

    if (s + ((n + SECTOR - 1) >> 9) > END) {
        wrong = "past the first 2 GB";
        return 0;
    }
    if (lseek (disk, s << 9, SEEK_SET) < 0) {
        wrong = why ();
        return 0;
    }
    while (n) {
        if ((got = read (disk, p, n)) <= 0) {
            wrong = got ? why () : "the disk ends too soon";
            return 0;
        }
        p += got;
        n -= got;
    }
    return 1;
}

static unsigned word (const unsigned char* p)
{
    return *(unsigned*) p;
}

static num dword (const unsigned char* p)
{
    return *(num*) p;
}

static void same (num s);
static void fatflush (void);

/* The FAT's byte n */
static unsigned char fatbyte (num n)
{
    num s = fat + (n >> 9);

    if (s != insec) {
        fatflush ();
        insec = 0xFFFFFFFF;
        if (!sectors (s, sec, SECTOR)) {
            return 0;
        }
        if (changes) {
            same (s);
        }
        insec = s;
    }
    return sec[(unsigned) n & (SECTOR - 1)];
}

/* The cluster after c.  OUT: 0: there's none (wrong: NULL), or it can't be known (wrong) */
static num after (num c)
{
    num n, at;
    unsigned char* p;

    wrong = 0;
    if (bits == 12) {
        at = c + (c >> 1);
        n = fatbyte (at) | ((unsigned) fatbyte (at + 1) << 8);
        n = (c & 1) ? n >> 4 : n & 0xFFF;
        if (n >= 0xFF8) {
            return 0;
        }
    } else {
        at = bits == 16 ? c << 1 : c << 2;
        fatbyte (at);
        p = sec + ((unsigned) at & (SECTOR - 1));
        if (bits == 16) {
            n = word (p);
            if (n >= 0xFFF8) {
                return 0;
            }
        } else {
            n = dword (p) & 0x0FFFFFFF;
            if (n >= 0x0FFFFFF8) {
                return 0;
            }
        }
    }
    if (wrong) {
        return 0;
    }
    if (n < 2 || n >= last) {
        wrong = "damaged";
        return 0;
    }
    return n;
}

/* p at the start of cluster c */
static void enter (register struct place* p, num c)
{
    p->cluster = c;
    p->left = per;
    p->sector = data + (c - 2) * per;
}

/* p at the start of n */
static void begin (register struct place* p, struct node* n)
{
    if (n->first == 0 && n->dir) {
        p->cluster = 0;
        p->left = rootlen;
        p->sector = root;
    } else if (n->first < 2 || n->first >= last) {      /* (Nothing in it, or nonsense) */
        p->cluster = 0;
        p->left = 0;
    } else {
        enter (p, n->first);
    }
}

/* p on to where there's a sector to read.  OUT: 0: there's none (wrong: NULL, or why it can't be known) */
static unsigned char more (register struct place* p)
{
    num c;

    wrong = 0;
    if (p->left == 0) {
        if (p->cluster == 0 || (c = after (p->cluster)) == 0) {
            return 0;
        }
        enter (p, c);
    }
    return 1;
}

/* The disk looked at: what kind it is, and where its parts are */
static void look (void)
{
    static const unsigned char kinds[] = { 0x0C, 0x0B, 0x0E, 0x06, 0x04, 0x01, 0x07 };
    num start = 0, total, size;
    unsigned char i, j;
    unsigned char* p;

    if (!sectors (0, sec, SECTOR)) {
        stop (wrong);
    }
    if (word (sec + 510) != 0xAA55) {
        stop ("not a FAT disk");
    }
    if (sec[0] != 0xEB && sec[0] != 0xE9) {             /* A table of partitions: the first it could be */
        for (i = 0; i < 4 && start == 0; ++i) {
            p = sec + 446 + i * 16;
            for (j = 0; j < sizeof kinds; ++j) {
                if (p[4] == kinds[j]) {
                    start = dword (p + 8);
                }
            }
        }
        if (start == 0) {
            stop ("not a FAT disk");
        }
        if (!sectors (start, sec, SECTOR)) {
            stop (wrong);
        }
    }
    if (memcmp (sec + 3, "EXFAT", 5) == 0) {
        stop ("exFAT: format it as FAT32");
    }
    per = sec[13];
    if (word (sec + 510) != 0xAA55 || (sec[0] != 0xEB && sec[0] != 0xE9) || per == 0 || (per & (per - 1)) || sec[16] == 0) {
        stop ("not a FAT disk");
    }
    if (word (sec + 11) != SECTOR) {
        stop ("its sectors aren't of 512 bytes");
    }
    if ((size = word (sec + 22)) == 0) {
        size = dword (sec + 36);
    }
    if ((total = word (sec + 19)) == 0) {
        total = dword (sec + 32);
    }
    fat = start + word (sec + 14);
    fatlen = size;
    fats = sec[16];
    root = fat + size * fats;
    rootlen = (word (sec + 17) + 15) >> 4;
    data = root + rootlen;
    last = (total - (data - start)) / per + 2;
    if (last < 4085 + 2) {
        bits = 12;
    } else if (last < 65525UL + 2) {
        bits = 16;
    } else {
        bits = 32;
        root = dword (sec + 44);
        if (word (sec + 48) != 0 && word (sec + 48) != 0xFFFF) {
            info = start + word (sec + 48);
        }
    }
    if (changes) {
        if (sec[bits == 32 ? 65 : 37] & 1) {            /* (Windows' own note that it wasn't taken out cleanly) */
            stop ("not taken out cleanly: check it on a PC first");
        }
        if ((bits == 32 && (sec[40] & 0x80)) || (last - 1) / (SECTOR * 8 / bits) >= fatlen) {
            stop ("damaged: check it on a PC first");   /* (Or its FATs not kept the same: no PC makes one now) */
        }
    }
}

/* ---- Directories */

/* The entry r is at (32 bytes, in dirsec).  OUT: NULL: the directory has no more room (wrong: NULL), or it can't be read */
static unsigned char* raw (register struct reader* r)
{
    if (r->entry == 16) {
        if (!more (&r->p)) {
            return 0;
        }
        r->entry = 0;
        ++r->p.sector;
        --r->p.left;
    }
    if (indir != r->p.sector - 1) {                     /* (Another directory's been read since) */
        indir = 0xFFFFFFFF;
        if (!sectors (r->p.sector - 1, dirsec, SECTOR)) {
            return 0;
        }
        indir = r->p.sector - 1;
    }
    return dirsec + ((unsigned) r->entry << 5);
}

/* The next entry of the directory r is in: name, shortname and n.  OUT: 0: there are no more (wrong: NULL, or why) */
static unsigned char next (register struct reader* r, struct node* n)
{
    static const unsigned char places[] = { 1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30 };
    register unsigned char* e;
    unsigned char i, j, k, sum, wants = 0, check = 0;
    unsigned c;

    for (;;) {
        if ((e = raw (r)) == 0) {
            return 0;
        }
        ++r->entry;
        if (e[0] == 0) {                                /* The end */
            --r->entry;
            wrong = 0;
            return 0;
        }
        if (e[0] == 0xE5) {                             /* (One removed) */
            wants = 0;
            continue;
        }
        if ((e[11] & 0x3F) == A_LONG) {                 /* A long name's piece: 13 characters, the last ones first */
            i = e[0] & 0x1F;
            if (e[0] & 0x40) {
                check = e[13];
                wants = i;
                n->from = *r;
                --n->from.entry;
                if (i == 0 || i > 19) {
                    wants = 0;
                    continue;
                }
                name[i * 13] = 0;
            } else if (i != wants || e[13] != check) {
                wants = 0;
            }
            if (wants) {
                --wants;
                c = wants * 13;
                for (j = 0; j < 13; ++j, ++c) {
                    k = e[places[j]];
                    name[c] = e[places[j] + 1] || k >= 0x7F || (k && k < ' ') ? '_' : k;
                    if (k == 0 && name[c] == 0) {
                        break;
                    }
                }
                if (wants == 0) {
                    wants = 0xFF;                       /* (All of it: its file's next) */
                }
            }
            continue;
        }
        if ((e[11] & A_LABEL) || e[0] == '.') {         /* (The disk's name; . and ..) */
            wants = 0;
            continue;
        }
        sum = 0;                                        /* The short name */
        for (i = j = 0; i < 11; ++i) {
            k = e[i];
            sum = ((sum << 7) | (sum >> 1)) + k;
            if (i == 8 && k != ' ') {
                shortname[j++] = '.';
            }
            if (k != ' ') {
                if (i == 0 && k == 0x05) {
                    k = 0xE5;
                }
                if (k >= 0x7F || k < ' ') {
                    k = '_';
                }
                if (e[12] & (i < 8 ? 0x08 : 0x10)) {    /* (Kept in small letters) */
                    k = tolower (k);
                }
                shortname[j++] = k;
            }
        }
        shortname[j] = 0;
        if (wants != 0xFF || sum != check) {
            strcpy (name, shortname);
            n->from = *r;
            --n->from.entry;
        }
        n->attr = e[11];
        n->at = indir;
        n->entry = r->entry - 1;
        n->dir = e[11] & A_DIR;
        n->first = word (e + 26);
        if (bits == 32) {
            n->first |= (num) (word (e + 20) & 0x0FFF) << 16;
        }
        n->size = dword (e + 28);
        n->time = word (e + 22);
        n->date = word (e + 24);
        if (n->dir && (n->first < 2 || n->first >= last || (bits == 32 && n->first == root))) {
            n->first = 1;                               /* (Damaged: nothing's in it, and it's not taken for the root) */
        }
        return 1;
    }
}

static void rewind_ (struct reader* r, struct node* dir)
{
    begin (&r->p, dir);
    r->entry = 16;
}

static void theroot (struct node* n)
{
    memset (n, 0, sizeof *n);
    n->first = bits == 32 ? root : 0;
    n->dir = A_DIR;
    name[0] = 0;
}

/* What's called p (len characters: its long name, or its short one) in the directory dir, into n (n may be dir).
** OUT: 0: there's none (wrong: NULL), or it can't be known (wrong) */
static unsigned char lookin (struct node* dir, const char* p, unsigned len, struct node* n)
{
    static struct reader r;

    rewind_ (&r, dir);
    while (next (&r, n)) {
        if ((strlen (name) == len && strnicmp (name, p, len) == 0) ||
            (strlen (shortname) == len && strnicmp (shortname, p, len) == 0)) {
            return 1;
        }
    }
    return 0;
}

/* What path is, into n (name: its last part, as the disk has it).  OUT: 0: it isn't there (wrong) */
static unsigned char find (const char* path, struct node* n)
{
    unsigned len;
    const char* p = path;

    theroot (n);
    for (;;) {
        while (*p == '/') {
            ++p;
        }
        if (*p == 0) {
            return 1;
        }
        for (len = 0; p[len] && p[len] != '/'; ++len) {
        }
        if (!n->dir) {
            wrong = "not a directory";
            return 0;
        }
        if (!lookin (n, p, len, n)) {
            if (wrong == 0) {
                wrong = "not found";
            }
            return 0;
        }
        p += len;
    }
}

/* ---- What's done */

/* The file n written to fd.  OUT: 0: it couldn't all be read (said, about path) */
static unsigned char copyout (struct node* n, int fd, const char* path)
{
    static struct place p;
    num left = n->size, was;
    unsigned want;
    unsigned char k, m;

    begin (&p, n);
    while (left) {
        if (!more (&p)) {
            say (path, wrong ? wrong : "damaged");
            return 0;
        }
        k = 0;                                          /* As many sectors in a row as there's room for */
        was = p.sector;
        for (;;) {
            m = BUF / SECTOR - k;
            if (m > p.left) {
                m = p.left;
            }
            k += m;
            p.sector += m;
            p.left -= m;
            if (k == BUF / SECTOR || (num) k << 9 >= left || !more (&p) || p.sector != was + k) {
                break;
            }
        }
        want = (unsigned) k << 9;
        if (!sectors (was, buf, want)) {
            say (path, wrong);
            return 0;
        }
        if (want > left) {
            want = (unsigned) left;
        }
        if (write (fd, buf, want) != (int) want) {
            if (fd != 1 || _oserror != HY_E_PIPE) {
                say (fd == 1 ? "write error" : to, why ());
            }
            if (fd == 1) {
                hy_exits ("write error");
            }
            return 0;
        }
        left -= want;
    }
    return 1;
}

static void list (struct node* dir, const char* path)
{
    static struct reader r;
    static struct node n;

    rewind_ (&r, dir);
    while (next (&r, &n)) {
        if (lflag) {
            printf ("%9lu %u-%02u-%02u %02u:%02u ", n.size, 1980 + (n.date >> 9), (n.date >> 5) & 15, n.date & 31,
                    n.time >> 11, (n.time >> 5) & 63);
        }
        fputs (name, stdout);
        if (n.dir) {
            putchar ('/');
        }
        putchar ('\n');
    }
    if (wrong) {
        say (path, wrong);
    }
}

/* /name (or its short one) added to to.  OUT: its length before; 0: it can't be (said) */
static unsigned char addname (void)
{
    unsigned len = strlen (to);
    const char* n = name;

    if (strlen (n) > NAME_OWN) {
        n = shortname;
        fflush (stdout);
        fprintf (stderr, "fat: %s: copied as %s (the name's too long)\n", name, n);
    }
    if (len + 1 + strlen (n) > HY_PATH_MAX) {
        say (n, "name too long");
        return 0;
    }
    if (to[len - 1] != '/') {
        strcat (to, "/");
    }
    strcat (to, n);
    return len;
}

/* n copied to the name in to: a file, or a directory and all that's in it */
static void copy (struct node* n, unsigned char depth)
{
    static struct stat st;
    struct reader r;
    struct node in;
    unsigned char len;
    int fd;

    if (!n->dir) {
        if ((fd = open (to, O_WRONLY | O_CREAT | O_TRUNC)) < 0) {
            say (to, why ());
            return;
        }
        copyout (n, fd, to);
        if (close (fd) < 0) {
            say (to, why ());
        }
        return;
    }
    if (depth == DEPTH_MAX) {
        say (to, "too deep");
        return;
    }
    if ((stat (to, &st) != 0 || !S_ISDIR (st.st_mode)) && mkdir (to, 0777) != 0) {
        say (to, why ());
        return;
    }
    rewind_ (&r, n);
    while (next (&r, &in)) {
        if ((len = addname ()) != 0) {
            copy (&in, depth + 1);
            to[len] = 0;
        }
    }
    if (wrong) {
        say (to, wrong);
    }
}

/* ---- Changes
**
**   -w: files and directories copied to the card, into its root or the folder given after a colon, as cp -r does it: a file
** of the same name is replaced, a directory joined.  A name keeps its capitals; FAT's short one is made for it as Windows
** does (LETTER~1.TXT).  -v: each file said.  -m: directories made.  -d: files and empty directories removed; -r: all that's
** in them too.
**   The order things are written in is what keeps the card sound if it's taken out half way (the storage driver writes a
** card's blocks in the order they come): a file's bytes and its clusters' chain, in clusters nothing points to; then its
** directory's entry, one sector, which makes it the file; then the old file's clusters freed.  So it's the old file or the
** new one, and the worst that's left is clusters lost.
**   A card whose FATs differ, or that a PC noted as not taken out cleanly, isn't written.
*/

static unsigned char tmp[SECTOR];       /* The other FAT's sector, or FAT32's of what's free */
static unsigned char dirty;             /* <> 0: sec's been changed */
static num hint = 2;                    /* Where the search for a free cluster starts ... */
static num lim;                         /*   and ends */
static unsigned char marked;            /* <> 0: the card's been changed */
static unsigned nowdate, nowtime;       /* What's written now's date (stamp) */

static void write_ (num s, const unsigned char* p, unsigned n)
{
    if (s + (n >> 9) > END) {
        stop ("past the first 2 GB");
    }
    if (lseek (disk, s << 9, SEEK_SET) < 0 || write (disk, p, n) != (int) n) {
        stop (why ());
    }
}

/* The first change's to come: how much is free isn't known any more.  Changes tmp */
static void mark (void)
{
    if (!marked) {
        marked = 1;
        if (info && sectors (info, tmp, SECTOR) && dword (tmp) == 0x41615252UL && dword (tmp + 484) == 0x61417272UL) {
            *(num*) (tmp + 488) = 0xFFFFFFFFUL;
            write_ (info, tmp, SECTOR);
        } else {
            info = 0;
        }
    }
}

/* n bytes (whole sectors) at p written from sector s on.  It can't be done: said, and the end */
static void put (num s, const unsigned char* p, unsigned n)
{
    mark ();
    write_ (s, p, n);
}

/* The FAT's sector s, in sec, as the other FATs have it: if one differs, the end */
static void same (num s)
{
    unsigned char i;

    for (i = 1; i < fats; ++i) {
        s += fatlen;
        if (!sectors (s, tmp, SECTOR)) {
            stop (wrong);
        }
        if (memcmp (sec, tmp, SECTOR) != 0) {
            stop ("its two tables differ: check it on a PC first");
        }
    }
}

/* The FAT's sector written, if it's been changed: in each FAT */
static void fatflush (void)
{
    unsigned char i;
    num s = insec;

    if (dirty) {
        dirty = 0;
        for (i = 0; i < fats; ++i, s += fatlen) {
            put (s, sec, SECTOR);
        }
    }
}

/* The FAT's byte n made (it & keep) | b */
static void setbyte (num n, unsigned char keep, unsigned char b)
{
    fatbyte (n);
    if (insec == 0xFFFFFFFF) {
        stop (wrong);
    }
    n = (unsigned) n & (SECTOR - 1);
    sec[(unsigned) n] = (sec[(unsigned) n] & keep) | b;
    dirty = 1;
}

/* The cluster after c made v (0: c free) */
static void setfat (num c, num v)
{
    num at;

    if (bits == 12) {
        at = c + (c >> 1);
        if (c & 1) {
            setbyte (at, 0x0F, (unsigned char) (v << 4));
            setbyte (at + 1, 0, (unsigned char) (v >> 4));
        } else {
            setbyte (at, 0, (unsigned char) v);
            setbyte (at + 1, 0xF0, (unsigned char) (v >> 8) & 0x0F);
        }
        return;
    }
    at = bits == 16 ? c << 1 : c << 2;
    setbyte (at, 0, (unsigned char) v);
    setbyte (at + 1, 0, (unsigned char) (v >> 8));
    if (bits == 32) {
        setbyte (at + 2, 0, (unsigned char) (v >> 16));
        setbyte (at + 3, 0xF0, (unsigned char) (v >> 24) & 0x0F);
    }
}

/* The first free cluster from c on, before end.  OUT: 0: there's none */
static num freefrom (num c, num end)
{
    register unsigned char* p;
    unsigned n;
    num at;

    while (c < end) {
        if (bits == 12) {
            at = c + (c >> 1);
            n = fatbyte (at) | ((unsigned) fatbyte (at + 1) << 8);
            if (((c & 1) ? n >> 4 : n & 0xFFF) == 0) {
                return c;
            }
            ++c;
            continue;
        }
        at = bits == 16 ? c << 1 : c << 2;
        fatbyte (at);
        if (insec == 0xFFFFFFFF) {
            stop (wrong);
        }
        for (n = (unsigned) at & (SECTOR - 1); n < SECTOR && c < end; ++c) {
            p = sec + n;
            if (bits == 16) {
                if (p[0] == 0 && p[1] == 0) {
                    return c;
                }
                n += 2;
            } else {
                if (p[0] == 0 && p[1] == 0 && p[2] == 0 && (p[3] & 0x0F) == 0) {
                    return c;
                }
                n += 4;
            }
        }
    }
    return 0;
}

/* Are there n clusters free? */
static unsigned char room (num n)
{
    num c = hint;
    unsigned char round = 0;

    while (n) {
        c = freefrom (c, round ? hint : lim);
        if (c) {
            --n;
            ++c;
        } else if (round) {
            return 0;
        } else {
            round = 1;
            c = 2;
        }
    }
    return 1;
}

/* A free cluster made the one after before (0: none is), the last of its chain.  OUT: 0: there's none */
static num take (num before)
{
    num c = freefrom (hint, lim);

    if (c == 0 && (c = freefrom (2, hint)) == 0) {
        return 0;
    }
    hint = c + 1 < lim ? c + 1 : 2;
    setfat (c, 0x0FFFFFFFUL);
    if (before) {
        setfat (before, c);
    }
    return c;
}

/* The chain from c on, free */
static void giveback (num c)
{
    num n;

    if (c < 2 || c >= last) {
        return;
    }
    do {
        n = after (c);
        if (wrong) {
            break;                                      /* (Damaged: the rest stays as it is) */
        }
        setfat (c, 0);
        c = n;
    } while (c);
    fatflush ();
}

/* nowdate, nowtime: t (seconds since 2000) as FAT has it */
static void stamp (unsigned long t)
{
    static const unsigned char days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    unsigned d = (unsigned) (t / 86400UL), n;
    unsigned long s = t % 86400UL;
    unsigned char y = 20, m;

    for (; d >= (n = (y & 3) == 0 && y != 120 ? 366 : 365); ++y) {  /* (y: from 1980; 2100 isn't a leap year) */
        d -= n;
    }
    for (m = 0; d >= (n = days[m] + (m == 1 && (y & 3) == 0 && y != 120)); ++m) {
        d -= n;
    }
    if (y > 127) {                                      /* (FAT's last year is 2107) */
        y = 127;
    }
    nowdate = ((unsigned) y << 9) | ((m + 1) << 5) | (d + 1);
    nowtime = ((unsigned) (s / 3600) << 11) | ((unsigned) (s / 60 % 60) << 5) | (unsigned) (s % 60) >> 1;
}

/* ---- A new name */

static unsigned char s11[11];           /* Its short one, as an entry has it ... */
static unsigned char sflags;            /*   which halves of it are in small letters ... */
static unsigned char pieces;            /*   and how many entries its long one takes (0: the short one's all of it) */

/* Can a FAT name be nm?  (No: said) */
static unsigned char allowed (const char* nm)
{
    const char* p;

    for (p = nm; *p; ++p) {
        if (*p < ' ' || *p > '~' || strchr ("\"*/:<>?\\|", *p)) {
            break;
        }
    }
    if (*p || p == nm || p[-1] == '.' || p[-1] == ' ') {
        say (nm, "not a name a FAT disk can have");
        return 0;
    }
    return 1;
}

/* n characters at p as one half of a short name, size characters at to.  OUT: 0: just as it is; 8: in small letters;
** 1: it can't be told from it */
static unsigned char half (const char* p, unsigned char n, unsigned char* to, unsigned char size)
{
    unsigned char c, i, k = 0, big = 0, little = 0, lost = n > size;

    for (i = 0; i < n; ++i) {
        c = p[i];
        if (c == '.' || c == ' ') {
            lost = 1;
            continue;
        }
        if (strchr ("+,;=[]", c)) {
            c = '_';
            lost = 1;
        } else if (isupper (c)) {
            big = 1;
        } else if (islower (c)) {
            little = 1;
            c = toupper (c);
        }
        if (k < size) {
            to[k++] = c;
        }
    }
    return lost || (big && little) ? 1 : little ? 8 : 0;
}

/* s11, sflags and pieces for nm (a tail, ~N, still to come if it has pieces) */
static void shorten (const char* nm)
{
    const char* dot = strrchr (nm, '.');
    unsigned char len = strlen (nm), n = len, a, b = 0;

    memset (s11, ' ', 11);
    if (dot && dot != nm) {
        n = dot - nm;
        b = half (dot + 1, len - n - 1, s11 + 8, 3);
    }
    a = half (nm, n, s11, 8);
    if (s11[0] == ' ') {
        s11[0] = '_';
        a = 1;
    }
    pieces = 0;
    sflags = a | (b << 1);                              /* (8, and 16) */
    if (a == 1 || b == 1) {
        pieces = (len + 12) / 13;
        sflags = 0;
    }
}

static unsigned char used[TAILS / 8];   /* The tails of names like it */

/* The entry e's short name, if it's s11 with a tail: used */
static void tail (const unsigned char* e, unsigned char len)
{
    unsigned char t, i;
    unsigned n = 0;

    if (memcmp (e + 8, s11 + 8, 3) != 0) {
        return;
    }
    for (t = 0; e[t] != '~'; ) {
        if (++t == 7) {
            return;
        }
    }
    for (i = t + 1; i < 8 && e[i] != ' '; ++i) {
        if (!isdigit (e[i]) || n >= TAILS / 10) {
            return;
        }
        n = n * 10 + e[i] - '0';
    }
    if (n < TAILS && t == (len < 8 - (i - t) ? len : 8 - (i - t)) && memcmp (e, s11, t) == 0) {
        used[n >> 3] |= 1 << (n & 7);
    }
}

/* s11 given the first tail that isn't used.  OUT: 0: there are too many (said) */
static unsigned char addtail (const char* nm, unsigned char len)
{
    char digits[8];
    unsigned n;
    unsigned char k;

    for (n = 1; used[n >> 3] & (1 << (n & 7)); ) {
        if (++n == TAILS) {
            say (nm, "too many names like it");
            return 0;
        }
    }
    digits[0] = '~';
    utoa (n, digits + 1, 10);
    k = strlen (digits);
    memcpy (s11 + (len < 8 - k ? len : 8 - k), digits, k);
    return 1;
}

/* An entry for nm, which isn't there, in dir: its attributes attr, its first cluster and its length.  Its clusters' chain
** is written first.  OUT: 0: there's no room for it (said) */
static unsigned char enlist (struct node* dir, const char* nm, unsigned char attr, num first, num size)
{
    static const unsigned char places[] = { 1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30 };
    static struct reader r, hole, t;
    register unsigned char* e;
    unsigned char i, j, len, sum, wants, run = 0, found = 0, ended = 0, big = strlen (nm);
    unsigned c;
    num at, k;

    shorten (nm);
    wants = pieces + 1;
    for (len = 0; len < 8 && s11[len] != ' '; ++len) {
    }
    memset (used, 0, sizeof used);
    rewind_ (&r, dir);                                  /* Wants entries free in a row, and the tails there are */
    while ((e = raw (&r)) != 0) {
        if (e[0] == 0) {
            ended = 1;                                  /* (From here on, whatever's there) */
        }
        if (ended || e[0] == 0xE5) {
            if (!found) {
                if (run == 0) {
                    hole = r;
                }
                if (++run == wants) {
                    found = 1 + ended;                  /* (2: the end mark's written over) */
                }
            }
            if (found && ended) {
                break;
            }
        } else {
            if (!found) {
                run = 0;
            }
            if (!(e[11] & A_LABEL)) {
                tail (e, len);
            }
        }
        ++r.entry;
    }
    if (e == 0 && wrong) {
        say (nm, wrong);
        return 0;
    }
    if (pieces && !addtail (nm, len)) {
        return 0;
    }
    if (!found) {                                       /* A cluster more, all zeros, and then the directory's */
        if (dir->first == 0) {
            say (nm, "no room in the disk's root: use a folder");
            return 0;
        }
        if ((at = take (0)) == 0) {
            say (nm, "no room on the disk");
            return 0;
        }
        mark ();                                        /* (tmp's its own, the first time) */
        memset (tmp, 0, SECTOR);
        for (i = 0, k = data + (at - 2) * per; i < per; ++i, ++k) {
            put (k, tmp, SECTOR);
        }
        fatflush ();
        setfat (r.p.cluster, at);
        if (run == 0) {
            enter (&hole.p, at);
            hole.entry = 16;
        }
    }
    fatflush ();                                        /* (All it points to is on the disk before it) */
    if (found == 2) {                                   /* The end's mark after it, if there's more room */
        t = hole;
        for (i = 0; i < wants && raw (&t); ++i) {
            ++t.entry;
        }
        if ((e = raw (&t)) != 0 && e[0] != 0) {
            e[0] = 0;
            put (indir, dirsec, SECTOR);
        }
    }
    for (sum = i = 0; i < 11; ++i) {
        sum = ((sum << 7) | (sum >> 1)) + s11[i];
    }
    for (i = pieces; ; --i) {
        if ((e = raw (&hole)) == 0) {
            stop (wrong ? wrong : "damaged");
        }
        ++hole.entry;
        memset (e, 0, 32);
        if (i == 0) {
            break;
        }
        e[0] = i == pieces ? i | 0x40 : i;              /* A piece of its long name, the last first */
        e[11] = A_LONG;
        e[13] = sum;
        c = (i - 1) * 13;
        for (j = 0; j < 13; ++j, ++c) {
            if (c < big) {
                e[places[j]] = nm[c];
            } else if (c > big) {
                e[places[j]] = 0xFF;
                e[places[j] + 1] = 0xFF;
            }
        }
        if (hole.entry == 16) {
            put (indir, dirsec, SECTOR);
        }
    }
    memcpy (e, s11, 11);
    e[11] = attr;
    e[12] = sflags;
    *(unsigned*) (e + 14) = nowtime;
    *(unsigned*) (e + 16) = nowdate;
    *(unsigned*) (e + 18) = nowdate;
    *(unsigned*) (e + 20) = (unsigned) (first >> 16);
    *(unsigned*) (e + 22) = nowtime;
    *(unsigned*) (e + 24) = nowdate;
    *(unsigned*) (e + 26) = (unsigned) first;
    *(num*) (e + 28) = size;
    put (indir, dirsec, SECTOR);
    return 1;
}

/* n's entry in dirsec */
static unsigned char* entryof (struct node* n)
{
    if (indir != n->at) {
        indir = 0xFFFFFFFF;
        if (!sectors (n->at, dirsec, SECTOR)) {
            stop (wrong);
        }
        indir = n->at;
    }
    return dirsec + ((unsigned) n->entry << 5);
}

/* ---- Files and directories to the card */

/* The directory nm made in dir, into n.  OUT: 0: it can't be (said) */
static unsigned char makedir (struct node* dir, const char* nm, struct node* n)
{
    unsigned char i;
    num c, s;

    if (!allowed (nm)) {
        return 0;
    }
    if ((c = take (0)) == 0) {
        say (nm, "no room on the disk");
        return 0;
    }
    stamp (hy_time ());
    memset (buf, 0, SECTOR);
    s = data + (c - 2) * per;
    for (i = 1; i < per; ++i) {
        put (s + i, buf, SECTOR);
    }
    for (i = 0; i < 2; ++i) {                           /* . and .. */
        memset (buf + i * 32, ' ', 11);
        memset (buf + i * 32, '.', i + 1);
        buf[i * 32 + 11] = A_DIR;
        *(unsigned*) (buf + i * 32 + 22) = nowtime;
        *(unsigned*) (buf + i * 32 + 24) = nowdate;
    }
    *(unsigned*) (buf + 20) = (unsigned) (c >> 16);
    *(unsigned*) (buf + 26) = (unsigned) c;
    if (dir->first != 0 && !(bits == 32 && dir->first == root)) {
        *(unsigned*) (buf + 32 + 20) = (unsigned) (dir->first >> 16);
        *(unsigned*) (buf + 32 + 26) = (unsigned) dir->first;
    }
    put (s, buf, SECTOR);
    if (!enlist (dir, nm, A_DIR, c, 0)) {
        giveback (c);
        return 0;
    }
    memset (n, 0, sizeof *n);
    n->first = c;
    n->dir = A_DIR;
    return 1;
}

/* The file to, st its record, copied to nm in dir */
static void putfile (struct node* dir, const char* nm, struct stat* st)
{
    static struct node old;
    static struct place p;
    unsigned char there, m, k, ok = 0;
    register unsigned char* e;
    unsigned char* q;
    unsigned n;
    int got, fd;
    num first = 0, size = 0, c;

    there = lookin (dir, nm, strlen (nm), &old);
    if (wrong) {
        say (to, wrong);
        return;
    }
    if (there ? old.dir || (old.attr & A_READONLY) : !allowed (nm)) {
        if (there) {
            say (to, old.dir ? "a folder there has its name" : "the one there is read-only");
        }
        return;
    }
    if ((fd = open (to, O_RDONLY)) < 0) {
        say (to, why ());
        return;
    }
    if (st->st_size && !room (((num) st->st_size - 1) / ((num) per * SECTOR) + 1)) {
        say (to, "no room on the disk");
        close (fd);
        return;
    }
    p.cluster = 0;
    p.left = 0;
    for (;;) {
        for (n = 0; n < BUF; n += got) {
            if ((got = read (fd, buf + n, BUF - n)) <= 0) {
                break;
            }
        }
        if (n < BUF && got < 0) {
            say (to, why ());
            goto done;
        }
        if (n == 0) {
            break;
        }
        size += n;
        k = (n + SECTOR - 1) >> 9;
        if (n < BUF) {
            memset (buf + n, 0, ((unsigned) k << 9) - n);
        }
        for (q = buf; k; k -= m, q += (unsigned) m << 9) {
            if (p.left == 0) {
                if ((c = take (p.cluster)) == 0) {
                    say (to, "no room on the disk");
                    goto done;
                }
                if (first == 0) {
                    first = c;
                }
                enter (&p, c);
            }
            m = k > p.left ? p.left : k;
            put (p.sector, q, (unsigned) m << 9);
            p.sector += m;
            p.left -= m;
        }
        if (n < BUF) {
            break;
        }
    }
    stamp (st->st_mtim.tv_sec ? (unsigned long) st->st_mtim.tv_sec - 946684800UL : hy_time ());
    fatflush ();
    if (there) {                                        /* The same entry, for what's new */
        e = entryof (&old);
        *(unsigned*) (e + 20) = (unsigned) (first >> 16);
        *(unsigned*) (e + 22) = nowtime;
        *(unsigned*) (e + 24) = nowdate;
        *(unsigned*) (e + 26) = (unsigned) first;
        *(num*) (e + 28) = size;
        e[11] |= A_FILE;
        put (indir, dirsec, SECTOR);
        giveback (old.first);
        ok = 1;
    } else {
        ok = enlist (dir, nm, A_FILE, first, size);
    }
done:
    close (fd);
    if (!ok) {
        giveback (first);
    } else if (vflag) {
        puts (to);
    }
}

/* to, a file or a directory and all in it, copied into dir */
static void putin (struct node* dir, unsigned char depth)
{
    static struct stat st;
    struct node n;
    struct dirent* d;
    DIR* from;
    unsigned char len;
    const char* nm = strrchr (to, '/');

    nm = nm ? nm + 1 : to;
    if (stat (to, &st) != 0) {
        say (to, why ());
        return;
    }
    if (!S_ISDIR (st.st_mode)) {
        putfile (dir, nm, &st);
        return;
    }
    if (depth == DEPTH_IN) {
        say (to, "too deep");
        return;
    }
    if (lookin (dir, nm, strlen (nm), &n)) {
        if (!n.dir || n.first == 1) {
            say (to, n.dir ? "damaged" : "a file there has its name");
            return;
        }
    } else if (wrong) {
        say (to, wrong);
        return;
    } else if (!makedir (dir, nm, &n)) {
        return;
    }
    if ((from = opendir (to)) == 0) {
        say (to, why ());
        return;
    }
    len = strlen (to);
    while (_oserror = 0, (d = readdir (from)) != 0) {
        if (len + 1 + strlen (d->d_name) > HY_PATH_MAX) {
            say (d->d_name, "name too long");
            continue;
        }
        to[len] = '/';
        strcpy (to + len + 1, d->d_name);
        putin (&n, depth + 1);
        to[len] = 0;
    }
    if (_oserror) {
        say (to, why ());
    }
    closedir (from);
}

/* ---- What's on it removed */

/* n, called path, removed (with -r, all that's in it first).  OUT: 0: it isn't (said) */
static unsigned char discard (struct node* n, const char* path, unsigned char depth)
{
    struct reader r;
    struct node in;
    unsigned char ok = 1;

    if (n->attr & A_READONLY) {
        say (path, "read-only");
        return 0;
    }
    if (n->dir) {
        if (n->first == 1 || depth == DEPTH_MAX) {
            say (path, depth == DEPTH_MAX ? "too deep" : "damaged");
            return 0;
        }
        rewind_ (&r, n);
        while (next (&r, &in)) {
            if (!rflag) {
                say (path, "not empty (-dr: all that's in it too)");
                return 0;
            }
            ok &= discard (&in, path, depth + 1);
        }
        if (wrong) {
            say (path, wrong);
            return 0;
        }
        if (!ok) {
            return 0;
        }
    }
    entryof (n)[0] = 0xE5;                              /* Its entry, then its long name's */
    put (indir, dirsec, SECTOR);
    r = n->from;
    while (raw (&r) && !(indir == n->at && r.entry == n->entry)) {
        dirsec[(unsigned) r.entry << 5] = 0xE5;
        if (++r.entry == 16 || (indir == n->at && r.entry == n->entry)) {
            put (indir, dirsec, SECTOR);
        }
    }
    giveback (n->first);
    return 1;
}

/* What was asked for, with the n names at a */
static void change (char** a, int n)
{
    static struct node dir, it;
    char* p;
    unsigned len;

    lim = (END - data) / per + 2;
    if (lim > last) {
        lim = last;
    }
    fatbyte (0);                                        /* (The FAT's own note: taken out cleanly?) */
    if (insec == 0xFFFFFFFF) {
        stop (wrong);
    }
    if ((bits == 16 && !(sec[3] & 0x80)) || (bits == 32 && !(sec[7] & 0x08))) {
        stop ("not taken out cleanly: check it on a PC first");
    }
    if (info && sectors (info, tmp, SECTOR) && dword (tmp + 484) == 0x61417272UL) {
        hint = dword (tmp + 492);
    }
    if (hint < 2 || hint >= lim) {
        hint = 2;
    }
    theroot (&dir);
    if (wflag && a[n - 1][0] == ':') {
        p = a[--n];
        if (!find (p + 1, &dir) || !dir.dir || dir.first == 1) {
            say (p, wrong ? wrong : dir.dir ? "damaged" : "not a folder");
            return;
        }
        if (n == 0) {
            usage ();
        }
    }
    for (; n; --n, ++a) {
        p = *a;
        len = strlen (p);
        while (len > 1 && p[len - 1] == '/') {
            p[--len] = 0;
        }
        if (wflag) {
            if (len > HY_PATH_MAX) {
                say (p, "name too long");
                continue;
            }
            strcpy (to, p);
            p = strrchr (to, '/');
            p = p ? p + 1 : to;
            if (*p == 0 || strcmp (p, ".") == 0 || strcmp (p, "..") == 0) {
                say (to, "it has no name of its own");
                continue;
            }
            putin (&dir, 0);
        } else if (dflag) {
            if (!find (p, &it)) {
                say (p, wrong);
            } else if (name[0] == 0) {
                say (p, "the disk's root");
            } else {
                discard (&it, p, 0);
            }
        } else if (find (p, &it)) {
            say (p, "already there");
        } else if (strcmp (wrong, "not found") != 0) {
            say (p, wrong);
        } else {
            char* q = strrchr (p, '/');                 /* What it's in, and its own name */

            if (q) {
                *q = 0;
            }
            if (!find (q ? p : "", &dir) || !dir.dir || dir.first == 1) {
                say (p, wrong ? wrong : dir.dir ? "damaged" : "not a folder");
            } else {
                makedir (&dir, q ? q + 1 : p, &it);
            }
        }
    }
    fatflush ();
    if (marked && info && sectors (info, tmp, SECTOR)) {    /* (Where to look first, the next time) */
        *(num*) (tmp + 492) = hint;
        write_ (info, tmp, SECTOR);
    }
    if (close (disk) < 0) {                             /* (The last block's written now) */
        stop (why ());
    }
    fflush (stdout);
}

int main (int argc, char* argv[])
{
    static char dev[] = "/dev/sd/x/data";
    static struct stat st;
    static struct node n;
    const char* p;
    int i, end;
    unsigned char into = 0, len;

    for (i = 1; i < argc && argv[i][0] == '-' && argv[i][1]; ++i) {
        if (strcmp (argv[i], "--") == 0) {
            ++i;
            break;
        }
        for (p = argv[i] + 1; *p; ++p) {
            if (*p == 'l') {
                lflag = 1;
            } else if (*p == 'c') {
                cflag = 1;
            } else if (*p == 'w') {
                wflag = 1;
            } else if (*p == 'm') {
                mflag = 1;
            } else if (*p == 'd') {
                dflag = 1;
            } else if (*p == 'r') {
                rflag = 1;
            } else if (*p == 'v') {
                vflag = 1;
            } else {
                usage ();
            }
        }
    }
    changes = wflag | mflag | dflag;
    if (i >= argc || (cflag && argc - i < 3) || (changes && argc - i < 2) || lflag + cflag + wflag + mflag + dflag > 1 ||
        (rflag && !dflag) || (vflag && !wflag)) {
        usage ();
    }
    diskname = argv[i++];
    if (strlen (diskname) == 1) {
        dev[8] = *diskname;
        diskname = dev;
    }
    if ((disk = open (diskname, changes ? O_RDWR : O_RDONLY)) < 0) {
        say (diskname, why ());
        return 1;
    }
    look ();
    if (changes) {
        change (argv + i, argc - i);
        return failed;
    }
    end = argc;
    if (cflag) {
        --end;
        if (strlen (argv[end]) > HY_PATH_MAX) {
            usage ();
        }
        strcpy (to, argv[end]);
        into = stat (to, &st) == 0 && S_ISDIR (st.st_mode);
        if (!into && end - i > 1) {
            say (to, "not a directory");
            return 1;
        }
    }
    do {
        p = i < end ? argv[i] : "/";
        if (!find (p, &n)) {
            say (p, wrong);
        } else if (cflag) {
            if (!into || name[0] == 0) {
                copy (&n, 0);
            } else if ((len = addname ()) != 0) {
                copy (&n, 0);
                to[len] = 0;
            }
        } else if (n.dir) {
            list (&n, p);
        } else {
            fflush (stdout);
            copyout (&n, 1, p);
        }
    } while (++i < end);
    if (fflush (stdout) || ferror (stdout)) {
        if (_oserror != HY_E_PIPE) {        /* (A pipe whose reader has gone, as head does: not said) */
            say ("write error", why ());
        }
        hy_exits ("write error");
    }
    return failed;
}
