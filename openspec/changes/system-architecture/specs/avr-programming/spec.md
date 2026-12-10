# Spec Delta

## Purpose
Beschreibt, wie der ESP32-H2 den AVR per ISP identifiziert, ausliest, programmiert und verifiziert, sodass AVR-Firmware per Funk aktualisierbar ist.

## ADDED Requirements

### Requirement: Identifikation vor jedem Schreibzugriff
Der ESP SHALL vor jedem Lösch- oder Schreibzugriff die Signatur lesen und MUST abbrechen, wenn sie nicht zum erwarteten Controller (ATmega169P/PA/PV) passt.

#### Scenario: Falscher Controller
- **WHEN** die gelesene Signatur nicht passt
- **THEN** wird nichts gelöscht und ein Fehler an HA gemeldet

### Requirement: Erstkontakt mit unbekanntem Takt
Der ESP SHALL den ISP-Takt so niedrig beginnen, dass ein AVR mit Werks-Fuses sicher erreicht wird, und erst nach Lesen der Fuses beschleunigen.

#### Scenario: Werksneues Gerät
- **WHEN** ein Comet mit Originalfirmware angeschlossen wird
- **THEN** gelingt Programming-Enable und das Auslesen von Signatur, Fuses und Lock-Bits

### Requirement: Flashen mit Verifikation
Der ESP SHALL Flash und Fuses schreiben und anschließend vollständig zurücklesen; ein Unterschied MUST als Fehler gemeldet und der Vorgang wiederholbar sein.

#### Scenario: Verifikation schlägt fehl
- **WHEN** der zurückgelesene Inhalt abweicht
- **THEN** meldet der ESP den Fehler und hält den AVR im Reset, bis ein neuer Versuch gelingt

### Requirement: Firmware-Update aus HA
Die AVR-Firmware SHALL über die Funkverbindung auf den ESP gelangen und von dort geflasht werden; der Vorgang MUST in HA ausgelöst werden und Fortschritt sowie Ergebnis melden.

#### Scenario: Update angestoßen
- **WHEN** der Nutzer in HA das AVR-Update startet
- **THEN** flasht der ESP, verifiziert, startet den AVR und meldet die neue Versionsnummer

### Requirement: Wiederherstellbarkeit
Solange der ESP läuft, SHALL ein AVR mit fehlerhafter oder leerer Firmware immer neu programmierbar sein. Fuses, die ISP abschalten (SPIEN aus, RSTDISBL), MUST nie geschrieben werden.

#### Scenario: Abgebrochenes Update
- **WHEN** die Versorgung während des Flashens ausfällt
- **THEN** kann das Update nach Wiederkehr vollständig wiederholt werden
