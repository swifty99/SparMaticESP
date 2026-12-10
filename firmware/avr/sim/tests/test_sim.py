"""Schlafmodi und Echtzeitmodus von sparsim (Test-Firmware fw/psave, fw/blink)."""
import time

import pytest

from runner.sim import ROOT, Sim

PSAVE = ROOT / "build/fw/psave.elf"
BLINK = ROOT / "build/fw/blink.elf"


def register(sim, addr, n=1):
    ev = sim.cmd(f"peek {addr:#x} {n}")[-1]
    return int.from_bytes(bytes(int(b, 16) for b in ev.args[1:]), "little")


@pytest.fixture
def sim(request):
    s = Sim(request.param, f_cpu=1_000_000)
    yield s
    s.close()


@pytest.mark.parametrize("sim", [PSAVE], indirect=True)
@pytest.mark.parametrize("pb4, mode", [(1, "power-save"), (0, "idle")])
def test_timer0_im_schlaf(sim, pb4, mode):
    sim.cmd(f"pin PB4 {pb4}")
    sim.run(5)
    seconds = register(sim, 0x3E)          # GPIOR0: Timer2-Weckungen
    t0_ovf = register(sim, 0x4A, 2)        # GPIOR1/2: Timer0-Overflows
    assert seconds == 4                    # Timer2 weckt in beiden Modi im Sekundentakt
    expected = 5 * 1_000_000 / 8 / 256     # Timer0 /8, 8 Bit, durchgehend laufend
    if mode == "idle":
        assert t0_ovf == pytest.approx(expected, rel=0.01)
    else:
        assert t0_ovf <= seconds           # höchstens Wachzeit zwischen den Weckungen


@pytest.mark.parametrize("sim", [BLINK], indirect=True)
@pytest.mark.parametrize("factor", [1, 10])
def test_echtzeit_faktor(sim, factor):
    sim.cmd("set tick 0.1")
    sim.cmd(f"realtime {factor}")
    t0, w0 = sim.t, time.monotonic()
    time.sleep(1.0)
    sim.cmd("pause")
    dt_sim, dt_wall = sim.t - t0, time.monotonic() - w0
    assert any(e.kind == "time" for e in sim.events)
    assert dt_sim == pytest.approx(factor * dt_wall, rel=0.1)


@pytest.mark.parametrize("sim", [BLINK], indirect=True)
def test_pause_und_befehle_im_lauf(sim):
    sim.cmd("set trace_pins 1")
    sim.cmd("realtime 1")
    ev = sim.events_until(lambda e: e.kind == "pin" and e.args[0].startswith("PE6"), timeout=3)
    assert ev and ev.t == pytest.approx(1.0, abs=0.01)
    w = time.monotonic()
    sim.cmd("pause")                       # Antwort kommt während des Laufs
    assert time.monotonic() - w < 0.2
    t_pause = sim.t
    time.sleep(0.5)
    assert sim.cmd("stats") is not None and sim.t == t_pause
    sim.cmd("resume")
    time.sleep(0.3)
    sim.cmd("pause")
    assert sim.t - t_pause == pytest.approx(0.3, abs=0.1)


@pytest.mark.parametrize("sim", [BLINK], indirect=True)
def test_run_im_echtzeitmodus_pausiert_am_ziel(sim):
    sim.cmd("realtime max")
    sim.cmd("run 3600")                    # ab der Zeit im "ok", dann Pause
    t_cmd = sim.t
    ev = sim.events_until(lambda e: e.kind == "paused", timeout=10)
    assert ev and ev.t == pytest.approx(t_cmd + 3600, abs=1e-5)
