# Spec Delta

## Purpose
Definiert die elektrische und logische Verbindung zwischen AVR und ESP32-H2 über die ISP-Leitungen, inklusive Wecken und Buszugriff.

## ADDED Requirements

### Requirement: Leitungen
Die Verbindung SHALL ausschließlich die ISP-Signale PB1 (SCK), PB2 (MOSI), PB3 (MISO), RESET und GND/VCC nutzen. Dieselben Leitungen MUST sowohl für Programmierung als auch für den Datenaustausch im Betrieb dienen.

#### Scenario: Nachrüstung ohne weitere Lötstellen am Comet
- **WHEN** der Adapter angeschlossen wird
- **THEN** genügen Mini-USB-/ISP-Kontakte plus ein RESET-Kontakt

### Requirement: Gegenseitiges Wecken
Der AVR SHALL den schlafenden ESP wecken können, und der ESP SHALL den schlafenden AVR wecken können, jeweils ohne Datenverlust der ersten Nachricht. Der ESP MUST dabei im Light Sleep mit abgeschalteter Peripherie bleiben können (Wake ausschließlich über LP-GPIO).

#### Scenario: AVR meldet Bedieneingabe
- **WHEN** der Nutzer am Gerät den Sollwert ändert, während der ESP schläft
- **THEN** wird der ESP geweckt und die Änderung kommt vollständig an

### Requirement: Nachrichten mit Integrität und Version
Jede Nachricht SHALL eine Prüfsumme tragen; fehlerhafte Nachrichten MUST verworfen und vom Sender wiederholt werden. Beide Seiten SHALL beim Verbindungsaufbau Protokollversion und AVR-Firmwareversion austauschen.

#### Scenario: Gestörte Übertragung
- **WHEN** eine Nachricht mit falscher Prüfsumme ankommt
- **THEN** wird sie verworfen und nach Timeout erneut gesendet

### Requirement: Buszugriff ohne Kollision
Solange der ESP RESET aktiv hält, SHALL der AVR keine Leitung treiben. Der ESP MUST Leitungen zum AVR (PB1, PB2, RESET) ausschließlich low ziehen oder freigeben (Open Drain), nie aktiv high treiben, weil der AVR an VBAT liegt. Im Betrieb MUST jede Leitung genau einen Treiber haben; ein stromloser ESP MUST den AVR weder im Reset halten noch über die Leitungen versorgen.

#### Scenario: ESP stromlos
- **WHEN** der ESP keine Versorgung hat
- **THEN** läuft der AVR normal weiter und der Ruhestrom steigt nicht

### Requirement: Mindestinhalt des Austauschs
Der Austausch SHALL mindestens Ist-Temperatur, Sollwert, Modus, Ventilstellung, Batteriezustand, Fehlerstatus und Firmwareversion vom AVR sowie Sollwert, Modus, optionale externe Temperatur, Ventilvorgabe und Uhrzeit vom ESP umfassen.

#### Scenario: Zeitsynchronisation
- **WHEN** der ESP eine gültige Uhrzeit aus HA hat
- **THEN** übernimmt der AVR sie für seine Zeitprogramme
