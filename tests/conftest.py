import os

import pytest


@pytest.fixture(scope="session")
def rom():
    from tools.rom import load_rom, rom_path

    path = rom_path()
    if not os.path.exists(path):
        pytest.skip("ROM not found")
    return load_rom(path)


def pytest_collection_modifyitems(config, items):
    for item in items:
        if {"rom", "real_check"} & set(item.fixturenames):
            item.add_marker(pytest.mark.real_rom)
