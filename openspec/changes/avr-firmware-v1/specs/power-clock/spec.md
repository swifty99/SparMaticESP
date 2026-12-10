## ADDED Requirements

### Requirement: Schlaf
Zwischen Ereignissen SHALL der AVR im Power-Save schlafen. Nur Timer2 (32,768 kHz), LCD und Weckquellen (Tasten, Drehrad, Link, Batterieentnahme) bleiben aktiv; Timer0/1 und ADC MUST im Schlaf stehen.

#### Scenario: Ruhe
- **WHEN** keine Eingabe, keine Motorfahrt und kein Link-Verkehr anstehen
- **THEN** verbringt der AVR die Zeit überwiegend im Power-Save, und der Simulator meldet keine laufenden Timer0/1 im Schlaf

### Requirement: Uhr
Die Firmware SHALL eine Uhrzeit aus Timer2 führen, die per Link gestellt werden kann. Ohne gestellte Uhr MUST die Uhr als ungültig gelten und ist für die Regelung nicht nötig.

#### Scenario: Zeit setzen
- **WHEN** der ESP eine Uhrzeit sendet
- **THEN** zeigt TIME diese Uhrzeit plus die seitdem vergangene Zeit

### Requirement: Batterie
Die Firmware SHALL die Batteriespannung über die Bandgap-Referenz messen und melden. Unter der Warnschwelle MUST das Batteriesymbol erscheinen; unter der Abschaltschwelle MUST das Ventil in die konfigurierte Sicherheitsstellung fahren und danach nicht mehr bewegt werden.

#### Scenario: Batterie schwach
- **WHEN** VBAT unter die Warnschwelle sinkt
- **THEN** zeigt das LCD das Batteriesymbol und der Link meldet Batterie schwach

### Requirement: Batterieentnahme
Bei erkannter Batterieentnahme SHALL die Firmware den Motor stoppen, Verbraucher abschalten und die Lernwerte sichern, solange der Pufferkondensator reicht (`kb/notes/sparmatic-hardware.md`).

#### Scenario: Batterien raus
- **WHEN** der Batterieentnahme-Pin anspricht
- **THEN** stoppt der Motor sofort und die Lernwerte stehen nach dem Neustart unverändert zur Verfügung
