# macos9-rage-patch

**Rage 128 1080p Patcher** (`Rage1080Patcher.bin`, creator `Rg18`, version
0.1) is a small Mac OS 9 (PowerPC) application that changes the 1920x1080
60 Hz display timing built into ATI's Rage 128 drivers for Mac OS 9.

## What it changes and why

Mac OS 9's "ATI Driver Update" extension offers a 1920x1080 60 Hz mode on
Rage 128 cards, but with ATI's own timing: a 2368-pixel line and a 159.84 MHz
pixel clock. Current monitors expect the standard HDTV timing for 1920x1080 at
60 Hz (2200-pixel line, 148.50 MHz pixel clock), and may not show ATI's version
correctly over VGA. The app rewrites that one timing entry to the standard
values:

| Field | ATI's value | Standard value |
|---|---|---|
| Pixel clock | 159.84 MHz | 148.50 MHz |
| Line length (total pixels) | 2368 | 2200 |
| Horizontal front porch | 32 | 88 |
| Horizontal sync width | 144 | 44 |
| Vertical front porch | 3 | 4 |
| Vertical sync width | 3 | 5 |

That is 8 bytes per driver, in each of the four Rage 128 drivers in the file
that carry the entry: `ATY,Rage128y`, `ATY,Rage128s`, `ATY,Rage128Ps` and
`ATY,Rage128Pd` (32 bytes in all), in the data fork only. Nothing else in the
file changes; its resource fork and Finder information are untouched. Cards
whose Mac OS 9 driver is one of these four are affected; other modes and other
cards are not.

## The file it expects

"ATI Driver Update" version 2.4.4, whose data fork is exactly 3010576 bytes.
On a Mac OS 9 system it is `System Folder:Extensions:ATI Driver Update`. The
copy this was developed against has the data fork MD5
`36017f16d9b24875b3e1c58b6bc6686d`. The app checks the size and, for each
driver, that all 8 bytes are either ATI's values or the standard values; a
driver whose bytes are anything else is shown as "not recognised; will be
left alone" and is not written.

## Using it

1. Keep a copy of "ATI Driver Update".
2. Start the app. It opens "ATI Driver Update" in the Extensions folder of the
   running System Folder (or use **Choose File** to pick another copy) and
   shows each driver's state: "ATI timing", "standard timing", "read error"
   or "not recognised".
3. Click **Use Standard**, then **Confirm** (clicking anywhere else cancels).
   Every driver that has ATI's timing gets the standard timing, and the
   bytes are read back.
4. Restart Mac OS 9 for the change to take effect.

**Undo:** **Use ATI's**, then **Confirm**, writes ATI's original bytes back
into every driver that has the standard timing. Restart again.

The file in the running System Folder may be in use and refuse to be written;
the app then says so. In that case patch a copy with Choose File, swap it in,
and restart. Everything the app finds and does is appended to
`Rage 128 1080p Patcher Log.txt` next to the app. The File menu has the same
commands as the buttons.

## Status on real hardware

Version 0.1 has been run on the owner's Power Mac G4 (MDD) under Mac OS 9 (as
reported by the person who ran it; no log or photograph was examined):
reading "ATI Driver Update" works and reports the expected states. Its write
path has not been confirmed on a real machine.

## Getting the app onto Mac OS 9

`Rage1080Patcher.bin` (attached to the release) is MacBinary: one file holding
the data fork (the PEF code), the resource fork, and the Finder type (`APPL`)
and creator. Copy it to the Mac by any route (network share, FTP, CD, USB
stick) and decode it there with StuffIt Expander or another MacBinary
decoder. Copying the decoded app across a non-Mac file system loses its
resource fork and type, so decode on the Mac. It needs a PowerPC Mac running
Mac OS 9 and asks for a 4 MB memory partition.

## Command-line alternative: `tools/ati1080-patch.pl`

A Perl script that makes the same change from Mac OS X or Linux, for example
from Mac OS X on the same machine with the Mac OS 9 volume mounted, or from a
Linux machine with the volume mounted read-write:

```sh
sudo perl tools/ati1080-patch.pl "/Volumes/<OS 9 disk>/System Folder/Extensions/ATI Driver Update"
sudo perl tools/ati1080-patch.pl "<same path>" undo
```

Its limits:

- It changes only the `ATY,Rage128y` driver's entry (8 bytes), not the other
  three drivers. The app changes all four.
- It needs the path to reach the file's data fork, as it does on Mac OS X
  and with Linux's `hfs` file system. Only the data fork is written.
- It checks the file size (3010576 bytes) and every byte before writing; if
  the file is not the expected version, or is only partly patched, nothing
  is changed. It reads the bytes back afterwards.

The script was run here on a plain copy of the expected file: apply, a second
apply (reported "already patched"), undo back to the original MD5, and a
wrong-size file (refused). It has not been run on a mounted Mac OS 9 volume
or on a real Mac.

## Building

The app is built with [Retro68](https://github.com/autc04/Retro68)'s PowerPC
toolchain: GCC produces an XCOFF executable, `MakePEF` turns it into a PEF
code fragment, and `Rez` wraps that fragment and the resources from
`src/app.r` into a MacBinary file.

Prerequisites on Arch Linux: a Retro68 build with PowerPC support under
`/opt/retro68` (`powerpc-apple-macos-gcc`, `MakePEF`, `Rez`, `RIncludes`), and
`sudo pacman -S meson ninja`. If Retro68 lives somewhere else, change the
`retro68` constant at the top of `cross/retro68-ppc.ini`. If `meson setup`
stops with "Unknown linker(s)" naming `powerpc-apple-macos-ar`, run that
program by hand: Retro68's binutils may need flex's `libfl.so.2` (Arch
package `flex`).

```sh
meson setup build --cross-file cross/retro68-ppc.ini
meson compile -C build          # builds build/Rage1080Patcher.bin
```

## Layout

```
meson.build                 build definition
cross/retro68-ppc.ini       Meson cross file for Retro68 (PowerPC)
src/ati_main.c              the app (Mac OS 9 user interface and file access)
src/atitiming.c, .h         the timing bytes, their offsets and state recognition
src/app.r                   Rez source: 'cfrg' and 4 MB 'SIZE' resources
tools/ati1080-patch.pl      command-line alternative (one driver only)
```

Licensed under the MIT License; see [LICENSE](LICENSE).
