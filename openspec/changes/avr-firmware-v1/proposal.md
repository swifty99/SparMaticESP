## Why

Die Comet braucht eine eigene AVR-Firmware, die mit dem ESP-Adapter spricht, sparsam regelt und von HA aus bedienbar ist. dl8dtl dient als Referenz für Hardwareverhalten, nicht als Basis: Link, Lernregler, Inbetriebnahme und Konfigurationsdatei fehlen dort (LEDGER, Nachtrag 2026-12-10: „von Grund auf“).

## What Changes

- Neue AVR-Firmware unter `firmware/avr/app/`, modular: Motor/Adaption, Regelung, LCD/UI, Uhr/Schlaf, Link, Inbetriebnahme.
- Lokal „dumm“: kein Wochenprogramm und keine Zeitprogramme. ESP/HA dürfen LCD-Inhalt und Tastenbedeutung überschreiben.
- Regler in zwei Stufen. Stufe 1 ist ein einfacher, ereignisgesteuerter Schrittregler. Stufe 2 lernt Öffnungspunkt, Haltestellungen, Totzeit und NTC-Versatz (`kb/notes/ventilregelung-lernend.md`).
- Link-Protokoll gehört zu v1 (`kb/notes/link-protokoll.md`, D2).
- Rückfallebene bei langem ESP-Ausfall, in HA einstellbar.
- Inbetriebnahme-Modus testet jedes Hardware-Element, auch jedes LCD-Segment.
- Alle Parameter stehen in einer Konfigurationsdatei, der Code enthält keine Zahlenwerte.
- Jede Anforderung hat ein Szenario in sparsim. Dasselbe Szenario läuft gegen dl8dtl (Referenz, soweit dort vorhanden) und gegen die neue Firmware.

Nicht im Umfang: Wochenprogramm, ISP-Flashen durch den ESP (eigener Change, RMT, später), ESPHome-Komponente (eigener Change), Zielwerte für Laufzeit und Ströme (setzt Jan).

## Capabilities

### New Capabilities
- `valve-drive`: Motorfahrt, Adaption an das Ventil, Positionsführung, Blockade- und Fehlererkennung.
- `temperature-control`: Messung, Sollwert, Regelung Stufe 1 und lernende Stufe 2, Fenster offen, Frostschutz, externer Ist-Wert.
- `local-ui`: LCD, Tasten und Drehrad im lokalen Betrieb sowie das Überschreiben durch ESP/HA.
- `power-clock`: Uhr, Schlaf, Batteriemessung und Batteriewechsel.
- `link-protocol`: Nachrichten, Wecken, Integrität und Version auf PB1–PB3.
- `fallback-mode`: Verhalten bei langem ESP-Ausfall.
- `commissioning`: Inbetriebnahme- und Prüfmodus für alle Hardware-Elemente.
- `firmware-config`: eine Konfigurationsdatei für alle Parameter, persistente Lernwerte.

### Modified Capabilities
- keine (`device-roles` und `avr-esp-link` liegen im noch offenen Change `system-architecture`; `fallback-mode` präzisiert dort „Funkausfall“, siehe design.md)

## Impact

- `firmware/avr/app/` neu, `firmware/avr/sim/scenarios/` je Anforderung, Runner unterstützt Firmware-Auswahl.
- ESPHome-Seite muss das Protokoll später spiegeln; bis dahin gilt der ESP-Fake in sparsim als Gegenstelle.
- Alles ist nur im Simulator nachgewiesen und bleibt „unverifiziert“, bis es am echten Comet getestet ist.
