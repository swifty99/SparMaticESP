## ADDED Requirements

### Requirement: Echtes Firmware-Image simulieren
Der Simulator SHALL ein unverändertes AVR-Firmware-Image (`.elf`) für ATmega169P ausführen und die Comet-Peripherie modellieren (Motor mit Lichtschranke und Strommessung, NTC, Tasten, Drehgeber, LCD, Batterie).

#### Scenario: Firmware startet
- **WHEN** ein für den Comet gebautes Image geladen wird
- **THEN** läuft es bis in die Hauptschleife und das LCD-Modell zeigt die Ausgabe der Firmware

### Requirement: Szenario-Tests
Der Simulator SHALL Szenarien aus Dateien abspielen (Zeitachse mit Eingaben und Erwartungen) und das Ergebnis als bestanden/nicht bestanden mit Log melden, lokal und in CI.

#### Scenario: Ventil fährt bei Kälte auf
- **WHEN** das Szenario die Raumtemperatur unter den Sollwert senkt
- **THEN** treibt die Firmware den Motor Richtung offen und das Szenario prüft Richtung und Endlage

### Requirement: Link zum ESP simulieren
Der Simulator SHALL die Leitungen PB1–PB3 an einen ESP-Fake anbinden, sodass das AVR↔ESP-Protokoll inklusive Wecken ohne Hardware getestet werden kann.

#### Scenario: Sollwert über Link
- **WHEN** der ESP-Fake einen neuen Sollwert sendet
- **THEN** übernimmt die Firmware ihn und bestätigt über den Link

### Requirement: Debuggen
Der Simulator SHALL einen GDB-Zugang zum simulierten AVR bieten.

#### Scenario: Breakpoint
- **WHEN** GDB sich verbindet und einen Breakpoint in der Firmware setzt
- **THEN** hält die Simulation dort an und Register sind lesbar

### Requirement: Host-Unit-Tests
Reine Logik der Firmware (Regelung, Protokoll, Menü) SHALL ohne AVR auf dem Host kompilier- und testbar sein.

#### Scenario: Logik-Test
- **WHEN** die Host-Tests laufen
- **THEN** werden Regelung und Protokoll ohne Simulator geprüft
