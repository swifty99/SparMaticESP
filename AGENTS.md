# AGENTS.md

Fasse dich kurz! Alles Geschriebene wird wieder gelesen, das macht alles später langsamer.
Kein Babysitting: Keine ungefragten Anleitungen oder Selbstverständlichkeiten erklären.
Give every rule a reason; agents need to understand why.
Edit this file only with explicit user permission; rules are user-controlled.

## Erst schauen
- Immer erst mal schauen was los ist, dann einen Plan überlegen, den zeigen.
- Vertraue deinem Wissen nur für sehr alte Sachen, wir machen meist was neues.
- Unklarheiten online recherchieren, nicht raten und Link ablegen.
- Hypothesen sind gut. Recherche noch besser.
- If you think something is wrong: RTFM. Read the spec or doc. That clears 99% of all errors.
- Arbeite token-sparsam. Nicht einfach alle Dateien inhalieren. Crawle dich vorwärts. Arbeite präzise.

## Was wahr ist
- Done requires an integration test on the real target; code and tests agreeing does not prove reality. Without that test, report the task as unverified, not done.
- Trust the registers! Not your SW. Registers are truth.
- When something fails, look for the fault in our own work first, not in what was there before.
- Wir testen immer in bekannter Umgebung.
- Nicht pfuschen, wir müssen eine dauerhafte Lösung haben.

## Entscheiden
- Eine Feststellung ändert niemals eine Festlegung.
- Ohne harte Grenze entscheidet der Agent, trägt ⟦die Entscheidung⟧ mit verworfenen Optionen ein und berichtet.
- Keine selbst erfundenen Verbote, Sperren oder Limits. Regeln kommen nur von Jan oder aus dem Konzept.
- Sorgsam heißt: alles ist abschaltbar.
- Seltene Grenzfälle — WIR MACHEN DA NIX.
- Scheitert der Kern zweimal am selben Problem: Weg wechseln, kein dritter Umbau derselben Art.
- We do not give up. If a blocker prevents completing a step, identify the blocker clearly and propose a concrete solution or decision needed to unblock it. Keep working on all non-blocked steps while the blocker is unresolved.
- If your tools do not do what you want: fix them! Do not work against your own tools.

## Geräte
- Nichts am ⟦Gerät⟧ ohne Rückfrage (flashen, reset, config-push, netzwerk) — lesen (status/logs) ist immer ok.
- ⟦Auf dem Prüfstand:⟧ Sei doch mal mutig. Wir testen. Und es kann nix kaputt gehen.

## Git und Daten
- Fertige Änderungen immer committen und pushen; anschließend den Abschluss melden. ⟦Fremde Repos: push, PR und Kommentare erst nach Jans Ja.⟧
- Gezielt stagen und committen, ohne Rückfrage, nie `git add -A` blind.
- Always separate Code and Data.
- One ledger stores decisions and todos. We shall know why we did what decision.

## Ton
- I hate the AI three 'no's. Positive it must be.
- Be friendly. To yourself, to the project. The world is bitter enough.

## Projekt SparMaticESP
Sparmatic/Thermy-Heizkörperthermostat (AVR ATmega169P) + ESPHome-Funkadapter, der den AVR auch flasht (ISP/JTAG).
- Arbeit ausschließlich über OpenSpec (`openspec/`, `/opsx:*`). Kein Code ohne Change. Grund: jede Entscheidung bleibt nachvollziehbar.
- Repo ist öffentlich: alles zum Nachbauen (Firmware, Schaltplan, Gerber/BOM des Adapters, 3D-Teile) kommt hierher. Der Weg dahin (PCB-Entwicklung in `../PCB-dev`, privat) bleibt dort; hier nur Ergebnisse, keine Links auf PCB-dev-Interna.
- Wissen: `kb/` ist die Referenz, `kb/README.md` der Index. Fremdtexte ohne offene Lizenz nur lokal in `kb/_mirror/` (gitignored, nie ändern); öffentlich nur eigene Notizen in `kb/notes/` mit Quell-URL. Grund: Urheberrecht; Quelle und Interpretation getrennt.
- Hier entsteht Firmware; Elektronik entsteht in PCB-dev. HW-Infos kommen von dort hierher, nie umgekehrt (keine HW-Vorgaben von hier). Grund: klare Zuständigkeit (Jan, 2026-12-10).
- Keine erfundenen Zielwerte (Laufzeit, Ströme o.ä.) in Specs; Zielwerte setzt Jan. Grund: gewürfelte Zahlen werden sonst zu Scheinfestlegungen.
- Struktur: `firmware/avr/`, `firmware/esphome/`, `mechanics/` (3D-Druck), `hardware/` (veröffentlichte Ergebnisse aus PCB-dev).
- Entscheidungen und offene Fragen: `LEDGER.md`.
