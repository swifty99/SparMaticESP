# Spec Delta

## Purpose
Legt die Energieversorgung aus 2×AA, die Überwachung von Batteriespannung und Batterieentnahme sowie die Anforderungen der Firmware an den Energieverbrauch fest.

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

### Requirement: Energieverbrauch der Firmware
Die Firmware von AVR und ESP SHALL den mittleren Strom minimieren (Schlafzustände, seltene Funk- und Motoraktivität). Jede von der Firmware gesteuerte Stromsenke MUST einzeln abschaltbar und ihr Anteil messbar sein. Ein Laufzeit-Zielwert wird nur von Jan festgelegt.

#### Scenario: Langzeitmessung
- **WHEN** das Gerät 24 h im typischen Betrieb gemessen wird
- **THEN** liegt eine Hochrechnung der Laufzeit mit Anteil je Stromsenke vor
