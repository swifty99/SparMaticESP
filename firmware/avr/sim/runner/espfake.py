"""ESP-Fake, Leitungsebene: steuert die ESP-Seite des Link-Modells (src/esplink.c).

Nur Physik und generische Primitiven (Pegel, Bitfolgen, UART 8N1); das Link-Protokoll
kommt als Unterklasse, sobald es feststeht. Zeiten sind absolute Simulationssekunden;
`None` heißt „jetzt“. Ausgaben des ESP plant der Simulator auf den Zyklus genau, darum
Sendungen vor dem `run` absetzen, der sie abdecken soll.
"""
from dataclasses import dataclass

from .sim import Sim

CHUNK = 160   # Bits je Befehlszeile (sparsim liest höchstens 255 Zeichen)


@dataclass
class Frame:
    t: float          # Beginn des Startbits
    value: int | None # None: Bit undefiniert („x“)
    ok: bool          # Stoppbit high


class EspFake:
    def __init__(self, sim: Sim):
        self.sim = sim
        self.log: dict[str, list[tuple[float, str]]] = {"PB1": [], "PB3": []}
        self.resets: list[tuple[float, int]] = []
        self._seen = 0

    # Ausgänge (Open Drain bzw. RESET-MOSFET)
    def _at(self, t):
        return "" if t is None else f" {t:.9f}"

    def pull_low(self, net, t=None):
        self.sim.cmd(f"esp pull {net}{self._at(t)}")

    def release(self, net, t=None):
        self.sim.cmd(f"esp release {net}{self._at(t)}")

    def reset(self, active: bool, t=None):
        self.sim.cmd(f"esp reset {int(active)}{self._at(t)}")

    def send_bits(self, net, bits: str, bit_s: float, t=None):
        """'0' = low ziehen, '1' = freigeben; danach bleibt der letzte Pegel. Gibt das Ende zurück."""
        t0 = self.sim.t if t is None else t
        for i in range(0, len(bits), CHUNK):
            self.sim.cmd(f"esp bits {net} {bit_s:.12g} {bits[i:i + CHUNK]} {t0 + i * bit_s:.9f}")
        return t0 + len(bits) * bit_s

    def send_uart(self, net, data: bytes, baud: float, t=None, idle_bits=0):
        """UART 8N1, LSB zuerst; Open Drain: 1 = freigeben."""
        bits = "".join("0" + "".join(str(b >> i & 1) for i in range(8)) + "1" + "1" * idle_bits
                       for b in data)
        return self.send_bits(net, bits, 1 / baud, t)

    # Eingänge: vom ESP gesehene Pegel ("0", "1", "x" = zwischen V_IL und V_IH)
    def poll(self):
        for ev in self.sim.events[self._seen:]:
            if ev.kind != "esp":
                continue
            net, _, lvl = ev.args[0].partition("=")
            if net in self.log:
                self.log[net].append((ev.t, lvl))
            elif net == "reset":
                self.resets.append((ev.t, int(ev.args[1])))
        self._seen = len(self.sim.events)

    def level(self, net, t):
        """Vom ESP gesehener Pegel zur Zeit t (None vor dem ersten Ereignis)."""
        self.poll()
        lvl = None
        for te, v in self.log[net]:
            if te > t:
                break
            lvl = v
        return lvl

    def edges(self, net, t_from=0.0):
        self.poll()
        return [(t, v) for t, v in self.log[net] if t >= t_from]

    def decode_uart(self, net, baud, t_from=0.0, x_as=None) -> list[Frame]:
        """8N1 aus dem Pegel-Log: Startbit an fallender Flanke, Abtastung in Bitmitte.
        x_as: '0'/'1' wertet undefinierte Pegel so; None macht das Byte ungültig."""
        T = 1 / baud
        edges = self.edges(net, t_from)

        def norm(v):
            return x_as if v == "x" and x_as else v

        def at(t):
            return norm(self.level(net, t))

        frames, i = [], 0
        while i < len(edges):
            t, v = edges[i]
            if norm(v) != "0" or at(t - 1e-12) == "0":
                i += 1
                continue
            bits = [at(t + (1.5 + k) * T) for k in range(8)]
            value = None if any(b not in ("0", "1") for b in bits) else \
                sum(int(b) << k for k, b in enumerate(bits))
            frames.append(Frame(t, value, at(t + 9.5 * T) == "1"))
            end = t + 9.5 * T
            while i < len(edges) and edges[i][0] <= end:
                i += 1
        return frames
