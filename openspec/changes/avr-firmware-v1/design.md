## Context

Die neue AVR-Firmware entsteht von Grund auf (LEDGER, Nachtrag 2026-12-10) und wird zuerst nur in sparsim getestet. dl8dtl dient als Lesereferenz für Registerwerte und Hardwarefolgen (Public Domain, `kb/notes/avr-firmware-kandidaten.md`). Zielhardware: ATmega169PV/PA, 16 KB Flash, 1 KB RAM, 512 B EEPROM, 32,768-kHz-Quarz (`kb/notes/sparmatic-hardware.md`).

## Goals / Non-Goals

**Goals:** kleine, modulare Firmware. Jedes Modul ist einzeln von einem Agenten baubar und im Simulator testbar. Alle Parameter stehen in einer Datei. Der Link ist in v1 enthalten.
**Non-Goals:** Wochenprogramm, ISP-Flashen, ESPHome-Seite, Zielwerte für Energie.

## Decisions

### F1 Takt 4 MHz per CLKPR
Die Firmware setzt beim Start CLKPR auf 8 MHz RC / 2 und ist damit unabhängig von der CKDIV8-Fuse. Grund: Der 169PV ist unter 2,7 V nur bis etwa 4,9 MHz spezifiziert (`kb/notes/link-protokoll.md`). simavr bildet CLKPR nicht nach, deshalb setzen die Szenarien `f_cpu: 4000000`.
Verworfen: 8 MHz wie dl8dtl (außerhalb der Spezifikation), 1 MHz (Soft-UART mit 9600 Bd zu knapp).

### F2 Ereignisschleife statt RTOS
ISRs setzen Bits in einem Ereigniswort und wecken den AVR. `main` verteilt die Ereignisse an die Module (`*_event()`) und ruft `*_busy()` ab. Sind alle Module untätig, folgt Power-Save, sonst Idle (Motor- und Link-Timing über Timer0/1). Das gemeinsame Abbild (Ist, Soll, Modus, Position, Fehler, Batterie) liegt in `state.h` und hat je Feld genau einen Schreiber.
Verworfen: kooperativer Scheduler mit Tasks (mehr RAM, keine Vorteile bei 6 Modulen), Logik in ISRs (schwer testbar).

### F3 Module und Besitz
| Modul | Dateien | Besitzt | Spec |
| --- | --- | --- | --- |
| hal | `hal/*` | Register, Pins, ADC, Timer, PCINT-Verteilung | — |
| motor | `motor.c` | Position, Adaption, Blockade, Ventilschutz | valve-drive |
| ctl | `ctl.c`, `learn.c` | Regelgröße, Stufe 1/2, Fenster, Frost, Modi | temperature-control |
| ui | `ui.c`, `font` (erzeugt) | LCD-Inhalt, Tasten, Drehrad, Overrides, Sperre | local-ui |
| clock | `clock.c`, `power.c`, `persist.c` | Uhr, Schlaf, Batterie, Entnahme, EEPROM | power-clock, firmware-config |
| link | `link.c`, `fallback.c` | Soft-UART, Wecken, Rahmen, Rückfallebene | link-protocol, fallback-mode |
| commission | `commission.c` | Prüfmodus | commissioning |

Schnittstellen stehen in Headern, die das Gerüst vorgibt. Ein Modul ruft andere nur über diese Header auf.

### F4 Konfiguration: YAML → Header
`firmware/avr/app/config.yaml` ist die einzige Parameterquelle. Jeder Eintrag hat Wert, Einheit, Status (`vorläufig`/`gemessen`/`Jan`) und Quelle. Daraus erzeugt `tools/genconfig.py` `build/config.h` mit `CFG_*`-Makros und die Tabelle der laufzeitänderbaren Parameter (Link-ID, EEPROM-Offset). `tools/lint_literals.py` lässt den Build scheitern, wenn außerhalb von `hal/` Zahlenliterale ≥ 2 stehen. Ausnahmen sind Bitpositionen und Feldgrößen mit `/* hw */`-Kommentar. Zahlenwerte ohne Beleg tragen den Status `vorläufig`.
Verworfen: Werte in einem C-Header (Code und Daten gemischt), EEPROM als einzige Quelle (nicht versionierbar).

### F5 LCD-Zeichensatz aus Daten
`data/lcd-comet.json` aus sparsim ist die Quelle. Daraus erzeugt `tools/genfont.py` die Segmenttabellen. Simulator-Dekoder und Firmware nutzen damit dieselbe Tabelle.

### F6 Link nach D2, binärer Rahmen
Physik: 9600 Bd 8N1 als Soft-UART, PB2 RX über PCINT-Startbit, PB3 TX. Getaktet wird über Timer0 mit OSCCAL-Abgleich gegen Timer2. Gewacht wird über PB1 per Open Drain (B-014). Der ESP ist Master, der AVR antwortet mit derselben SEQ.
Rahmen: binär `SOF | LEN | TYPE | SEQ | Payload | CRC8` (CRC8 Poly 0x07), Weck-Präambel `0xFF` plus Pause `link_wake_gap_us` (`kb/notes/link-protokoll.md`). Typen: `H` hello/version, `P` poll/status, `S` set, `X` ext temp, `T` time, `D` display override, `K` key route/lock, `F` fallback, `C` config get/set, `L` learn, `M` commissioning. Das Payload-Layout steht unten (Link-Agent). Lesbar werden die Rahmen über einen Python-Dekoder im ESP-Fake bzw. in der UI.
Jan (2026-12-10) hat die Wahl delegiert und neigt zu binär. Damit gibt es eine Abweichung von D2 („Zeilenprotokoll“), die Jan freigegeben hat. Begründung: kleinerer AVR-Parser (opencomet ASCII ≈ 2,8 KB), kürzere Wachzeit je Nachricht. Lesbarkeit kommt aus Werkzeugen statt aus dem Format.
Verworfen: ASCII-Zeile mit CRC8 (größer, länger auf der Leitung), opencomet-Format mit XOR (schwache Prüfsumme).

### F7 Regler
Stufe 1 ist ein Zustandsautomat (HALTEN, KORRIGIEREN, WARTEN, ANFAHREN, FENSTER, ZU) in Impulsen relativ zum Öffnungspunkt. Stufe 2 lernt `open_point`, `hold_pos[bins]`, Totzeit, Anstieg und den NTC-Versatz per EMA. Ins EEPROM wird nur bei Änderung geschrieben, höchstens im Abstand `ee_write_min_interval`. Bereiche (Bins) gibt es nach Außentemperatur, sobald der ESP sie liefert, sonst nur einen. Quelle: `kb/notes/ventilregelung-lernend.md`.

### F8 Rückfallebene präzisiert device-roles
`device-roles` sagt „letzter Sollwert“. Jan (2026-12-10) will die Rückfallart in HA einstellbar haben. Umgesetzt wird das als `halten` (entspricht device-roles), `sollwert` oder `minimum`, Vorgabe in config.yaml: `halten`.

### F9 Tests
Szenarien liegen unter `sim/scenarios/v1/<capability>/` und haben das Feld `req`. Sie laufen gegen `comet` (dl8dtl, mit xfail, wo dl8dtl die Funktion nicht hat) und gegen `app`. Host-Unit-Tests für reine Logik (Regler, CRC, Parser, Konfig) liegen unter `firmware/avr/test/`.

## Risks / Trade-offs

- [Soft-UART mit 4 MHz RC driftet über VBAT/Temperatur] → OSCCAL-Abgleich gegen Timer2. Der Simulator zeigt diese Drift nicht, gemessen wird am Comet.
- [16 KB Flash] → Größenbericht je Build, Module schlank. Commissioning ist im Build abschaltbar.
- [Modellwerte vorläufig] → bleiben im Simulator grün, am Comet aber unverifiziert.

## Open Questions

- Startwerte der Reglerparameter (Jan bzw. Messung).
- Batterieentnahme-Pin E0 oder E5 am Comet 2026 (messen).
