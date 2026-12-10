"""Spielt ein Szenario (YAML) gegen sparsim ab.

Kopf:
  name       Kurzbeschreibung
  req        <capability>/<Requirement-Titel> (Rückverfolgung, tools/coverage.py)
  scenario   Titel des Spec-Scenarios
  firmware   Name unter build/fw/ ohne .elf, oder Liste [comet, app]; je Firmware ein Testfall
  f_cpu      Takt in Hz; Vorgabe aus data/firmwares.yaml (simavr modelliert CLKPR nicht)
  model      sparsim-Parameter beim Start
  xfail      {<firmware>: <Grund>}  erwarteter Fehlschlag (pytest xfail, strict=False)
  slow       true: Stunden/Tage Simulationszeit, nur mit `make test-slow`
Varianten: Jeder Wert darf {<firmware>: wert, ...} sein (Texte, Zeiten je Firmware). Fehlt die
  aktuelle Firmware darin, ist der Wert offen → skip.
Zeitfenster (within, during, secs) sind Testgrenzen, keine Spezifikationswerte.

steps: Liste aus Einzel-Schritten
  run: <s>                     Zeit vorspulen
  set: {param: wert}           Modellparameter ändern (temp, vcc, jam, pos …)
  ramp: {param: temp, to: <x>, secs: <s>, every: <s>}   Parameter linear verändern
  press: <menu|time|ok> | {key: ok, secs: 2}
  enc: <rasten>                Drehgeber, + / −
  pin: {PE0: 1}                Eingangspin extern treiben
  mark: <name>                 Ereignisstand und Position merken (expect_motor_count since, expect_pos near)
  expect_lcd: {text: <regex>, within: <s>, absent: false}   absent: Text darf bis within nicht erscheinen
  expect_symbol: {name: <batt|radio|lock|…>, on: true, within: <s>}   Symbole aus data/lcd-comet.json
  expect_valve_bar: {tol: <Segmente>, within: <s>}   Balken ∝ Ventilöffnung (pos_contact … pos_max)
  expect_motor: {dir: <open|close|stop>, within: <s>}   Ereignis seit der letzten Motor-Erwartung
                               oder dem letzten Reiz (set, ramp, press, enc, pin)
  expect_motor_count: {max: <n>, min: <n>, during: <s> | since: <mark>}   Fahrten (open/close-Starts)
  expect_pos: {min: <n>, max: <n>, within: <s>} | {near: <mark>, tol: <n>, within: <s>}
  expect_segment_walk: {within: <s>}   jedes LCD-Bild höchstens ein Segment, alle Segmente aus
                               data/lcd-comet.json kommen einzeln dran
  expect_no_fault: true        bisher kein sparsim-Fault, auch keiner aus known_faults
  expect_sleep: {during: <s>, min_ratio: <0..1>, timers_off: true, samples: <n>}
                               Anteil Schlafzyklen; timers_off: Timer0/1 und ADC laut Registern aus
Nicht unterstützt (→ skip, bis Gegenstelle/Werkzeug da ist): esp (ESP-Fake, symbolisch
  {send: <nachricht>, …} / {expect: <nachricht>, fields: {…}}), restart, build, eeprom, room.
Am Ende jedes Szenarios: kein sparsim-Fault außer known_faults der Firmware (data/firmwares.yaml).
Aufruf: uv run python -m runner.scenario scenarios/<datei>.yaml [--fw comet]
"""
import re
import sys
from pathlib import Path

import yaml

from .lcd import DATA
from .sim import ROOT, Sim, SimError

FIRMWARES = yaml.safe_load((ROOT / "data/firmwares.yaml").read_text())
UNSUPPORTED = {"esp", "restart", "build", "eeprom", "room"}
SUPPORTED = {"run", "set", "ramp", "press", "enc", "pin", "mark", "expect_lcd", "expect_symbol",
             "expect_valve_bar", "expect_motor", "expect_motor_count", "expect_pos", "expect_segment_walk",
             "expect_no_fault", "expect_sleep"}
ALL_SEGMENTS = {tuple(s) for d in DATA["digits"] for s in d.values()} | \
    {tuple(s) for g in ("symbols", "weekdays") for s in DATA[g].values()} | \
    {tuple(s) for s in DATA["bargraph"]} | {tuple(DATA["point"]), tuple(DATA["colon"])}
REG = {"TCCR0A": 0x44, "TCCR1B": 0x81, "PRR": 0x64, "ADCSRA": 0x7A}


class ScenarioFailed(AssertionError):
    pass


class ScenarioSkipped(Exception):
    pass


def load(path):
    spec = yaml.safe_load(Path(path).read_text())
    fws = spec.get("firmware", "comet")
    spec["firmware"] = [fws] if isinstance(fws, str) else list(fws)
    for step in spec["steps"]:
        (op, _), = step.items()
        if op not in SUPPORTED | UNSUPPORTED:
            raise ValueError(f"{path}: unbekannter Schritt {op}")
    return spec


def resolve(value, fw, fws):
    """Löst Varianten {<firmware>: wert} für fw auf, rekursiv."""
    if isinstance(value, dict):
        if value and set(value) <= set(fws) | set(FIRMWARES):
            if fw not in value or value[fw] is None:
                raise ScenarioSkipped(f"Wert für {fw} offen: {value}")
            return resolve(value[fw], fw, fws)
        return {k: resolve(v, fw, fws) for k, v in value.items()}
    if isinstance(value, list):
        return [resolve(v, fw, fws) for v in value]
    return value


def run_scenario(path, firmware=None, log=print):
    spec = load(path)
    fw = firmware or spec["firmware"][0]
    fws = spec["firmware"]
    elf = ROOT / "build/fw" / f"{fw}.elf"
    if not elf.exists():
        raise ScenarioSkipped(f"{elf.relative_to(ROOT)} fehlt")
    if spec["steps"] and next(iter(spec["steps"][0])) in UNSUPPORTED:
        raise ScenarioSkipped(f"Schritt {next(iter(spec['steps'][0]))} nicht unterstützt")
    fwcfg = FIRMWARES.get(fw) or {}
    f_cpu = resolve(spec.get("f_cpu", fwcfg.get("f_cpu")), fw, fws)
    if not f_cpu:
        raise ScenarioSkipped(f"f_cpu für {fw} offen")
    sim = Sim(elf, f_cpu, resolve(spec.get("model"), fw, fws))
    seen = 0
    mark = 0     # Motor-Ereignisse ab hier zählen für die nächste Erwartung
    marks = {}

    def motor_event(direction):
        nonlocal mark
        for i in range(mark, len(sim.events)):
            ev = sim.events[i]
            if ev.kind == "motor" and ev.args[0] == direction:
                mark = i + 1
                return True
        return False

    def motor_starts(since):
        return sum(1 for ev in sim.events[since:] if ev.kind == "motor" and ev.args[0] in ("open", "close"))

    def flush():
        nonlocal seen
        last = None
        for ev in sim.events[seen:]:
            line = f"{ev.kind:6} {' '.join(ev.args)}"
            if line != last:     # Fault-Schwälle nur einmal
                log(f"{ev.t:10.3f}  {line}")
            last = line
        seen = len(sim.events)

    def expect(ok, what):
        flush()
        if not ok:
            raise ScenarioFailed(f"t={sim.t:.3f}: erwartet {what}; LCD {sim.lcd}, Motor {sim.motor}, pos {sim.pos}")
        log(f"{sim.t:10.3f}  ✓ {what}")

    def faults(known=()):
        return [ev for ev in sim.events if ev.kind == "fault"
                and not any(k["match"] in " ".join(ev.args) for k in known)]

    def peek(name):
        sim.cmd(f"peek {REG[name]:#x} 1")
        return int(sim.events[-1].args[1], 16)

    def timers_running():
        prr = peek("PRR")
        on = []
        if peek("TCCR0A") & 7:
            on.append("Timer0")
        if peek("TCCR1B") & 7 and not prr & 8:
            on.append("Timer1")
        if peek("ADCSRA") & 0x80 and not prr & 1:
            on.append("ADC")
        return on

    def stats():
        sim.cmd("stats")
        f = dict(a.split("=") for a in sim.events[-1].args)
        return int(f["cycles"]), int(f["slept"])

    try:
        for n, step in enumerate(spec["steps"]):
            (op, arg), = step.items()
            if op in UNSUPPORTED:
                flush()
                raise ScenarioSkipped(f"Schritt {n + 1} ({op}: {arg}) nicht unterstützt")
            arg = resolve(arg, fw, fws)
            if op in ("set", "ramp", "press", "enc", "pin"):
                mark = len(sim.events)
            if op == "run":
                sim.run(arg)
            elif op == "set":
                for k, v in arg.items():
                    sim.cmd(f"set {k} {v}")
            elif op == "ramp":
                start, end = sim.params.get(arg["param"]), sim.t + arg["secs"]
                if start is None:
                    raise ValueError(f"ramp: Startwert von {arg['param']} unbekannt, vorher set")
                every = arg.get("every", 10)
                while sim.t < end - 1e-9:
                    sim.run(min(every, end - sim.t))
                    v = start + (arg["to"] - start) * min(1, 1 - (end - sim.t) / arg["secs"])
                    sim.cmd(f"set {arg['param']} {v:.4f}")
            elif op == "press":
                key, secs = (arg, 0.2) if isinstance(arg, str) else (arg["key"], arg.get("secs", 0.2))
                sim.cmd(f"press {key} {secs}")
            elif op == "enc":
                sim.cmd(f"enc {arg}")
            elif op == "pin":
                for p, v in arg.items():
                    sim.cmd(f"pin {p} {v}")
            elif op == "mark":
                sim.cmd("pos")
                marks[arg] = len(sim.events)
                marks[arg, "pos"] = sim.pos
            elif op == "expect_lcd":
                rx = re.compile(arg["text"])
                if arg.get("absent"):
                    expect(not sim.wait_for(lambda: rx.search(sim.lcd.text), arg.get("within", 0)),
                           f"LCD nie ~ /{arg['text']}/ für {arg.get('within', 0)} s")
                else:
                    expect(sim.wait_for(lambda: rx.search(sim.lcd.text), arg.get("within", 0)),
                           f"LCD ~ /{arg['text']}/")
            elif op == "expect_symbol":
                want = arg.get("on", True)
                expect(sim.wait_for(lambda: (arg["name"] in sim.lcd.symbols) == want, arg.get("within", 0)),
                       f"Symbol {arg['name']} {'an' if want else 'aus'}")
            elif op == "expect_valve_bar":
                def bar_ok():
                    sim.cmd("pos")
                    span = sim.pos_max - sim.pos_contact
                    opening = min(1, max(0, (sim.pos_max - sim.pos) / span))
                    return abs(bin(sim.lcd.bar).count("1") - round(25 * opening)) <= arg.get("tol", 0)
                expect(sim.wait_for(bar_ok, arg.get("within", 0), step=0.5), f"Ventilbalken ∝ Öffnung ±{arg.get('tol', 0)}")
            elif op == "expect_motor":
                expect(sim.wait_for(lambda: motor_event(arg["dir"]), arg.get("within", 0)),
                       f"Motor {arg['dir']}")
            elif op == "expect_motor_count":
                if "since" in arg:
                    since = marks[arg["since"]]
                else:
                    since = len(sim.events)
                    sim.run(arg["during"])
                count = motor_starts(since)
                lo, hi = arg.get("min", 0), arg.get("max", 10**9)
                expect(lo <= count <= hi, f"Motorfahrten {count} in [{lo}, {hi}]")
                mark = len(sim.events)
            elif op == "expect_pos":
                lo, hi = arg.get("min", -10**9), arg.get("max", 10**9)
                if "near" in arg:
                    lo, hi = marks[arg["near"], "pos"] - arg["tol"], marks[arg["near"], "pos"] + arg["tol"]

                def in_range():
                    sim.cmd("pos")
                    return lo <= sim.pos <= hi
                expect(sim.wait_for(in_range, arg.get("within", 0), step=0.5), f"Position in [{lo}, {hi}]")
            elif op == "expect_segment_walk":
                since = len(sim.events)
                sim.run(arg["within"])
                single, multi = set(), None
                for ev in sim.events[since:]:
                    if ev.kind != "lcd":
                        continue
                    bits = {(i, b) for i, byte in enumerate(bytes.fromhex(ev.raw)) for b in range(8) if byte >> b & 1}
                    if len(bits) > 1:
                        multi = multi or (ev.t, len(bits))
                    single |= bits if len(bits) == 1 else set()
                missing = ALL_SEGMENTS - single
                expect(not multi and not missing, "Segmenttest: je Bild ein Segment, alle dran"
                       + (f"; t={multi[0]:.3f} {multi[1]} Segmente an" if multi else "")
                       + (f"; {len(missing)} nie einzeln" if missing else ""))
            elif op == "expect_no_fault":
                found = faults()
                expect(not found, "kein Fault" + (f", aber {found[0].args}" if found else ""))
            elif op == "expect_sleep":
                samples, during = arg.get("samples", 20), arg["during"]
                c0, s0 = stats()
                busy = set()
                for _ in range(samples):
                    sim.run(during / samples)
                    if arg.get("timers_off"):
                        busy.update(timers_running())
                c1, s1 = stats()
                ratio = (s1 - s0) / max(1, c1 - c0)
                expect(ratio >= arg.get("min_ratio", 0), f"Schlafanteil {ratio:.3f} ≥ {arg.get('min_ratio', 0)}")
                if arg.get("timers_off"):
                    expect(not busy, "Timer0/1 und ADC im Schlaf aus" + (f", aber {sorted(busy)} an" if busy else ""))
            else:
                raise ValueError(f"unbekannter Schritt {op}")
        found = faults(fwcfg.get("known_faults", []))
        expect(not found, "kein unbekannter Fault" + (f", aber {found[0].args}" if found else ""))
    except SimError as e:      # Firmware hält an (sleep mit cli) oder stürzt ab
        raise ScenarioFailed(f"t={sim.t:.3f}: sparsim {e}") from e
    finally:
        flush()
        sim.close()


def main(argv):
    only = None
    if "--fw" in argv:
        i = argv.index("--fw")
        only = argv[i + 1]
        del argv[i:i + 2]
    ok = True
    for p in argv:
        spec = load(p)
        for fw in spec["firmware"]:
            if only and fw != only:
                continue
            print(f"== {p} [{fw}]")
            try:
                run_scenario(p, fw)
                print("BESTANDEN")
            except ScenarioSkipped as e:
                print(f"ÜBERSPRUNGEN: {e}")
            except ScenarioFailed as e:
                xf = (spec.get("xfail") or {}).get(fw)
                print(f"ERWARTET NICHT BESTANDEN ({xf}): {e}" if xf else f"NICHT BESTANDEN: {e}")
                ok = ok and bool(xf)
    return ok


if __name__ == "__main__":
    sys.exit(0 if main(sys.argv[1:]) else 1)
