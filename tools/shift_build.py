import argparse
import re
import shutil
import sys
import tempfile
from pathlib import Path

from tools.asar import run_asar
from tools.rom import ROOT

MIN_FREE = 16
POINTS = Path(ROOT) / "config" / "shift_points.txt"
BYTE = re.compile(r"\$([0-9A-F]{2})")
BANK_FILE = re.compile(r"bank_([0-9A-F]{2})\.asm$")
DATA_LINE = re.compile(r"(db|dw|dl|incbin|fill|fillbyte|%cx_\w+)\b")
HEADER = "rom_header:"
FULL = "full"


class ShiftError(Exception):
    pass


class BankIsFull(ShiftError):
    pass


def _run_ending_at(lines, last):
    value = None
    run = 0
    for line in reversed(lines[: last + 1]):
        if not line.startswith("db "):
            break
        for byte in reversed(BYTE.findall(line)):
            value = value or byte
            if byte != value or value not in ("FF", "00"):
                return run
            run += 1
    return run


def _free_line(lines, after):
    if HEADER not in lines:
        for last in range(len(lines) - 1, after, -1):
            if _run_ending_at(lines, last) >= MIN_FREE:
                return last
            if not (lines[last].endswith(":") or set(BYTE.findall(lines[last])) in ({"FF"}, {"00"})):
                return None
        return None
    for last in range(lines.index(HEADER) - 1, after, -1):
        if lines[last].startswith("db ") and _run_ending_at(lines, last) >= MIN_FREE:
            return last
    return None


def shift_lines(lines, label=None):
    bank = lines[0][5:7]
    at = 1
    if label is not None:
        at = next((i for i, line in enumerate(lines) if line.removeprefix("#") == f"{label}:"), None)
        if at is None:
            raise ShiftError(f"bank ${bank} has no label {label}")
    free = _free_line(lines, at)
    if free is None:
        raise BankIsFull(f"bank ${bank} has no free space at its end")
    follows = next((line for line in lines[at:] if not line.endswith(":")), "db")
    extra = "db $00" if label is None or DATA_LINE.match(follows) else "nop"
    left = BYTE.findall(lines[free])[:-1]
    kept = ["db " + ",".join(f"${b}" for b in left)] if left else []
    return lines[:at] + [extra] + lines[at:free] + kept + lines[free + 1:]


def _bank_files(asm):
    return {int(found.group(1), 16): path for path in sorted(Path(asm).iterdir()) if (found := BANK_FILE.match(path.name))}


def _lines(path):
    return path.read_text(encoding="utf-8").splitlines()


def load_points(path):
    lines = Path(path).read_text(encoding="ascii").splitlines()
    return {int(bank, 16): label for bank, label in map(str.split, lines)}


def default_inserts(asm, points):
    found = {}
    for bank, path in _bank_files(asm).items():
        if points.get(bank) == FULL:
            continue
        try:
            shift_lines(_lines(path), points.get(bank))
        except BankIsFull:
            continue
        found[bank] = points.get(bank)
    return found


def shift_build(asm, inserts):
    asm = Path(asm)
    files = _bank_files(asm)
    with tempfile.TemporaryDirectory(prefix="mmx2_shift_") as folder:
        work = Path(folder) / "asm"
        shutil.copytree(asm, work)
        if (asm.parent / "assets").exists():
            shutil.copytree(asm.parent / "assets", Path(folder) / "assets")
        for bank, label in inserts.items():
            if bank not in files:
                raise ShiftError(f"there is no bank ${bank:02X}")
            text = "\n".join(shift_lines(_lines(files[bank]), label))
            (work / files[bank].name).write_text(text + "\n", encoding="utf-8", newline="\n")
        out = Path(folder) / "shifted.sfc"
        run_asar(work / "main.asm", out, fix_checksum=True)
        return out.read_bytes()


def parse_insert(text):
    bank, _, label = text.partition(":")
    return int(bank, 16), label or None


def main(argv=None):
    parser = argparse.ArgumentParser(prog="shift_build")
    parser.add_argument("banks", nargs="*", type=parse_insert, help="BANK or BANK:LABEL")
    parser.add_argument("--all", action="store_true")
    parser.add_argument("--out", default=str(Path(ROOT) / "build" / "shifted.sfc"))
    options = parser.parse_args(argv)
    asm = Path(ROOT) / "asm"
    inserts = default_inserts(asm, load_points(POINTS)) if options.all else {}
    inserts.update(options.banks)
    if not inserts:
        parser.error("name a bank or use --all")
    try:
        built = shift_build(asm, inserts)
    except (ShiftError, RuntimeError) as error:
        print(f"FAILED {error}")
        return 1
    Path(options.out).write_bytes(built)
    print(f"WROTE {options.out}: banks {' '.join(f'{b:02X}' for b in sorted(inserts))}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
