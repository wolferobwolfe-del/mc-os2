# Testing

## Done

On Windows, with the scripted console (`mctest.exe`): panels, menus, help, viewer, hex mode, editor, search and replace, copying, moving, deleting, making directories, drives, TAR and tar.gz archives, commands, F2 menu, finding and comparing files, mouse, resizing, saving the setup. The translation of keys for the Presentation Manager was tested by itself.

On ArcaOS in VirtualBox, by hand:

- Both programs start and draw correctly, `mc` also in a full screen, where the mouse pointer leaves no traces
- Commands, Ctrl-O and the F2 menu
- Copying, editing and deleting a file; extended attributes; FAT drives
- AltGr characters
- `mcpm`: mouse, clipboard, resizing, closing with a changed file in the editor, shutdown while it runs

## Not tested yet

Please note the OS/2 version, codepage and file system.

- [ ] Network drives: none was available
- [ ] A CD drive without a disc
- [ ] `mcpm`: changing the font, minimizing
- [ ] `mcpm --help` shows its text in a window
- [ ] OS/2 Warp and eComStation, and a real machine
