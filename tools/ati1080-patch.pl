#!/usr/bin/perl
# Changes the 1920x1080 60 Hz timing in the Mac OS 9 "ATI Driver Update"
# extension's ATY,Rage128y driver from ATI's own timing (2368-pixel line,
# 159.84 MHz) to the standard HDTV timing modern monitors expect over VGA
# (2200-pixel line, 148.50 MHz). Eight single bytes are changed in place, so
# the file's resource fork and Finder information are untouched.
#
# Usage under Mac OS X 10.4 on the MDD, with the Mac OS 9 disk mounted:
#     sudo perl ati1080-patch.pl "/Volumes/<OS 9 disk>/System Folder/Extensions/ATI Driver Update"
# (or on a Linux host with the volume mounted read-write, using its path there)
# To put the original bytes back:
#     sudo perl ati1080-patch.pl "<same path>" undo
#
# Every location is checked first. If the file is not exactly the expected
# version, nothing is changed.

use strict;
use Fcntl qw(SEEK_SET);

my $EXPECTED_SIZE = 3010576;

# file offset, original byte, new byte, field
my @sites = (
    [1230748, 0x3e, 0x3a, 'pixel clock (high byte): 159.84 -> 148.50 MHz'],
    [1230749, 0x70, 0x02, 'pixel clock (low byte)'],
    [1230752, 0x09, 0x08, 'line length (high byte): 2368 -> 2200'],
    [1230753, 0x40, 0x98, 'line length (low byte)'],
    [1230756, 0x20, 0x58, 'horizontal front porch: 32 -> 88'],
    [1230759, 0x90, 0x2c, 'horizontal sync width: 144 -> 44'],
    [1230766, 0x03, 0x04, 'vertical front porch: 3 -> 4'],
    [1230769, 0x03, 0x05, 'vertical sync width: 3 -> 5'],
);

my $path = shift or die "usage: perl ati1080-patch.pl <path to ATI Driver Update> [undo]\n";
my $undo = (defined $ARGV[0] && $ARGV[0] eq 'undo');

my $size = -s $path;
die "Cannot find $path\n" unless defined $size;
die "Unexpected file size $size (expected $EXPECTED_SIZE); nothing was changed.\n"
    unless $size == $EXPECTED_SIZE;

open(my $fh, '+<', $path) or die "Cannot open $path for writing: $!\n";
binmode($fh);

sub get_byte {
    my ($off) = @_;
    seek($fh, $off, SEEK_SET) or die "seek failed: $!\n";
    my $b = '';
    read($fh, $b, 1) == 1 or die "read failed at $off\n";
    return ord($b);
}

my ($n_orig, $n_new) = (0, 0);
foreach my $s (@sites) {
    my ($off, $orig, $new) = @$s;
    my $have = get_byte($off);
    if    ($have == $orig) { $n_orig++; }
    elsif ($have == $new)  { $n_new++; }
    else {
        die sprintf("Unexpected byte %02x at offset %d; this is not the expected file version.\n" .
                    "Nothing was changed.\n", $have, $off);
    }
}

my $total = scalar @sites;
if (!$undo && $n_new == $total)  { print "Already patched; nothing to do.\n"; exit 0; }
if ($undo  && $n_orig == $total) { print "Already original; nothing to do.\n"; exit 0; }
if ($n_orig != $total && $n_new != $total) {
    die "The file is partly patched ($n_new of $total bytes); nothing was changed.\n";
}

foreach my $s (@sites) {
    my ($off, $orig, $new, $what) = @$s;
    my $want = $undo ? $orig : $new;
    seek($fh, $off, SEEK_SET) or die "seek failed: $!\n";
    print $fh chr($want) or die "write failed at $off: $!\n";
    printf("%s offset %d -> %02x  (%s)\n", $undo ? 'restored' : 'patched ', $off, $want, $what);
}
close($fh) or die "close failed: $!\n";

open($fh, '<', $path) or die "Cannot reopen $path: $!\n";
binmode($fh);
foreach my $s (@sites) {
    my ($off, $orig, $new) = @$s;
    my $want = $undo ? $orig : $new;
    die "Read-back mismatch at offset $off.\n" unless get_byte($off) == $want;
}
close($fh);
print $undo ? "Done: original timing restored.\n" : "Done: standard 1920x1080 timing written and verified.\n";
