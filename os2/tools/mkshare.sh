#!/bin/sh
# Collect the support files in os2/share.  Needs a Unix shell with sed and perl;
# run it in the os2 directory.
set -e
rm -rf share.new; mkdir -p share.new/skins share.new/syntax share.new/help share.new/macros.d
cp ../misc/skins/*.ini share.new/skins/
cp ../misc/syntax/*.syntax share.new/syntax/
sed 's,@datarootdir@/@PACKAGE@,share,; s,@PACKAGE@,mc,' ../misc/syntax/Syntax.in > share.new/syntax/Syntax
for f in ../misc/syntax/*.syntax.in; do
  [ -f "$f" ] && sed 's/@[A-Z_]*@//g' "$f" > share.new/syntax/$(basename "$f" .in)
done
cp ../misc/mc.default.keymap ../misc/mc.emacs.keymap ../misc/mc.vim.keymap ../misc/filehighlight.ini share.new/
cp share.new/mc.default.keymap share.new/mc.keymap
cp ../misc/mc.lib share.new/
sed 's/@ENCODING_ISO8859@/ISO-8859/; s/@ENCODING_CP1251@/CP1251/; s/@ENCODING_CP866@/CP866/' ../misc/mc.charsets.in > share.new/mc.charsets
cp files/* share.new/
sed 's,@[A-Z_a-z]*@,,g' ../doc/man/mc.1.in > mc.1.tmp
sed 1d ../src/man2hlp/man2hlp.in > man2hlp.tmp
perl man2hlp.tmp mc.1.tmp ../doc/hlp/xnc.hlp share.new/help/mc.hlp
rm -f mc.1.tmp man2hlp.tmp
rm -rf share; mv share.new share
