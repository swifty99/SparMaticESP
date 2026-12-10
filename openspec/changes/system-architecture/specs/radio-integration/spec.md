# Spec Delta

## Purpose
Beschreibt die Funkanbindung des Thermostats an Home Assistant über Thread, inklusive Entities, Updates und Diagnose.

## ADDED Requirements

### Requirement: Thread als Sleepy End Device
Der ESP SHALL sich über Thread als schlafendes Endgerät anbinden und MUST zwischen Austauschen schlafen, ohne das Netz neu beitreten zu müssen.

#### Scenario: Normalbetrieb
- **WHEN** keine Änderung ansteht
- **THEN** wacht der ESP nur im konfigurierten Poll-Intervall kurz auf

### Requirement: Home-Assistant-Entities
Das Gerät SHALL in HA als Climate-Entity (Ist, Soll, Modus) erscheinen, plus Sensoren für Ventilstellung, Batteriespannung, Funkqualität und AVR-Firmwareversion sowie einen Eingang für externe Raumtemperatur.

#### Scenario: Sollwert aus HA
- **WHEN** der Nutzer in HA den Sollwert ändert
- **THEN** übernimmt das Gerät ihn spätestens nach einem Poll-Intervall und bestätigt ihn

### Requirement: OTA für ESP und AVR
Firmware für ESP und AVR SHALL über Thread aktualisierbar sein; ein fehlgeschlagenes ESP-Update MUST auf die vorherige Version zurückfallen.

#### Scenario: ESP-Update bricht ab
- **WHEN** das ESP-Update unterbrochen wird
- **THEN** startet der ESP mit der alten Firmware und bleibt erreichbar

### Requirement: Diagnose über Funk
Logs und Statuswerte von ESP und AVR SHALL über Funk abrufbar sein, ohne das Gerät zu öffnen; ein Wartungsmodus MUST den Schlaf zeitweise aussetzen.

#### Scenario: Fehlersuche
- **WHEN** der Wartungsmodus in HA aktiviert wird
- **THEN** bleibt der ESP erreichbar und streamt Logs, bis der Modus endet

### Requirement: Sendeleistung während Motorfahrt
Während der Ventilmotor läuft, SHALL der ESP nicht mit maximaler Sendeleistung senden. Der AVR MUST Beginn und Ende jeder Motorfahrt über den Link melden, bevor bzw. nachdem der Motor läuft.

#### Scenario: Funk während Ventilfahrt
- **WHEN** der AVR eine Motorfahrt ankündigt
- **THEN** sendet der ESP bis zur Ende-Meldung nur mit reduzierter Leistung oder gar nicht
