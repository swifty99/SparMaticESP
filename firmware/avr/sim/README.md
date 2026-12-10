# sparsim — Sparmatic-Comet-Simulator

Unverändertes ATmega169P-Image in simavr plus Modelle der Comet-Peripherie. GPL-3.0 (simavr).

```sh
./fetch.sh        # simavr + dl8dtl nach ext/ (fester Commit)
make              # build/sparsim, build/fw/{comet,blink,psave,linkecho}.elf, app
make test         # alle Szenarien außer slow (uv run pytest), danach Abdeckungsliste
make test-slow    # Szenarien mit slow: true (Stunden Simulationszeit)
make coverage     # je Spec-Scenario das YAML (tools/coverage.py)
uv run python -m runner.scenario scenarios/comet-adaption.yaml   # Szenario mit Log
./build/sparsim -f 8000000 -g 1234 build/fw/comet.elf             # GDB: avr-gdb, target remote :1234
./build/sparsim -f 8000000 -r 1 build/fw/comet.elf                # Echtzeit, Befehle von stdin
```

## Modelle (`src/`)
| Datei | Pins | Inhalt |
| --- | --- | --- |
| `motor.c` | PE6 zu, PE7 auf, PE2 LED, PE1/PE3 Lichtschranke | Position in Lichtschranken-Impulsen, Endlagen blockieren, Strom steigt ab Ventilkontakt; `jam=1` blockiert das Getriebe |
| `analog.c` | ADC0–3 | NTC (B-Gleichung) am Teiler PF3/R1, Motorstrom über Shunt, AVCC = VBAT |
| `inputs.c` | PB4 MENU, PB5 TIME, PB6 OK, PB7/PB0 Drehgeber, PE0 Batterie | extern getriebene Pins |
| `esplink.c` | PB1, PB2, PB3, RESET | Link-Leitungen und ESP-Seite: PB1/PB2 Wired-AND mit Pull-up und RC-Anstieg, PB3 push-pull, Schwellen ESP (3,3 V) und AVR (VBAT), RESET-Halten; `fault` bei B-014 und Treiberkonflikt |
| `lcd.c` | LCDDR0–19, LCD_vect | Rohbild bei Änderung, Start-of-Frame-Interrupt |
| `sleep.c` | SMCR, ASSR | Schlafmodi: Timer0/1, ADC, Timer2 stehen je nach SM-Modus (simavr lässt sonst alle laufen) |

Parameter in `struct model` (`sparsim.c`), per `-s key=wert` oder `set key wert`. Mit „vorläufig“ markierte Werte sind geschätzt, Messung am Comet steht aus.

## Protokoll (`sparsim -i`)
Befehle: `run <s>`, `set <key> <wert>`, `press <menu|time|ok> [s]`, `enc <rasten>`, `pin P<port><bit> <0|1>`, `lcd`, `pos`, `peek <addr> [n]`, `stats`, `esp …`, `realtime <faktor>|max|off`, `pause`, `resume`, `quit`. Jeder Befehl endet mit `ok <t>`, Fehler mit `err …`. stdin ist zeilenweise, EOF beendet.
Ereignisse: `<t> motor <open|close|stop> pos=<n>`, `<t> pos <n> max=<n> contact=<n>`, `<t> lcd <40 hex>`, `<t> key …`, `<t> pin Pxn=v` (mit `trace_pins=1`), `<t> time` (Echtzeit, alle `tick` s Wanduhr), `<t> paused`, `<t> fault link …`, `<t> cpu done|crashed`.

Zwei Betriebsarten:
- Schritt (Default, `realtime off`): Zeit steht, `run <s>` rechnet so schnell wie möglich und antwortet nach Ablauf. Für Szenarien.
- Echtzeit (`realtime <f>`, `-r <f>`): Simulationszeit = Wanduhr × f (`max` = so schnell wie möglich), läuft ohne Befehl weiter; Ereignisse kommen laufend. Jeder Befehl wird sofort angenommen und mit `ok <t>` beantwortet. `pause`/`resume` halten an und setzen fort; `run <s>` läuft ab jetzt s Sekunden und pausiert dann (`<t> paused`). Faktorwechsel ändert den Pausenzustand nicht.


ESP-Seite (`[t]` = absolute Simulationszeit, ohne = jetzt; zyklengenau geplant, also vor dem `run` senden):
`esp pull|release PB1|PB2 [t]`, `esp bits PB1|PB2 <bitdauer_s> <01…> [t]` (0 = low ziehen, 1 = freigeben, ≤ 255 Zeichen je Zeile), `esp reset 0|1 [t]` (1 = AVR im Reset), `esp state`.
Ereignisse: `<t> esp PB1|PB3=0|1|x` (vom ESP gesehen, x = zwischen V_IL und V_IH), `<t> esp reset 0|1`. Parameter: `vbat` (= `vcc`), `link_c_pf` (50), `link_pullup_ohm` (47000), `esp_vih` (2.475), `esp_vil` (0.825).
Python: `runner/espfake.py` (`pull_low`, `release`, `send_bits`, `send_uart`, `edges`, `decode_uart`); Test-Firmware `fw/linkecho` spiegelt PB2 auf PB3 und PB1.

## Szenarien (`scenarios/**/*.yaml`)
Format im Kopf von `runner/scenario.py`. `scenarios/v1/<capability>/` hat je Spec-Scenario aus `openspec/changes/avr-firmware-v1` ein YAML (`req`, `scenario`); jedes läuft je Firmware aus `firmware: [comet, app]`, erwartete Fehlschläge stehen in `xfail` mit Grund. Fehlt `build/fw/<name>.elf` oder ein Schritt ist noch nicht unterstützt (`esp`, `restart`, `build`, `eeprom`, `room`), meldet pytest skip. Takt und tolerierte Faults je Firmware: `data/firmwares.yaml`. Zeitfenster in Szenarien sind Testgrenzen, keine Spezifikationswerte. LCD-Text wird aus `data/lcd-comet.json` dekodiert (erzeugt von `tools/extract_lcd.py` aus dl8dtl). „5“ und „S“ sind auf dem 14-Segment-Display gleich, der Dekoder liefert „5“.

## UI
```sh
uv run python -m ui --fw comet    # oder --fw app; öffnet http://127.0.0.1:8765/ (--port, --no-browser)
```
Bridge `ui/bridge.py` (aiohttp, nur 127.0.0.1) startet sparsim mit `-r 1` und dem f_cpu der Firmware (comet 8 MHz, app 4 MHz), reicht Ereignisse per WebSocket an `ui/static/` und Befehle zurück. Tasten: Klick = `press k`, Halten = `press k <Haltedauer>` beim Loslassen. Ventilstellung: Bridge fragt `pos` ab, solange der Motor läuft. Regler setzen `temp`, `vbat`, `link_c_pf`; Neustart übernimmt sie.
Tastatur: M/T/O bzw. Enter = MENU/TIME/OK (halten = lang), Pfeile = Drehrad, Leertaste = Pause, 1–6 = ×1/×10/×60/×600/×3600/max, R = Neustart.
