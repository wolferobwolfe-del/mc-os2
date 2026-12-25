/*
   Entry point of the text mode OS/2 port of GNU Midnight Commander.

   Copyright (C) 2026 The mc-os2 authors

   This file is part of the OS/2 port of the Midnight Commander, distributed
   under the terms of the GNU General Public License, version 3 or later.
 */
#include <config.h>

int mc_main (int argc, char *argv[]);

int
main (int argc, char *argv[])
{
    mcos2_init (&argc, &argv);
    if (argc > 1 && strcmp (argv[1], "--diff") == 0)
    {
        /* there are no links to mc, so that the name of the program cannot select this */
        static char name[] = "mcdiff";

        argv++;
        argc--;
        argv[0] = name;
    }
    return mc_main (argc, argv);
}
