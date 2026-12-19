#!/usr/bin/env python3
"""Generate s2_symbols.h from the AS listing file (s2.lst) of the disassembly.

Every label, RAM address and constant in the disassembly's symbol table
becomes a C macro with the same name, so translated code can refer to
`Vint_routine` or `ArtNem_SEGA` exactly as the assembly does.

Three renames keep the macros from colliding with the C code itself:

* A symbol that is also the name of a C function in src/ (a translated
  routine such as `NemDec`) or of a goto label is emitted as `ADDR_NemDec`,
  so the bare name is free for the C code and the ROM address is still
  available.
* A symbol that collides with a C keyword or with an identifier used by the
  core headers gets a trailing underscore.
* Dots (AS local labels and struct fields) become underscores:
  `SoundQueue.Music0` -> `SoundQueue_Music0`.

The same pass writes three more files next to the header, so that adding a
translated routine never needs a hand-edited list:

* s2_protos.h - a prototype for every non-static `void Name(void)` or
  `bool Name(void)` defined in src/game, and for the stand-ins below.
* s2_fixes.h - the bug-fix flags declared in src/game with comments of the
  form `FIX: name - description`.
* s2_generated.c - the table that maps ROM addresses to translated routines
  (for calls through code pointers), and a stand-in for every routine of the
  disassembly that translated code calls but nobody has translated yet. A
  stand-in reports the routine's name and stops the game there.

usage: gen_symbols.py <s2.lst> <src dir> <output header>
"""
import pathlib
import re
import sys

C_KEYWORDS = set("""
auto break case char const continue default do double else enum extern float
for goto if inline int long register restrict return short signed sizeof
static struct switch typedef union unsigned void volatile while bool true
false NULL main
""".split())

ENTRY = re.compile(r"\*?([^\s:|*]+) :\s+([0-9A-F]+) [C-] \|")
VALID = re.compile(r"^[A-Za-z_][A-Za-z0-9_.]*$")
IDENT = re.compile(r"\b[A-Za-z_]\w*\b")
CALL = re.compile(r"\b([A-Za-z_]\w*)\s*\(")
GOTO = re.compile(r"\bgoto\s+([A-Za-z_]\w*)\s*;")
# a function definition or prototype at the start of a line
FUNC = re.compile(r"^((?:[A-Za-z_]\w*[ \t\*]+)+)([A-Za-z_]\w*)[ \t]*\(([^;{}]*)\)[ \t]*(;?)", re.M)
DEFINE_FN = re.compile(r"^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)\(", re.M)
FIX_NOTE = re.compile(r"FIX:[ \t]*([A-Za-z_]\w*)[ \t]*-[ \t]*(.+?)[ \t]*(?:\*/|$)", re.M)
MANUAL_FIX = re.compile(r"\bX\(([A-Za-z_]\w*)[ \t]*,")


def write_if_changed(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    if not path.exists() or path.read_text(encoding="utf-8") != text:
        path.write_text(text, encoding="utf-8")


def read_symbols(lst_path):
    symbols = {}
    in_table = False
    with open(lst_path, "r", encoding="latin-1") as f:
        for line in f:
            if not in_table:
                if "Symbol Table (* = unused):" in line:
                    in_table = True
                continue
            if re.match(r"^\s*\d+ symbols?\b", line):
                break
            for name, value in ENTRY.findall(line):
                if VALID.match(name) and not name.startswith("__"):
                    symbols[name] = int(value, 16) & 0xFFFFFFFF
    return symbols


def main():
    lst_path, src_dir, out_path = sys.argv[1:4]
    src = pathlib.Path(src_dir)

    def code_of(path):
        """Source text with comments and string literals removed."""
        text = path.read_text(encoding="utf-8")
        text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
        text = re.sub(r"//[^\n]*", " ", text)
        return re.sub(r'"(?:\\.|[^"\\\n])*"', '""', text)

    # Names the C code uses for itself: functions, and goto labels that keep
    # the name of the assembly label they stand for.
    function_names = set()
    for path in list(src.rglob("*.c")) + list(src.rglob("*.h")):
        code = code_of(path)
        function_names.update(CALL.findall(code))
        function_names.update(GOTO.findall(code))

    reserved = set(C_KEYWORDS)
    for path in (src / "core").glob("*.h"):
        reserved.update(IDENT.findall(code_of(path)))

    symbols = read_symbols(lst_path)
    if not symbols:
        sys.exit(f"gen_symbols: no symbol table found in {lst_path}")

    out = {}
    skipped = 0
    for name in sorted(symbols):
        value = symbols[name]
        cname = name.replace(".", "_")
        if cname in function_names:
            cname = "ADDR_" + cname
        elif cname in reserved:
            cname += "_"
        if cname in out and out[cname] != value:
            skipped += 1
            continue
        out[cname] = value

    # Every ROM label is also available as ADDR_Name, whether or not the plain
    # name is taken by a C function, so code can always take a routine's
    # address the same way.
    for name in sorted(symbols):
        value = symbols[name]
        alias = "ADDR_" + name.replace(".", "_")
        if value < 0x100000 and alias not in out:
            out[alias] = value

    lines = [
        "/* Generated by tools/gen_symbols.py from s2.lst. Do not edit. */",
        "#ifndef S2_SYMBOLS_H",
        "#define S2_SYMBOLS_H",
        "",
    ]
    for cname, value in out.items():
        suffix = "u" if value > 0x7FFFFFFF else ""
        lines.append(f"#define {cname} 0x{value:X}{suffix}")
    lines += ["", "#endif", ""]
    text = "\n".join(lines)

    out_file = pathlib.Path(out_path)
    write_if_changed(out_file, text)

    # ---- prototypes, the ROM address table, stand-ins, fix flags ----------
    defined = {}      # name -> (return type, is_static) for every definition
    declared_void = set()
    macros = set()
    called = set()
    fixes = {}
    for path in sorted(list(src.rglob("*.c")) + list(src.rglob("*.h"))):
        raw = path.read_text(encoding="utf-8")
        code = code_of(path)
        macros.update(DEFINE_FN.findall(code))
        in_game = "game" in path.parts
        if in_game:
            called.update(CALL.findall(code))
        if in_game or "core" in path.parts:
            for name, description in FIX_NOTE.findall(raw):
                fixes.setdefault(name, description.replace('"', "'"))
        for match in FUNC.finditer(code):
            qualifiers, name, params, semicolon = match.groups()
            words = qualifiers.replace("*", " ").split()
            if not words or words[0] in ("return", "else", "goto", "case", "typedef"):
                continue
            if semicolon:
                if words[-1] == "void":
                    declared_void.add(name)
                continue
            defined[name] = (words[-1], "static" in words, params.strip(), in_game)

    public = {name: info for name, info in defined.items()
              if info[3] and not info[1] and info[2] == "void" and info[0] in ("void", "bool")}
    rom_code = {name.replace(".", "_"): value for name, value in symbols.items()
                if value < 0x100000}

    stand_ins = sorted(name for name in called
                       if name in rom_code and name not in defined and name not in macros
                       and name not in C_KEYWORDS)

    protos = ["/* Generated by tools/gen_symbols.py. Do not edit. */",
              "#ifndef S2_PROTOS_H", "#define S2_PROTOS_H", ""]
    for name in sorted(public):
        protos.append(f"{public[name][0]} {name}(void);")
    protos += ["", "/* not translated yet (see s2_generated.c) */"]
    for name in stand_ins:
        protos.append(f"{'void' if name in declared_void else 'bool'} {name}(void);")
    protos += ["", "#endif", ""]
    write_if_changed(out_file.with_name("s2_protos.h"), "\n".join(protos))

    manual = set(MANUAL_FIX.findall((src / "core" / "platform.h").read_text(encoding="utf-8")))
    lines = ["/* Generated by tools/gen_symbols.py from the FIX: notes in src/game. Do not edit. */",
             "#ifndef S2_FIXES_H", "#define S2_FIXES_H", "", "#define FIX_LIST_GENERATED(X) \\"]
    for name in sorted(fixes):
        if name not in manual:
            lines.append(f'\tX({name}, "{fixes[name]}") \\')
    lines += ["\t/* end */", "", "#endif", ""]
    write_if_changed(out_file.with_name("s2_fixes.h"), "\n".join(lines))

    table = sorted((rom_code[name], name) for name in public
                   if name in rom_code and public[name][0] == "void")
    gen = ["/* Generated by tools/gen_symbols.py. Do not edit. */",
           '#include "s2.h"', "",
           "/* Translated routines by ROM address, sorted, for call_rom(). */",
           "const struct RomRoutine rom_routines[] = {"]
    for value, name in table:
        gen.append(f"\t{{ 0x{value:06X}, {name} }},")
    gen += ["};", "const unsigned rom_routine_count = sizeof rom_routines / sizeof rom_routines[0];", "",
            "/* Routines that translated code calls but that are not translated yet. */"]
    for name in stand_ins:
        if name in declared_void:
            gen.append(f'void {name}(void) {{ not_yet_fatal("{name}"); }}')
        else:
            gen.append(f'bool {name}(void) {{ not_yet_fatal("{name}"); return false; }}')
    gen.append("")
    write_if_changed(out_file.with_name("s2_generated.c"), "\n".join(gen))

    print(f"gen_symbols: {len(out)} symbols ({skipped} name clashes skipped), "
          f"{len(public)} routines, {len(table)} callable by address, "
          f"{len(stand_ins)} stand-ins, {len(fixes)} fix notes")


if __name__ == "__main__":
    main()
