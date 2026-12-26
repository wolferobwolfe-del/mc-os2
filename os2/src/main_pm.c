/*
   Entry point of the Presentation Manager version of the OS/2 port of
   GNU Midnight Commander.

   Copyright (C) 2026 The mc-os2 authors

   This file is part of the OS/2 port of the Midnight Commander, distributed
   under the terms of the GNU General Public License, version 3 or later.
 */
#include <config.h>
#include "console.h"

int mc_main (int argc, char *argv[]);

int
main (int argc, char *argv[])
{
    mcos2_init (&argc, &argv);
    return con_pm_main (argc, argv, mc_main);
}
