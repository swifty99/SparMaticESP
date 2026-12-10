## ADDED Requirements

### Requirement: Echtes Firmware-Image simulieren
Der Simulator SHALL ein unverändertes AVR-Firmware-Image (`.elf`) für ATmega169P ausführen und die Comet-Peripherie modellieren (Motor mit Lichtschranke und Strommessung, NTC, Tasten, Drehgeber, LCD, Batterie).

#### Scenario: Firmware startet
- **WHEN** ein für den Comet gebautes Image geladen wird
- **THEN** läuft es bis in die Hauptschleife und das LCD-Modell zeigt die Ausgabe der Firmware

### Requirement: Szenario-Tests
Der Simulator SHALL Szenarien aus Dateien abspielen (Zeitachse mit Eingaben und Erwartungen) und das Ergebnis als bestanden/nicht bestanden mit Log melden, lokal und in CI.

#### Scenario: Ventil fährt bei Kälte auf
- **WHEN** das Szenario die Raumtemperatur unter den Sollwert senkt
- **THEN** treibt die Firmware den Motor Richtung offen und das Szenario prüft Richtung und Endlage

### Requirement: Link zum ESP simulieren
Der Simulator SHALL die Leitungen PB1–PB3 an einen ESP-Fake anbinden, sodass das AVR↔ESP-Protokoll inklusive Wecken ohne Hardware getestet werden kann.

#### Scenario: Sollwert über Link
- **WHEN** der ESP-Fake einen neuen Sollwert sendet
- **THEN** übernimmt die Firmware ihn und bestätigt über den Link

### Requirement: Leitungsmodell des Links
Der Simulator SHALL PB1, PB2, PB3 und RESET elektrisch modellieren: PB1/PB2 Open Drain von beiden Seiten (Wired-AND) mit Pull-up an VBAT und Leitungskapazität, ansteigende Flanke als RC-Verlauf; jede Seite sieht einen Pegelwechsel erst beim Erreichen ihrer Eingangsschwelle (ESP gegen 3,3 V, AVR gegen VBAT). PB3 treibt der AVR push-pull, RESET zieht der ESP low. Pull-up, Kapazität, VBAT und ESP-Schwellen MUST per Parameter einstellbar sein (Rechenwerte vorläufig bis zur Messung am Prototyp). Ein AVR, der PB1 push-pull high treibt (B-014) oder PB1/PB2 high treibt, während der ESP low zieht, MUST als `fault` gemeldet werden.

#### Scenario: Batterie zu schwach für den Link
- **WHEN** VBAT unter der ESP-Schwelle V_IH liegt und der AVR PB3 high setzt
- **THEN** meldet der Simulator für den ESP keinen High-Pegel, sondern einen undefinierten

#### Scenario: Flankenverzögerung
- **WHEN** der ESP PB1 freigibt
- **THEN** sieht er High erst nach t = −R·C·ln(1 − V_IH/VBAT)

### Requirement: Schlafmodi
Der Simulator SHALL beim SLEEP die Taktdomänen anhalten, die der ATmega169P im per SMCR gewählten Modus stoppt: in allen Modi außer Idle stehen Timer0, Timer1 und ADC (ADC läuft in ADC Noise Reduction); Timer2 läuft nur asynchron (AS2) in Power-save und ADC Noise Reduction.

#### Scenario: Timer0 im Power-save
- **WHEN** eine Firmware Timer0 laufen lässt und im Power-save schläft
- **THEN** zählt Timer0 während des Schlafs nicht, Timer2 weckt weiter im Takt

#### Scenario: Timer0 im Idle
- **WHEN** dieselbe Firmware im Idle schläft
- **THEN** zählt Timer0 weiter

### Requirement: Echtzeitmodus
Der Simulator SHALL die Simulationszeit wahlweise an die Wanduhr koppeln (Faktor > 0 frei wählbar oder „so schnell wie möglich“), pausieren und fortsetzen können und Befehle auch während des Laufs annehmen; Ereignisse werden weiter zeilenweise ausgegeben.

#### Scenario: Zeitraffer
- **WHEN** Echtzeit mit Faktor f läuft
- **THEN** schreitet die Simulationszeit um f × Wanduhrzeit fort

#### Scenario: Pause
- **WHEN** der Lauf pausiert ist
- **THEN** steht die Simulationszeit, bis er fortgesetzt wird; Befehle werden weiter beantwortet

### Requirement: Browser-UI
Der Simulator SHALL eine lokale Browser-Oberfläche bieten, die eine wählbare Firmware im Echtzeitmodus laufen lässt: LCD als Segmentgrafik aus dem Rohbild, Tasten MENU/TIME/OK (kurz und lang), Drehrad, Ventilstellung mit Laufrichtung und Endlagen, Regler für Raumtemperatur, VBAT und Link-Kapazität, Zeitsteuerung (Pause, Zeitfaktor, Simulationszeit), filterbares Ereignis-Log mit auffälliger Fault-Anzeige und Neustart der Firmware. Die Bridge MUST nur an localhost binden.

#### Scenario: LCD im Browser
- **WHEN** die Firmware das LCD beschreibt
- **THEN** zeigt der Browser dieselben Segmente, Symbole, Wochentage und Balken, nicht gesetzte Segmente blass

#### Scenario: Bedienung
- **WHEN** im Browser eine Taste geklickt oder das Drehrad gedreht wird
- **THEN** erhält sparsim `press <taste> [s]` bzw. `enc ±n` und die LCD-Antwort der Firmware erscheint im Browser

#### Scenario: Fault
- **WHEN** sparsim ein `fault`-Ereignis meldet
- **THEN** zeigt der Browser es auffällig an, bis es quittiert wird

#### Scenario: Neustart
- **WHEN** im Browser Neustart mit gewählter Firmware ausgelöst wird
- **THEN** startet die Bridge sparsim mit dieser Firmware und ihrem f_cpu neu, die Simulationszeit beginnt bei 0

### Requirement: Debuggen
Der Simulator SHALL einen GDB-Zugang zum simulierten AVR bieten.

#### Scenario: Breakpoint
- **WHEN** GDB sich verbindet und einen Breakpoint in der Firmware setzt
- **THEN** hält die Simulation dort an und Register sind lesbar

### Requirement: Host-Unit-Tests
Reine Logik der Firmware (Regelung, Protokoll, Menü) SHALL ohne AVR auf dem Host kompilier- und testbar sein.

#### Scenario: Logik-Test
- **WHEN** die Host-Tests laufen
- **THEN** werden Regelung und Protokoll ohne Simulator geprüft
