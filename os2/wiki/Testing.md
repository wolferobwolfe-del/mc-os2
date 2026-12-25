# Testing

## Done

On Windows, with the scripted console (`mctest.exe`): panels, menus, help, viewer, hex mode, editor, search and replace, copying, moving, deleting, making directories, drives, TAR and tar.gz archives, commands, F2 menu, finding and comparing files, mouse, resizing, saving the setup. The translation of keys for the Presentation Manager was tested by itself.

On ArcaOS in VirtualBox, by hand: both programs start and draw correctly; commands and Ctrl-O; the F2 menu; copying, editing and deleting a file; mouse, clipboard and resizing in `mcpm`.

## To do on OS/2

Please note the OS/2 version, codepage and file system.

- [ ] `mc` in a full screen; the mouse pointer leaves no traces
- [ ] Alt and Ctrl combinations, AltGr characters
- [ ] Copy a file with extended attributes: `dir /n` shows the same EA size
- [ ] FAT drives, CD without a disc, network drives
- [ ] `mcpm`: changing the font, minimizing, closing with a changed file in the editor
- [ ] `mcpm --help` shows its text in a window
- [ ] Shutdown while `mcpm` runs
