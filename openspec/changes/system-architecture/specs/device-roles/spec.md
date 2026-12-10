# Spec Delta

## Purpose
Legt fest, welche Komponente (AVR, ESP32-H2, Home Assistant) welche Aufgabe im Thermostat übernimmt und wie sich das Gerät ohne Funk verhält.

## ADDED Requirements

### Requirement: AVR besitzt Aktorik und Anzeige
Der AVR SHALL alleinig Motor, Lichtschranke, Motorstrommessung, LCD, Tasten, Drehgeber und NTC bedienen. Der ESP MUST diese Peripherie nie direkt ansteuern.

#### Scenario: Ventilfahrt angefordert
- **WHEN** HA eine neue Solltemperatur setzt
- **THEN** übermittelt der ESP nur den Sollwert, und der AVR entscheidet und fährt das Ventil

### Requirement: Lokale Regelung als Grundfunktion
Der AVR SHALL immer einen eigenen Regelkreis auf Basis eines Sollwerts betreiben. Das Gerät MUST ohne ESP, ohne Funk und ohne HA als bedienbarer Thermostat funktionieren.

#### Scenario: Funkausfall
- **WHEN** der ESP länger als das Link-Timeout nicht antwortet
- **THEN** regelt der AVR mit dem zuletzt gültigen Sollwert weiter und zeigt den Funkausfall im LCD an

### Requirement: Betriebsmodi
Das System SHALL die Modi `autonom` (lokaler Sollwert, Bedienung am Gerät), `sollwert` (Sollwert von HA, lokale Regelung) und `ventil` (Ventilstellung von HA vorgegeben) unterstützen. Modus `ventil` MUST ein Timeout haben, nach dem der AVR in `sollwert` zurückfällt.

#### Scenario: Ventilmodus läuft ab
- **WHEN** im Modus `ventil` innerhalb des Timeouts keine neue Vorgabe kommt
- **THEN** wechselt der AVR in `sollwert` mit dem letzten Sollwert

### Requirement: Externe Raumtemperatur
Das System SHALL optional eine Raumtemperatur von HA als Ist-Wert für die Regelung annehmen. Ist der externe Wert älter als sein Gültigkeitsfenster, MUST der AVR auf den eigenen NTC zurückfallen.

#### Scenario: Externer Sensor fällt aus
- **WHEN** der externe Ist-Wert veraltet
- **THEN** regelt der AVR mit dem NTC-Wert

### Requirement: Bedienung am Gerät bleibt gleichrangig
Eine Eingabe am Gerät (Tasten/Drehgeber) SHALL sofort wirken und an HA gemeldet werden; die jeweils letzte Eingabe gewinnt, egal ob vom Gerät oder von HA.

#### Scenario: Drehgeber während HA-Steuerung
- **WHEN** der Nutzer im Modus `sollwert` am Drehgeber dreht
- **THEN** gilt der neue Sollwert sofort und erscheint beim nächsten Austausch in HA
