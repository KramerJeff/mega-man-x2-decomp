import pytest

from tools.movie import load_movie
from tools.play_port import MOVIES, movie_names

RUNS = ("5628m",)


@pytest.mark.parametrize("name", RUNS)
def test_a_tas_uses_the_pad_only(name):
    movie = load_movie(MOVIES / "tas" / f"{name}.txt")
    assert movie.is_steps
    assert len(movie.steps) > 120000
    assert not any(step.pokes for step in movie.steps)


def test_the_port_plays_the_long_runs_first():
    names = movie_names()
    assert set(names[: len(RUNS)]) == {f"tas/{name}" for name in RUNS}
    assert "attract" in names
