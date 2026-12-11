## 1. Grundgerüst
- [x] 1.1 avr-gcc/avr-libc und simavr (brew/Quelle) installieren, Versionen in `kb/notes/pruefstand.md`
- [x] 1.2 simavr-Kern ATmega169 prüfen: LCD, Timer2-async 32 kHz, Sleep-Modi, PCINT → Lücken in `kb/notes/avr-simulator.md`
- [x] 1.3 Minimal-Firmware (Blink PE6, Timer2-Uhr) läuft im Simulator, GDB hält an

## 2. Peripheriemodelle
- [x] 2.1 Motor + Lichtschranke + Motorstrom (PE6/PE7, PE1/PE2/PE3, PF2)
- [x] 2.2 NTC (PF1), Versorgung (PF3), Bandgap/VBAT
- [x] 2.3 Tasten (PB4–PB6), Drehgeber (PB7/PB0)
- [x] 2.4 LCD-Mitschnitt LCDDR → Segmente → Textausgabe

## 3. Erste echte Firmware
- [x] 3.1 dl8dtl `C/` (Comet) bauen und im Simulator starten → Display, Menü, Motorfahrt plausibel

## 4. Szenarien und CI
- [x] 4.1 Szenarioformat + Runner (beschleunigte Zeit), Daten getrennt in `firmware/avr/sim/scenarios/`
- [x] 4.2 Host-Unit-Test-Gerüst `firmware/avr/test/`
- [x] 4.3 CI-Workflow (GitHub Actions) für Host-Tests + Szenarien

## 5. ESP-Link
- [x] 5.1 Leitungsmodell PB1–PB3/RESET (`src/esplink.c`) + ESP-Fake-Basis `runner/espfake.py` (Pegel, Bitfolgen, UART 8N1); Test-Firmware `fw/linkecho`
- [ ] 5.2 ESP-Fake spricht das Link-Protokoll (Wake, Nachrichten) — folgt aus `avr-esp-protocol`

## 6. Schlafmodi und Echtzeit
- [x] 6.1 Schlafmodi nach SMCR: Timer0/1 (und Timer2/ADC je Modus) stehen im Schlaf, ohne simavr-Patch; Test-Firmware `fw/psave`
- [x] 6.2 Tempo dl8dtl vorher/nachher messen → `kb/notes/avr-simulator.md`
- [x] 6.3 Echtzeitmodus: `realtime <faktor>|max|off`, `pause`, `resume`, Befehle während des Laufs (stdin poll); README
- [x] 6.4 Tests: Power-Save/Idle, Echtzeit und Pause (pytest)

## 7. Browser-UI
- [x] 7.1 Bridge `sim/ui/` (aiohttp, nur localhost): sparsim im Echtzeitmodus, Firmware-Wahl mit f_cpu, WebSocket Ereignisse ↔ Befehle, Neustart
- [x] 7.2 Statische Seite (Vanilla JS/SVG): LCD-Segmente aus `data/lcd-comet.json`, Tasten/Drehrad/Tastatur, Ventil, Regler, Zeitsteuerung, Log, Fault-Anzeige
- [x] 7.3 pytest für die Bridge (Befehl → Antwort, LCD-Ereignis), manuelle Prüfung im Browser; README-Abschnitt „UI“
