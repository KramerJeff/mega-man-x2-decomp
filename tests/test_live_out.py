from tests.helpers import make_rom
from tools.hints import Hints
from tools.live_out import live_outputs
from tools.trace import Entry, trace


def outputs(chunks, start=0x8000):
    cm = trace(make_rom({a: bytes.fromhex(t) for a, t in chunks.items()}), [Entry(start, True, True)], Hints())
    return live_outputs(cm, set(chunks))


def test_a_result_the_caller_stores_is_live():
    assert outputs({0x8000: "20 10 80 85 10 60", 0x8010: "A9 01 60"})[0x8010] == {"OUT_A8"}


def test_a_result_the_caller_overwrites_is_not():
    assert outputs({0x8000: "20 10 80 A9 05 85 10 60", 0x8010: "A9 01 60"})[0x8010] == set()


def test_a_branch_after_the_call_needs_its_flag():
    assert outputs({0x8000: "20 10 80 90 02 A9 01 60", 0x8010: "38 60"})[0x8010] == {"OUT_CARRY"}


def test_a_result_passes_out_through_the_middle_routine():
    found = outputs({0x8000: "20 10 80 86 10 60", 0x8010: "20 20 80 60", 0x8020: "A2 05 60"})
    assert found[0x8010] == {"OUT_X"}
    assert found[0x8020] == {"OUT_X"}


def test_a_tail_jump_hands_back_the_same_results():
    found = outputs({0x8000: "20 10 80 84 10 60", 0x8010: "4C 20 80", 0x8020: "A0 05 60"})
    assert found[0x8020] == {"OUT_Y"}


def test_a_register_the_next_call_reads_is_live():
    found = outputs({0x8000: "20 10 80 20 20 80 60", 0x8010: "A9 01 60", 0x8020: "85 10 60"})
    assert found[0x8010] == {"OUT_A8"}


def test_a_register_the_next_call_overwrites_is_not():
    found = outputs({0x8000: "20 10 80 20 20 80 85 10 60", 0x8010: "A9 01 60", 0x8020: "A9 02 60"})
    assert found[0x8010] == set()
    assert found[0x8020] == {"OUT_A8"}


def test_a_word_store_needs_the_whole_of_a():
    found = outputs({0x8000: "20 10 80 C2 20 85 10 E2 20 60", 0x8010: "A9 01 60"})
    assert found[0x8010] == {"OUT_A"}


def test_saving_a_register_does_not_count_as_reading_it():
    found = outputs({0x8000: "20 10 80 48 68 A9 01 60", 0x8010: "A9 01 60"})
    assert found[0x8010] == set()


def test_loops_settle():
    found = outputs({0x8000: "20 10 80 D0 FB 60", 0x8010: "C6 10 60"})
    assert found[0x8010] == {"OUT_ZERO"}


def test_one_caller_does_not_make_a_shared_helper_need_more_from_another():
    chunks = {
        0x8000: "20 10 80 20 20 80 60",
        0x8010: "20 30 80 20 40 80 60",
        0x8020: "20 40 80 86 10 60",
        0x8030: "A2 05 60",
        0x8040: "E6 20 60",
    }
    found = outputs(chunks)
    assert found[0x8040] == {"OUT_X"}
    assert found[0x8030] == {"OUT_X"}
    assert found[0x8010] == {"OUT_X"}


def test_a_shared_helper_does_not_join_its_callers():
    chunks = {
        0x8000: "20 10 80 A2 01 20 20 80 60",
        0x8010: "20 30 80 20 40 80 A2 03 60",
        0x8020: "20 40 80 86 10 60",
        0x8030: "A2 05 60",
        0x8040: "E6 20 60",
    }
    assert outputs(chunks)[0x8030] == set()


def test_a_known_leak_is_left_out():
    chunks = {0x8000: "20 10 80 20 20 80 60", 0x8010: "E6 20 60", 0x8020: "84 10 60"}
    code = {a: bytes.fromhex(t) for a, t in chunks.items()}
    cm = trace(make_rom(code), [Entry(0x8000, True, True)], Hints())
    assert live_outputs(cm, set(chunks))[0x8010] == {"OUT_Y"}
    assert live_outputs(cm, set(chunks), leaks={0x8003})[0x8010] == set()


def test_masking_off_the_high_byte_reads_only_the_low_one():
    found = outputs({0x8000: "20 10 80 C2 20 29 FF 00 85 10 E2 20 60", 0x8010: "A9 01 60"})
    assert found[0x8010] == {"OUT_A8"}


def test_swapping_the_bytes_of_a_moves_the_need():
    found = outputs({0x8000: "20 10 80 EB A9 00 EB 85 10 60", 0x8010: "A9 01 60"})
    assert found[0x8010] == {"OUT_A8"}


def test_a_word_put_in_scratch_reads_only_the_low_byte():
    found = outputs({0x8000: "20 10 80 C2 20 8D 0E 00 E2 20 60", 0x8010: "A9 01 60"})
    assert found[0x8010] == {"OUT_A8"}


def test_a_shared_ending_does_not_join_its_callers():
    chunks = {
        0x8000: "20 10 80 A0 01 20 20 80 60",
        0x8010: "20 40 80 4C 30 80",
        0x8020: "20 30 80 84 10 60",
        0x8030: "E6 20 60",
        0x8040: "A0 05 60",
    }
    found = outputs(chunks)
    assert found[0x8030] == {"OUT_Y"}
    assert found[0x8040] == set()
