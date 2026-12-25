#!/bin/sh
# Pack the distribution archive dist/mc-os2-VERSION.zip.  Run it in the os2 directory after
# wmake and tools/mkshare.sh.  Needs zip (Info-ZIP).
set -e
v=$(sed -n 's/.*MCOS2_RELEASE "\(.*\)".*/\1/p' include/config.h)
for f in mc.exe mcpm.exe share/help/mc.hlp; do [ -f $f ] || { echo "$f is missing"; exit 1; }; done
mkdir -p dist
s=$(mktemp -d dist/stage.XXXXXX)
d=$s/mc-os2
mkdir $d
cp mc.exe mcpm.exe $d/
cp -r share $d/share
rmdir $d/share/macros.d 2>/dev/null || true
crlf() { sed 's/\r$//; s/$/\r/' "$1" > "$2"; }
for f in mcedit.cmd mcview.cmd mcdiff.cmd; do crlf doc/$f $d/$f; done
crlf doc/README.TXT $d/readme.txt
crlf ../COPYING $d/copying
crlf ../AUTHORS $d/authors
crlf doc/FILE_ID.DIZ $d/file_id.diz
# bulletin boards look for it at the top
cp $d/file_id.diz $s/FILE_ID.DIZ
rm -f dist/mc-os2-$v.zip
(cd $s && zip -q -9 -r -X ../mc-os2-$v.zip FILE_ID.DIZ mc-os2)
rm -r "$s"
ls -l dist/mc-os2-$v.zip
