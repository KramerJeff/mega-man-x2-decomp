import pytest

from tests.test_console import tiny_rom
from tools.port import Routine, build_port, find_ported, return_kinds, run_checks
from tools.hints import Hints
from tools.trace import Entry, trace

START = bytes([0x18, 0xFB, 0xC2, 0x30, 0xA2, 0xFF, 0x1F, 0x9A, 0xE2, 0x30])
LOOP = bytes([0x20, 0x00, 0x81, 0x22, 0x10, 0x81, 0x00, 0x80, 0xF7])
COUNT = bytes([0xA5, 0x40, 0x18, 0x69, 0x01, 0x85, 0x40, 0x60])
TWICE = bytes([0x20, 0x00, 0x81, 0x20, 0x00, 0x81, 0xA9, 0x05, 0x8D, 0x21, 0x21, 0x6B])
ROM = tiny_rom(START + LOOP, [(0x100, COUNT), (0x110, TWICE)])
ROUTINES = [Routine("count_up", 0x008100, True, True, None, "rts"), Routine("count_twice", 0x008110, True, True, None, "rtl")]
NAMES = {"WRAM_COUNTER": 0x40}
GOOD_COUNT = "ROUTINE(count_up) { set_ram8(g, WRAM_COUNTER, (uint8_t)(ram8(g, WRAM_COUNTER) + 1u)); }\n"
BAD_COUNT = "ROUTINE(count_up) { set_ram8(g, WRAM_COUNTER, (uint8_t)(ram8(g, WRAM_COUNTER) + 2u)); }\n"
GOOD_TWICE = "ROUTINE(count_twice) { count_up(g); count_up(g); reg_write8(g, 0x2121u, 5u); }\n"


def check(tmp_path, source, frames=2):
    folder = tmp_path / "src"
    folder.mkdir()
    (folder / "game.c").write_text('#include "game.h"\n' + source)
    library = build_port(tmp_path / "out", folder, ROUTINES, NAMES)
    return {r.name: r for r in run_checks(library, ROM, [(0, ())] * frames)}


def test_a_right_routine_passes(tmp_path):
    found = check(tmp_path, GOOD_COUNT)
    assert found["count_up"].same > 5
    assert found["count_up"].different == 0


def test_a_wrong_routine_fails_and_says_where(tmp_path):
    found = check(tmp_path, BAD_COUNT)
    assert found["count_up"].different > 0
    assert "7E0040" in found["count_up"].message


def test_a_routine_not_in_c_runs_from_the_rom(tmp_path):
    found = check(tmp_path, GOOD_TWICE)
    assert list(found) == ["count_twice"]
    assert found["count_twice"].same > 5
    assert found["count_twice"].different == 0


def test_a_missing_hardware_write_is_seen(tmp_path):
    found = check(tmp_path, "ROUTINE(count_twice) { count_up(g); count_up(g); }\n")
    assert found["count_twice"].different > 0
    assert "colour address" in found["count_twice"].message


def test_a_declared_return_value_is_compared(tmp_path):
    good = "ROUTINE_RETURNS(count_up, OUT_A) { g->a = (uint16_t)((g->a & 0xFF00u) | (uint8_t)(ram8(g, 0x40u) + 1u)); set_ram8(g, 0x40u, (uint8_t)g->a); }\n"
    assert check(tmp_path, good)["count_up"].different == 0


def test_a_wrong_return_value_fails(tmp_path):
    bad = "ROUTINE_RETURNS(count_up, OUT_A) { set_ram8(g, 0x40u, (uint8_t)(ram8(g, 0x40u) + 1u)); }\n"
    found = check(tmp_path, bad)["count_up"]
    assert found.different > 0
    assert "A is" in found.message


def test_the_checks_do_not_change_the_game(tmp_path):
    from tools.console import Console

    folder = tmp_path / "src"
    folder.mkdir()
    (folder / "game.c").write_text('#include "game.h"\n' + GOOD_COUNT)
    library = build_port(tmp_path / "out", folder, ROUTINES, NAMES)
    kept = []
    run_checks(library, ROM, [(0, ())] * 3, kept=kept)
    console = Console(ROM)
    for _ in range(3):
        console.frame(0, False)
    assert kept[0] == bytes(console.ram)
    console.close()


def test_ported_routines_are_found_in_the_source(tmp_path):
    (tmp_path / "deep").mkdir()
    (tmp_path / "deep" / "a.c").write_text("ROUTINE(one)\n{\n}\nstatic void two(Game *g) {}\nROUTINE_RETURNS(three, OUT_A | OUT_CARRY) {\n}\n")
    assert find_ported(tmp_path) == {"one": "0", "three": "OUT_A | OUT_CARRY"}


def test_a_routine_written_twice_is_refused(tmp_path):
    (tmp_path / "a.c").write_text("ROUTINE(one) {}\n")
    (tmp_path / "b.c").write_text("ROUTINE(one) {}\n")
    with pytest.raises(ValueError, match="one"):
        find_ported(tmp_path)


def test_return_kinds_follow_jumps():
    code = bytes([0x20, 0x10, 0x80, 0x22, 0x20, 0x80, 0x00, 0x60])
    from tests.helpers import make_rom

    rom = make_rom({0x8000: code, 0x8010: b"\x4C\x30\x80", 0x8020: b"\x6B", 0x8030: b"\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    assert return_kinds(cm, {0x8000, 0x8010, 0x8020}) == {0x8000: "rts", 0x8010: "rts", 0x8020: "rtl"}


def test_analysis_outputs_are_enforced_on_top_of_declared_ones(tmp_path):
    folder = tmp_path / "src"
    folder.mkdir()
    (folder / "game.c").write_text('#include "game.h"\nROUTINE(count_up) { set_ram8(g, 0x40u, (uint8_t)(ram8(g, 0x40u) + 1u)); }\n')
    routines = [Routine("count_up", 0x008100, True, True, None, "rts", frozenset({"OUT_A8"})), ROUTINES[1]]
    library = build_port(tmp_path / "out", folder, routines, NAMES)
    found = run_checks(library, ROM, [(0, ())] * 2)[0]
    assert found.different > 0
    assert "A is" in found.message


def test_random_states_reach_a_branch_the_game_did_not_take(tmp_path):
    branchy = bytes([0xA5, 0x41, 0xF0, 0x04, 0xA9, 0x07, 0x85, 0x42, 0x60])
    rom = tiny_rom(START + LOOP, [(0x100, branchy), (0x110, TWICE)])
    folder = tmp_path / "src"
    folder.mkdir()
    (folder / "game.c").write_text('#include "game.h"\nROUTINE(count_up) { (void)g; }\n')
    library = build_port(tmp_path / "out", folder, ROUTINES, NAMES)
    code = {0x8100, 0x8102, 0x8104, 0x8106, 0x8108}
    assert run_checks(library, rom, [(0, ())] * 2)[0].different == 0
    found = run_checks(library, rom, [(0, ())] * 2, tries=40, code=code)[0]
    assert found.different > 0
    assert "7E0042" in found.message


def test_a_random_state_that_leaves_the_known_code_is_not_counted(tmp_path):
    wild = bytes([0xA5, 0x41, 0xF0, 0x02, 0x80, 0x10, 0x60])
    rom = tiny_rom(START + LOOP, [(0x100, wild), (0x110, TWICE), (0x116, bytes([0xE6, 0x50, 0x60]))])
    folder = tmp_path / "src"
    folder.mkdir()
    (folder / "game.c").write_text('#include "game.h"\nROUTINE(count_up) { (void)g; }\n')
    library = build_port(tmp_path / "out", folder, ROUTINES, NAMES)
    found = run_checks(library, rom, [(0, ())] * 2, tries=40, code={0x8100, 0x8102, 0x8104, 0x8106})[0]
    assert found.different == 0
    assert found.outside > 0


def test_some_random_states_have_every_object_slot_taken(tmp_path):
    scan = bytes([0xAD, 0x18, 0x0D, 0xF0, 0x08, 0xAD, 0x98, 0x10, 0xF0, 0x03, 0xE6, 0x42, 0x60, 0x60])
    rom = tiny_rom(START + LOOP, [(0x100, scan), (0x110, TWICE)])
    folder = tmp_path / "src"
    folder.mkdir()
    (folder / "game.c").write_text('#include "game.h"\nROUTINE(count_up) { (void)g; }\n')
    library = build_port(tmp_path / "out", folder, ROUTINES, NAMES)
    code = {0x8100, 0x8103, 0x8105, 0x8108, 0x810A, 0x810C, 0x810D}
    assert run_checks(library, rom, [(0, ())] * 2, tries=60, code=code)[0].different > 0
