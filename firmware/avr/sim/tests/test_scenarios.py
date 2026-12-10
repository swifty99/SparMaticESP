"""Jedes Szenario unter scenarios/ ist ein Test je Firmware aus seinem Feld `firmware`."""
from pathlib import Path

import pytest
import yaml

from runner.scenario import ScenarioFailed, ScenarioSkipped, load, run_scenario

BASE = Path(__file__).resolve().parent.parent / "scenarios"
FIRMWARES = yaml.safe_load((BASE.parent / "data/firmwares.yaml").read_text())


def cases():
    for path in sorted(BASE.rglob("*.yaml")):
        spec = load(path)
        for fw in spec["firmware"]:
            marks = []
            if spec.get("slow"):
                marks.append(pytest.mark.slow)
            reason = (spec.get("xfail") or {}).get(fw)
            cap = path.relative_to(BASE).parts[1] if path.relative_to(BASE).parts[0] == "v1" else None
            if not reason and cap in (FIRMWARES.get(fw) or {}).get("wip", []):
                reason = f"{fw}: Capability {cap} in Arbeit (data/firmwares.yaml wip)"
            if reason:
                marks.append(pytest.mark.xfail(reason=reason, strict=False, raises=ScenarioFailed))
            yield pytest.param(path, fw, marks=marks, id=f"{path.relative_to(BASE).with_suffix('')}[{fw}]")


@pytest.mark.parametrize("path,fw", list(cases()))
def test_scenario(path, fw):
    try:
        run_scenario(path, fw, log=print)
    except ScenarioSkipped as e:
        pytest.skip(str(e))
