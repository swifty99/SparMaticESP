# Spec Delta

## Purpose
Legt die Energieversorgung aus 2×AA, die Überwachung von Batteriespannung und Batterieentnahme sowie die Anforderungen der Firmware an den Energieverbrauch fest.

## ADDED Requirements

### Requirement: Versorgung aus 2×AA
Das Gerät SHALL ausschließlich aus zwei AA-Zellen versorgt werden; der Comet läuft direkt an VBAT, der ESP an einem eigenen 3,3-V-Wandler aus VBAT. Die Regelung am Gerät MUST über den gesamten nutzbaren Zellbereich funktionieren.

#### Scenario: Fast leere Batterien
- **WHEN** die Zellspannung auf 2,2 V gefallen ist
- **THEN** fährt der Motor weiterhin zuverlässig und der Nutzer wurde vorher vor dem Ende der Funkverbindung gewarnt

### Requirement: Batteriespannung messbar
Das System SHALL die Batteriespannung messen (AVR per Bandgap, ESP über Teiler) und an HA melden. Die Batteriewarnung MUST kommen, bevor VBAT die Grenze erreicht, unter der der Link zum ESP nicht mehr zuverlässig ist. Vor Erreichen der Abschaltgrenze MUST das Ventil in eine definierte Sicherheitsstellung fahren.

#### Scenario: Batterie leer
- **WHEN** die Batteriespannung die Abschaltgrenze erreicht
- **THEN** fährt der AVR die Sicherheitsstellung an, meldet das und geht in den tiefsten Schlaf

### Requirement: Batterieentnahme erkennen
Der AVR SHALL eine Batterieentnahme wie im Original selbst erkennen und Zeit und Ventilposition im EEPROM sichern.

#### Scenario: Batteriewechsel
- **WHEN** die Batterien entnommen werden
- **THEN** sind Uhrzeit und Ventilposition nach dem Einsetzen noch bekannt

### Requirement: Energieverbrauch der Firmware
Die Firmware von AVR und ESP SHALL den mittleren Strom minimieren (Schlafzustände, seltene Funk- und Motoraktivität). Jede von der Firmware gesteuerte Stromsenke MUST einzeln abschaltbar und ihr Anteil messbar sein. Ein Laufzeit-Zielwert wird nur von Jan festgelegt.

#### Scenario: Langzeitmessung
- **WHEN** das Gerät 24 h im typischen Betrieb gemessen wird
- **THEN** liegt eine Hochrechnung der Laufzeit mit Anteil je Stromsenke vor
