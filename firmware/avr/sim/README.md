# sparsim — Sparmatic-Comet-Simulator

Unverändertes ATmega169P-Image in simavr plus Modelle der Comet-Peripherie. GPL-3.0 (simavr).

```sh
./fetch.sh        # simavr + dl8dtl nach ext/ (fester Commit)
make              # build/sparsim, build/fw/{comet,blink}.elf
make test         # alle Szenarien außer slow (uv run pytest), danach Abdeckungsliste
make test-slow    # Szenarien mit slow: true (Stunden Simulationszeit)
make coverage     # je Spec-Scenario das YAML (tools/coverage.py)
uv run python -m runner.scenario scenarios/comet-adaption.yaml   # Szenario mit Log
./build/sparsim -f 8000000 -g 1234 build/fw/comet.elf             # GDB: avr-gdb, target remote :1234
```

## Modelle (`src/`)
| Datei | Pins | Inhalt |
| --- | --- | --- |
| `motor.c` | PE6 zu, PE7 auf, PE2 LED, PE1/PE3 Lichtschranke | Position in Lichtschranken-Impulsen, Endlagen blockieren, Strom steigt ab Ventilkontakt; `jam=1` blockiert das Getriebe |
| `analog.c` | ADC0–3 | NTC (B-Gleichung) am Teiler PF3/R1, Motorstrom über Shunt, AVCC = VBAT |
| `inputs.c` | PB4 MENU, PB5 TIME, PB6 OK, PB7/PB0 Drehgeber, PE0 Batterie, PB1 | extern getriebene Pins; Regel B-014: PB1 push-pull high → `fault` |
| `lcd.c` | LCDDR0–19, LCD_vect | Rohbild bei Änderung, Start-of-Frame-Interrupt |

Parameter in `struct model` (`sparsim.c`), per `-s key=wert` oder `set key wert`. Mit „vorläufig“ markierte Werte sind geschätzt, Messung am Comet steht aus.

## Protokoll (`sparsim -i`)
Befehle: `run <s>`, `set <key> <wert>`, `press <menu|time|ok> [s]`, `enc <rasten>`, `pin P<port><bit> <0|1>`, `lcd`, `pos`, `peek <addr> [n]`, `stats`, `quit`. Jeder Befehl endet mit `ok <t>`.
Ereignisse: `<t> motor <open|close|stop> pos=<n>`, `<t> pos <n> max=<n> contact=<n>`, `<t> lcd <40 hex>`, `<t> key …`, `<t> pin Pxn=v` (mit `trace_pins=1`), `<t> cpu done|crashed`.

## Szenarien (`scenarios/**/*.yaml`)
Format im Kopf von `runner/scenario.py`. `scenarios/v1/<capability>/` hat je Spec-Scenario aus `openspec/changes/avr-firmware-v1` ein YAML (`req`, `scenario`); jedes läuft je Firmware aus `firmware: [comet, app]`, erwartete Fehlschläge stehen in `xfail` mit Grund. Fehlt `build/fw/<name>.elf` oder ein Schritt ist noch nicht unterstützt (`esp`, `restart`, `build`, `eeprom`, `room`), meldet pytest skip. Takt und tolerierte Faults je Firmware: `data/firmwares.yaml`. Zeitfenster in Szenarien sind Testgrenzen, keine Spezifikationswerte. LCD-Text wird aus `data/lcd-comet.json` dekodiert (erzeugt von `tools/extract_lcd.py` aus dl8dtl). „5“ und „S“ sind auf dem 14-Segment-Display gleich, der Dekoder liefert „5“.
