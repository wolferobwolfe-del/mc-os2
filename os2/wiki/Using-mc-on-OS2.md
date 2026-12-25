# Using mc on OS/2

F1 opens the complete manual, which describes the Unix version. This page tells what is different.

## Starting

```
mc [DIR [DIR]]           mc -e FILE             editor
mc --help                mc -v FILE             viewer
                         mc --diff FILE FILE    compare
```

`mcedit`, `mcview` and `mcdiff` are command files for the last three.

## Paths and drives

Inside mc, `C:\OS2` is written `/c/OS2` and `\\SERVER\DATA` is `/unc/SERVER/DATA`. You may type both ways. Commands get names the OS/2 way.

* `cd /`, or `..` in the root directory of a drive, shows all drives.
* `D:` in the command line changes the drive.

## Commands

* The command line runs `CMD.EXE`. `cd` changes the panel.
* **Ctrl-O** shows the output of commands (`MC.EXE`) or opens a command window (`MCPM.EXE`).
* **F2** is a menu of commands. Change it with F9, *Command*, *Edit menu file*. It is run as a command file: write `%%PATH%%` for a variable.
* What Enter, F3 and F4 do with a kind of file is set with *Edit extension file*.

## Files

* Copying keeps extended attributes and the hidden, system and archive flags.
* Only the write permission exists, as the read-only flag.
* The editor hides the CR of files whose lines all end in CR LF, and writes it back. New files get CR LF.

## Not included

FTP, SFTP and FISH; the external file systems (ZIP files are listed and unpacked, but not browsed; TAR and CPIO can be browsed); subshell; background copying; translations; spell checking; links and owners.
