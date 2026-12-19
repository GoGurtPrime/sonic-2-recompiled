# Translating a routine

s2c is `s2.asm` (in `..\s2disasm`) rewritten by hand as C, one routine at a
time, literally: "68000 written in C". Read `src/game/s2.h` (conventions and
helpers) and one finished file of the kind you are writing before you start:

- an object: `src/game/obj_title.c` (small), `src/game/obj_sonic.c` (large)
- engine code: `src/game/camera.c`, `src/game/level_draw.c`

## The rules

1. **Literal.** Keep the original's registers (`d0`..`d7`, `a0`..`a6` are
   globals), its order of operations, its labels and its comments. Do not
   restructure, rename or "clean up". The port's RAM must match the original
   game's byte for byte, so every write the original makes must happen.
2. **Sizes and signs are the whole job.** `move.b`/`.w`/`.l` change only the
   low 8/16/32 bits of a data register: use `SETB(d0, x)`, `SETW(d0, x)`,
   `d0 = x`. Read with `B(d0)`, `W(d0)`, `d0`. Word operations on address
   registers sign-extend (`adda.w d0,a1` is `a1 += EXT16(W(d0))`,
   `movea.w x,a1` is `a1 = EXT16(x)`). `moveq` sets all 32 bits, sign-extended.
   Branches: `bhi/bhs/blo/bls/bcc/bcs` are unsigned, `bgt/bge/blt/ble` are
   signed (`(s16)W(d0) > (s16)...`), `bmi/bpl` test the sign bit of the
   operation's size. `bcs`/`bcc` after `sub`/`subq`/`cmp` is a borrow: compute
   it before the subtraction (`bool carry = W(d0) < W(d1);`).
   `ext.w` = `SETW(d0, EXT8(B(d0)))`, `ext.l` = `d0 = (u32)EXT16(W(d0))`,
   `swap` = rotate by 16, `asr` shifts a signed value, `lsr` an unsigned one.
3. **Memory** is a big-endian image of the original RAM: `r8/r16/r32(address)`
   and `w8/w16/w32(address, value)`. Addresses are the original ones (RAM is
   `0xFFFFxxxx`); ROM data (mappings, tables, scripts) is read with the same
   functions and is never copied into C. `(a0)+` is a read then `a0 += size`.
4. **Symbols.** Every label and constant of the disassembly is a C macro with
   the same name (generated into `build/generated/s2_symbols.h`); dots become
   underscores (`status.player.in_air` -> `status_player_in_air`). A symbol
   that is used anywhere as a C function name or a `goto` label is emitted as
   `ADDR_Name` instead, so the plain name is free for C. Consequences:
   - never name a local variable, parameter or struct field after a symbol
     (`routine`, `id`, `offset`, `angle`, `status` ... are all symbols);
   - read an offset table as `r16(Obj0E_Index + ...)`, since `Obj0E_Index` is data.
   - when the original stores or compares the address of *code*
     (`move.l #Obj_Callback,objoff_3A(a0)`, `cmpi.l #Routine,(a1)`), always
     write `ADDR_Obj_Callback`: every ROM label has an `ADDR_` form, and the
     plain name stops being a number the moment someone translates it.
   - small helpers you need (`SWAP`, bit test/set/clear) are `static` or
     macros in your own file.
5. **Calls.** `bsr/jsr Name` is `Name();`, `rts` is `return;`, `bra/jmp Name`
   to another routine is `Name(); return;`. Every routine is
   `void Name(void)`. A routine that has a name in the disassembly is NOT
   `static` (other files may call it, by name or by address); only helpers you
   invent are `static`.
   Do not write prototypes for other files' routines: `s2_protos.h` is
   generated from all definitions. A routine nobody has translated yet gets a
   generated stand-in automatically, so just call it by its asm name.
   - A routine whose caller tests the flags it returns (`bsr AllocateObject` /
     `bne`) returns `bool`. Existing ones: `AllocateObject`,
     `AllocateObjectAfterCurrent`, `AllocateObject_2P` return true when a slot
     was found (`a1` = slot).
   - A routine that pops its return address (`addq.l #4,sp`) returns `bool`
     (true = "return from my caller too") and each caller returns on true.
   - Jump through an offset table: load the table word as the asm does, then
     `switch` on the index with one `case` per entry (see `Obj0E`). `default`
     calls `not_yet_fatal("...")`.
   - Call through a code pointer (`jsr (a1)`, object pointers, `objoff_3A`
     style callbacks): `call_rom(address)`. Any non-static `void Name(void)`
     whose name is a ROM label is callable that way automatically, so a
     routine that is only reached through a pointer must be non-static.
   - `movem.l ...,-(sp)` / `(sp)+` become saved C locals.
6. **Bugs.** A `if fixBugs` / `else` block becomes `if (fix.some_name) {...}
   else {...}` with the disassembly's explanation kept as the comment, and
   one line anywhere in the file declares the flag for `--fix`:
   `/* FIX: some_name - one-line description of the original bug */`.
   Other conditionals: this is REV01 (`gameRevision` = 1), `removeJmpTos` and
   `skipChecksumCheck` etc. are off; translate the branch the stock build uses.
7. **Hardware.** `move #$2700,sr` / `#$2300,sr` are dropped (leave the
   comment). `stopZ80()`/`startZ80()` exist. VDP ports are written with
   `w16`/`w32` to `VDP_control_port`/`VDP_data_port` exactly as the original.
8. **Not yet.** If something in your range truly cannot be done now, call
   `not_yet_fatal("Name")` at that point and say so in your report. Never
   leave a silent gap.

## Checking your file

Do not run `build.bat` while others are working; compile just your files:

    tools\check.bat src\game\your_file.c

(run from the s2c folder with cmd, e.g. `cmd /c "C:\Users\colin\src\s2c\tools\check.bat C:\Users\colin\src\s2c\src\game\your_file.c"`).
It regenerates the symbol header privately and syntax-checks your file with
the real compiler. "undeclared identifier Foo" usually means `Foo` became
`ADDR_Foo` because it is also a function or label name, or that the symbol
is spelled differently in the disassembly; check `s2.lst`'s symbol table or
`build/generated/s2_symbols.h`.

Only create or edit the files you were given. Shared files (`s2.h`,
`platform.h`, `not_yet.c`, anything in `src/core`) belong to the integrator.

## Working on a line range

You are usually given a range of `s2.asm` lines and file names to create.
Translate every routine in the range, in order, except routines that already
exist under `src/game` (search for `Name(void)` first). Data in the range
(mappings, animation scripts, tables) stays in ROM: skip it. Use one file per
object or subsystem, named like the existing ones (`obj41_spring.c`,
`special_stage.c`), each starting with a comment that says what it is and
which labels of s2.asm it covers. The `JmpTo_` trampolines do not exist in
this build: call the target directly.

Check every `not_yet_fatal` you were tempted to write: the goal is zero.
When finished, report in a few lines: the files, whether check.bat is clean,
anything left out or uncertain, and anything you need changed in a file that
is not yours (for example a `static` routine there that you call).
