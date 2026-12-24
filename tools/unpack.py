from dataclasses import dataclass

from tools.rom import snes_to_pc

GRAPHICS_LIST = 0x06FA01


@dataclass
class Layout:
    width: int
    height: int
    screens: int
    cells: bytes
    end: int


def _next(at):
    return at + 1 if at & 0xFFFF != 0xFFFF else (at & 0xFF0000) + 0x018000


def unpack_layout(rom, at):
    pc = snes_to_pc(at)
    width, height, screens = rom[pc : pc + 3]
    pc += 3
    cells = bytearray()
    while rom[pc] != 0xFF:
        run, value = rom[pc], rom[pc + 1]
        step = 0 if run & 0x80 else 1
        cells.extend((value + step * n) & 0xFF for n in range(run & 0x7F))
        pc += 2
    return Layout(width, height, screens, bytes(cells), at + pc + 1 - snes_to_pc(at))


def unpack_graphics(rom, at, size):
    out = bytearray()

    def take():
        nonlocal at
        value = rom[snes_to_pc(at)]
        at = _next(at)
        return value

    while len(out) < size:
        flags = take()
        for bit in range(7, -1, -1):
            if not flags >> bit & 1:
                out.append(take())
            else:
                first, low = take(), take()
                distance = (first & 3) << 8 | low
                if not 0 < distance <= len(out):
                    raise ValueError(f"copy from before the start at ${at:06X}")
                for _ in range(first >> 2):
                    out.append(out[-distance])
            if len(out) >= size:
                break
    if len(out) > size:
        raise ValueError(f"stream overruns its size at ${at:06X}")
    return bytes(out), at
