"""Jedes Szenario unter scenarios/ ist ein Test."""
from pathlib import Path

import pytest

from runner.scenario import run_scenario

SCENARIOS = sorted((Path(__file__).resolve().parent.parent / "scenarios").glob("*.yaml"))


@pytest.mark.parametrize("path", SCENARIOS, ids=[p.stem for p in SCENARIOS])
def test_scenario(path):
    run_scenario(path, log=lambda s: print(s))
