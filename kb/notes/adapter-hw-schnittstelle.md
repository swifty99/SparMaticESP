# Adapter-Hardware — Schnittstelle für die Firmware

Quelle: Elektronik-Entwicklung (extern), Pinplan ESP32-H2-MINI-1 Stand 2026-12-10 (G3). Comet an VBAT, ESP an eigenem 3,3-V-Wandler, kein Pegelwandler.

| Signal | Richtung | ESP-Pin | Firmware-Folge |
| --- | --- | --- | --- |
| VBAT 2×AA (2,0–3,2 V) | — | Comet: AVR, LCD, Motor unverändert | AVR-Bandgap misst Batterie wie im Original |
| 3,3 V (Wandler aus VBAT) | — | nur ESP | — |
| Batteriespannung | → ESP | GPIO1 (ADC1_CH0, ATTEN3), direkt über 47 k + 100 nF | kein Teiler, kein Enable-GPIO |
| PB3 MISO | AVR → ESP | GPIO10 (LP) | Link-RX + Wecken; ISP-MISO |
| PB1 SCK | ↔ | GPIO11 (LP), nur Open Drain | bidirektional: Wecken/ISP-SCK vom ESP, Wecken vom AVR. **AVR nur Open Drain** (PORT = 0, DDR umschalten), nie push-pull high |
| PB2 MOSI | ESP → AVR | GPIO0, nur Open Drain | Link-TX (UART-TX im Open-Drain-Modus); ISP-MOSI |
| RESET | ESP → AVR | GPIO22 `AVR_RESET_AKTIV` push-pull auf Gate eines N-MOSFET (Gate-Pulldown 10 k), AVR-Pin `AVR_RESET_N` | GPIO22 high = AVR im Reset |
| Sensor Qwiic (JST SH: 1 GND, 2 3V3, 3 SDA, 4 SCL) | — | SDA GPIO2 (auch ADC), SCL GPIO12 (LP, weckt) | I²C; Pull-ups 4,7 k DNP (Qwiic-Module bringen eigene); Kontaktsensor ohne Pull-up → interner Pull-up an GPIO2/12 erlaubt |
| Testpads | — | USB D−/D+ GPIO26/27, BOOT GPIO9, EN, 3V3, GND, ROM-UART U0TXD/U0RXD GPIO24/23 | — |
| Sonstiges | — | GPIO8 10 k Pull-up (Strapping); frei: GPIO3, 4, 5, 13, 14, 25 | — |

Elektrik des Links (Rechenwerte bis zur Oszi-Messung am Prototyp):
- Pull-ups 47 k an VBAT auf PB1 und PB2. PB3 ohne Pull-up: AVR treibt push-pull, GPIO10 reiner Eingang.
- Leitungskapazität je Netz noch nicht gemessen. Sie setzt sich zusammen aus ESP-Pin 2 pF (H2-Datenblatt Tab. 5-3), AVR-Pin etwa 10 pF (angenommen), Leiterbahn 2–5 pF und Litze 10–15 cm mit 10–30 pF. Rechenwert 50 pF → τ = 2,35 µs, Anstieg 10–90 % 2,83 µs; im Simulator 20–100 pF variieren.
- ESP-Schwellen bei 3,3 V: V_IH min = 0,75 · VDD = 2,475 V, V_IL max = 0,25 · VDD = 0,825 V (Tab. 5-3, Hysterese nicht spezifiziert) → ein AVR-High unter VBAT ≈ 2,48 V ist für den ESP nicht garantiert; im Simulator VBAT 2,0–3,2 V variieren.
- ESP Open-Drain-Low: V_OL max 0,33 V; bei 47 k (≤ 68 µA) praktisch 0 V → im Simulator ideal.
- RESET: GPIO22 high schaltet den AO3400A in ns, RESET sofort low. Beim Loslassen steigt RESET über den internen AVR-Pull-up (30–60 k) mit etwa 50 pF, τ ≈ 1,5–3 µs, vernachlässigbar gegen das Reset-Timeout. Mindestpulsbreite: ATmega169P-Datenblatt Tab. 28-4.

Auflagen an die Firmware:
- GPIO0, 10, 11: nie internen Pull-up einschalten (sonst liegt der AVR-Pin unter VBAT ≈ 2,3 V über VCC + 0,5 V).
- GPIO0 und GPIO11 nie push-pull high treiben.
- AVR: PB1 nur Open Drain (B-014); push-pull high gegen einen ESP, der low zieht, wäre ein Kurzschluss zweier Treiber. sparsim meldet das als `fault`.
- EFUSE_STRAP_JTAG_SEL_ENABLE nicht brennen.
- ISP-Takt höchstens 25 kHz (RC der 47-k-Pull-ups).
- Wake-Quellen auf LP-GPIO → Light Sleep mit abgeschalteter Peripherie (Datenblatt ~25 µA) nutzbar; so vorsehen.
- Während Motorfahrt nicht mit voller Sendeleistung senden (ursprünglich wegen gemeinsamen Wandlers; mit getrennter Versorgung zu prüfen).
- Kein Entnahme-Signal vom Adapter; Comet erkennt Entnahme selbst.
