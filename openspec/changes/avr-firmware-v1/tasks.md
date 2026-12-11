Ein Modul gehört einem Agenten. Fertig heißt: Szenarien `scenarios/v1/<capability>/` gegen `app` grün, Host-Tests grün, `make lint` sauber. Am Comet bleibt es danach noch unverifiziert.

## 1. Gerüst (Koordinator)
- [x] 1.1 `firmware/avr/app/`: config.yaml, genconfig/genfont/lint_literals, Makefile → `sim/build/fw/app.elf`
- [x] 1.2 HAL (Takt, Pins, LCD, ADC, Timer2-Tick, PCINT-Hooks, Schlaf), Ereignisschleife, `state.h`, Modul-Stubs, `lcd.c`
- [x] 1.3 Runner: Szenarien je Firmware (`comet`/`app`), `req`-Feld, Abdeckungsliste
- [x] 1.4 Host-Test-Anbindung `firmware/avr/test/` an reine Logikdateien

## 2. Motor/Adaption — valve-drive
- [ ] 2.1 Fahren mit Flankenzählung (PCINT Lichtschranke), Stopp an Zielposition, Strommessung
- [ ] 2.2 Adaption: Auffahren, INST/OK, Zufahren, Leerlaufstrom, Ventilkontakt, Hub; Abbruch ohne Ventil
- [ ] 2.3 Blockadeerkennung (Flanken-Timeout, Strom), Fehlerstatus
- [ ] 2.4 Nachadaption, Ventilschutz (abschaltbar)

## 3. Regelung — temperature-control
- [ ] 3.1 NTC-Messung, Filter, Versatz; externer Ist-Wert mit Gültigkeitsfenster
- [ ] 3.2 Stufe 1: Zustandsautomat, Totband, Trend, Sperrzeiten (Host-Test der Logik)
- [ ] 3.3 Fenster offen, Frostschutz, Modi inkl. Ventil-Timeout
- [ ] 3.4 Stufe 2: Öffnungspunkt, Haltestellung je Bereich, Totzeit, NTC-Versatz; abschaltbar; über Link les-/rücksetzbar

## 4. LCD/UI — local-ui
- [ ] 4.1 Normalanzeige (Temperatur, Balken, Symbole), Tasten entprellen, Drehgeber
- [ ] 4.2 Sollwert am Drehrad, TIME, MENU (Adaption, Inbetriebnahme, Info)
- [ ] 4.3 Overrides vom ESP (Text, Symbole, Balken, Dauer), Tastenumleitung, Tastensperre

## 5. Uhr/Schlaf/Batterie/Persistenz — power-clock, firmware-config
- [ ] 5.1 Uhr aus Timer2, EV_SECOND, setzbar
- [ ] 5.2 Schlaf: Power-Save nur wenn kein Modul busy; Nachweis in sparsim (Timer0/1 stehen)
- [ ] 5.3 VBAT-Messung, Warn- und Abschaltschwelle, Batterieentnahme (Motor stopp, Sichern)
- [ ] 5.4 EEPROM: Laufzeitparameter + Lernwerte mit CRC und Layout-Version, Schreibschutz-Intervall, Werkseinstellung

## 6. Link + Rückfallebene — link-protocol, fallback-mode
- [ ] 6.1 Soft-UART 9600 8N1 (Timer0), RX per PCINT-Startbit, OSCCAL-Abgleich gegen Timer2
- [ ] 6.2 Wecken: Präambel ESP→AVR, PB1 Open Drain AVR→ESP (B-014)
- [ ] 6.3 Zeilenrahmen, CRC8, SEQ-Wiederholung, Typen H/P/S/X/T/D/K/F/C/L/M (design F6)
- [ ] 6.4 Ausfall-Timeout, Rückfallarten, Rückkehr
- [ ] 6.5 ESP-Fake-Protokollschicht in `sim/runner/espfake.py` für die Szenarien

## 7. Inbetriebnahme — commissioning
- [ ] 7.1 Segmenttest (je Segment einzeln, Nummer per Link), alle an
- [ ] 7.2 Tasten-, Drehgeber-, Motor-, Lichtschranken-, NTC-, VBAT-, Entnahme-, Link-Leitungstest
- [ ] 7.3 Ergebnisse per Link, Verlassen per Taste/Link

## 8. Integration
- [ ] 8.1 Alle v1-Szenarien gegen `app` grün, Größenbericht (Flash/RAM)
- [ ] 8.2 Bericht „im Simulator grün, unverifiziert“; Prüfplan für den echten Comet in `kb/notes/pruefstand.md`
