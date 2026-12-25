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
