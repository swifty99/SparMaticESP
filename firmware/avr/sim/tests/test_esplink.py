"""Leitungsmodell PB1/PB2/PB3/RESET mit fw/linkecho (PB2 → PB3 push-pull, PB1 Open Drain)."""
import math

import pytest

from runner.espfake import EspFake
from runner.sim import ROOT, Sim

FW = ROOT / "build/fw"
CYCLE = 1 / 8e6
R = 47e3
ESP_VIL, ESP_VIH = 0.825, 2.475


def t_cross(vth, vbat, c_pf):
    return -R * c_pf * 1e-12 * math.log(1 - vth / vbat)


def avr_vih(vbat):   # ATmega169P 8018O Kap. 28.2
    return (0.7 if vbat < 2.4 else 0.6) * vbat


@pytest.fixture
def link(request):
    sims = []

    def make(elf="linkecho.elf", **params):
        sim = Sim(FW / elf, params=params)
        sims.append(sim)
        return sim, EspFake(sim)
    yield make
    for s in sims:
        s.close()


def pulse(fake, net, t_low=0.001, t_high=0.002):
    fake.pull_low(net, t_low)
    fake.release(net, t_high)
    fake.sim.run(0.02)
    return fake.edges(net if net != "PB2" else "PB3", t_high)


@pytest.mark.parametrize("c_pf", [20, 50, 100])
def test_rc_rise_pb1(link, c_pf):
    sim, fake = link(vbat=3.0, link_c_pf=c_pf)
    edges = pulse(fake, "PB1")
    assert [v for _, v in edges] == ["x", "1"]
    for (t, _), vth in zip(edges, (ESP_VIL, ESP_VIH)):
        assert t - 0.002 == pytest.approx(t_cross(vth, 3.0, c_pf), abs=CYCLE + 1e-9)


def test_capacitance_shifts_edge(link):
    delay = {}
    for c in (20, 100):
        _, fake = link(vbat=3.0, link_c_pf=c)
        delay[c] = pulse(fake, "PB1")[-1][0] - 0.002
    shift = t_cross(ESP_VIH, 3.0, 100) - t_cross(ESP_VIH, 3.0, 20)
    assert delay[100] - delay[20] == pytest.approx(shift, abs=2 * CYCLE)


@pytest.mark.parametrize("vbat,high", [(3.2, "1"), (2.0, "x")])
def test_echo_vbat(link, vbat, high):
    sim, fake = link(vbat=vbat)
    pb3 = pulse(fake, "PB2")
    pb1 = fake.edges("PB1", 0.002)
    assert fake.level("PB3", 0.0015) == "0" and fake.level("PB1", 0.0015) == "0"
    assert [v for _, v in pb3] == [high]
    assert pb1[-1][1] == high
    if high == "x":   # ESP sieht nie High
        assert "1" not in {v for _, v in pb1 + pb3}
    t_avr = t_cross(avr_vih(vbat), vbat, 50)
    assert t_avr <= pb3[0][0] - 0.002 <= t_avr + 10e-6   # + ISR-Latenz


@pytest.mark.parametrize("vbat,ok", [(3.0, True), (2.0, False)])
def test_uart_echo(link, vbat, ok):
    sim, fake = link(vbat=vbat)
    data = bytes([0x55, 0xA3, 0x00, 0xFF])
    end = fake.send_uart("PB2", data, 9600, t=0.001)
    sim.run(end + 0.001)
    for net in ("PB3", "PB1"):
        frames = fake.decode_uart(net, 9600, 0.0009)
        if ok:
            assert bytes(f.value for f in frames) == data and all(f.ok for f in frames)
        else:   # Nullbits kommen an, Einsen sind undefiniert
            assert [f.value for f in frames] == [None, None, 0, None]
            assert not any(f.ok for f in frames)


def test_fault_push_pull(link):
    sim, fake = link("linkecho-pp.elf", vbat=3.0)
    sim.run(0.001)
    faults = [" ".join(e.args) for e in sim.events if e.kind == "fault"]
    assert any("PB1 push-pull high (B-014" in f for f in faults)
    fake.pull_low("PB2", 0.002)
    sim.run(0.01)
    faults = [" ".join(e.args) for e in sim.events if e.kind == "fault"]
    assert any("PB2 Treiberkonflikt" in f for f in faults)


def test_reset_holds_avr(link):
    sim, fake = link(vbat=3.0)
    fake.reset(True, 0.001)
    fake.pull_low("PB2", 0.002)
    fake.release("PB2", 0.003)
    fake.reset(False, 0.004)
    fake.pull_low("PB2", 0.006)
    sim.run(0.02)
    fake.poll()
    assert fake.resets == [(pytest.approx(0.001), 1), (pytest.approx(0.004), 0)]
    assert fake.edges("PB3", 0.0011)[0][1] == "0"       # erst die Flanke nach dem Reset
    assert 0.006 < fake.edges("PB3", 0.0011)[0][0] < 0.00601
