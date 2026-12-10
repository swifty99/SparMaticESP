## ADDED Requirements

### Requirement: Normalanzeige
Im Betrieb SHALL das LCD die Ist-Temperatur oder den Sollwert, die Ventilstellung als Balken sowie Symbole für Funkverbindung, Batterie schwach, Fenster offen und Fehler zeigen. Wochenprogramme und Zeitprogramme gibt es nicht.

#### Scenario: Gerät läuft
- **WHEN** die Adaption abgeschlossen ist
- **THEN** zeigt das LCD die Temperatur mit Gradzeichen und den Ventilbalken

### Requirement: Sollwert am Gerät
Ein Dreh am Drehrad SHALL den Sollwert in konfigurierbaren Schritten innerhalb der konfigurierten Grenzen ändern und ihn während der Eingabe anzeigen. Die Änderung MUST sofort wirken und beim nächsten Link-Austausch gemeldet werden (letzte Eingabe gewinnt).

#### Scenario: Sollwert hochdrehen
- **WHEN** der Nutzer das Drehrad um zwei Rasten nach rechts dreht
- **THEN** steigt der Sollwert um zwei Schritte, das LCD zeigt ihn, und nach der Anzeigezeit erscheint wieder die Normalanzeige

### Requirement: Tasten lokal
Die Tasten SHALL lokal eine feste, minimale Bedeutung haben: OK bestätigt bzw. schaltet die Anzeige Ist/Soll, MENU öffnet ein kurzes Menü (Adaption neu, Inbetriebnahme, Info), TIME zeigt die Uhrzeit. Eine Taste ohne Bedeutung MUST ignoriert werden.

#### Scenario: Uhrzeit anzeigen
- **WHEN** der Nutzer TIME drückt
- **THEN** zeigt das LCD die Uhrzeit und kehrt nach der Anzeigezeit zurück

### Requirement: Überschreiben durch ESP/HA
Der ESP SHALL Text, Symbole und Balken des LCD für eine Dauer überschreiben und jede Taste sowie das Drehrad umleiten können, sodass das Ereignis nur gemeldet und nicht lokal ausgewertet wird. Nach Ablauf der Dauer oder bei Link-Ausfall MUST die lokale UI zurückkehren.

#### Scenario: HA zeigt Text
- **WHEN** der ESP einen Anzeigetext mit Dauer sendet
- **THEN** zeigt das LCD diesen Text für die Dauer und danach wieder die Normalanzeige

#### Scenario: Taste umgeleitet
- **WHEN** MENU umgeleitet ist und der Nutzer MENU drückt
- **THEN** öffnet sich kein lokales Menü, und das Tastenereignis geht an den ESP

### Requirement: Tastensperre
Die Firmware SHALL eine per Link setzbare Tastensperre bieten, die Tasten und Drehrad lokal wirkungslos macht und das im LCD anzeigt.

#### Scenario: Gesperrt
- **WHEN** die Sperre aktiv ist und der Nutzer dreht
- **THEN** bleibt der Sollwert unverändert
