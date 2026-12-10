# Adapter-Hardware — Schnittstelle für die Firmware

Quelle: Elektronik-Entwicklung (extern), Stand 2026-12-10. Signale und Spannungen fest, GPIO-Nummern folgen.

| Signal | Richtung | ESP-Seite | Firmware-Folge |
| --- | --- | --- | --- |
| 3,3-V-Schiene (Buck-Boost aus 2×AA) | — | ESP, AVR, LCD, Motor | AVR-Bandgap misst Schiene, nicht Batterie |
| Batteriespannung | → ESP | schaltbarer Teiler, ADC (GPIO1–5) | Teiler nur zur Messung einschalten |
| PB1 SCK | ↔ | LP-GPIO (8–14) | Wecken; ISP-Takt |
| PB2 MOSI | ESP → AVR | GPIO | Link-TX; ISP-MOSI |
| PB3 MISO | AVR → ESP | LP-GPIO (8–14) | Link-RX + Wake; ISP-MISO |
| RESET | ESP → AVR | Open Drain, nur low | nie high treiben |
| Batterie vorhanden / Entnahme | → Comet (PE0) und ESP | LP-GPIO (8–14) | Wake; AVR sichert EEPROM |
| Sensorstecker | — | 3,3 V, GND, 2 GPIO | I²C über GPIO-Matrix |
| ESP-Flash | — | Testpads USB D−/D+ (GPIO26/27), BOOT (GPIO9), EN | — |

Auflagen an die Firmware:
- Wake-Quellen auf LP-GPIO → Light Sleep mit abgeschalteter Peripherie (Datenblatt ~25 µA) nutzbar; so vorsehen.
- Während Motorfahrt nicht mit voller Sendeleistung senden (Spitzenstrom Motor-Blockade + TX 20 dBm + leere Batterie liegt knapp über dem Wandlerlimit).
