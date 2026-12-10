## ADDED Requirements

### Requirement: Raumtemperatur messen
Die Firmware SHALL die Temperatur über den NTC in einem konfigurierbaren Intervall messen, filtern und mit einem Versatz korrigieren. Ein gültiger externer Ist-Wert vom ESP MUST den NTC-Wert als Regelgröße ersetzen, bis er älter als sein Gültigkeitsfenster ist.

#### Scenario: Temperaturanzeige
- **WHEN** die NTC-Temperatur sich ändert
- **THEN** zeigt das LCD nach höchstens einem Messintervall den neuen Wert

#### Scenario: Externer Wert veraltet
- **WHEN** der ESP einen externen Ist-Wert liefert und danach länger als das Gültigkeitsfenster keinen mehr
- **THEN** regelt die Firmware wieder mit dem NTC-Wert

### Requirement: Regelung Stufe 1
Die Firmware SHALL das Ventil ereignisgesteuert regeln: Sie fährt nur, wenn die Abweichung vom Sollwert außerhalb eines Totbands liegt und sich nicht schon von selbst abbaut. Nach jeder Fahrt MUST eine Sperrzeit gelten. Das Totband oberhalb des Sollwerts MAY breiter sein als unterhalb. Quelle: `kb/notes/ventilregelung-lernend.md`.

#### Scenario: Raum zu kalt
- **WHEN** die Raumtemperatur unter Sollwert minus Totband fällt
- **THEN** öffnet das Ventil weiter, und bis zum Ablauf der Sperrzeit folgt keine weitere Fahrt

#### Scenario: Abweichung baut sich ab
- **WHEN** die Temperatur außerhalb des Totbands liegt, sich aber bereits auf den Sollwert zubewegt
- **THEN** fährt das Ventil nicht

#### Scenario: Ruhiger Raum
- **WHEN** die Temperatur über einen langen Zeitraum innerhalb des Totbands bleibt
- **THEN** fährt das Ventil in dieser Zeit nicht

### Requirement: Lernende Regelung Stufe 2
Die Firmware SHALL den Öffnungspunkt des Ventils, die Haltestellung je Betriebsbereich, die Totzeit des Raums und den NTC-Versatz lernen, persistent speichern und als Vorsteuerung nutzen. Das Lernen MUST abschaltbar sein; ohne Lernwerte gilt Stufe 1. Gelernte Werte MUST über den Link lesbar und rücksetzbar sein.

#### Scenario: Gelernte Haltestellung
- **WHEN** die Firmware eine Haltestellung für den aktuellen Bereich gelernt hat und der Sollwert erreicht wird
- **THEN** fährt das Ventil direkt in die Nähe der Haltestellung, und bis zum Einschwingen sind weniger Fahrten nötig als ohne Lernwert

#### Scenario: Lernen abgeschaltet
- **WHEN** das Lernen in der Konfiguration oder per Link abgeschaltet ist
- **THEN** verhält sich der Regler wie Stufe 1 und schreibt keine Lernwerte

### Requirement: Fenster offen
Fällt die Temperatur innerhalb einer konfigurierbaren Zeit um mehr als eine konfigurierbare Schwelle, SHALL die Firmware das Ventil schließen und die Fenstersperre anzeigen. Nach der konfigurierten Sperrzeit oder bei steigender Temperatur MUST die Regelung wieder aufgenommen werden. Die Funktion MUST abschaltbar sein; der ESP MAY „Fenster offen“ auch direkt melden.

#### Scenario: Fenster wird geöffnet
- **WHEN** die Temperatur schnell um mehr als die Schwelle fällt
- **THEN** schließt das Ventil und das LCD zeigt das Fenstersymbol

### Requirement: Frostschutz
Unabhängig von Modus und Vorgaben SHALL die Firmware das Ventil öffnen, wenn die Temperatur unter die konfigurierte Frostschutztemperatur fällt.

#### Scenario: Ventilmodus mit Frost
- **WHEN** HA das Ventil auf zu vorgibt und die Temperatur unter die Frostschutztemperatur fällt
- **THEN** öffnet die Firmware das Ventil

### Requirement: Betriebsmodi
Die Firmware SHALL die Modi `autonom`, `sollwert` und `ventil` aus Spec `device-roles` umsetzen. Im Modus `ventil` MUST nach dem konfigurierten Timeout ohne neue Vorgabe `sollwert` gelten.

#### Scenario: Ventilvorgabe läuft ab
- **WHEN** im Modus `ventil` die Vorgabe länger als das Timeout nicht erneuert wird
- **THEN** wechselt die Firmware in `sollwert` mit dem letzten Sollwert
