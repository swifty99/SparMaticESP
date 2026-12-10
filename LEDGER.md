# Ledger — Entscheidungen & offene Punkte

## Festlegungen (Jan, 2026-12-10)
- Funk: ESP32-C6 (C5 als Alternative), Thread und/oder Zigbee.
- Versorgung bleibt 2×AA → Ultra-Deep-Sleep; deshalb eigene Adapterplatine.
- Der ESP flasht den AVR (ISP) — Kernfunktion.
- Repo öffentlich: alles zum Nachbauen. PCB-Entwicklung privat in `PCB-dev`; nur Ergebnis (Schaltplan, Fertigungsdaten) wird hier veröffentlicht.
- AGENTS.md-Basis: `best-of-agents/JAN-AGENTS.md`.

## Entscheidungen (Agent)
- 2026-12-10 KB: mikrocontroller.net hat keine offene Lizenz (Autoren räumen nur dem Betreiber Rechte ein, siehe https://www.mikrocontroller.net/articles/Hilfe:Forum_Nutzungsbedingungen). → Vollkopie nur lokal in `kb/_mirror/` (gitignored), öffentlich eigene Faktennotizen mit Quellverweis. Verworfen: Vollkopie öffentlich (Urheberrecht), nur Linkliste (zu wenig Substanz).
- 2026-12-10 OpenSpec `spec-driven`, Artefakte Deutsch, Tool-Integration Claude Code.

## Offen
- Zielgerät festlegen (Zero v2 / Comet / Thermy V3 …) — bestimmt Pinout, ISP-Zugang, Display-Mapping.
- ISP vom ESP: ≤ 20 kHz beim Erstkontakt, Pegel 3,0 V (2×AA) vs. ESP 3,3 V; Reset nicht an Mini-USB → Reset-Pad nötig.
- Basis-Firmware: dl8dtl/sparmatic, OpenZero, NerdyProjects/sparmatic-zero, openHR20 sichten (Lizenzen prüfen).
- KB: Forenthreads (86596, 153235, 160462, 237375) auswerten → `kb/notes/`, Mirror lokal.
