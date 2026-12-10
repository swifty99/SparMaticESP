## ADDED Requirements

### Requirement: Link-Ausfall erkennen
Bleibt jede gültige Abfrage des ESP länger als das konfigurierte Ausfall-Timeout aus, SHALL die Firmware den Link als ausgefallen werten und das Funksymbol entsprechend anzeigen.

#### Scenario: ESP schweigt
- **WHEN** nach einer gültigen Abfrage länger als das Timeout keine weitere kommt
- **THEN** zeigt das LCD den Funkausfall

### Requirement: Rückfallebene
Bei Link-Ausfall SHALL die Firmware die in HA eingestellte Rückfallart anwenden: `halten` (letzten Sollwert weiter regeln), `sollwert` (fester Rückfall-Sollwert) oder `minimum` (Mindesttemperatur). Rückfallart und Werte MUST per Link gesetzt, persistent gespeichert und in der Konfigurationsdatei vorbelegt sein. Ein Ventil- oder Anzeige-Override MUST beim Ausfall enden.

#### Scenario: Rückfall auf Mindesttemperatur
- **WHEN** HA die Rückfallart `minimum` eingestellt hat und der Link ausfällt
- **THEN** regelt die Firmware auf die Mindesttemperatur, und die lokale Bedienung ist wieder voll aktiv

#### Scenario: Link kommt zurück
- **WHEN** nach einem Ausfall wieder eine gültige Abfrage eintrifft
- **THEN** verschwindet die Ausfallanzeige und Vorgaben vom ESP gelten wieder
