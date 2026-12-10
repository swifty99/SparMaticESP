# Ledger — Entscheidungen & offene Punkte

## Festlegungen (Jan, 2026-12-10)
- Funk: Thread und/oder Zigbee (MCU siehe Nachtrag: H2).
- Versorgung bleibt 2×AA → Ultra-Deep-Sleep; deshalb eigene Adapterplatine.
- Der ESP flasht den AVR (ISP) — Kernfunktion.
- Repo öffentlich: alles zum Nachbauen. PCB-Entwicklung privat in `PCB-dev`; nur Ergebnis (Schaltplan, Fertigungsdaten) wird hier veröffentlicht.
- AGENTS.md-Basis: `best-of-agents/JAN-AGENTS.md`.
- Referenzgerät: Eurotronic Sparmatic Comet (EAN 4260012710472) — Bestellung nach Prüfung der aktuellen HW-Revision.
- µA-Messplatz vorhanden.
- Regelung: Mischung AVR/ESP/HA — in Phase 2 klären.

- 2026-12-10 Architektur D1–D4 aus `openspec/changes/system-architecture/design.md` bestätigt (Rollen/Modi, Soft-UART PB2/PB3, Bit-Bang-ISP mit eingebetteter AVR-FW, gemeinsame 3,3-V-Schiene). D5 folgt der H2-Festlegung.
- Referenz-Programmer: AVR Dragon (ISP + JTAG) für Task 1.3 (`avrdude -c dragon_isp`, langsamer Takt).
- Flashen ohne Rückfrage erlaubt für Prüfstand-ESPs C6 fc:01:2c:f6:45:d0 und H2 10:51:db:62:f9:59 (nur diese MACs; vorher MAC am Port prüfen).

- Arbeitsteilung: hier Firmware, PCB-dev Elektronik. HW-Infos fließen von PCB-dev hierher, nicht umgekehrt. Keine selbst gewürfelten Zielwerte (Laufzeit o.ä.) — die setzt Jan.

- 2026-12-10 Versorgung geändert (Jan, via PCB-dev): Comet bleibt an 2×AA (VBAT), Adapter nur Abgriff + eigener 3,3-V-Wandler für ESP, kein Pegelwandler → ESP-Ausgänge zum AVR nur Open Drain, Link unzuverlässig < ≈ 2,5 V. Ersetzt D4 „gemeinsame Schiene“.

- 2026-12-10 Keine µA-Messung an Devkits (Jan): nicht aussagekräftig, gemessen wird am fertigen Adapter.
- 2026-12-10 Nächste Session: Sparmatic-Simulator, AVR-Firmware offboard bauen und testen (Change `avr-simulator`).

- 2026-12-10 Lizenz (Jan): wie `kb/notes/lizenz.md` — PolyForm Noncommercial 1.0.0 für firmware/avr (außer sim), GPL-3.0 für firmware/avr/sim (simavr) und ESPHome-C++ (GPLv3-Runtime), CC BY-NC-SA 4.0 für hardware/mechanics; Zweitlizenz durch uns, Fremdbeiträge nur mit CLA. Umsetzung als eigener Change; offen: Copyright-Inhaber der Notice, Lizenz kb/notes.
- 2026-12-10 Link-Rahmen binär (Jan delegiert, Agent entschieden): SOF|LEN|TYPE|SEQ|Payload|CRC8, Dekoder in Python für Logs/UI; Abweichung von D2 freigegeben. Verworfen: ASCII-Zeile (Parser größer, länger auf der Leitung).
- 2026-12-10 Welle 3 freigegeben (Jan): Modul-Agenten für avr-firmware-v1.

## Entscheidungen (Agent)
- 2026-12-10 Simulator-LCD: sparsim gibt nur das Rohbild (LCDDR0–19) aus, Dekodierung im Python-Runner aus `firmware/avr/sim/data/lcd-comet.json` (aus dl8dtl-Tabellen erzeugt). Verworfen: Segmenttabellen in C (Daten im Code, zweite Pflege).
- 2026-12-10 Simulator-Modellwerte ohne Messung (Motorstrom frei/blockiert, Impulsrate, Ventilkontakt) sind im Code als „vorläufig“ markiert; Messung am Comet ersetzt sie.
- 2026-12-10 Simulator: simavr aus Quelle (fester Commit, `firmware/avr/sim/fetch.sh` → `ext/`, gitignored) gegen avr-gcc@15. Verworfen: Homebrew-Formel (zieht avr-gcc@9), Git-Submodul (Fetch-Skript hält Fremdcode wie dl8dtl einheitlich draußen), Ubuntu-Paket `libsimavr-dev` in CI (andere Version als lokal).
- 2026-12-10 Simulator-Szenarien: YAML-Dateien, Python-Runner (pytest) steuert den C-Simulator über Zeilenprotokoll auf stdin/stdout; ESP-Fake ebenfalls Python. Verworfen: YAML-Parser in C (Prüfungen umständlich), ESPHome-Komponente im Host-Build (langsamer, Protokoll noch offen).
- 2026-12-10 KB: mikrocontroller.net hat keine offene Lizenz (Autoren räumen nur dem Betreiber Rechte ein, siehe https://www.mikrocontroller.net/articles/Hilfe:Forum_Nutzungsbedingungen). → Vollkopie nur lokal in `kb/_mirror/` (gitignored), öffentlich eigene Faktennotizen mit Quellverweis. Verworfen: Vollkopie öffentlich (Urheberrecht), nur Linkliste (zu wenig Substanz).
- 2026-12-10 AVR-Firmware-Basis: dl8dtl/sparmatic `C/` (Public Domain, Comet/Zero v2). Vorlage ESP-Link: DavidoTek/opencomet-vibe (MIT, ungetestet). Verworfen: OpenZero & Co. (keine Lizenz), GPL-Projekte (nur Lesereferenz). → `kb/notes/avr-firmware-kandidaten.md`
- 2026-12-10 ISP: eigene ESPHome-External-Component, Bit-Bang (Erstkontakt ≤ 4 kHz, dann ~100 kHz), Logik nach Adafruit_AVRProg (MIT). Verworfen: HW-SPI (C6-Teiler nicht tief genug), STK500-über-TCP (unnötig), JTAG (nichts vorhanden, belegt PF4–7). → `kb/notes/esp-avr-isp.md`
- 2026-12-10 Simulator-Link (`esplink.c`): RC-Anstieg auf PB1/PB2, Schwellen als garantierte Datenblattgrenzen (ESP 0,25/0,75·3,3 V, AVR 0,2/0,7 bzw. 0,3/0,6·VBAT), ESP-Pegel 0/1/x, Kippzeit per Cycle-Timer. Verworfen: typische Schwellen (verdecken VBAT < 2,48 V), Rechnen pro Zyklus. → `design.md` S4
- 2026-12-10 OpenSpec `spec-driven`, Artefakte Deutsch, Tool-Integration Claude Code.

- 2026-12-10 AVR-Firmware: ein Change `avr-firmware-v1` (8 Capabilities), Code unter `firmware/avr/app/`; Sim-Ausbau als Tasks im Change `avr-simulator`, Lizenz eigener Change. Verworfen: ein Change je Modul (Querbezüge Link/UI/Regler zu eng).
- 2026-12-10 Link: ESP ist Master, AVR weckt über PB1 und antwortet nur; CRC8 + Sequenznummer; Rahmenformat siehe Eintrag „Link-Rahmen binär“. F_CPU ≤ 4 MHz (169PV unter 2,7 V). Verworfen: UART-Wake des H2, Manchester, 8 MHz.
- 2026-12-10 Regler: Stufe 1 ereignisgesteuerter Schrittregler mit Totband und Sperrzeit, Stufe 2 lernt Öffnungspunkt, Haltestellung je Bereich, Totzeit, NTC-Versatz (`kb/notes/ventilregelung-lernend.md`). Verworfen: PID als Kern, MPC/Kalman, Auf/Zu-Takten, feste %-Schwellen.
- 2026-12-10 Rückfallebene: Arten `halten`/`sollwert`/`minimum`, per Link setzbar, persistent.
- 2026-12-10 Spec-Szenarien v1: ein YAML je Spec-Scenario unter `firmware/avr/sim/scenarios/v1/<capability>/`, je Firmware (comet, app) ein Testfall; dl8dtl-Lücken als xfail mit Grund; Werte je Firmware als Variante `{comet: …, app: …}`, offener app-Wert (`null`) → skip; fehlende Gegenstellen (ESP-Fake, Neustart mit EEPROM, Build-Varianten, Raummodell) → skip. Verworfen: app-Werte von dl8dtl übernehmen (Scheinfestlegung), Szenarien nur gegen app (keine Referenz).

## Roadmap
1. Recherche/KB: Threads, Firmwares (Lizenz), ESPHome Thread/Zigbee + Sleep auf C6/C5, ESP-AVR-ISP, Energiebilanz.
2. Architektur (`system-architecture`): Rollen, AVR↔ESP-Schnittstelle, Energie, Flash-Konzept.
3. Prüfstand: Comet öffnen, Pinout messen, Original-FW sichern, Ruhestrom.
4. Durchstich Devkit: `esp-avr-isp` → `avr-firmware-base` → `avr-esp-protocol` → `esphome-climate`.
5. Energie messen, Laufzeit hochrechnen.
6. HW-Schnittstelle aus PCB-dev übernehmen (Pins, Signale, Spannungen) → Firmware anpassen.
7. Feldtest, Nachbauanleitung, Release.

## Festlegungen (Jan, 2026-12-10, Nachtrag)
- ESP-ISP per RMT; kommt später, ebenso ein ISP-Modell im Simulator.
- Nächste Session: multi-agent, spec-driven. Erst Anforderungen und Testfälle, dann AVR-Firmware von Grund auf, dazu eine UI-Simulation für Jan.
- AVR-Firmware lokal „dumm“: kein Wochenprogramm, keine Zeitprogramme; ESP/HA können UI-Elemente (LCD, Tasten) überschreiben.
- Pflicht: guter Temperaturregler, der möglichst selten eingreift, sich Ventilstellungen merkt und Raum sowie Heizkörperkurve temperaturabhängig anlernt (Reaktionszeit). Kein klassischer PID als Ziel; Ansatz per Recherche-Agent. Start: einfache Temperaturregelung, Lernen danach. Später ggf. externer Sensor.
- Lizenz Firmware: offen zum Nachbauen, nicht-kommerziell für andere; kommerzieller Vertrieb nur durch uns.
- Rückfallebene bei langem ESP-Ausfall: in HA/ESP einstellbar (Solltemperatur oder Mindesttemperatur); Details entwirft die Session.
- Link-Protokoll gehört in die erste Firmware-Version.
- Code und Daten getrennt: alle Parameter in einer Konfigurationsdatei, nie als Werte im Code.
- Inbetriebnahme-Firmware/-Modus: alle Hardware-Elemente testbar (u. a. jedes LCD-Segment, später per Webcam prüfbar); vorher im Simulator.
- sparsim bekommt Echtzeitmodus für die UI-Simulation; Timer0-Bremse lösen. Erledigt 2026-12-10: Schlafmodi nach SMCR ohne simavr-Patch (dl8dtl ≈ 16 000× statt 20× Echtzeit), `realtime`/`pause`/`resume` im Zeilenprotokoll.
- Parallelität: 4–6 Agenten.
- Funk-MCU: ESP32-H2 (Fallback C6, C5 raus); H2-Devkit vorhanden. Thread als Sleepy End Device, Auto-Light-Sleep statt Deep Sleep (Deep Sleep = Rejoin 12–45 s pro Wake). Buck-Boost nötig (alle ESP 3,0–3,6 V), AVR + ESP an gemeinsamer 3,3-V-Schiene. Zigbee: kein climate, kein OTA → Thread. → `kb/notes/esp32-funk-und-schlaf.md`

## Offen
- local-ui: Darstellung von Adaptionsfehler, Blockade, Fenster offen (LCD hat kein Fenstersymbol) und Funkausfall festlegen; die v1-Szenarien haben dort Platzhalter (`app: null`).
- Prüfstand: Motorstrom-Anstieg bei Ventilkontakt, Impulse je mm Hub (Regelauflösung).
- PCB-Start blockiert nicht auf Comet-Messwerten (Jan, 2026-12-10): Prozessor-, Versorgungs- und Sensorteil sind ohne Comet entwerfbar. Kontaktierung zum Comet offen (Mini-USB-Stecker oder Federkontakte auf Pins/Pads) → erst nach Vermessung.
- Adapter bekommt einen externen Sensor (Art/Zweck offen).
- Comet-Revision 2026: ATmega169 plausibel, nicht belegt → 1 Gerät kaufen, Chip/Label fotografieren, Signatur/Fuses/Lock lesen (Original-FW ist gelockt, kein Backup möglich). → `kb/notes/comet-aktuelle-revision.md`
- Lichtschranken-Ausgang PE1 oder PE3 (revisionsabhängig?) → messen.
- Ruhestrom H2 Light Sleep auf eigener HW; AVR-GPIO-Wake aus Light Sleep in ESPHome.
- Reset nicht an Mini-USB → Reset-Pad/Lötpunkt; RESET über N-MOSFET mit Gate-Pulldown.
- Basis-Firmware: dl8dtl/sparmatic, OpenZero, NerdyProjects/sparmatic-zero, openHR20 sichten (Lizenzen prüfen).
- KB: Forenthreads (86596, 153235, 160462, 237375) auswerten → `kb/notes/`, Mirror lokal.
