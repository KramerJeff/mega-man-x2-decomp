import hashlib
import pickle
from bisect import bisect_right
from dataclasses import dataclass
from pathlib import Path

import yaml

from tools.emit import all_data_names
from tools.layout import project_layout
from tools.live_out import live_outputs
from tools.name_queue import routine_starts
from tools.port import Routine, return_kinds
from tools.rom import ROOT, load_rom, rom_path, snes_to_pc
from tools.structs import load_project_structs
from tools.symbols import load_symbols
from tools.trace import successors, trace_project

ROOT = Path(ROOT)
CACHE = ROOT / "build" / "port" / "project.pickle"
LEAKS = ROOT / "config" / "port.yaml"
FACTS = ROOT / "build" / "facts"


@dataclass
class Project:
    routines: list
    names: dict
    code: set
    bodies: dict
    files: dict
    hits: dict


def load_leaks(path):
    listed = yaml.safe_load(Path(path).read_text(encoding="utf-8")) or {}
    return {int(at.replace("$", "").replace(":", ""), 16) for at in listed.get("leaks", ())}


def header_names(ram, fields, labels):
    names = {}
    found = [(name.upper(), at & 0x1FFFF) for at, name in ram.items()]
    found += list(fields.items()) + [(name.upper(), at) for at, name in labels.items()]
    for name, value in found:
        if names.setdefault(name, value) != value:
            raise ValueError(f"{name} stands for both ${names[name]:X} and ${value:X}")
    return names


def choose_movies(hits, routines, limit, lengths=None):
    lengths = lengths or {}
    left = set(routines)
    chosen = []
    while len(chosen) < limit:
        best = max(sorted(hits), key=lambda name: (len(hits[name] & left), -lengths.get(name, 0)))
        if chosen and not hits[best] & left:
            break
        chosen.append(best)
        left -= hits[best]
        if not left:
            break
    return chosen


def missed(project, name, covered):
    return [at for at in project.bodies[name] if not covered[snes_to_pc(at)]]


def _body(cm, start, starts):
    seen = set()
    work = [start]
    while work:
        addr = work.pop()
        if addr in seen or addr not in cm.instrs or addr != start and addr in starts:
            continue
        seen.add(addr)
        work.extend(dest for dest, is_call in successors(cm, cm.instrs[addr]) if not is_call)
    return tuple(sorted(seen))


def _hits(folder, movies, starts):
    found = {}
    for path in (folder / f"{movie.stem}.log" for movie in sorted(movies.glob("*.txt"))):
        if not path.is_file():
            raise FileNotFoundError(f"{path}; run python -m tools.play movies/*.txt")
        with open(path, encoding="ascii") as file:
            found[path.stem] = {at for at in (int(line[3:9], 16) for line in file if line.startswith("op ")) if at in starts}
    return found


def _files(layout, routines):
    pieces = sorted(layout, key=lambda piece: piece.start)
    keys = [piece.start for piece in pieces]
    found = {}
    for routine in routines:
        at = routine.address
        place = bisect_right(keys, at) - 1
        piece = pieces[place] if place >= 0 else None
        inside = piece is not None and piece.start <= at < piece.end
        found[routine.name] = piece.path if inside else f"bank_{at >> 16:02X}.asm"
    return found


def _read_project():
    rom = load_rom(rom_path())
    cm = trace_project(rom, str(ROOT))
    symbols = load_symbols(str(ROOT / "symbols"))
    structs = load_project_structs(str(ROOT))
    starts = routine_starts(cm)
    outputs = live_outputs(cm, starts, load_leaks(LEAKS))
    kinds = return_kinds(cm, starts)
    routines = []
    for start in sorted(starts):
        m, x = cm.flags[start]
        page = cm.direct_page.get(start)
        routines.append(Routine(symbols.name_for(start), start, m, x, cm.data_bank.get(start), kinds[start], frozenset(outputs[start]), page if isinstance(page, int) else None))
    fields = {field.name: field.offset for struct in structs.values() for field in struct.all_fields()}
    labels = {at: name for at, name in symbols.rom.items() if at not in starts}
    labels |= all_data_names(rom, cm, symbols, structs, starts - set(cm.not_routines))
    return Project(
        routines, header_names(symbols.ram, fields, labels), set(cm.instrs), {symbols.name_for(a): _body(cm, a, starts) for a in starts},
        _files(project_layout(str(ROOT), symbols), routines), _hits(FACTS, ROOT / "movies", starts),
    )


def _stamp():
    paths = [*(ROOT / "symbols").glob("*.txt"), *(ROOT / "config").iterdir(), *(ROOT / "tools").glob("*.py"), *FACTS.glob("*.log")]
    text = "".join(f"{path}{path.stat().st_mtime_ns}" for path in sorted(paths))
    return hashlib.sha1(text.encode()).hexdigest()


def load_project(cache=CACHE):
    stamp = _stamp()
    if cache.is_file():
        kept, project = pickle.loads(cache.read_bytes())
        if kept == stamp:
            return project
    project = _read_project()
    cache.parent.mkdir(parents=True, exist_ok=True)
    made = cache.with_suffix(f".{hashlib.sha1(stamp.encode()).hexdigest()[:8]}")
    made.write_bytes(pickle.dumps((stamp, project)))
    made.replace(cache)
    return project
