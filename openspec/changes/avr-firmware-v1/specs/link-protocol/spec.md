## ADDED Requirements

### Requirement: Physik nach D2 und B-014
Der Link SHALL PB2 als Empfang (ESP → AVR) und PB3 als Senden (AVR → ESP) nutzen und PB1 als Weckleitung in beide Richtungen. Der AVR MUST PB1 ausschließlich als Open Drain betreiben (B-014) und PB2 nie treiben. Solange RESET aktiv ist, treibt der AVR keine Leitung.

#### Scenario: Kein Treiberkonflikt
- **WHEN** beliebiger Link-Verkehr über alle Szenarien läuft
- **THEN** meldet sparsim keinen Fault auf PB1 oder PB2

### Requirement: ESP ist Master
Der ESP SHALL jeden Austausch beginnen; der AVR antwortet nur. Hat der AVR etwas zu melden, MUST er den ESP über PB1 wecken und auf eine Abfrage warten.

#### Scenario: AVR meldet Drehrad-Eingabe
- **WHEN** der Nutzer den Sollwert ändert, während der ESP schläft
- **THEN** zieht der AVR PB1 low, der ESP fragt ab, und die Antwort enthält den neuen Sollwert

### Requirement: Wecken ohne Verlust
Der ESP SHALL den schlafenden AVR mit einer Weck-Präambel wecken; die darauf folgende Nachricht MUST vollständig ankommen.

#### Scenario: Abfrage im Schlaf
- **WHEN** der AVR schläft und der ESP Präambel plus Abfrage sendet
- **THEN** antwortet der AVR innerhalb des Antwort-Timeouts korrekt

### Requirement: Integrität, Wiederholung, Version
Jede Nachricht SHALL eine CRC8 und eine Sequenznummer tragen. Fehlerhafte Nachrichten MUST still verworfen werden; eine wiederholte Sequenznummer MUST die letzte Antwort erneut liefern, ohne den Befehl erneut anzuwenden. Die erste Abfrage nach einem Start liefert Protokoll- und Firmwareversion.

#### Scenario: Gestörte Nachricht
- **WHEN** der ESP eine Nachricht mit falscher CRC sendet
- **THEN** antwortet der AVR nicht, und die Wiederholung mit korrekter CRC wird beantwortet

#### Scenario: Doppelte Sequenz
- **WHEN** der ESP einen Sollwert-Befehl mit derselben Sequenznummer zweimal sendet
- **THEN** wird er einmal angewendet und beide Male bestätigt

### Requirement: Inhalt
Der AVR SHALL auf Abfrage Ist-Temperatur, Sollwert, Modus, Ventilstellung, Batteriespannung, Fehlerstatus, Ereignisse (Tasten, Drehrad) und Firmwareversion liefern. Der ESP SHALL Sollwert, Modus, externen Ist-Wert, Ventilvorgabe, Uhrzeit, Anzeige-Überschreibungen, Tastenumleitung, Tastensperre, Rückfallparameter, Lernsteuerung und Konfigurationswerte setzen können (Spec `avr-esp-link`, Mindestinhalt).

#### Scenario: Sollwert von HA
- **WHEN** der ESP einen neuen Sollwert sendet
- **THEN** bestätigt der AVR, zeigt ihn an und regelt darauf

### Requirement: Niedrige Batteriespannung
Bei VBAT unterhalb der ESP-Eingangsschwelle SHALL der AVR ohne Link weiterregeln; ausbleibende Abfragen MUST keinen Fehler im Regler auslösen (`kb/notes/adapter-hw-schnittstelle.md`).

#### Scenario: VBAT 2,2 V
- **WHEN** VBAT so tief ist, dass der ESP AVR-High nicht erkennt
- **THEN** regelt der AVR weiter und zeigt den Funkausfall an
