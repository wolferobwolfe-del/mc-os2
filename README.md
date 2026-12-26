# mc-os2

A native OS/2 port of GNU Midnight Commander 4.8.33, built with Open Watcom C.
It has two programs: `mc.exe` for text mode and `mcpm.exe` for the Presentation
Manager.

* [User documentation](https://github.com/wolferobwolfe-del/mc-os2/blob/main/os2/doc/README.TXT)
* [Building](https://github.com/wolferobwolfe-del/mc-os2/blob/main/os2/wiki/Building.md): `cd os2` and `wmake -h`
* [How the port works](https://github.com/wolferobwolfe-del/mc-os2/blob/main/os2/wiki/How-the-port-works.md)
* [Issue log](https://github.com/wolferobwolfe-del/mc-os2/blob/main/os2/ISSUES.md)

Everything written for OS/2 is in `os2/`. The rest is the original source, with
changes marked by `#ifdef MC_OS2`.

First release: both programs work on ArcaOS. What is still to be tried is listed in
[Testing](https://github.com/wolferobwolfe-del/mc-os2/blob/main/os2/wiki/Testing.md).

License: GNU General Public License, version 3 or later, see [COPYING](https://github.com/wolferobwolfe-del/mc-os2/blob/main/COPYING).
