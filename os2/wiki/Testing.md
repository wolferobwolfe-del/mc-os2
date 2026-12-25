# Testing

## Done

On Windows, with the scripted console (`mctest.exe`): panels, menus, help, viewer, hex mode, editor, search and replace, copying, moving, deleting, making directories, drives, TAR and tar.gz archives, commands, F2 menu, finding and comparing files, mouse, resizing, saving the setup. The translation of keys for the Presentation Manager was tested by itself.

On ArcaOS in VirtualBox: both programs start and draw the panels correctly, `mc` in an OS/2 window.

## To do on OS/2

Please note the OS/2 version, codepage and file system.

- [ ] `mc` starts in a full screen and in an OS/2 window; colours and lines are right
- [ ] Function keys, cursor keys, Alt and Ctrl combinations, AltGr characters
- [ ] Mouse in both; the pointer leaves no traces
- [ ] Copy a file with extended attributes: `dir` in CMD.EXE shows the same EA size (`dir /n`)
- [ ] Commands, Ctrl-O, and the screen after leaving mc
- [ ] FAT drives, CD without a disc, network drives
- [ ] `mcpm` starts; menus, fonts, resizing, minimizing, closing with a changed file in the editor
- [ ] `mcpm` runs commands in windows and comes back after them
- [ ] Clipboard in both directions
- [ ] `mcpm --help` shows its text in a window
- [ ] Shutdown while `mcpm` runs
