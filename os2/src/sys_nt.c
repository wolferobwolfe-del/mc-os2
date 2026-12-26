/*
   System calls for the Windows test build of the OS/2 port.  This is only
   meant for testing the shared code; it is not part of the OS/2 programs.

   Copyright (C) 2026 The mc-os2 authors

   This file is part of the OS/2 port of the Midnight Commander, distributed
   under the terms of the GNU General Public License, version 3 or later.
 */
#define MCOS2_NATIVE_API
#define WIN32_LEAN_AND_MEAN
#include <config.h>
#include <windows.h>

unsigned long mcos2_msec (void) { return GetTickCount (); }
void mcos2_sleep (unsigned long ms) { Sleep (ms); }
unsigned long mcos2_drives (void) { return GetLogicalDrives (); }

int
mcos2_codepage (void)
{
    const char *cp = getenv ("MC_TEST_CP");

    return cp != NULL ? atoi (cp) : 437;
}

int
mcos2_program_dir (char *buf, size_t n)
{
    char *p;

    if (GetModuleFileNameA (NULL, buf, (DWORD) n) == 0)
        return 0;
    p = strrchr (buf, '\\');
    if (p != NULL)
        *p = '\0';
    return 1;
}

int
mcos2_copy_attrs (const char *from, const char *to)
{
    (void) from;
    (void) to;
    return 0;
}

int
mcos2_fsinfo (int drive, char *label, char *type, unsigned long long *total,
              unsigned long long *avail)
{
    char root[4] = "A:\\";
    ULARGE_INTEGER a, t, f;

    root[0] = (char) ('A' + drive - 1);
    if (!GetDiskFreeSpaceExA (root, &a, &t, &f))
        return -1;
    *total = ((unsigned long long) t.HighPart << 32) | t.LowPart;
    *avail = ((unsigned long long) a.HighPart << 32) | a.LowPart;
    label[0] = type[0] = '\0';
    GetVolumeInformationA (root, label, 32, NULL, NULL, NULL, type, 32);
    return 0;
}
