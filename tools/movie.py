from dataclasses import dataclass, field
from itertools import groupby

from tools.console import BUTTONS, button_mask

RAM_BYTES = 0x20000


@dataclass(frozen=True)
class Step:
    buttons: int
    pokes: tuple = ()


@dataclass
class Movie:
    steps: list = field(default_factory=list)

    def frames(self):
        return iter(self.steps)

    def play(self, console, draw=False):
        for step in self.steps:
            for address, value in step.pokes:
                console.ram[address] = value
            console.frame(step.buttons, draw)
        return len(self.steps)


def _byte(address, value):
    address, value = int(address, 16), int(value, 16)
    if not (0 <= address < RAM_BYTES and 0 <= value <= 0xFF):
        raise ValueError("out of range")
    return address, value


def parse_movie(text):
    steps, held, once = [], {}, {}
    for number, line in enumerate(text.splitlines(), 1):
        words = line.split()
        if not words:
            continue
        try:
            match words:
                case ["wait", count]:
                    buttons, count = 0, int(count)
                case ["press", names, count]:
                    buttons, count = button_mask(names), int(count)
                case ["poke", address, value]:
                    once.update([_byte(address, value)])
                    continue
                case ["hold", address, value]:
                    held.update([_byte(address, value)])
                    continue
                case ["release"]:
                    held.clear()
                    continue
                case _:
                    raise ValueError("unknown line")
        except ValueError as error:
            raise ValueError(f"line {number}: {error}: {line!r}") from None
        pokes = tuple(held.items())
        for _ in range(count):
            steps.append(Step(buttons, pokes + tuple(once.items())))
            once = {}
    return Movie(steps)


def load_movie(path):
    with open(path, encoding="ascii") as file:
        return parse_movie(file.read())


def button_names(mask):
    return "+".join(name for i, name in enumerate(BUTTONS) if mask >> i & 1)


def movie_lines(buttons):
    for mask, run in groupby(buttons):
        count = len(list(run))
        yield f"press {button_names(mask)} {count}" if mask else f"wait {count}"


def write_movie(path, first_lines, buttons):
    with open(path, "w", encoding="ascii", newline="\n") as file:
        file.write("\n".join([*first_lines, *movie_lines(buttons)]) + "\n")


class Recorder:
    def __init__(self, console):
        self.console = console
        self.lines = []
        self.held = {}

    def hold(self, address, value):
        self.held[address] = value
        self.lines.append(f"hold {address:04X} {value:02X}")

    def release(self):
        self.held.clear()
        self.lines.append("release")

    def poke(self, address, value):
        self.console.ram[address] = value
        self.lines.append(f"poke {address:04X} {value:02X}")

    def frame(self, buttons):
        for address, value in self.held.items():
            self.console.ram[address] = value
        self.console.frame(buttons, False)

    def run(self, count, buttons=0):
        for _ in range(count):
            self.frame(buttons)
        self.lines += movie_lines([buttons] * count)

    def until(self, done, buttons=0, limit=3000):
        count = 0
        while not done(self.console.ram):
            if count == limit:
                raise TimeoutError(f"nothing happened in {limit} frames")
            self.frame(buttons)
            count += 1
        self.lines += movie_lines([buttons] * count)
