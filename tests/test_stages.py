import pytest

from tests.test_console import console as console
from tools.explore import LEVEL, MODE
from tools.movie import Recorder, parse_movie
from tools.stages import STAGES, enter_stage


@pytest.mark.real_rom
@pytest.mark.parametrize("stage, kit", [(0, False), (5, True), (12, True)])
def test_enter_stage_can_be_replayed(console, rom, stage, kit):
    one = console(rom)
    recorder = Recorder(one)
    enter_stage(recorder, stage, kit)
    assert one.ram[LEVEL] == stage
    assert bytes(one.ram[MODE : MODE + 3]) == b"\x02\x04\x04"
    again = console(rom)
    parse_movie("\n".join(recorder.lines)).play(again)
    assert bytes(again.ram) == bytes(one.ram)


def test_thirteen_stages():
    assert list(STAGES) == list(range(13))
