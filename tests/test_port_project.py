import pytest

from tools.port import Routine
from tools.port_project import Project, choose_movies, header_names, load_leaks, missed


def test_header_names_come_from_ram_fields_and_labels():
    names = header_names({0x7E09D8: "wram_player", 0x7F0010: "wram_far"}, {"OBJ_X": 5}, {0x06F324: "sine_table"})
    assert names == {"WRAM_PLAYER": 0x09D8, "WRAM_FAR": 0x10010, "OBJ_X": 5, "SINE_TABLE": 0x06F324}


def test_two_things_with_one_name_are_refused():
    with pytest.raises(ValueError, match="OBJ_X"):
        header_names({}, {"OBJ_X": 5}, {0x06F324: "obj_x"})


def test_leaks_are_read_from_yaml(tmp_path):
    path = tmp_path / "port.yaml"
    path.write_text("leaks:\n  - $29:B4FD\n")
    assert load_leaks(path) == {0x29B4FD}


def test_movies_are_chosen_to_reach_every_routine():
    hits = {"a": {1, 2}, "b": {3}, "c": {1}}
    assert choose_movies(hits, {1, 2, 3}, 4) == ["a", "b"]
    assert choose_movies(hits, {1}, 4, {"a": 9, "b": 9, "c": 2}) == ["c"]
    assert choose_movies(hits, {9}, 4) == ["a"]


def test_missed_instructions_are_grouped():
    covered = bytearray(0x180000)
    covered[0x10] = 1
    project = Project([Routine("one", 0x8010, True, True, None, "rts")], {}, {0x8010, 0x8012, 0x8013, 0x8015}, {"one": (0x8010, 0x8012, 0x8013, 0x8015)}, {}, {})
    assert missed(project, "one", bytes(covered)) == [0x8012, 0x8013, 0x8015]


@pytest.mark.real_rom
def test_the_project_knows_every_routine():
    from tools.port_project import load_project

    project = load_project()
    by_name = {r.name: r for r in project.routines}
    assert len(by_name) == len(project.routines) > 6000
    assert by_name["set_anim"].returns == "rtl"
    assert by_name["player_walk"].page == 0x09D8
    assert by_name["set_anim"].page is None
    assert project.names["WRAM_GAME_MODE"] == 0x38
    assert project.names["SINE_TABLE"] == 0x06F324
    assert project.files["set_anim"].startswith("objects/")
