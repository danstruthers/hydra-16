/*
** sysrename.c - the call behind rename (cc65's sets errno from what it returns: 0, or the kernel's error code): a new
** name in its own directory (WSTAT: a record with the new name, the rest $FF: changed no further).  The kernel can't
** move a file to another directory (mv copies it, then removes the old one): such a name is refused, E_INVAL (errno
** has no EXDEV), and nothing is changed.
*/

#include <string.h>
#include <hydra.h>
#include <errno.h>

#define NAME_MAX        31

extern struct hy_regs _hy_r;                           /* (hyregs.s's: the calls' registers, shared) */

int __fastcall__ _hy_stat (const char* name, unsigned char* rec);

/* A name's last part: past its last / */
static const char* __fastcall__ last (const char* name)
{
    const char* p = strrchr (name, '/');

    return p ? p + 1 : name;
}

/* The stat record of the directory name is in.  0, or -1 (_oserror) */
static int __fastcall__ dirstat (const char* name, unsigned char* rec)
{
    char dir[HY_PATH_MAX + 1];
    unsigned n = last (name) - name;

    if (n > 1) {                                        /* (Less its last /, but for the root's own) */
        --n;
    }
    if (n > HY_PATH_MAX) {
        _oserror = HY_E_NAMETOOLONG;
        return -1;
    }
    memcpy (dir, name, n);
    dir[n] = 0;
    return _hy_stat (n ? dir : ".", rec);
}

unsigned char __fastcall__ _sysrename (const char* oldname, const char* newname)
{
    unsigned char a[HY_SR_SIZE], b[HY_SR_SIZE];
    const char* name = last (newname);

    if (*name == 0) {
        return HY_E_INVAL;
    }
    if (strlen (name) > NAME_MAX) {
        return HY_E_NAMETOOLONG;
    }
    if (dirstat (oldname, a) || dirstat (newname, b)) {
        return _oserror;
    }
    if (a[HY_SR_DEV] != b[HY_SR_DEV] || a[HY_SR_INST] != b[HY_SR_INST] ||     /* (As mv tells: the same directory?) */
        memcmp (a + HY_SR_QPATH, b + HY_SR_QPATH, 4)) {
        return HY_E_INVAL;
    }
    memset (a, 0xFF, sizeof a);
    strcpy ((char*) a + HY_SR_NAME, name);
    _hy_r.r[0] = (unsigned) oldname;
    _hy_r.r[1] = (unsigned) a;
    return hy_call (HY_WSTAT, &_hy_r);
}
