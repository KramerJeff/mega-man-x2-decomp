import argparse
import hashlib
import os
import struct
import sys
import zlib
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
from typing import NamedTuple

from tools.console import Console
from tools.movie import load_movie
from tools.rom import ROOT, load_rom, rom_path
from tools.shift_build import POINTS, default_inserts, load_points, parse_insert, shift_build

MOVIES = Path(ROOT) / "movies"
FOLDER = Path(ROOT) / "build" / "shifted"


AREAS = (("tiles", "vram"), ("colours", "cgram"), ("sprites", "oam"))
SUMS = struct.Struct("<3I")
SCHEDULER_WAIT = slice(0x100, 0x105)


class Difference(NamedTuple):
    frame: int
    where: str


def moved_by(original, shifted):
    return shifted.index(original[SCHEDULER_WAIT], SCHEDULER_WAIT.start) - SCHEDULER_WAIT.start


def _sums(rom, movie, moved=0):
    console = Console(rom)
    try:
        if movie.is_steps:
            console.start_steps(moved)
        for step in movie.steps:
            for address, value in step.pokes:
                console.ram[address] = value
            if movie.is_steps:
                console.step(step.buttons, step.kind, step.cut)
            else:
                console.frame(step.buttons, False)
            yield tuple(zlib.crc32(getattr(console, name)) for _, name in AREAS)
    finally:
        console.close()


def frame_sums(rom, movie):
    return list(_sums(rom, movie))


def saved_sums(rom, path, folder):
    key = hashlib.sha1(Path(path).read_bytes()).hexdigest()[:12]
    saved = Path(folder) / f"{Path(path).stem}-{key}.sums"
    if not saved.exists():
        sums = frame_sums(rom, load_movie(path))
        saved.write_bytes(b"".join(SUMS.pack(*frame) for frame in sums))
    return list(SUMS.iter_unpack(saved.read_bytes()))


def first_difference(expected, rom, movie, moved=0):
    frame = 0
    try:
        for frame, (ours, theirs) in enumerate(zip(expected, _sums(rom, movie, moved)), 1):
            for (where, _), one, other in zip(AREAS, ours, theirs):
                if one != other:
                    return Difference(frame, where)
    except RuntimeError:
        return Difference(frame + 1, "stuck")
    return None


def _save(movie):
    saved_sums(load_rom(rom_path()), movie, FOLDER)


def _play(job):
    names, shifted, movie = job
    expected = saved_sums(None, movie, FOLDER)
    rom = Path(shifted).read_bytes()
    moved = moved_by(load_rom(rom_path()), rom)
    return names, movie, first_difference(expected, rom, load_movie(movie), moved)


def _names(inserts):
    return " ".join(f"{bank:02X}" + (f":{label}" if label else "") for bank, label in inserts.items())


def main(argv=None):
    parser = argparse.ArgumentParser(prog="play_shifted")
    parser.add_argument("banks", nargs="*", type=parse_insert, help="BANK or BANK:LABEL; every bank with room if none")
    parser.add_argument("--each", action="store_true", help="one ROM per bank")
    parser.add_argument("--movies", nargs="*", default=sorted(MOVIES.glob("*.txt")), type=Path)
    parser.add_argument("--jobs", type=int, default=os.cpu_count())
    options = parser.parse_args(argv)
    asm = Path(ROOT) / "asm"
    inserts = dict(options.banks) or default_inserts(asm, load_points(POINTS))
    groups = [{bank: label} for bank, label in inserts.items()] if options.each else [inserts]
    FOLDER.mkdir(parents=True, exist_ok=True)
    jobs = []
    for number, group in enumerate(groups):
        path = FOLDER / f"{number:02d}.sfc"
        path.write_bytes(shift_build(asm, group))
        jobs += [(_names(group), path, movie) for movie in options.movies]
    wrong = 0
    with ProcessPoolExecutor(options.jobs) as pool:
        list(pool.map(_save, options.movies))
        for names, movie, found in pool.map(_play, jobs):
            if found:
                wrong += 1
                shown = names if len(groups) > 1 else "all"
                print(f"{shown}: {movie.stem} frame {found.frame}: {found.where}", flush=True)
    print(f"{len(jobs) - wrong} of {len(jobs)} plays are the same")
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
