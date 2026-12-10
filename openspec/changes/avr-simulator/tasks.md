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
- [ ] 4.3 CI-Workflow (GitHub Actions) für Host-Tests + Szenarien

## 5. ESP-Link
- [x] 5.1 Leitungsmodell PB1–PB3/RESET (`src/esplink.c`) + ESP-Fake-Basis `runner/espfake.py` (Pegel, Bitfolgen, UART 8N1); Test-Firmware `fw/linkecho`
- [ ] 5.2 ESP-Fake spricht das Link-Protokoll (Wake, Nachrichten) — folgt aus `avr-esp-protocol`
