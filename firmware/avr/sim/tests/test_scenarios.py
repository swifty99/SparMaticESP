"""Jedes Szenario unter scenarios/ ist ein Test je Firmware aus seinem Feld `firmware`."""
from pathlib import Path

import pytest

from runner.scenario import ScenarioFailed, ScenarioSkipped, load, run_scenario

BASE = Path(__file__).resolve().parent.parent / "scenarios"


def cases():
    for path in sorted(BASE.rglob("*.yaml")):
        spec = load(path)
        for fw in spec["firmware"]:
            marks = []
            if spec.get("slow"):
                marks.append(pytest.mark.slow)
            reason = (spec.get("xfail") or {}).get(fw)
            if reason:
                marks.append(pytest.mark.xfail(reason=reason, strict=False, raises=ScenarioFailed))
            yield pytest.param(path, fw, marks=marks, id=f"{path.relative_to(BASE).with_suffix('')}[{fw}]")


@pytest.mark.parametrize("path,fw", list(cases()))
def test_scenario(path, fw):
    try:
        run_scenario(path, fw, log=print)
    except ScenarioSkipped as e:
        pytest.skip(str(e))
