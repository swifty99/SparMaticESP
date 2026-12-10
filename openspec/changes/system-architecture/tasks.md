# Tasks

## 1. Comet am Prüfstand (Lesen, nichts schreiben)

- [ ] 1.1 Comet öffnen, Platine beidseitig fotografieren, Controller-Aufdruck und Platinenlabel notieren → `kb/notes/comet-messung.md` mit Fotos unter `kb/img/`
- [ ] 1.2 ISP-Pinout der Mini-USB-Buchse, RESET-Pad und Lichtschranke (PE1/PE3) durchmessen → Tabelle in `kb/notes/comet-messung.md`, Abgleich mit `avr-firmware-kandidaten.md`
- [ ] 1.3 Signatur, Fuses, Lock-Bits mit AVR Dragon (`avrdude -c dragon_isp`, ≤ 4 kHz) lesen → Ausgabe in `kb/notes/comet-messung.md`; Signatur = `1E 94 05` bestätigt D3
- [ ] 1.4 Ruhestrom und Motorstrom (Leerlauf/blockiert) im Originalzustand bei 3,0 V und 3,3 V messen → Werte in `kb/notes/comet-messung.md`, Risiko „Motor an 3,3 V“ bewertet

## 2. Spike Funk und Schlaf (H2-Devkit)

- [ ] 2.1 (Stand 2026-12-10: API über Thread vom Mac läuft; HA-Einbindung offen) Minimal-ESPHome-Config (≥ 2026.11) mit `openthread` MTD + `power_management` unter `firmware/esphome/spikes/` → Gerät erscheint in HA über Thread
- [x] 2.2 ~~Entfällt (Jan 2026-12-10): µA am Devkit nicht aussagekräftig, gemessen wird am fertigen Adapter.~~ Mittleren Strom bei Poll 60 s und 180 s mit µA-Messgerät über 1 h messen → Werte + Hochrechnung in `kb/notes/esp32-funk-und-schlaf.md` (Abschnitt Messung)
- [ ] 2.3 OTA und Log-Abruf über Thread mit Wartungsmodus (Poll 0) testen → erfolgreiches OTA dokumentiert

## 3. Spike Link-Wecken

- [ ] 3.1 H2 aus Light Sleep per UART-RX bzw. GPIO wecken, Präambel-Handshake mit zweitem MCU/USB-UART bei 9600 Bd → kein Zeichenverlust über 1000 Nachrichten, Ergebnis in `kb/notes/`

## 4. Abschluss Architektur

- [ ] 4.1 Ergebnisse aus 1–3 gegen design.md prüfen; bei Abweichung D-Entscheidung anpassen und im `LEDGER.md` begründen → `openspec validate system-architecture` grün
- [ ] 4.2 Folge-Changes anlegen: `esp-avr-isp`, `avr-firmware-base`, `avr-esp-protocol`, `esphome-climate` → `openspec list` zeigt sie

## Workflow follow-up

- Nach 4.1: `/opsx:archive system-architecture` überführt die Specs nach `openspec/specs/`.
