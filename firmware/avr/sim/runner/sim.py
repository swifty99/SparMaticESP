"""Steuert einen sparsim-Prozess über das Zeilenprotokoll auf stdin/stdout."""
import subprocess
from dataclasses import dataclass
from pathlib import Path

from . import lcd as lcdmod

ROOT = Path(__file__).resolve().parent.parent
SPARSIM = ROOT / "build/sparsim"


@dataclass
class Event:
    t: float
    kind: str
    args: list
    raw: str = None     # lcd: LCDDR-Rohbild (hex)


class SimError(RuntimeError):
    pass


class Sim:
    def __init__(self, elf, f_cpu=8_000_000, params=None):
        cmd = [str(SPARSIM), "-i", "-f", str(f_cpu)]
        for k, v in (params or {}).items():
            cmd += ["-s", f"{k}={v}"]
        cmd.append(str(elf))
        self.proc = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                     stderr=subprocess.DEVNULL, text=True, bufsize=1)
        self.t = 0.0
        self.events: list[Event] = []
        self.lcd = lcdmod.decode("00" * 20)
        self.motor = "stop"
        self.pos = None
        self.pos_max = self.pos_contact = None
        self.params = {k: float(v) for k, v in (params or {}).items()}   # gesetzte Modellwerte

    def _parse(self, line):
        parts = line.split()
        if parts[0] == "err":
            raise SimError(line)
        ev = Event(float(parts[0]), parts[1], parts[2:])
        if ev.kind == "lcd":
            ev.raw = ev.args[0]
            self.lcd = lcdmod.decode(ev.args[0])
            ev.args = [str(self.lcd)]
        elif ev.kind == "motor":
            self.motor = ev.args[0]
            self.pos = int(ev.args[1].split("=")[1])
        elif ev.kind == "pos":
            self.pos = int(ev.args[0])
            extra = dict(a.split("=") for a in ev.args[1:])
            self.pos_max, self.pos_contact = int(extra["max"]), int(extra["contact"])
        elif ev.kind == "cpu":
            raise SimError(f"CPU {line}")
        self.events.append(ev)
        return ev

    def cmd(self, line):
        """Schickt einen Befehl, liefert die bis zum 'ok' entstandenen Ereignisse."""
        if line.startswith("set "):
            _, k, v = line.split()
            self.params[k] = float(v)
        self.proc.stdin.write(line + "\n")
        self.proc.stdin.flush()
        new = []
        for out in self.proc.stdout:
            out = out.strip()
            if not out or out.startswith("Loaded "):
                continue
            if out.startswith("ok "):
                self.t = float(out.split()[1])
                return new
            new.append(self._parse(out))
        raise SimError("sparsim beendet")

    def run(self, secs):
        return self.cmd(f"run {secs}")

    def wait_for(self, pred, within, step=0.05):
        """Simuliert in kleinen Schritten, bis pred() wahr ist; False bei Zeitablauf."""
        end = self.t + within
        while True:
            if pred():
                return True
            if self.t >= end:
                return False
            self.run(min(step, end - self.t))

    def close(self):
        if self.proc.poll() is None:
            self.proc.stdin.write("quit\n")
            self.proc.stdin.close()
            self.proc.wait(timeout=5)
