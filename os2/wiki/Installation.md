# Installation

You need OS/2 Warp 3 or later, eComStation or ArcaOS, and a drive with long file names (HPFS or JFS). No additional DLLs are needed.

1. Unpack the archive with its directories: `unzip mc-os2-1.0.zip -d C:\`. This makes `C:\MC-OS2`. The directory `SHARE` has to stay next to the programs.
2. Optional: add `C:\MC-OS2` to the `PATH` in `CONFIG.SYS`, and set `HOME` (for example `SET HOME=C:\HOME`), then restart.
3. For `MCPM.EXE`, drag a program object from the Templates folder and enter `C:\MC-OS2\MCPM.EXE`.

## Where settings are kept

| What | Where |
|---|---|
| Settings, own menu, own key bindings | `%HOME%\config\mc` |
| Histories, cursor positions | `%HOME%\data\mc` |
| Window size and font of `MCPM.EXE` | `OS2.INI`, application `Midnight Commander/2` |

## Environment variables

| Variable | Meaning |
|---|---|
| `HOME` | where the settings are kept |
| `TMP` | temporary files |
| `OS2_SHELL`, `COMSPEC` | the command processor |
| `MC_CODEPAGE` | overrides the codepage, for example `CP850` |

## Programs mc can use

They are not included, and have to be in the `PATH`: `gzip`, `bzip2`, `xz` (compressed files and archives), `unzip`, `zip` (F2 menu and ZIP files).
