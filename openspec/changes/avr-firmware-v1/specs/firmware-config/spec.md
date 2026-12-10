## ADDED Requirements

### Requirement: Eine Konfigurationsdatei
Alle Parameter der Firmware (Zeiten, Schwellen, Grenzen, Schritte, Pinzuordnung, Schalter zum Abschalten von Funktionen) SHALL in genau einer Konfigurationsdatei stehen; der Quellcode MUST keine Parameterwerte enthalten. Werte ohne Messung oder Festlegung MUST als vorläufig markiert sein.

#### Scenario: Parameter ändern
- **WHEN** ein Parameter in der Konfigurationsdatei geändert und neu gebaut wird
- **THEN** ändert sich das Verhalten ohne Codeänderung

#### Scenario: Prüfung im Build
- **WHEN** im Quellcode ein Parameterwert als Literal steht
- **THEN** schlägt die Prüfung im Build fehl

### Requirement: Laufzeitwerte und Persistenz
Ausgewählte Parameter SHALL per Link zur Laufzeit änderbar sein und zusammen mit Lernwerten im EEPROM mit Prüfsumme gespeichert werden. Bei ungültiger Prüfsumme oder anderer Layout-Version MUST die Firmware die Werte aus der Konfigurationsdatei verwenden. EEPROM-Schreibzugriffe MUST nur bei Änderung und höchstens im konfigurierten Mindestabstand erfolgen.

#### Scenario: Neue Firmware mit anderem Layout
- **WHEN** die EEPROM-Layout-Version nicht passt
- **THEN** startet die Firmware mit den Werten aus der Konfigurationsdatei

#### Scenario: Werkseinstellung
- **WHEN** der ESP „Werkseinstellung“ sendet
- **THEN** gelten wieder die Werte aus der Konfigurationsdatei und die Lernwerte sind gelöscht
