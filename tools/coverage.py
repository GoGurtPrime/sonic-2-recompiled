#!/usr/bin/env python3
"""Which labels in a range of s2.asm have no C function yet.

usage: coverage.py FIRST_LINE LAST_LINE   (line numbers in ../s2disasm/s2.asm)
       coverage.py all                    (a summary per 2000 lines)

A label counts as translated when src/ defines a function of that name or
uses it as a goto label. Data labels (mappings, animation scripts, tables)
are skipped by name, so a few data labels with code-like names may still be
listed: check them in s2.asm before translating.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
ASM = ROOT.parent / "s2disasm" / "s2.asm"
DATA = re.compile(r"^(Ani_|Map|Obj\w*_MapUnc|Obj\w*_Map|ArtNem|ArtKos|ArtUnc|Pal_|PalCycle_\w+_|off_|word_|byte_|dword_|unk_|Off_|SSRAM|Ring|Col_|Level|PLC|PlrList|Demo|Anim|DPLC|Obj_Index|.*_Index$|.*Table$|.*Data$|.*Ptrs?$|.*Pointers$|.*Text$|.*Layout$)")
LABEL = re.compile(r"^([A-Za-z_][A-Za-z0-9_]*):")


def translated():
    names = set()
    for path in (ROOT / "src").rglob("*.[ch]"):
        text = path.read_text(encoding="utf-8", errors="replace")
        names.update(re.findall(r"^\s*(?:static\s+)?(?:void|bool|int|u8|u16|u32)\s+([A-Za-z_]\w*)\s*\(", text, re.M))
        names.update(re.findall(r"^\s*([A-Za-z_]\w*)\s*:", text, re.M))
        names.update(re.findall(r"/\*\s*([A-Za-z_]\w*)\s*:", text))
    return names


def missing(lines, first, last, done):
    out = []
    for number in range(first, last + 1):
        match = LABEL.match(lines[number - 1])
        if not match:
            continue
        name = match.group(1)
        if DATA.match(name) or name in done:
            continue
        # skip a label followed only by data directives
        following = ""
        for k in range(number, min(number + 6, len(lines))):
            stripped = lines[k].split(";")[0].strip()
            if stripped:
                following = stripped
                break
        if following.startswith(("dc.", "binclude", "BINCLUDE", "include", "even", "align", "ds.", "objsubdecl", "mappingsTable", "spriteHeader", "zoneOffsetTable", "offsetTable", "dplcHeader")):
            continue
        out.append((number, name))
    return out


def main():
    lines = ASM.read_text(encoding="latin-1").split("\n")
    done = translated()
    if sys.argv[1:] == ["all"]:
        for first in range(1, len(lines), 2000):
            last = min(first + 1999, len(lines))
            print(f"{first:6}-{last:6}: {len(missing(lines, first, last, done)):4} untranslated labels")
        return
    first, last = int(sys.argv[1]), int(sys.argv[2])
    for number, name in missing(lines, first, last, done):
        print(f"{number:6} {name}")


if __name__ == "__main__":
    main()
