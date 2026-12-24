import pytest

from tools.movie import Movie, Recorder, Step, parse_movie, write_movie


def frames(text):
    return [(step.buttons, dict(step.pokes)) for step in parse_movie(text).frames()]


def test_waits_and_presses():
    assert frames("wait 2\npress b+right 1\n") == [(0, {}), (0, {}), (0x81, {})]


def test_blank_lines_are_skipped():
    assert frames("\nwait 1\n\n") == [(0, {})]


def test_poke_lands_on_the_next_frame_only():
    assert frames("poke 1FB3 09\nwait 2") == [(0, {0x1FB3: 9}), (0, {})]


def test_hold_lands_on_every_frame_until_released():
    assert frames("hold 09FF 10\nwait 2\nrelease\nwait 1") == [(0, {0x9FF: 0x10}), (0, {0x9FF: 0x10}), (0, {})]


@pytest.mark.parametrize("line", ["jump 3", "press fire 2", "wait", "poke 20000 1", "poke 10 100", "wait x"])
def test_wrong_lines_name_their_number(line):
    with pytest.raises(ValueError, match="line 2"):
        parse_movie("wait 1\n" + line)


def test_recorded_buttons_become_runs(tmp_path):
    path = tmp_path / "a.txt"
    write_movie(path, ["hold 09FF 10"], [0, 0, 0x81, 0x81, 0x81, 8])
    assert path.read_text() == "hold 09FF 10\nwait 2\npress b+right 3\npress start 1\n"
    assert [step.buttons for step in parse_movie(path.read_text()).frames()] == [0, 0, 0x81, 0x81, 0x81, 8]


def test_play_feeds_the_console():
    class Fake:
        ram = bytearray(0x20000)
        seen = []

        def frame(self, buttons, draw):
            self.seen.append((buttons, self.ram[5], draw))

    movie = Movie([Step(1, ()), Step(2, ((5, 7),))])
    assert movie.play(Fake()) == 2
    assert Fake.seen == [(1, 0, False), (2, 7, False)]


class Counter:
    def __init__(self):
        self.ram = bytearray(0x20000)
        self.seen = []

    def frame(self, buttons, draw=False):
        self.ram[0] += 1
        self.seen.append((buttons, self.ram[9]))


def test_recorder_writes_what_it_did():
    console = Counter()
    recorder = Recorder(console)
    recorder.until(lambda ram: ram[0] == 3)
    recorder.hold(9, 7)
    recorder.run(2, 0x81)
    recorder.release()
    recorder.poke(9, 1)
    recorder.run(1)
    assert recorder.lines == ["wait 3", "hold 0009 07", "press b+right 2", "release", "poke 0009 01", "wait 1"]
    again = Counter()
    parse_movie("\n".join(recorder.lines)).play(again)
    assert again.seen == console.seen


def test_recorder_gives_up():
    with pytest.raises(TimeoutError):
        Recorder(Counter()).until(lambda ram: False, limit=5)
