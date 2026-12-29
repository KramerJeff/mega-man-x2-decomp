from tests.test_console import tiny_rom
from tests.test_steps import moved_rom, scheduler_rom
from tools.movie import parse_movie
from tools.play_shifted import Difference, first_difference, frame_sums, moved_by, saved_sums

MOVIE = "wait 2\npoke 0010 07\nwait 2\n"


def rom(code):
    return tiny_rom(bytes.fromhex(code))


def difference(first, second):
    movie = parse_movie(MOVIE)
    return first_difference(frame_sums(rom(first), movie), rom(second), movie)


def test_the_same_game_moved_by_a_byte_has_no_difference():
    assert difference("E60780FC", "EAE60780FC") is None


def test_a_different_colour_is_found():
    assert difference("9C2121A9118D22218D222180FE", "9C2121A9128D22218D222180FE") == Difference(1, "colours")


def test_pokes_reach_both_and_the_frame_is_named():
    found = difference("9C2121A5108D22218D222180F4", "9C2121A5100A8D22218D222180F3")
    assert found == Difference(3, "colours")


def test_sums_are_saved_and_follow_the_movie(tmp_path):
    movie = tmp_path / "short.txt"
    movie.write_text(MOVIE)
    game = rom("E60780FC")
    first = saved_sums(game, movie, tmp_path)
    assert saved_sums(None, movie, tmp_path) == first
    movie.write_text(MOVIE + "wait 1\n")
    assert len(saved_sums(game, movie, tmp_path)) == len(first) + 1


def test_the_scheduler_is_found_where_the_byte_moved_it():
    assert moved_by(scheduler_rom(), moved_rom()) == 1
    assert moved_by(scheduler_rom(), scheduler_rom()) == 0


def test_a_movie_of_steps_plays_on_a_moved_game():
    movie = parse_movie("steps\nwait 3\nlag none 1\ncut 2\nwait 2\n")
    expected = frame_sums(scheduler_rom(), movie)
    assert len(expected) == 6
    assert first_difference(expected, moved_rom(), movie, 1) is None


def test_a_moved_game_that_gets_stuck_is_a_difference():
    movie = parse_movie("steps\nwait 3\n")
    expected = frame_sums(scheduler_rom(), movie)
    assert first_difference(expected, rom("80FE"), movie) == Difference(1, "stuck")
