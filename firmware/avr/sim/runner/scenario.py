"""Spielt ein Szenario (YAML) gegen sparsim ab.

Format: name, firmware (Name unter build/fw/ ohne .elf), f_cpu, model (Parameter),
steps: Liste aus Einzel-Schritten
  run: <s>                     Zeit vorspulen
  set: {param: wert}           Modellparameter ändern (z. B. temp, vcc)
  press: <menu|time|ok> | {key: ok, secs: 2}
  enc: <rasten>                Drehgeber, + / −
  expect_lcd: {text: <regex>, within: <s>}
  expect_motor: {dir: <open|close|stop>, within: <s>}   Ereignis seit der letzten Motor-Erwartung
  expect_pos: {min: <n>, max: <n>, within: <s>}
Aufruf: uv run python -m runner.scenario scenarios/<datei>.yaml
"""
import re
import sys
from pathlib import Path

import yaml

from .sim import ROOT, Sim


class ScenarioFailed(AssertionError):
    pass


def run_scenario(path, log=print):
    spec = yaml.safe_load(Path(path).read_text())
    elf = ROOT / "build/fw" / f"{spec.get('firmware', 'comet')}.elf"
    sim = Sim(elf, spec.get("f_cpu", 8_000_000), spec.get("model"))
    seen = 0
    mark = 0   # Motor-Ereignisse ab hier zählen für die nächste Erwartung

    def motor_event(direction):
        nonlocal mark
        for i in range(mark, len(sim.events)):
            ev = sim.events[i]
            if ev.kind == "motor" and ev.args[0] == direction:
                mark = i + 1
                return True
        return False

    def flush():
        nonlocal seen
        for ev in sim.events[seen:]:
            log(f"{ev.t:10.3f}  {ev.kind:6} {' '.join(ev.args)}")
        seen = len(sim.events)

    def expect(ok, what):
        flush()
        if not ok:
            raise ScenarioFailed(f"t={sim.t:.3f}: erwartet {what}; LCD {sim.lcd}, Motor {sim.motor}, pos {sim.pos}")
        log(f"{sim.t:10.3f}  ✓ {what}")

    try:
        for step in spec["steps"]:
            (op, arg), = step.items()
            if op == "run":
                sim.run(arg)
            elif op == "set":
                for k, v in arg.items():
                    sim.cmd(f"set {k} {v}")
            elif op == "press":
                key, secs = (arg, 0.2) if isinstance(arg, str) else (arg["key"], arg.get("secs", 0.2))
                sim.cmd(f"press {key} {secs}")
            elif op == "enc":
                sim.cmd(f"enc {arg}")
            elif op == "expect_lcd":
                rx = re.compile(arg["text"])
                expect(sim.wait_for(lambda: rx.search(sim.lcd.text), arg.get("within", 0)),
                       f"LCD ~ /{arg['text']}/")
            elif op == "expect_motor":
                expect(sim.wait_for(lambda: motor_event(arg["dir"]), arg.get("within", 0)),
                       f"Motor {arg['dir']}")
            elif op == "expect_pos":
                lo, hi = arg.get("min", -10**9), arg.get("max", 10**9)

                def in_range():
                    sim.cmd("pos")
                    return lo <= sim.pos <= hi
                expect(sim.wait_for(in_range, arg.get("within", 0), step=0.5), f"Position in [{lo}, {hi}]")
            else:
                raise ValueError(f"unbekannter Schritt {op}")
        flush()
    finally:
        sim.close()


if __name__ == "__main__":
    ok = True
    for p in sys.argv[1:]:
        print(f"== {p}")
        try:
            run_scenario(p)
            print("BESTANDEN")
        except ScenarioFailed as e:
            print(f"NICHT BESTANDEN: {e}")
            ok = False
    sys.exit(0 if ok else 1)
