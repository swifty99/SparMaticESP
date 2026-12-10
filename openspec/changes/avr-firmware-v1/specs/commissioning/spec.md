## ADDED Requirements

### Requirement: Inbetriebnahme-Modus
Die Firmware SHALL einen Inbetriebnahme-Modus haben, erreichbar über das lokale Menü und per Link. Er MUST jedes Hardware-Element einzeln prüfbar machen: jedes LCD-Segment, alle Segmente gleichzeitig, jede Taste, Drehrad in beide Richtungen, Motor auf/zu mit Impulszählung und Strom, Lichtschranke, NTC, Batteriespannung, Batterieentnahme-Pin und die Link-Leitungen.

#### Scenario: Segmenttest
- **WHEN** der Segmenttest läuft
- **THEN** ist zu jedem Zeitpunkt genau ein bekanntes Segment an, alle Segmente kommen in fester Reihenfolge an die Reihe, und die Segmentnummer ist per Link abfragbar (später Kamera-Prüfung)

#### Scenario: Tastentest
- **WHEN** der Nutzer im Tastentest eine Taste drückt
- **THEN** zeigt das LCD den Namen der Taste und meldet sie per Link

#### Scenario: Motortest
- **WHEN** der Motortest auf und zu fährt
- **THEN** meldet die Firmware Impulse und Strommesswerte je Richtung

### Requirement: Ergebnis und Verlassen
Jeder Prüfschritt SHALL ein Ergebnis (ok/fehler/übersprungen) liefern, abrufbar per Link. Der Modus MUST durch Taste oder Link verlassen werden und führt danach in den normalen Start.

#### Scenario: Prüflauf per Link
- **WHEN** der ESP den Inbetriebnahme-Modus startet und alle Schritte abfragt
- **THEN** erhält er für jeden Schritt ein Ergebnis
