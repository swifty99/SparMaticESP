# Ledger — Entscheidungen & offene Punkte

## Festlegungen (Jan, 2026-12-10)
- Funk: ESP32-C6 (C5 als Alternative), Thread und/oder Zigbee.
- Versorgung bleibt 2×AA → Ultra-Deep-Sleep; deshalb eigene Adapterplatine.
- Der ESP flasht den AVR (ISP) — Kernfunktion.
- Repo öffentlich: alles zum Nachbauen. PCB-Entwicklung privat in `PCB-dev`; nur Ergebnis (Schaltplan, Fertigungsdaten) wird hier veröffentlicht.
- AGENTS.md-Basis: `best-of-agents/JAN-AGENTS.md`.
- Referenzgerät: Eurotronic Sparmatic Comet (EAN 4260012710472) — Bestellung nach Prüfung der aktuellen HW-Revision.
- µA-Messplatz vorhanden.
- Regelung: Mischung AVR/ESP/HA — in Phase 2 klären.

## Entscheidungen (Agent)
- 2026-12-10 KB: mikrocontroller.net hat keine offene Lizenz (Autoren räumen nur dem Betreiber Rechte ein, siehe https://www.mikrocontroller.net/articles/Hilfe:Forum_Nutzungsbedingungen). → Vollkopie nur lokal in `kb/_mirror/` (gitignored), öffentlich eigene Faktennotizen mit Quellverweis. Verworfen: Vollkopie öffentlich (Urheberrecht), nur Linkliste (zu wenig Substanz).
- 2026-12-10 OpenSpec `spec-driven`, Artefakte Deutsch, Tool-Integration Claude Code.

## Roadmap
1. Recherche/KB: Threads, Firmwares (Lizenz), ESPHome Thread/Zigbee + Sleep auf C6/C5, ESP-AVR-ISP, Energiebilanz.
2. Architektur (`system-architecture`): Rollen, AVR↔ESP-Schnittstelle, Energie, Flash-Konzept.
3. Prüfstand: Comet öffnen, Pinout messen, Original-FW sichern, Ruhestrom.
4. Durchstich Devkit: `esp-avr-isp` → `avr-firmware-base` → `avr-esp-protocol` → `esphome-climate`.
5. Energie messen, Laufzeit hochrechnen.
6. `adapter-hw-requirements` → PCB-dev; `mechanics`.
7. Feldtest, Nachbauanleitung, Release.

## Offen
- Aktuelle Comet-Revision: noch ATmega169? ISP/JTAG-Zugang?
- ISP vom ESP: ≤ 20 kHz beim Erstkontakt, Pegel 3,0 V (2×AA) vs. ESP 3,3 V; Reset nicht an Mini-USB → Reset-Pad nötig.
- Basis-Firmware: dl8dtl/sparmatic, OpenZero, NerdyProjects/sparmatic-zero, openHR20 sichten (Lizenzen prüfen).
- KB: Forenthreads (86596, 153235, 160462, 237375) auswerten → `kb/notes/`, Mirror lokal.
