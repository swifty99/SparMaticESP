# sparsim — Sparmatic-Comet-Simulator

Unverändertes ATmega169P-Image in simavr plus Modelle der Comet-Peripherie. GPL-3.0 (simavr).

```sh
./fetch.sh        # simavr + dl8dtl nach ext/ (fester Commit)
make              # build/sparsim, build/fw/{comet,blink}.elf
make test         # alle Szenarien (uv run pytest)
uv run python -m runner.scenario scenarios/comet-adaption.yaml   # Szenario mit Log
./build/sparsim -f 8000000 -g 1234 build/fw/comet.elf             # GDB: avr-gdb, target remote :1234
```

## Modelle (`src/`)
| Datei | Pins | Inhalt |
| --- | --- | --- |
| `motor.c` | PE6 zu, PE7 auf, PE2 LED, PE1/PE3 Lichtschranke | Position in Lichtschranken-Impulsen, Endlagen blockieren, Strom steigt ab Ventilkontakt |
| `analog.c` | ADC0–3 | NTC (B-Gleichung) am Teiler PF3/R1, Motorstrom über Shunt, AVCC = VBAT |
| `inputs.c` | PB4 MENU, PB5 TIME, PB6 OK, PB7/PB0 Drehgeber, PE0 Batterie | extern getriebene Pins |
| `esplink.c` | PB1, PB2, PB3, RESET | Link-Leitungen und ESP-Seite: PB1/PB2 Wired-AND mit Pull-up und RC-Anstieg, PB3 push-pull, Schwellen ESP (3,3 V) und AVR (VBAT), RESET-Halten; `fault` bei B-014 und Treiberkonflikt |
| `lcd.c` | LCDDR0–19, LCD_vect | Rohbild bei Änderung, Start-of-Frame-Interrupt |

Parameter in `struct model` (`sparsim.c`), per `-s key=wert` oder `set key wert`. Mit „vorläufig“ markierte Werte sind geschätzt, Messung am Comet steht aus.

## Protokoll (`sparsim -i`)
Befehle: `run <s>`, `set <key> <wert>`, `press <menu|time|ok> [s]`, `enc <rasten>`, `pin P<port><bit> <0|1>`, `esp …`, `lcd`, `pos`, `peek <addr> [n]`, `stats`, `quit`. Jeder Befehl endet mit `ok <t>`.
Ereignisse: `<t> motor <open|close|stop> pos=<n>`, `<t> lcd <40 hex>`, `<t> key …`, `<t> pin Pxn=v` (mit `trace_pins=1`), `<t> fault link …`, `<t> cpu done|crashed`.

ESP-Seite (`[t]` = absolute Simulationszeit, ohne = jetzt; zyklengenau geplant, also vor dem `run` senden):
`esp pull|release PB1|PB2 [t]`, `esp bits PB1|PB2 <bitdauer_s> <01…> [t]` (0 = low ziehen, 1 = freigeben, ≤ 255 Zeichen je Zeile), `esp reset 0|1 [t]` (1 = AVR im Reset), `esp state`.
Ereignisse: `<t> esp PB1|PB3=0|1|x` (vom ESP gesehen, x = zwischen V_IL und V_IH), `<t> esp reset 0|1`. Parameter: `vbat` (= `vcc`), `link_c_pf` (50), `link_pullup_ohm` (47000), `esp_vih` (2.475), `esp_vil` (0.825).
Python: `runner/espfake.py` (`pull_low`, `release`, `send_bits`, `send_uart`, `edges`, `decode_uart`); Test-Firmware `fw/linkecho` spiegelt PB2 auf PB3 und PB1.

## Szenarien (`scenarios/*.yaml`)
Format im Kopf von `runner/scenario.py`. LCD-Text wird aus `data/lcd-comet.json` dekodiert (erzeugt von `tools/extract_lcd.py` aus dl8dtl). „5“ und „S“ sind auf dem 14-Segment-Display gleich, der Dekoder liefert „5“.
