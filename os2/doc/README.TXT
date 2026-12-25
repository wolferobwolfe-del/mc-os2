GNU Midnight Commander 4.8.33 for OS/2                          Release 1.0
===========================================================================

Midnight Commander (mc) is a file manager with two panels, a viewer and an
editor. This is a native 32-bit version for OS/2 Warp, eComStation and ArcaOS.
It needs no additional DLLs.

  MC.EXE        text mode, for full screens and OS/2 windows
  MCPM.EXE      Presentation Manager, with a window, menus and fonts

Both do the same, and both use the files in the SHARE directory.

IMPORTANT: This is the first release. The code which both programs share was
tested, but not yet the programs themselves on a running OS/2 system. Try them
with files you have a copy of.


INSTALLATION
------------
1. Unpack the archive with its directories, on a drive with long file names
   (HPFS, JFS):

       unzip mc-os2-1.0.zip -d C:\

   This makes the directory C:\MC-OS2. SHARE has to stay next to the programs.

2. Add the directory to the PATH in CONFIG.SYS, if you want to start mc from
   everywhere, and set HOME if you have not yet:

       SET HOME=C:\HOME

   mc keeps its settings in %HOME%\config\mc and its histories in
   %HOME%\data\mc.

3. For MCPM.EXE, make a program object: drag one from the Templates folder and
   enter C:\MC-OS2\MCPM.EXE as path and file name.

To remove mc, delete its directory and those two. MCPM.EXE also keeps the size
of its window in OS2.INI, under "Midnight Commander/2".


STARTING
--------
  mc                       with the current directory
  mc C:\OS2 D:\DATA        with these directories in the panels
  mc -e FILE               editor           (or: mcedit FILE)
  mc -v FILE               viewer           (or: mcview FILE)
  mc --diff FILE1 FILE2    compare files    (or: mcdiff FILE1 FILE2)
  mc --help                all options

--diff has to be the first option. MCPM.EXE takes the same options.


THE MOST IMPORTANT KEYS
-----------------------
  F1  Help             F6  Rename or move     Tab      other panel
  F2  User menu        F7  Make directory     Ins      tag a file
  F3  View             F8  Delete             + - *    tag by pattern
  F4  Edit             F9  Menu               Ctrl-O   show the output of
  F5  Copy             F10 Exit                        commands
  Alt-?  Find file     Ctrl-R  Read the panel again
  Ctrl-S Quick search  Ctrl-\  Directory hotlist

F1 opens the complete manual. It describes the Unix version. This file tells
what is different.


FILE NAMES AND DRIVES
---------------------
Inside mc, paths are written the Unix way: C:\OS2\SYSTEM is /c/OS2/SYSTEM, and
\\SERVER\DATA is /unc/SERVER/DATA. You may type both ways, everywhere. Commands
you start get names the OS/2 way.

Drives: the directory / shows all drives. Get there with

    cd /          or with ".." from the root directory of a drive

or type a drive letter, for example D: in the command line.


COMMANDS
--------
The command line runs CMD.EXE, or what OS2_SHELL or COMSPEC name. "cd" works
inside mc and changes the panel.

In MC.EXE, Ctrl-O shows the screen with the output of your commands.

In MCPM.EXE, commands run in OS/2 windows of their own. These wait for a key
when the command has ended. Ctrl-O opens a command window.

F2 has a menu with commands which you can change: F9, Command, "Edit menu
file". What Enter, F3 and F4 do with a kind of file is written in the file
which "Edit extension file" opens. The entries call programs such as unzip,
gzip, bzip2 and xz. They are not part of this package; put them in your PATH.


THE WINDOW OF MCPM.EXE
----------------------
Window   Font size, and some sizes of the window. You can also drag the border;
         mc uses all the lines and columns that fit. Size, position and font
         are kept.
Edit     Hold Shift and drag with the left button to mark a block. It is copied
         to the clipboard when you let go. "Paste" types the text of the
         clipboard into mc.
Mouse    Click, double-click, drag and the wheel work in the panels, menus and
         dialogs.
F1, F10 and Alt belong to mc here and not to the window.


THE EDITOR
----------
If all lines of a file end in CR LF, as usual on OS/2, the editor does not show
the CR and writes it back. New files get CR LF. Other files stay as they are.
F9, File, "Save as" converts them.


CODEPAGES
---------
mc uses the codepage of the session (CHCP). SET MC_CODEPAGE=CP850 overrides it.
Files in other character sets, UTF-8 too, can be viewed and edited: Alt-E.


WHAT IS DIFFERENT FROM THE UNIX VERSION
---------------------------------------
Added:
  Extended attributes and the hidden, system and archive flags are kept when
  files are copied. A line comparison is built in.

Not included:
  FTP, SFTP and FISH connections
  the external file systems: ZIP, RAR and others open as a list of their
    contents and can be unpacked from the F2 menu, but not be browsed.
    TAR (also .gz, .bz2, .xz with these programs) and CPIO can be browsed.
  the subshell and background copying
  translations; mc speaks English
  spell checking
  links, owners and Unix permissions, which OS/2 does not have. Only the
    write permission exists, as the read-only flag.


IF SOMETHING GOES WRONG
-----------------------
* Colours or lines look wrong: mc -b starts without colours, mc -a draws the
  lines with + - |.
* The mouse disturbs: mc -d.
* mc finds no help or colours: SHARE is not in the directory of the program.
* Settings are damaged: delete %HOME%\config\mc.

Please report problems with the name of the program, the OS/2 version, the
codepage and the file system at

    http://brinkbbs.org:8080/robert/mc-os2


LICENSE AND SOURCE
------------------
Midnight Commander is Copyright (C) 1994-2025 the Free Software Foundation and
its authors. See the file COPYING: GNU General Public License, version 3 or
later. There is ABSOLUTELY NO WARRANTY.

The complete source, with the changes for OS/2, is in the repository named
above. The original is at https://www.midnight-commander.org/

Built with Open Watcom C 2.0.
