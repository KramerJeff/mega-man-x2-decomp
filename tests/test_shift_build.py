import pytest

from tests.helpers import assemble
from tools.shift_build import ShiftError, default_inserts, load_points, shift_build, shift_lines

PAD = "db " + ",".join(["$FF"] * 16)


def test_a_byte_goes_in_at_the_start_and_one_comes_off_the_end():
    lines = ["org $018000", "data_018000:", "db $01,$02", PAD]
    assert shift_lines(lines) == ["org $018000", "db $00", "data_018000:", "db $01,$02", "db " + ",".join(["$FF"] * 15)]


def test_free_space_may_span_lines_and_be_zeros():
    lines = ["org $018000", "db $01", "db " + ",".join(["$00"] * 15), "db $00"]
    assert shift_lines(lines) == ["org $018000", "db $00", "db $01", "db " + ",".join(["$00"] * 15)]


@pytest.mark.parametrize("tail", ["db " + ",".join(["$FF"] * 15), "db " + ",".join(["$55"] * 16), "rts"])
def test_a_bank_without_free_space_is_refused(tail):
    with pytest.raises(ShiftError, match="\\$01.*free space"):
        shift_lines(["org $018000", "db $01", tail])


def test_a_label_stops_the_run():
    with pytest.raises(ShiftError):
        shift_lines(["org $018000", "db $FF,$FF", "data_018002:", "db " + ",".join(["$FF"] * 14)])


def test_bank_zero_gives_up_a_byte_before_the_header():
    lines = ["org $008000", "nop", PAD, "db $41,$42", "rom_header:", "db $4D", PAD]
    assert shift_lines(lines)[-4:] == ["db $41,$42", "rom_header:", "db $4D", PAD]
    assert shift_lines(lines)[1:4] == ["db $00", "nop", "db " + ",".join(["$FF"] * 15)]


def test_insert_before_a_label_of_code_is_a_nop():
    lines = ["org $018000", "rts", "code_018001:", "rtl", PAD]
    assert shift_lines(lines, "code_018001")[1:5] == ["rts", "nop", "code_018001:", "rtl"]


def test_insert_before_a_label_of_data_is_a_byte():
    lines = ["org $018000", "rts", "data_018001:", "db $01", PAD]
    assert shift_lines(lines, "data_018001")[1:4] == ["rts", "db $00", "data_018001:"]


def test_unknown_label_is_refused():
    with pytest.raises(ShiftError, match="nowhere"):
        shift_lines(["org $018000", PAD], "nowhere")


def project(tmp_path):
    asm = tmp_path / "asm"
    asm.mkdir()
    (asm / "main.asm").write_text('lorom\nincsrc "bank_00.asm"\nincsrc "bank_01.asm"\n')
    (asm / "bank_00.asm").write_text("org $008000\nlda.l data_018001\nrts\nfillbyte $00\nfill 32763\n")
    lines = ["org $018000", "db $07", "data_018001:", "db $09", "fillbyte $FF", "fill 32750", PAD]
    (asm / "bank_01.asm").write_text("\n".join(lines) + "\n")
    return asm


def test_labels_follow_the_moved_bank_and_the_sources_stay(tmp_path):
    asm = project(tmp_path)
    before = {p.name: p.read_text() for p in asm.iterdir()}
    old = assemble(asm / "main.asm")
    built = shift_build(asm, {1: None})
    assert len(built) == len(old)
    assert old[1:4] == b"\x01\x80\x01"
    assert built[1:4] == b"\x02\x80\x01"
    assert built[0x8000:0x8003] == b"\x00\x07\x09"
    assert {p.name: p.read_text() for p in asm.iterdir()} == before


def test_banks_with_room(tmp_path):
    assert default_inserts(project(tmp_path), {}) == {1: None}


def test_a_label_on_the_last_free_byte_stays_where_it_is():
    lines = ["org $018000", "db $01", PAD, "data_01FFFF:", "db $FF"]
    short = "db " + ",".join(["$FF"] * 15)
    assert shift_lines(lines) == ["org $018000", "db $00", "db $01", short, "data_01FFFF:", "db $FF"]


def test_free_space_before_other_data_does_not_count():
    with pytest.raises(ShiftError):
        shift_lines(["org $018000", "db $01", PAD, "data_01FFFF:", "db $12"])


def test_a_bank_that_starts_inside_a_stream_is_split_at_its_label(tmp_path):
    (tmp_path / "bank_01.asm").write_text(f"org $018000\ndb $01\ndata_018001:\ndb $02\n{PAD}\n")
    (tmp_path / "bank_02.asm").write_text(f"org $028000\ndb $01\n{PAD}\n")
    (tmp_path / "bank_03.asm").write_text("org $038000\ndb $01\n")
    assert default_inserts(tmp_path, {0x01: "data_018001"}) == {0x01: "data_018001", 0x02: None}


def test_shift_points_file(tmp_path):
    path = tmp_path / "points.txt"
    path.write_text("27 data_2780EA\n")
    assert load_points(path) == {0x27: "data_2780EA"}


def test_a_label_that_leaves_the_scope_alone_is_found_too():
    lines = ["org $018000", "rts", "#walk_data:", "db $01", PAD]
    assert shift_lines(lines, "walk_data")[1:4] == ["rts", "db $00", "#walk_data:"]


def test_a_bank_whose_last_bytes_are_data_can_be_marked_full(tmp_path):
    for bank in ("01", "02"):
        (tmp_path / f"bank_{bank}.asm").write_text(f"org ${bank}8000\ndb $01\n{PAD}\n")
    path = tmp_path / "points.txt"
    path.write_text("01 full\n")
    assert default_inserts(tmp_path, load_points(path)) == {0x02: None}


def test_a_wrong_label_in_the_shift_points_is_an_error(tmp_path):
    (tmp_path / "bank_01.asm").write_text(f"org $018000\ndb $01\n{PAD}\n")
    with pytest.raises(ShiftError, match="no label nowhere"):
        default_inserts(tmp_path, {0x01: "nowhere"})
