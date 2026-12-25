# How the port works

The sources of mc 4.8.33 are used directly. Changes are marked with `#ifdef MC_OS2`. Everything new is in `os2/`.

| Part | Files |
|---|---|
| The functions of GLib which mc uses | `os2/glib` |
| Files, paths, processes in the Unix way | `os2/src/posix.c`, `sys_os2.c`, `os2/include/mcos2.h` |
| Screen, keyboard and mouse layer of mc | `os2/src/tty-os2.c`, `con_keys.c` |
| Text mode console (VIO, KBD, MOU) | `os2/src/con_vio.c` |
| Presentation Manager window | `os2/src/con_pm.c`, `mcpm.rc` |
| Scripted console for tests on Windows | `os2/src/con_test.c`, `sys_nt.c` |
| Comparison of lines, in place of `diff` | `os2/src/linediff.c` |

The three consoles have the same interface, `os2/include/console.h`. That is the only difference between `MC.EXE` and `MCPM.EXE`.

In `MCPM.EXE`, the main thread owns the window and mc runs in a second thread. They share the contents of the screen and a queue of events. Commands are started with `DosStartSession`.
