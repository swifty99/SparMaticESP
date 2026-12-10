# Adapter-Hardware — Schnittstelle für die Firmware

Quelle: Elektronik-Entwicklung (extern), Pinplan ESP32-H2-MINI-1 Stand 2026-12-10 (G3). Comet an VBAT, ESP an eigenem 3,3-V-Wandler, kein Pegelwandler.

| Signal | Richtung | ESP-Pin | Firmware-Folge |
| --- | --- | --- | --- |
| VBAT 2×AA (2,0–3,2 V) | — | Comet: AVR, LCD, Motor unverändert | AVR-Bandgap misst Batterie wie im Original |
| 3,3 V (Wandler aus VBAT) | — | nur ESP | — |
| Batteriespannung | → ESP | GPIO1 (ADC1_CH0, ATTEN3), direkt über 47 k + 100 nF | kein Teiler, kein Enable-GPIO |
| PB3 MISO | AVR → ESP | GPIO10 (LP) | Link-RX + Wecken; ISP-MISO |
| PB1 SCK | ↔ | GPIO11 (LP), nur Open Drain | Wecken; ISP-SCK |
| PB2 MOSI | ESP → AVR | GPIO0, nur Open Drain | Link-TX (UART-TX im Open-Drain-Modus); ISP-MOSI |
| RESET | ESP → AVR | GPIO22 push-pull auf Gate eines N-MOSFET | GPIO22 high = AVR im Reset |
| Sensor Qwiic (JST SH: 1 GND, 2 3V3, 3 SDA, 4 SCL) | — | SDA GPIO2 (auch ADC), SCL GPIO12 (LP, weckt) | I²C |
| Testpads | — | USB D−/D+ GPIO26/27, BOOT GPIO9, EN, 3V3, GND, ROM-UART U0TXD/U0RXD GPIO24/23 | — |
| Sonstiges | — | GPIO8 10 k Pull-up (Strapping); frei: GPIO3, 4, 5, 13, 14, 25 | — |

Elektrik des Links:
- Pull-ups 47 k an VBAT auf PB1 und PB2.
- Unter VBAT ≈ 2,48 V ist ein AVR-High für den ESP nicht garantiert.

Auflagen an die Firmware:
- GPIO0, 10, 11: nie internen Pull-up einschalten (sonst liegt der AVR-Pin unter VBAT ≈ 2,3 V über VCC + 0,5 V).
- GPIO0 und GPIO11 nie push-pull high treiben.
- EFUSE_STRAP_JTAG_SEL_ENABLE nicht brennen.
- ISP-Takt höchstens 25 kHz (RC der 47-k-Pull-ups).
- Wake-Quellen auf LP-GPIO → Light Sleep mit abgeschalteter Peripherie (Datenblatt ~25 µA) nutzbar; so vorsehen.
- Während Motorfahrt nicht mit voller Sendeleistung senden (ursprünglich wegen gemeinsamen Wandlers; mit getrennter Versorgung zu prüfen).
- Kein Entnahme-Signal vom Adapter; Comet erkennt Entnahme selbst.
