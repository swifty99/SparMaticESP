## Context
ATmega169P, Comet-Pinbelegung laut `kb/notes/sparmatic-hardware.md`. simavr (github.com/buserror/simavr, GPL-3.0) hat `sim_mega169.c` mit Timer0–2, ADC, PCINT; kein LCD-Controller. Firmware-Basis ist noch offen (`avr-firmware-base`); der Simulator muss mit jeder lauffähigen Firmware funktionieren.

## Goals / Non-Goals
- Ziel: echte Firmware unverändert simulieren; Peripherie so genau, dass Regelung, Motor-Endlagen, Batterie-/Link-Logik und LCD-Ausgabe prüfbar sind.
- Ziel: GDB am simulierten AVR (simavr gdb-Stub).
- Kein Ziel: zyklengenaue Analogtechnik, Stromverbrauch, Funk.

## Decisions
### S1 Zwei Ebenen
Host-Unit-Tests für reine Logik (schnell, Fehlerort klar) + simavr für das echte Image (Register, Interrupts, Timing). Verworfen: nur Host-Build (Registerfehler unsichtbar), nur simavr (langsamer Fehlerort), QEMU-AVR (kein ATmega169), Wokwi (kein ATmega169, Cloud).

### S2 Peripheriemodelle in C gegen libsimavr
- Motor: PE6/PE7 → Position; Lichtschranke (PE2 LED, PE1/PE3 Ausgang) liefert Impulse; Motorstrom an PF2/ADC2 steigt an Endlagen/Blockade.
- NTC an PF1 aus Raumtemperatur-Modell; Versorgung an PF3; Bandgap für VBAT.
- Tasten PB4–PB6, Drehgeber PB7/PB0 per Szenario.
- LCD: Schreibzugriffe auf LCDDR0–19 mitschneiden → Segmente → Text/ASCII-Bild.
- Timer2 asynchron mit 32,768 kHz (Uhr, Schlafen) — Unterstützung in simavr prüfen, sonst ergänzen.
- UART-Link: Soft-UART auf PB2/PB3 als Bitstrom ↔ ESP-Fake (Python oder C), PB1 als Wake.

### S4 Link-Leitungsmodell
Je Netz Treiberzustand (ESP low, AVR DDR/PORT) → Leitungszustand (low, RC-Anstieg ab t0, high); Schwellendurchgänge t = −RC·ln(1 − V_th/VBAT) als Cycle-Timer, ESP-Pegel dreiwertig (0/1/x). Schwellen: garantierte Datenblattgrenzen (Worst Case). Verworfen: Spannung pro Zyklus rechnen (langsam), typische Schwelle 0,5·VDD (verdeckt das VBAT-Problem), `avr_reset()` für RESET (setzt Simulationszeit und Modell-Timer zurück).

### S3 Szenarien als Dateien
Daten getrennt von Code: Szenario (YAML/JSON) mit Zeitachse und Erwartungen; Runner beschleunigt Simulationszeit. Ergebnisse als Log + LCD-Verlauf.

### S4 Schlafmodi ohne simavr-Patch
simavr kennt nur einen Schlaf und lässt alle Timer laufen. sparsim hängt sich in `avr->sleep`: beim Einschlafen nimmt es die Cycle-Timer der laut SMCR gestoppten Module (Timer0/1/2, ADC) aus der Warteschlange, beim Aufwachen trägt es sie um die Schlafdauer verschoben wieder ein und verschiebt `tov_base` der Timer (TCNT zählt dort weiter, wo er stand). Nutzt nur öffentliche Header (`sim_cycle_timers.h`, `avr_timer.h`). Verworfen: Patch in `ext/simavr` (Fremdcode, fester Commit, Patch-Pflege bei jedem Update; nur nötig, falls die Strukturen sich ändern); CS-Bits beim Schlaf auf 0 schreiben (Prescaler-/TCNT-Rückschreiben fehleranfällig, 16-Bit-TEMP-Register).

### S5 Echtzeit im Zeilenprotokoll
Zwei Betriebsarten: Schritt (`run <s>` blockiert, wie bisher, für Szenarien) und Freilauf (`realtime <f>|max`): die Simulation läuft in Scheiben, dazwischen poll(stdin); jeder Befehl antwortet sofort mit `ok <t>`. Ein Stopp-Zeitgeber an der Zielzeit verhindert, dass ein langer SLEEP-Sprung über die Wanduhr hinausschießt. Verworfen: Thread pro stdin (simavr ist nicht threadsicher), simavrs `avr_callback_sleep_raw` (blockiert mit usleep, nimmt keine Befehle an).

### S6 Browser-UI über eine Python-Bridge
`sim/ui/` (aiohttp: statische Seite + WebSocket, nur 127.0.0.1) startet sparsim mit `-r 1`, leitet Zeilen gebündelt (50 ms, aufeinanderfolgende `lcd` zusammengefasst) an den Browser und Befehlszeilen zurück; Seite ohne Build-Kette (Vanilla JS/SVG), Segmentzuordnung aus `data/lcd-comet.json`. Lange Taste: Haltedauer (Wanduhr) wird beim Loslassen als `press <k> <s>` gesendet, damit die Haltedauer unabhängig vom Zeitfaktor ist. Stößelposition fragt die Bridge per `pos` ab, solange der Motor läuft. Verworfen: sparsim mit eigenem HTTP-Server (C, Protokoll bleibt zeilenbasiert), `websockets` + `http.server` (zwei Server), Framework mit Build-Schritt (unnötig), `pin PBx` bei Halten (Haltedauer skaliert mit dem Faktor).

## Risks / Trade-offs
- [Modell ≠ Comet] → Modellparameter aus Messungen am echten Gerät nachziehen (Task 1 `system-architecture`); bis dahin Werte aus der Literatur, als vorläufig markiert.
- [simavr-Lücken (LCD, Timer2-async, Sleep-Modi)] → fehlende Teile im eigenen Modell oder als Patch upstream.

## Open Questions
- Firmware-Basis zum ersten Test: dl8dtl `C/` (Comet, Public Domain) bauen und im Simulator starten?
- ESP-Fake in Python (schnell) oder echte ESPHome-Komponente im Host-Build?
