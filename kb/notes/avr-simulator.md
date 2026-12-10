# simavr und ATmega169P — Abdeckung und Lücken

Quelle: simavr `simavr/cores/sim_mega169.c`, `sim/avr_timer.c`, `sim/sim_core.c` @ 13d4ed3 (v1.8-41, 2026-11-19), https://github.com/buserror/simavr

| Funktion | Stand in simavr | Folge für uns |
| --- | --- | --- |
| Ports A–G, PCINT | PE0–7 = PCINT0–7 (PCMSK0), PB0–7 = PCINT8–15 (PCMSK1), INT0 an PD1 | Tasten/Drehgeber/Link-Wake direkt nutzbar |
| Timer0/1/2, ADC (inkl. Bandgap-Kanal 30), USART0, SPI, EEPROM, Watchdog, Analogkomparator | vorhanden | — |
| Timer2 asynchron (AS2) | Takt nur virtuell: `AVR_IOCTL_TIMER_SET_VIRTCLK('2')` mit 32768 Hz setzen, sonst steht Timer2 | Simulator setzt den virtuellen Takt beim Start |
| ASSR-Busy-Bits (TCN2UB …) | nicht modelliert, lesen 0 | Warte-Schleifen laufen sofort durch (harmlos) |
| SLEEP | ein Modus für alle: springt zum nächsten Timer-Ereignis; Timer0/1 laufen im Power-Save weiter | Uhr/Wake stimmen; Fehler „Timer0/1 im Schlaf aktiv" bleibt unsichtbar. dl8dtl lässt Timer0 mit /1, OCR0A = 3 laufen → SLEEP springt nur 4 Zyklen, Simulation ≈ 18× Echtzeit statt viel schneller |
| LCD-Controller (LCDCRA–LCDDR18, LCD_vect) | fehlt, Register sind nur Speicher | eigenes Modell: Schreibzugriffe mitschneiden, Start-of-Frame-Interrupt selbst erzeugen |
| Kern-Registrierung | Fehler: `sim_core_config.h` setzt `CONFIG_MEGA169`, `sim_core_decl.h` fragt `CONFIG_MEGA169P` → `avr_make_mcu_by_name("atmega169p")` scheitert | `sparsim` holt den Kern direkt über das Symbol `mega169p` |
| Externe Pegel an Eingängen | interner Pullup überschreibt einen extern gesetzten Pegel bei jedem PORT-Schreibzugriff | Pins per `AVR_IOCTL_IOPORT_SET_EXTERNAL` als extern getrieben melden (`inputs_pin`) |
| USI | fehlt | Comet nutzt ihn nicht (Link ist Soft-UART) |

Werkzeug: Homebrew-Formel `osx-cross/avr/simavr` hängt an avr-gcc@9 → simavr aus Quelle gegen avr-gcc@15 bauen (`firmware/avr/sim/fetch.sh`).

## Nachweis (2026-12-10)
`firmware/avr/sim/fw/blink`: Timer2-Overflow aus 32,768 kHz/128/256 toggelt PE6 exakt im Sekundentakt (1,000061 s, 2,000061 s …); 5,5 s Simulationszeit in 0,27 s. `avr-gdb` an `sparsim -g 1234`: Breakpoint `__vector_5` (TIMER2_OVF) hält, `seconds`, PC, SP lesbar.

## Link-Leitungsmodell (`src/esplink.c`, 2026-12-10)
Elektrik aus `adapter-hw-schnittstelle.md`, alles vorläufig bis zur Oszi-Messung.
- AVR-Eingangsschwellen bei VCC = VBAT, garantierte Werte: VCC 1,8–2,4 V V_IL 0,2·VCC / V_IH 0,7·VCC; 2,4–5,5 V 0,3·VCC / 0,6·VCC. Quelle: ATmega169P-Datenblatt 8018O–AVR–10/09, Kap. 28.2 DC Characteristics, S. 329, https://ww1.microchip.com/downloads/en/DeviceDoc/doc8018.pdf. RESET-Mindestpuls t_RST 2,5 µs (Tab. 28-4, VCC 3 V).
- Modell rechnet mit den garantierten Grenzen (Worst Case); der echte Kipppunkt liegt meist dazwischen → Simulator eher pessimistisch.
- Gemessen im Modell (47 k, ESP-High-Zeitpunkt nach Freigabe PB1): VBAT 3,0 V 20/50/100 pF → 1,75/4,13/8,25 µs (Formel 1,64/4,10/8,19, Auflösung 1 Zyklus bei 8 MHz). VBAT 2,0 V → ESP sieht nur `x`, nie High; UART-Echo 9600 Bd dann nicht dekodierbar (Nullbits kommen an).
- Nicht modelliert: interner AVR-Pull-up auf PB1/PB2 (DDR 0, PORT 1), Start-up-Zeit nach RESET, Leckströme; PB3 als AVR-Eingang hält den letzten Pegel.
- RESET ohne `avr_reset()`: der setzt Zyklenzähler und alle Cycle-Timer zurück. Eigener Reset setzt Register/Peripherie zurück und hält die CPU im Schlafzustand.
- `run` endet im Schlaf erst am nächsten Timer-Ereignis (bis 15,6 ms über dem Ziel bei laufendem LCD-Takt); darum ESP-Aktionen mit Zeitstempel planen.

## dl8dtl `C/` im Simulator (2026-12-10)
Baut mit avr-gcc 15 (13 KB, eine `-Warray-bounds`-Warnung in `Clear_Screen`). Ablauf wie am Gerät: Startton über die Motorbrücke (Timer0-ISR, PE6/PE7 im Wechsel), Auffahren bis Endlage (Timeout über LCD-Frames), „INST/OK“, nach OK Adaption: Zufahren, Leerlaufstrom bei 20 Impulsen, Ventilkontakt über Stromanstieg (+10 ADC-Counts), Endlage zu, Normalanzeige Temperatur/Uhr. Bei Raumtemperatur unter Soll öffnet der Regler.
- OK-Druck in den ersten ~0,3 s nach „INST“ wird verworfen (Firmware-Verhalten).
- MaxAdaptWay = 400 Impulse ohne Kontakt → Abbruch; Modell: Ventil zu bei 380 (Notiz `sparmatic-hardware.md`).
