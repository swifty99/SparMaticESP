## ADDED Requirements

### Requirement: Montageposition und Adaption
Nach dem Einlegen der Batterien SHALL die Firmware das Ventil ganz auffahren und „INST“ anzeigen. Nach Bestätigung mit OK MUST sie das Ventil zufahren, den Ventilkontakt über den Motorstrom erkennen, die Endlage „zu“ bestimmen und den Hub in Lichtschranken-Impulsen speichern. Quelle Hardwareverhalten: `kb/notes/avr-simulator.md` (dl8dtl-Ablauf).

#### Scenario: Erstinbetriebnahme
- **WHEN** die Firmware startet und der Nutzer nach „INST“ OK drückt
- **THEN** fährt das Ventil auf, dann zu bis zum Ventilkontakt, und das Gerät wechselt in die Normalanzeige

#### Scenario: Kein Ventil montiert
- **WHEN** innerhalb des konfigurierten Maximalwegs kein Ventilkontakt erkannt wird
- **THEN** bricht die Adaption ab und das LCD zeigt einen Adaptionsfehler

### Requirement: Positionsführung
Die Firmware SHALL die Ventilstellung in Impulsen relativ zur gelernten Endlage „zu“ führen und Stellvorgaben als Zielposition anfahren. Ein Stellwert MUST in Impulsen und als Anteil des Hubs nach außen meldbar sein.

#### Scenario: Stellvorgabe
- **WHEN** der Regler eine neue Zielposition vorgibt
- **THEN** fährt der Motor in die passende Richtung und stoppt an der Zielposition innerhalb der konfigurierten Toleranz

### Requirement: Blockade und Fehler
Bleiben die Lichtschranken-Impulse während einer Fahrt aus oder steigt der Strom außerhalb der erwarteten Endlage über die Blockadeschwelle, SHALL der Motor sofort stoppen. Der Fehler MUST im LCD und über den Link gemeldet werden.

#### Scenario: Motor blockiert
- **WHEN** der Motor während einer Fahrt keine Impulse mehr liefert
- **THEN** stoppt er innerhalb des konfigurierten Timeouts und ein Fehlerstatus ist gesetzt

### Requirement: Nachadaption
Die Firmware SHALL die Endlage „zu“ in einem konfigurierbaren Intervall und nach jedem Blockadefehler neu anfahren, um Impulsverluste zu korrigieren. Das Intervall MUST abschaltbar sein.

#### Scenario: Zählfehler wird korrigiert
- **WHEN** die gezählte Position durch verlorene Impulse von der wahren Position abweicht und eine Nachadaption fällig ist
- **THEN** stimmt die Position danach wieder mit der Endlage überein

### Requirement: Ventilschutz
Die Firmware SHALL das Ventil in einem konfigurierbaren Intervall einmal ganz bewegen, falls es so lange nicht gefahren ist (Festsitzen verhindern). Die Funktion MUST abschaltbar sein.

#### Scenario: Lange Stillstandszeit
- **WHEN** das Ventil länger als das Schutzintervall nicht gefahren ist
- **THEN** fährt es einmal auf und zurück in die vorherige Stellung
