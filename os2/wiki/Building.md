# Building

You need Open Watcom 2.0 with the OS/2 headers and libraries, on Windows or OS/2. The language is C.

```
cd os2
wmake -h              mc.exe and mcpm.exe
wmake -h mc.exe       only the text mode program
wmake -h TARGET=nt    mctest.exe, the test program for Windows
wmake -h clean
```

`WATCOM` has to be set and its programs be in the `PATH`. From Git Bash, `sh os2/build.sh` does both, if Open Watcom is in `C:\WATCOM`.

These need a Unix shell with perl, Git Bash for example:

| Script | Makes |
|---|---|
| `sh tools/mkshare.sh` | the support files in `os2/share` |
| `sh tools/mkzip.sh` | the archive in `os2/dist` |
| `sh tools/genrules.sh` | `objs.mk` and `rules.mk`, after files were added to `tools/sources.txt` |

After changing options in the makefile, run `wmake -h clean` first.
