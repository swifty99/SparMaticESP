# Adapter-Hardware — Schnittstelle für die Firmware

Quelle: Elektronik-Entwicklung (extern), Stand 2026-12-10 (Versorgung geändert: Comet an VBAT, ESP eigener Wandler). Signale und Spannungen fest, GPIO-Nummern folgen.

| Signal | Richtung | ESP-Seite | Firmware-Folge |
| --- | --- | --- | --- |
| VBAT 2×AA (2,0–3,2 V) | — | Comet: AVR, LCD, Motor unverändert | AVR-Bandgap misst Batterie wie im Original |
| 3,3 V (Wandler aus VBAT) | — | nur ESP | — |
| Batteriespannung | → ESP | schaltbarer Teiler, ADC (GPIO1–5) | Teiler nur zur Messung einschalten |
| PB1 SCK | ↔ | LP-GPIO (8–14) | Wecken; ISP-Takt — ESP nur Open Drain, Pull-up an VBAT |
| PB2 MOSI | ESP → AVR | GPIO, Open Drain | Link-TX (UART-TX Open Drain); ISP-MOSI |
| PB3 MISO | AVR → ESP | LP-GPIO (8–14) | Link-RX + Wake; ISP-MISO; High < VBAT ≈ 2,5 V nicht garantiert |
| RESET | ESP → AVR | Open Drain, nur low | nie high treiben |
| Sensorstecker | — | 3,3 V, GND, 2 GPIO | I²C über GPIO-Matrix |
| ESP-Flash | — | Testpads USB D−/D+ (GPIO26/27), BOOT (GPIO9), EN | — |

Auflagen an die Firmware:
- Wake-Quellen auf LP-GPIO → Light Sleep mit abgeschalteter Peripherie (Datenblatt ~25 µA) nutzbar; so vorsehen.
- Während Motorfahrt nicht mit voller Sendeleistung senden (ursprünglich wegen gemeinsamen Wandlers; mit getrennter Versorgung zu prüfen).
- Kein Entnahme-Signal vom Adapter; Comet erkennt Entnahme selbst.
