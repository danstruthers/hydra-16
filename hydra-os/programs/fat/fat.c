/*
** fat.c - fat [-l] disk [path ...], fat -c disk path ... to: what's on a card (or its image) that a PC wrote: FAT12, FAT16
** and FAT32, as cards of up to 32 GB come.  It's only read: nothing on it is changed.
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
#include <hydra.h>

#define SECTOR      512
#define BUF         2048        /* What's copied at a time */
#define NAME_LONG   256         /* A long name's most, and its 0 */
#define NAME_OWN    31          /* The Hydra's own */
#define DEPTH_MAX   16          /* Directories in one another, copied */

#define A_LABEL     0x08        /* An entry's attributes: the disk's name ... */
#define A_DIR       0x10        /*   a directory ... */
#define A_LONG      0x0F        /*   and a piece of a long name */

typedef unsigned long num;

/* A file, or a directory: where it is */
struct node {
    num             first;      /* Its first cluster (0: none; for a directory, FAT12's and FAT16's root) */
    num             size;
    unsigned        date, time;
    unsigned char   dir;
};

/* A place in one: the sector it's at, and what comes after it */
struct place {
    num             cluster;    /* The cluster being read (0: that root) ... */
    unsigned        left;       /*   and its sectors still to read */
    num             sector;     /* The next one */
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

static unsigned char sec[SECTOR];       /* The FAT's sector read last ... */
static num insec = 0xFFFFFFFF;          /*   (which it is) */
static unsigned char dirsec[SECTOR];    /*   a directory's ... */
static num indir = 0xFFFFFFFF;
static unsigned char buf[BUF];          /*   and a file's bytes */

static char name[NAME_LONG];    /* An entry's name, as it's shown ... */
static char shortname[13];      /*   and its short one */
static char to[HY_PATH_MAX + 1];
static unsigned char lflag, cflag, failed;

static void usage (void)
{
    fputs ("usage: fat [-l] disk [path ...]\n       fat -c disk path ... to\n", stderr);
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
    hy_exits (what);
}

/* ---- The disk */

static const char* wrong;       /* Why what was asked for last couldn't be */

/* n bytes (whole sectors) from sector s to p.  OUT: 0: they can't be read (wrong) */
static unsigned char sectors (num s, unsigned char* p, unsigned n)
{
    int got;

    if (s >= 0x400000) {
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

/* The FAT's byte n */
static unsigned char fatbyte (num n)
{
    num s = fat + (n >> 9);

    if (s != insec) {
        insec = 0xFFFFFFFF;
        if (!sectors (s, sec, SECTOR)) {
            return 0;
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
    root = fat + size * sec[16];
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
    }
}

/* ---- Directories */

/* An entry's place in a directory */
struct reader {
    struct place    p;
    unsigned char   entry;      /* The next one, in dirsec (16: none left there) */
};

/* The next entry of the directory r is in: name, shortname and n.  OUT: 0: there are no more (wrong: NULL, or why) */
static unsigned char next (register struct reader* r, struct node* n)
{
    static const unsigned char places[] = { 1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30 };
    register unsigned char* e;
    unsigned char i, j, k, sum, wants = 0, check = 0;
    unsigned c;

    for (;;) {
        if (r->entry == 16) {
            if (!more (&r->p)) {
                return 0;
            }
            r->entry = 0;
            ++r->p.sector;
            --r->p.left;
        }
        if (indir != r->p.sector - 1) {                 /* (Another directory's been read since) */
            indir = 0xFFFFFFFF;
            if (!sectors (r->p.sector - 1, dirsec, SECTOR)) {
                return 0;
            }
            indir = r->p.sector - 1;
        }
        e = dirsec + ((unsigned) r->entry << 5);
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
        }
        n->dir = e[11] & A_DIR;
        n->first = word (e + 26);
        if (bits == 32) {
            n->first |= (num) (word (e + 20) & 0x0FFF) << 16;
        }
        n->size = dword (e + 28);
        n->time = word (e + 22);
        n->date = word (e + 24);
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
    n->first = bits == 32 ? root : 0;
    n->size = 0;
    n->dir = A_DIR;
    name[0] = 0;
}

/* What path is, into n (name: its last part, as the disk has it).  OUT: 0: it isn't there (wrong) */
static unsigned char find (const char* path, struct node* n)
{
    static struct reader r;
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
        rewind_ (&r, n);
        do {
            if (!next (&r, n)) {
                if (wrong == 0) {
                    wrong = "not found";
                }
                return 0;
            }
        } while (!(strlen (name) == len && strnicmp (name, p, len) == 0) &&
                 !(strlen (shortname) == len && strnicmp (shortname, p, len) == 0));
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
            } else {
                usage ();
            }
        }
    }
    if (i >= argc || (cflag && (lflag || argc - i < 3))) {
        usage ();
    }
    diskname = argv[i++];
    if (strlen (diskname) == 1) {
        dev[8] = *diskname;
        diskname = dev;
    }
    if ((disk = open (diskname, O_RDONLY)) < 0) {
        say (diskname, why ());
        return 1;
    }
    look ();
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
