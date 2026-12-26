# Issue log of the OS/2 port

Each entry is meant to become an issue in the devlion project
`robert/mc-os2`. "Status" says whether it is resolved and how.

## 1. Open Watcom C rejects run-time values in struct and array initializers

* Symptom: `E1054: Expression must be constant` for automatic variables such as
  `WRect r = { y, x, lines, cols };` and for all lists of dialog widgets.
* Resolution: rectangles are set with `rect_init()`, dialogs with the new
  `quick_dialog_init()`, and lists of widgets are written between
  `QUICK_WIDGETS (name)` and `QUICK_WIDGETS_END`, which on OS/2 makes them the
  arguments of `quick_widgets_init()` (`lib/widget/quick.[ch]`). The remaining
  places assign the members one by one.
* Status: resolved.

## 2. Open Watcom C rejects a typedef of an enum which is defined later

* Symptom: `E1115: Incomplete enum declaration` in `lib/search.h`.
* Resolution: the definition of `mc_search_cbret_t` was moved to its typedef.
* Status: resolved.

## 3. Checked integer arithmetic needs `__typeof__` or compiler builtins

* Symptom: the tar file system does not compile (`ckd_add` and friends).
* Resolution: `os2/include/lib/stdckdint.h` and `mcos2_ckd()` in
  `os2/src/posix.c` do the calculation with 64 bits.
* Status: resolved.

## 4. The Watcom headers define S_IFBLK, S_IFLNK and S_IFSOCK as 0

* Symptom: `E1039: Duplicate case value` in the cpio file system; every one of
  these tests would also have matched the wrong files.
* Resolution: `os2/include/mcos2.h` gives them the usual Unix values.
* Status: resolved.

## 5. A struct member called `lstat` collided with `stat`

* Symptom: `E1130: Duplicate name` in `lib/vfs/vfs.h`, since both names were
  mapped to the same function by a macro.
* Resolution: `mcos2_lstat()` is a function of its own.
* Status: resolved.

## 6. `con.h` cannot be created or committed

* Symptom: git refused the header of the console layer with "unable to index
  file 'os2/include/con.h'". CON is a device name on OS/2 and Windows, with any
  extension.
* Resolution: the header is called `console.h`.
* Status: resolved.

## 7. Saving a file in the editor made it read-only

* Symptom: after F2, the file and all copies of it were read-only, and the next
  save failed. `fstat()` of Open Watcom reports how the handle was opened, not
  the attributes of the file.
* Resolution: `mcos2_open()` remembers the name of each handle, and
  `mcos2_fstat()` asks for the attributes by name.
* Status: resolved.

## 8. Crash when mc ends

* Symptom: access violation in `g_string_free()` while the panels were freed.
  GLib accepts NULL there, the replacement did not.
* Resolution: `g_string_free()`, `g_ptr_array_foreach()` and
  `g_hash_table_remove_all()` accept NULL in `os2/glib/core.c`.
* Status: resolved.

## 9. Crash when a command of the user menu is started

* Symptom: access violation in `fputs()`. `fdopen()` returns NULL when its mode
  does not match the text or binary translation of the handle.
* Resolution: `mcos2_fdopen()` sets the translation first and passes a matching
  mode.
* Status: resolved.

## 10. Files were locked against other programs

* Symptom: a file which mc had open for writing could not be opened a second
  time. `open()` of Open Watcom does not share files.
* Resolution: `mcos2_open()` uses `sopen()` with `SH_DENYNO`.
* Status: resolved.

## 11. mcedit showed ^M at the end of every line

* Symptom: files with CR LF, that is, nearly all text files on OS/2.
* Resolution: when every line of a file ends in CR LF, the editor hides the CRs
  and writes them again when it saves. New files get CR LF. Files with other or
  mixed line ends are not changed.
* Status: resolved.

## 12. The comparison of files needs a `diff` program

* Symptom: "Two files are needed to compare", since there is no `diff` on OS/2
  and CMD.EXE does not understand the quoting of its options.
* Resolution: `os2/src/linediff.c` compares the lines itself. Its results were
  checked against GNU diff with 60 pairs of random files.
* Status: resolved.

## 13. 16-bit system calls near a 64 KB boundary of the stack

* Symptom: found by reading the generated code, not by a crash. VIO, KBD and MOU
  are 16-bit code. With the compiler option `-s` nothing makes sure that enough
  of the stack is left in the 64 KB segment when they are called. Large stack
  frames could also jump over the guard page.
* Resolution: compiled with `-s -sg`, which makes the compiler move the stack
  before such calls and grow it page by page.
* Status: resolved. Needs a longer run on a real system to be sure.

## 14. `wlink option resource` left mcpm.exe without resources

* Symptom: `wdump` showed 0 resources: no menu, no icon, and the window would
  not have been created.
* Resolution: the makefile binds them with `wrc`.
* Status: resolved.

## 15. The programs need a full test on OS/2

* The code which mc.exe and mcpm.exe share was tested on Windows with a scripted
  console. `con_vio.c`, `con_pm.c`, `main_pm.c` and `sys_os2.c` can only be
  tested on OS/2.
* Tested by hand on ArcaOS in VirtualBox. Seen step by step: both programs start
  and draw correctly; Ctrl-O in mc.exe shows the command screen and brings the
  panels back; a command in mcpm.exe opens a window, waits for a key, closes and
  mcpm.exe goes on.
* Also seen in a screenshot: mc.exe in a full screen draws correctly. The mouse
  pointer leaves no traces there.
* Reported as fine without details: Ctrl-O and the F2 menu in mcpm.exe; copying,
  editing and deleting a file; mouse, clipboard and resizing in mcpm.exe;
  extended attributes; AltGr characters; FAT drives; closing with a changed file;
  shutdown while mcpm.exe runs.
* Not tested: network drives, since none was available. The wiki page "Testing"
  lists this and a few smaller checks.
* Status: closed. Please open a new issue for problems with network drives.
