/*
** file.c - file name ...: what each is, from what's in it (its first 512 bytes), not its name: a directory, a program, a
** picture, a song, a disk's image, a text (of what kind), or data.  A device's file isn't read (it may wait, or do something).
*/

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <hydra.h>

#define BLOCK       512

static const struct {
    unsigned        at;         /* Where it is ... */
    unsigned char   len;        /*   how long ... */
    const char*     is;         /*   what's there ... */
    const char*     what;       /*   and what the file is */
} kinds[] = {
    { 0, 6, "HYBASE", "a HyBase database" },
    { 0, 8, "HYDRAFS1", "a HydraFS disk's image" },
    { 0, 4, "HYFL", "a HyForth library" },
    { 0, 3, "BMX", "a BMX picture (the Vera's)" },
    { 0, 3, "zm\1", "a ZSM song" },
    { 8, 4, "WAVE", "a WAV sound" },
    { 257, 5, "ustar", "a tar archive" },
    { 0, 4, "PK\3\4", "a zip archive" },
    { 0, 2, "\x1F\x8B", "a gzip file" },
    { 1, 3, "PNG", "a PNG picture" },
    { 0, 4, "GIF8", "a GIF picture" },
    { 0, 3, "\xFF\xD8\xFF", "a JPEG picture" },
    { 0, 5, "%PDF-", "a PDF document" },
    { 0, 5, "\1\0o65", "an o65 module" },
    { 54, 5, "FAT16", "a FAT disk's image" },
    { 82, 5, "FAT32", "a FAT disk's image" },
    { 510, 2, "\x55\xAA", "a disk's image, with partitions" },
    { 0, 2, "\1\x08", "a Commodore or X16 program" }
};

static unsigned char b[BLOCK + 1];

static const char* why (void)
{
    return _oserror ? _stroserror (_oserror) : strerror (errno);
}

/* A Hydra program, from its header */
static void program (void)
{
    b[HY_HX_NAME + 11] = 0;
    if (b[HY_HX_TYPE] == HY_HT_DRIVER) {
        printf ("a driver: %s, device %c\n", b + HY_HX_NAME, b[HY_HX_DEVICE]);
    } else if (b[HY_HX_TYPE] == HY_HT_LIBRARY) {
        printf ("a library: %s\n", b + HY_HX_NAME);
    } else {
        printf ("a program%s%s%s\n", b[HY_HX_NAME] ? ": " : "", b + HY_HX_NAME, b[HY_HX_FLAGS] & HY_HF_INPLACE ? ", in the ROM" :
            b[HY_HX_FLAGS] & HY_HF_BANK ? ", run in a bank" : "");
    }
}

/* n bytes: a text's?  What kind, or NULL */
static const char* text (unsigned n)
{
    unsigned i;
    unsigned char c, more = 0, high = 0, crlf = 0, bad = 0;

    for (i = 0; i < n; ++i) {
        c = b[i];
        if (c < ' ' && (c < 8 || c > 13) && c != 27) {
            return 0;
        }
        if (c == '\r' && b[i + 1] == '\n') {
            crlf = 1;
        }
        if (more) {                                     /* (UTF-8's bytes after the first) */
            if ((c & 0xC0) != 0x80) {
                bad = 1;
            }
            --more;
        } else if (c > 127) {
            high = 1;
            more = c >= 0xC2 && c < 0xE0 ? 1 : c >= 0xE0 && c < 0xF0 ? 2 : c >= 0xF0 && c < 0xF5 ? 3 : 0;
            bad |= more == 0;
        }
    }
    if (bad) {
        return 0;
    }
    if (b[0] == '#' && b[1] == '!') {
        return "a script";
    }
    return high ? "text, in UTF-8" : crlf ? "text, its lines ended as a PC's" : "text";
}

static unsigned char one (const char* name)
{
    struct stat st;
    const char* s;
    unsigned char i, dev;
    unsigned n = 0;
    int fd, k;

    if (stat (name, &st) != 0) {
        fprintf (stderr, "file: %s: %s\n", name, why ());
        return 1;
    }
    dev = st.st_dev;
    if (S_ISDIR (st.st_mode)) {
        printf ("%s: a directory\n", name);
        return 0;
    }
    if (dev != 'f' && dev != 'P' && dev != 'm') {       /* (A disk's, the PC's, the ROM's modules) */
        printf ("%s: a device's file (#%c)\n", name, dev);
        return 0;
    }
    if ((fd = open (name, O_RDONLY)) < 0) {
        fprintf (stderr, "file: %s: %s\n", name, why ());
        return 1;
    }
    memset (b, 0, sizeof b);
    while (n < BLOCK && (k = read (fd, b + n, BLOCK - n)) > 0) {
        n += k;
    }
    if (n < BLOCK && k < 0) {
        fprintf (stderr, "file: %s: %s\n", name, why ());
        close (fd);
        return 1;
    }
    close (fd);
    printf ("%s: ", name);
    if (n == 0) {
        puts ("empty");
        return 0;
    }
    if (n >= HY_HX_SIZE && memcmp (b, "HYX2", 4) == 0) {
        program ();
        return 0;
    }
    for (i = 0; i < sizeof kinds / sizeof kinds[0]; ++i) {
        if (n >= kinds[i].at + kinds[i].len && memcmp (b + kinds[i].at, kinds[i].is, kinds[i].len) == 0) {
            puts (kinds[i].what);
            return 0;
        }
    }
    s = text (n);
    puts (s ? s : "data");
    return 0;
}

int main (int argc, char* argv[])
{
    unsigned char failed = 0;
    int i = 1;

    if (argc > 1 && strcmp (argv[1], "--") == 0) {
        ++i;
    } else if (argc > 1 && argv[1][0] == '-') {
        argc = 0;
    }
    if (i >= argc) {
        fputs ("usage: file name ...\n", stderr);
        hy_exits ("usage");
    }
    for (; i < argc; ++i) {
        failed |= one (argv[i]);
    }
    return failed;
}
