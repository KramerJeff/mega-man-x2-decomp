import pytest

from tools.rom import load_rom, rom_path, snes_to_pc
from tools.unpack import GRAPHICS_LIST, Layout, unpack_graphics, unpack_layout


def rom_with(parts, size=0x10000):
    rom = bytearray(b"\xff" * size)
    for at, data in parts.items():
        rom[snes_to_pc(at) : snes_to_pc(at) + len(data)] = data
    return bytes(rom)


def test_layout_runs_repeat_or_count_up():
    rom = rom_with({0x008000: bytes([5, 1, 9, 0x82, 7, 3, 1, 0xFF])})
    assert unpack_layout(rom, 0x008000) == Layout(5, 1, 9, bytes([7, 7, 1, 2, 3]), 0x008008)


def test_graphics_mix_plain_bytes_and_copies():
    rom = rom_with({0x008000: bytes([0b00100000, 0x41, 0x42, 5 << 2, 2, 0x43])})
    assert unpack_graphics(rom, 0x008000, 8) == (b"ABABABAC", 0x008006)


def test_graphics_streams_cross_into_the_next_bank():
    rom = rom_with({0x00FFFE: b"\x00\x41", 0x018000: b"\x42"})
    assert unpack_graphics(rom, 0x00FFFE, 2) == (b"AB", 0x018001)


def test_graphics_that_overrun_their_size_fail():
    rom = rom_with({0x008000: bytes([0b01000000, 0x41, 5 << 2, 1])})
    with pytest.raises(ValueError, match="overruns"):
        unpack_graphics(rom, 0x008000, 3)


@pytest.mark.real_rom
def test_every_packed_graphics_entry_unpacks_to_its_size():
    rom = load_rom(rom_path())
    for at in range(GRAPHICS_LIST, GRAPHICS_LIST + 165 * 5, 5):
        entry = rom[snes_to_pc(at) : snes_to_pc(at) + 5]
        size = int.from_bytes(entry[3:], "little")
        data, _ = unpack_graphics(rom, int.from_bytes(entry[:3], "little"), size)
        assert len(data) == size


@pytest.mark.real_rom
def test_every_stage_layout_fills_its_rectangle():
    rom = load_rom(rom_path())
    for table in (0x068888, 0x068AB3):
        for at in range(table, table + 13 * 3, 3):
            pc = snes_to_pc(at)
            found = unpack_layout(rom, int.from_bytes(rom[pc : pc + 3], "little"))
            assert len(found.cells) == found.width * found.height
            assert max(found.cells) < found.screens
