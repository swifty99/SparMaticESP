# Spec Delta

## Purpose
Legt die Energieversorgung aus 2×AA, die Überwachung von Batteriespannung und Batterieentnahme sowie das Energiebudget für mindestens eine Heizperiode fest.

## ADDED Requirements

### Requirement: Versorgung aus 2×AA
Das Gerät SHALL ausschließlich aus zwei AA-Zellen versorgt werden und MUST über den gesamten nutzbaren Zellbereich (bis ca. 2,2 V Summenspannung) voll funktionsfähig bleiben, einschließlich Funk und Motorfahrt.

#### Scenario: Fast leere Batterien
- **WHEN** die Zellspannung auf 2,2 V gefallen ist
- **THEN** funken ESP und fährt der Motor weiterhin zuverlässig

### Requirement: Batteriespannung messbar
Das System SHALL die ungeregelte Batteriespannung messen und an HA melden. Vor Erreichen der Abschaltgrenze MUST das Ventil in eine definierte Sicherheitsstellung fahren.

#### Scenario: Batterie leer
- **WHEN** die Batteriespannung die Abschaltgrenze erreicht
- **THEN** fährt der AVR die Sicherheitsstellung an, meldet das und geht in den tiefsten Schlaf

### Requirement: Batterieentnahme erkennen
Das System SHALL eine Batterieentnahme erkennen und dem AVR genug Energie lassen, um Zeit und Ventilposition im EEPROM zu sichern.

#### Scenario: Batteriewechsel
- **WHEN** die Batterien entnommen werden
- **THEN** sind Uhrzeit und Ventilposition nach dem Einsetzen noch bekannt

### Requirement: Energiebudget
Der mittlere Gesamtstrom (AVR, ESP, Wandler, Motor, LCD) SHALL so niedrig sein, dass Alkali-AA-Zellen mindestens eine Heizperiode (7 Monate) halten. Jede Stromsenke MUST einzeln abschaltbar oder messbar sein.

#### Scenario: Langzeitmessung
- **WHEN** das Gerät 24 h im typischen Betrieb gemessen wird
- **THEN** ergibt die Hochrechnung ≥ 7 Monate Laufzeit
