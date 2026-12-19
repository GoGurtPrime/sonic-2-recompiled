# s2c

A hand translation of Sonic the Hedgehog 2 (Mega Drive, REV01) from the
[Sonic Retro disassembly](https://github.com/sonicretro/s2disasm) into C, so
the game runs as a native program with no 68000 or Z80 emulation.

No game data is in this repository. Art, levels, palettes and music are read
at run time from a ROM image, which you build from the disassembly or supply
yourself.

## Status

The whole game is translated: every routine of `s2.asm` and the Z80 sound
driver has a C version, and nothing in the game is left as a stand-in. All
zones load and play, with Tails, objects, badniks, bosses, act endings and
music and sound effects.

Played by hand from the start through Emerald Hill and Chemical Plant. Checked
by scripted runs: every zone loads; Emerald Hill 1 can be finished through the
results screen; the Chemical Plant, Aquatic Ruin, Mystic Cave, Casino Night
and Metropolis bosses appear and attack. Not tested yet: beating most bosses,
the special stage, the options and level select menus, two-player and the
ending. Expect bugs there. If the game reaches code it has no translation
for, it says so on the console and skips it.

Keys: arrows, A/S/D for A/B/C, Enter for Start, Esc to quit.

Current progress, the plan and the integration to-do list are in
[docs/STATUS.md](docs/STATUS.md); the translation rules are in
[docs/TRANSLATING.md](docs/TRANSLATING.md).

## Building (Windows)

Needs Visual Studio with the C++ tools, CMake, Ninja, Python 3, SDL2 from
vcpkg (`vcpkg install sdl2:x64-windows`, with vcpkg in `..\vcpkg` or
`VCPKG_ROOT` set), and a built copy of s2disasm in `..\s2disasm` (run its
`build.bat` once; that produces `s2built.bin` and `s2.lst`).

    build.bat
    build\s2c.exe

Keys: arrows, A/S/D for A/B/C, Enter for Start, Esc to quit.
`s2c --help` lists the options, including the bug-fix switches (`--fix NAME`
or `--fix all`) and test options such as `--zone ZZAA` (start in a zone and
act) and `--start X:Y` (start at a level position).

## Layout

- `src/core` - the machine: RAM, ROM and hardware address decoding, the VDP
  (ports, DMA and a scanline renderer), the YM2612 and PSG sound chips, and
  the translated Z80 sound driver.
- `src/game` - the translated game, one file per area of `s2.asm`. Routines
  keep their original names, labels and comments; `s2.h` explains the
  conventions; `dev_hooks.c` holds test-only options.
- `src/platform` - the SDL window, input, timing and test options.
- `tools/gen_symbols.py` - turns the disassembly's symbol table into
  `s2_symbols.h`, so the C code uses the same names as the assembly, and
  generates the prototypes, the fix-flag list and the table that maps ROM
  code addresses to C functions.

## Fidelity

RAM is a big-endian image with the original layout, and the translation keeps
values in the same 68000 registers as the original, so the port's RAM can be
compared with the original game's frame by frame (`--ram-trace`). The original
game's bugs are kept unless switched off with `--fix`.

Known differences: the port never drops a frame during play, so the
original's slowdown does not happen (load times are imitated); DAC drums may
play a few percent fast; and horizontal interrupts see RAM as it is at the end of the
frame's game logic.
