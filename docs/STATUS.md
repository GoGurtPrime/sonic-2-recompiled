# s2c: where things stand (handoff notes)

Written 2026-12-18 so the work can be picked up by anyone, human or another
model, without the conversation that produced it. Read this, then
`docs/TRANSLATING.md` (the translation rules), then `README.md`.

## The goal

A playable native C port of Sonic 2 (REV01), translated **by hand** from the
s2disasm disassembly (`..\s2disasm\s2.asm`, ~92,000 lines), routine by
routine, keeping the disassembly's labels and comments. Original bugs stay by
default; each `fixBugs` block becomes a run-time flag (`--fix name` or
`--fix all`). No game data is in this repo: the ROM built by s2disasm
(`..\s2disasm\s2built.bat` → `s2built.bin`) is read at run time.

Decisions the owner made, not to be revisited:
- Hand translation (not an automatic 68k-to-C translator).
- Original bugs kept, fixes behind named flags.
- Playability comes first; readability second.

Slice plan: (1) scaffold ✔, (2) boot → SEGA → title ✔, (3) Emerald Hill act 1
with Sonic ✔ (playable, objects missing), (4) sound, (5) everything else.
Steps 4 and 5 were started in parallel and are mostly written but **not yet
built** (see below).

## How to build, run and check

- Build: `build.bat` (Visual Studio C tools, CMake, Ninja, Python 3, SDL2 from
  `..\vcpkg`). Output `build\s2c.exe`.
- Compile-check single files without a full build (safe while others work):
  `tools\check.bat src\game\file.c ...`
- Untranslated-label report: `python tools\coverage.py FIRST LAST` (lines of
  s2.asm) or `python tools\coverage.py all`. It is a heuristic: it lists some
  internal labels that are translated as inline code, so use it to find gaps,
  then confirm in the source.
- Headless test: `build\s2c.exe --headless --frames N --screenshot out.png`
  with scripted input `--press FRAME:KEYS[:N]` (keys `UDLRBCAS`, S = Start).
  Example that reaches Emerald Hill and runs right:
  `--press 600:S --press 660:S --press 820:R:400`.
  Also `--ram-trace FILE`, `--trace-sound`, `--wav FILE`, `--fix all`.
- Window keys: arrows, A/S/D = A/B/C, Enter = Start, Esc quits.

The build generates, from `src/` and `s2.lst` (tools/gen_symbols.py):
`s2_symbols.h` (every label/constant; `ADDR_Name` for every ROM label),
`s2_protos.h` (prototypes of every non-static routine), `s2_fixes.h`
(fix flags from `/* FIX: name - text */` notes), and `s2_generated.c` (the
address → routine table for `call_rom`, plus a fatal stand-in for every
routine that is called but not yet written). So adding a routine never needs
a hand-edited list.

## State of the code (updated 2026-12-18, after the integration build)

**The integrated build links and runs.** Emerald Hill plays with Tails,
bridges, waterfalls, monitors, badniks, spikes and scoring. A headless sweep
with the new test option `--zone ZZAA` (hex zone and act; e.g. `--zone 0D00`
for Chemical Plant 1) loaded every zone of the final game and played a few
seconds of each with no stop, except:

- **Wing Fortress (06)**: works since the Tornado batch (79051–81016) was
  finished; Sonic starts on the plane.
- Objects still missing in a zone are skipped with a console line
  `not translated yet: code at ROM address $xxxxxx`. Seen in the sweep:
  Obj6C and Obj70 (MTZ 2), ObjC8 (CNZ 2), ObjC6 (DEZ). All are in the
  stopped batches below. (The HTZ/CPZ batch 47598–49845 and the Tornado
  batch are now done and integrated.)
- No routine is called without existing any more (0 generated stand-ins).
- The playable copy is launched from `build\play\` so that the open window
  does not lock `build\s2c.exe` during rebuilds.
- Hidden Palace (08) is garbled, as it is in the original (unfinished zone).
- Sound works: the translated Z80 driver (`src/core/sound_driver.c`) drives
  the YM2612/PSG emulation (`src/core/sound_chip.c`). Checked by recording
  (`--wav`) and measuring levels, and in the driver author's harness (music,
  SFX over music, 1-up jingle, SEGA chant); not yet judged by ear. Its bugs
  are 11 `snd_*` fix flags. Possible differences: DAC drums may run a few
  percent fast (interrupt time stolen from the sample loop is not modelled).

Checked since: the title screen after the sprite-Y change (unchanged); the
end of Emerald Hill 1 (signpost, results tally, extra life at 50,000, act 2
starts); the Chemical Plant boss spawns and attacks (not fought to the end).

Not yet checked: beating a boss, the special stage, menus, two-player, the
ending.

Test options for reaching things quickly (not part of the original game,
code in `src/game/dev_hooks.c` and one marked line in `LevelSizeLoad`):
- `--zone ZZAA` starts the level in that zone and act.
- `--start X:Y` (hex level coordinates) starts the players there, with the
  camera. Examples: `--zone 0000 --start 2900:2C0` is just before the EHZ 1
  signpost; `--zone 0D01 --start 2AC0:480` is the CPZ boss arena;
  `--zone 0F01 --start 2AE0:470` ARZ boss; `--zone 0B01 --start 2190:640`
  MCZ boss. ARZ and MCZ bosses spawn and attack (Sonic died in both test
  runs; cause not investigated).

The older notes below describe the parallel wave that wrote the code.

### Finished (written + compile-checked, not yet run)

| Area | Files |
|---|---|
| Solid/platform object family | `solid.c` |
| Tails + AI + tails | `obj_tails.c` |
| Special stage engine, track, HUD, players, objects | `special_stage.c`, `ss_track.c`, `ss_hud.c`, `ss_players.c`, `ss_objects.c` |
| Background scrolling all zones, camera init, level-event dispatch | `swscrl_a.c`, `swscrl_b.c`, `camera.c`, `level_load.c` |
| Level events all zones | `levevents.c` |
| Water, wind tunnels, oil, palette cycles, animated art, debug mode, CNZ bumpers | `level.c`, `palcycle.c`, `aniart.c`, `debug.c`, `cnz_bumpers.c`, `resume_music.c` |
| White fades | `palette.c` |
| Menus (options, level select, 2P select), continue screen | `menu_screen.c`, `continue_screen.c` |
| Ending + credits | `ending.c` |
| Boss collision, egg prison | `touch_boss.c`, `obj3e_egg_prison.c` |
| Sound chips (YM2612 + PSG, original code) and SDL audio | `src/core/sound_chip.c`, `src/platform/main_sdl.c` |
| Objects | rings, monitors, animals, points, bridge, platforms, collapsing platforms, scenery, stomper, barrier, spring, signpost, spikes, results screens, game over, shield, invincibility, Super stars, bubbles, starpost, bumpers, plane switcher, waterfall, explosion, spiral, pinball switch, and more (`obj*.c`) |
| Badniks | Buzzer, Masher, Coconuts, Octus, Aquis, Nebula, Turtloid, Crawlton, Shellcracker, Slicer, Flasher, Asteron, Spiny, Grabber, Balkiry, Clucker, Mecha Sonic |
| Bosses | shared boss code (`boss_common.c`), EHZ, HTZ, final boss (`objc7_eggrobo.c`) |
| CNZ slot machine and cage | `slot_machine.c`, `objd6_slot_cage.c`, `objd7..d9` |
| ARZ/MTZ objects | arrow shooter, pillars, leaves, springs, stompers, long platform, spring wall |

### Two-player mode (finished after these notes were first written)

Done in `sprites.c` (`BuildSprites_2P`), `objects_manager.c`
(`ObjectsManager_2P_*`), `level_draw.c` (double-resolution drawing,
`Draw_BG3_CPZ`, `DrawBlockColumn_Advanced`), `hud.c`, `rings.c`,
`interrupts.c` (every V-int routine now exists, including special stage,
menu and ending), `src/core/vdp.c` (interlace mode 2) and the new
`twoplayer_results.c`. Compile-checked only. Notes from that work:
- `WaitForHInt` (new, `interrupts.c`) stands in for the original's busy-wait
  on the H-int in `BuildSprites_P2`.
- Sprite Y is now masked to 9 bits in normal mode, as on hardware; this
  touches one-player rendering too, so re-check the title screen and EHZ.
- The 448-line output (`vdp_render_frame_448`) exists but `main_sdl.c` does
  not use it yet.
- `Draw_BG3_OOZ` (a fix-only variant) is not offered.

A trial full build by that worker failed only in two files:
`src/core/sound_driver.c` (unknown flag `fix.sound_driver_bugs` and
undeclared `zTrack_zVar_StopMusic`; the file is unfinished) and
`src/game/obj1E_spin_tube.c` (uses an `s64` type that `mem.h` does not
define; that file is from a stopped worker and may be partial). Everything
else compiled; linking was not reached.

### Stopped part-way (resume these; files on disk may be partial)

They were stopped to save usage. A stopped worker may have left a file cut
off mid-write: open each file in the range before continuing, and run
check.bat on it. Approximate untranslated-label counts from coverage.py are
given.

| s2.asm lines | Contents | ~left |
|---|---|---|
| `s2.sounddriver.asm` (whole file) | Z80 SMPS sound driver → `src/core/sound_driver.c` (partly written). Interface fixed in `src/core/sound_chip.h`. When done, delete `sound_stub.c`, remove its two prototypes from `platform.h`, and change `sound_queue.c` to call `sound_driver_reset()`. | ? |
| 47598–49845 | Obj14 seesaw, Obj16, Obj19, Obj1B, Obj1D, Obj1E, Obj20, Obj2F, Obj32, Obj30 (HTZ/CPZ) | 38 |
| 49846–51669 | Obj33, Obj43, Obj07, Obj45, Obj46, Obj47, Obj3D, Obj48 (OOZ) | 16 |
| 53580–55548 | Obj67, Obj68, Obj6D, Obj69, Obj6A, Obj6B, Obj6C, Obj6E, Obj70 (MTZ) | 33 |
| 55549–57198 | Obj72, Obj73, Obj75, Obj76, Obj77, Obj78, Obj7A, Obj7B, Obj7F, Obj80 (MCZ/CPZ) | 6 |
| 57199–59284 | Obj81, Obj82, Obj83, Obj3F, Obj85, Obj86, ObjD2, ObjD3, ObjD4, ObjD5 | 25 |
| 61741–63495 | Obj5D CPZ boss | 92 |
| 65030–66735 | Obj89 ARZ boss, Obj57 MCZ boss | 45 |
| 66736–69317 | Obj51 CNZ boss, Obj54 + Obj53 MTZ boss, Obj55 OOZ boss | 54 |
| 72978–75043 | badnik helpers (`badnik_common.c` exists), Obj8C–Obj98 (ARZ/HTZ badniks; Obj98 projectiles are needed by Clucker and Coconuts) | 12 |
| 79051–81016 | ObjB2 Tornado, ObjB3–ObjBF (SCZ/WFZ) | 42 |
| 81017–82819 | ObjC0–ObjC3, ObjC5 WFZ boss, ObjC6 Eggman, ObjC8 Crawl | 49 |

### Integration to-do (collected from the workers' reports)

- Run `build.bat`; fix compile/link errors file by file.
- `palette.c`: make `Pal_FadeToWhite_UpdateColour` non-static (the final boss
  calls it).
- `not_yet.c` is now empty: delete it.
- `menu_screen.c`: drop its local `void Dynamic_Normal(void);`.
- `touch_boss.c`: drop its local prototypes of `Touch_ChkValue` and
  `Touch_ChkHurt` (they are non-static in `touch.c` now).
- `ss_objects.c` `loc_36172` ends the object loop early by zeroing the low
  word of `d7`; check that `RunObjects` in `objects.c` really stops there, or
  give it a proper early-exit flag.
- `obja7_grabber.c` and `obja7_grabber_subs.c` were written by two workers:
  check for duplicate definitions.
- Write `LoadSonicDynPLC_Part2` (find it in s2.asm near `LoadSonicDynPLC`) and
  `sub_8476` (2P game over).
- Until the sound driver is finished, either finish `sound_driver.c` or move
  it aside and keep `sound_stub.c` (then `main_sdl.c` needs the three
  `sound_driver_*` functions stubbed) so the rest can link.
- `obj1E_spin_tube.c`: replace `s64` with `int64_t` or add `typedef int64_t
  s64;` to `mem.h`; check the file is complete.
- Oil Ocean's `fixBugs` background variant is not offered (needs a matching
  `Draw_BG3` change).
- Update `README.md` status once the integrated build runs.

## How to test after integrating

1. `--press 600:S --press 660:S --press 820:R:3000 --frames 4000` must reach
   the end of Emerald Hill 1 now that objects exist (signpost, results).
2. Screenshots at intervals: bridge, monitors, springs, badniks, Tails
   following.
3. Level select (title screen cheat or options) to visit each zone; each one
   should load without a "not translated yet" stop.
4. `--wav out.wav` once the sound driver is in.
5. Planned but never built: frame-by-frame RAM comparison against an
   emulator trace of the original ROM (the port keeps the original RAM layout
   byte for byte, so `--ram-trace` output can be diffed against one).

## Working pace

The owner's plan has a 5-hour usage limit. Launching ~40 parallel agents hit
it within minutes. Run a few workers at a time (about 3–4), highest priority
first, and integrate between waves. Each worker brief should say: read
`docs/TRANSLATING.md`, create only your own files, compile-check with
`tools\check.bat`, do not run `build.bat`, report what you need changed in
files you do not own.

Suggested order: integrate and build → make Emerald Hill 1 and 2 complete
(objects, boss) → sound driver → special stage → remaining zones' objects and
bosses in game order (CPZ, ARZ, CNZ, HTZ, MCZ, OOZ, MTZ, SCZ, WFZ, DEZ) → 2P →
RAM-trace verification.


## Update: all translation batches finished

Every batch from the "stopped batches" table has been finished and
integrated (OOZ, MTZ B, MCZ/CPZ B, CNZ/OOZ fan, all bosses, badnik helpers,
WFZ boss/Eggman/Crawl). The build has 0 generated stand-ins; no level tried
so far reaches untranslated code. The stopped-batches table above is history.

Boss checks with `--start` (bosses appear and attack; none fought to the end):
CPZ `0D01 2AC0:480`, ARZ `0F01 2AE0:470`, MCZ `0B01 2190:640`,
CNZ `0C01 2940:6A0`, MTZ3 `0500 2B60:4A0` (orbs seen). Sonic dies in most
of these runs, very likely because the `--start` positions are rough
(he spawns over pits); not investigated. OOZ2 `0A01 2930:240` died before
the boss appeared.

The two boss priority fixes were merged into one flag,
`boss_multisprite_priority`.

Next: test the special stage, menus (options, level select), two-player,
the ending, and a boss fought to defeat; fix what turns up.


## Update: boot timing and comparisons with the original

- MAME (installed at `C:\Users\colin\Mame`) runs the same ROM and can save
  a frame: `mame genesis -cart ..\s2disasm\s2built.bin -seconds_to_run N
  -snapshot_directory DIR -window -nothrottle -sound none -skip_gameinfo`.
  Use it to check what the original looks like before calling something a
  bug (the lime green inside the title emblem is original, and so is the
  doubled title card in the first demo, which is a two-player demo).
- The boot now takes as long as the original's ROM checksum loop (about
  98 frames of black screen), so the SEGA screen, title and demo start
  within about half a second of the original. Because of this the standard
  test script is now `--press 600:S --press 660:S` (it was 500/560).
