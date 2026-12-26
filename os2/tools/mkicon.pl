#!/usr/bin/perl
# Draws src/mcpm.ico, an OS/2 icon of 32 x 32 pixels in 16 colours:  perl tools/mkicon.pl src/mcpm.ico
use strict;
use warnings;
my @p = map { [(-1) x 32] } 0 .. 31;    # -1: transparent; row 0 is the top one
sub box { my ($x0, $y0, $x1, $y1, $c) = @_; for my $y ($y0 .. $y1) { $p[$y][$_] = $c for $x0 .. $x1 } }
box(0, 3, 31, 28, 0);                   # outline
box(1, 4, 30, 6, 6);                    # menu bar
box(1, 7, 30, 24, 4);                   # panels
box(1, 25, 30, 27, 6);                  # keys
box(3, 5, 6, 5, 0); box(9, 5, 12, 5, 0); box(15, 5, 19, 5, 0);
for my $x0 (1, 16) {
    box($x0, 8, $x0 + 14, 8, 14); box($x0, 23, $x0 + 14, 23, 14);
    box($x0, 8, $x0, 23, 14); box($x0 + 14, 8, $x0 + 14, 23, 14);
}
box(2, 12, 14, 12, 14);                 # selected file
box(3, 10, 8, 10, 15); box(3, 14, 10, 14, 15); box(3, 16, 7, 16, 15); box(3, 18, 11, 18, 11); box(3, 20, 9, 20, 15);
box(18, 10, 24, 10, 15); box(18, 12, 22, 12, 15); box(18, 14, 27, 14, 10); box(18, 16, 25, 16, 15); box(18, 18, 21, 18, 15);
box($_, 26, $_ + 2, 26, 0) for 3, 8, 13, 18, 23;
my @rgb = ([0,0,0],[0x80,0,0],[0,0x80,0],[0x80,0x80,0],[0,0,0x80],[0x80,0,0x80],[0,0x80,0x80],[0x80,0x80,0x80],
    [0xcc,0xcc,0xcc],[0xff,0,0],[0,0xff,0],[0xff,0xff,0],[0,0,0xff],[0xff,0,0xff],[0,0xff,0xff],[0xff,0xff,0xff]);
my ($and, $xor, $col) = ('', '', '');
for my $y (reverse 0 .. 31) {
    $and .= pack 'B32', join '', map { $_ < 0 ? 1 : 0 } @{ $p[$y] };
    $xor .= pack 'B32', '0' x 32;
    $col .= pack 'H32', join '', map { sprintf '%x', $_ < 0 ? 0 : $_ } @{ $p[$y] };
}
# as in every OS/2 colour icon: the masks first (XOR below AND), then the colours
my $h = 14 + 12 + 6 + 14 + 12 + 48;
sub head { my ($off, $cy, $bits) = @_; pack 'a2VvvV Vvvvv', 'CI', 26, 16, 16, $off, 12, 32, $cy, 1, $bits }
open my $f, '>:raw', $ARGV[0] or die "$ARGV[0]: $!\n";
print $f head($h, 64, 1), "\0\0\0\xff\xff\xff", head($h + 256, 32, 4),
    (map { pack 'CCC', reverse @$_ } @rgb), $xor, $and, $col;
close $f;
