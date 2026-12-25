/*
   System calls of the OS/2 port of GNU Midnight Commander.

   Copyright (C) 2026 The mc-os2 authors

   This file is part of the OS/2 port of the Midnight Commander, distributed
   under the terms of the GNU General Public License, version 3 or later.
 */
#define MCOS2_NATIVE_API
#include <config.h>
#define INCL_DOS
#define INCL_DOSERRORS
#include <os2.h>

unsigned long
mcos2_msec (void)
{
    ULONG ms = 0;

    DosQuerySysInfo (QSV_MS_COUNT, QSV_MS_COUNT, &ms, sizeof (ms));
    return ms;
}

void
mcos2_sleep (unsigned long ms)
{
    DosSleep (ms);
}

unsigned long
mcos2_drives (void)
{
    ULONG cur, map = 0;

    DosQueryCurrentDisk (&cur, &map);
    return map & 0x3FFFFFFUL;
}

int
mcos2_codepage (void)
{
    ULONG cp[8], n = 0;

    if (DosQueryCp (sizeof (cp), cp, &n) != 0 || n < sizeof (ULONG) || cp[0] == 0)
        return 437;
    return (int) cp[0];
}

int
mcos2_program_dir (char *buf, size_t n)
{
    PTIB tib;
    PPIB pib;
    char *p;

    DosGetInfoBlocks (&tib, &pib);
    if (DosQueryModuleName (pib->pib_hmte, (ULONG) n, buf) != 0)
        return 0;
    p = strrchr (buf, '\\');
    if (p != NULL)
        *p = '\0';
    return 1;
}

int
mcos2_fsinfo (int drive, char *label, char *type, unsigned long long *total,
              unsigned long long *avail)
{
    FSALLOCATE a;
    FSINFO v;
    char dev[3], b[sizeof (FSQBUFFER2) + 3 * CCHMAXPATH];
    PFSQBUFFER2 q = (PFSQBUFFER2) (void *) b;
    ULONG n = sizeof (b);
    unsigned long long unit;

    label[0] = type[0] = '\0';
    if (DosQueryFSInfo ((ULONG) drive, FSIL_ALLOC, &a, sizeof (a)) != 0)
        return -1;
    unit = (unsigned long long) a.cSectorUnit * a.cbSector;
    *total = unit * a.cUnit;
    *avail = unit * a.cUnitAvail;
    if (DosQueryFSInfo ((ULONG) drive, FSIL_VOLSER, &v, sizeof (v)) == 0)
    {
        strncpy (label, v.vol.szVolLabel, 31);
        label[31] = '\0';
    }
    dev[0] = (char) ('A' + drive - 1);
    dev[1] = ':';
    dev[2] = '\0';
    if (DosQueryFSAttach ((PCSZ) dev, 0, FSAIL_QUERYNAME, q, &n) == 0)
    {
        strncpy (type, (const char *) q->szName + q->cbName + 1, 31);
        type[31] = '\0';
    }
    return 0;
}

/* Copy the extended attributes and the hidden, system and archive flags.
   mc itself copies only the data and the time stamps. */
int
mcos2_copy_attrs (const char *from, const char *to)
{
    char src[PATH_MAX], dst[PATH_MAX];
    FILESTATUS3 fs, fd;
    ULONG i;
    int bad = 0;
    PVOID mem = NULL;
    /* the list of values gets a 64K segment of its own */
    const ULONG ENUM_SIZE = 1024, FEA_START = 0x10000, FEA_SIZE = 0xFFF0;

    strcpy (src, mcos2_native (from));
    strcpy (dst, mcos2_native (to));

    if (DosAllocMem (&mem, FEA_START + 0x10000, PAG_COMMIT | PAG_READ | PAG_WRITE) == 0)
    {
        PDENA2 en = (PDENA2) mem;
        PGEA2LIST gl = (PGEA2LIST) (void *) ((char *) mem + ENUM_SIZE);
        PFEA2LIST fl = (PFEA2LIST) (void *) ((char *) mem + FEA_START);

        /* one attribute at a time: a file has only a few */
        for (i = 1;; i++)
        {
            ULONG count = 1;
            EAOP2 op;

            if (DosEnumAttribute (ENUMEA_REFTYPE_PATH, src, i, en, ENUM_SIZE, &count,
                                  ENUMEA_LEVEL_NO_VALUE) != 0 || count == 0)
                break;
            gl->list[0].oNextEntryOffset = 0;
            gl->list[0].cbName = en->cbName;
            memcpy (gl->list[0].szName, en->szName, (size_t) en->cbName + 1);
            gl->cbList = sizeof (GEA2LIST) + en->cbName;
            fl->cbList = FEA_SIZE;
            op.fpGEA2List = gl;
            op.fpFEA2List = fl;
            op.oError = 0;
            if (DosQueryPathInfo ((PCSZ) src, FIL_QUERYEASFROMLIST, &op, sizeof (op)) != 0)
            {
                bad = 1;
                continue;
            }
            op.fpGEA2List = NULL;
            op.oError = 0;
            if (DosSetPathInfo ((PCSZ) dst, FIL_QUERYEASIZE, &op, sizeof (op), 0) != 0)
                bad = 1;
        }
        DosFreeMem (mem);
    }

    if (DosQueryPathInfo ((PCSZ) src, FIL_STANDARD, &fs, sizeof (fs)) == 0
        && DosQueryPathInfo ((PCSZ) dst, FIL_STANDARD, &fd, sizeof (fd)) == 0)
    {
        const ULONG keep = FILE_HIDDEN | FILE_SYSTEM | FILE_ARCHIVED;
        ULONG want = (fd.attrFile & ~keep) | (fs.attrFile & keep);

        if (want != fd.attrFile)
        {
            fd.attrFile = want;
            if (DosSetPathInfo ((PCSZ) dst, FIL_STANDARD, &fd, sizeof (fd), 0) != 0)
                bad = 1;
        }
    }
    return bad ? -1 : 0;
}
