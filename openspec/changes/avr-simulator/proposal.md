## Why
AVR-Firmware soll ohne Comet auf dem Tisch entstehen und getestet werden: schneller, wiederholbar, in CI. Der Comet ist noch nicht da, und ein Gerät mit gesperrten Lock-Bits ist ein schlechter Debugger.

## What Changes
- Neuer Sparmatic-Simulator: das echte AVR-Image (`.elf`) läuft in simavr (ATmega169-Kern), umgeben von Modellen der Comet-Peripherie.
- Host-Build der reinen Logik (Regelung, Protokoll, Menü) für schnelle Unit-Tests.
- Szenario-Tests (Skript: Zeit, Temperatur, Tasten, Link-Nachrichten → erwartete Ventilfahrt, LCD, Link-Antworten), lokal und in CI.
- ESP-Seite als Fake am simulierten UART (PB2/PB3), damit das AVR↔ESP-Protokoll ohne Hardware testbar ist.

## Impact
- Neu: `firmware/avr/sim/` (Simulator, Modelle, Szenarien), `firmware/avr/test/` (Host-Tests), CI-Workflow.
- Lizenz: simavr ist GPL-3.0 → der Simulator wird GPL-3.0; die Firmware bleibt davon unberührt (getrenntes Programm). Firmware-Lizenz bleibt offen (LEDGER).
- Setzt die Pinbelegung aus `kb/notes/sparmatic-hardware.md` (Comet) voraus; Abweichungen klärt Task 1 von `system-architecture` am echten Gerät.
