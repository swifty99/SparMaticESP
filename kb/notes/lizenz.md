# Lizenzvorschlag SparMaticESP

Recherche 2026-12-10. Status: **Vorschlag, keine Rechtsberatung.** Wo „Auslegung“ steht, gibt es keine Rechtsprechung; vor kommerziellem Start Anwalt fragen (Open-Source-/Urheberrecht, DE).
Festlegung (LEDGER): offen zum Nachbauen, nicht-kommerziell für andere, kommerzieller Vertrieb nur durch uns.

## Vorschlag je Bereich
| Bereich | Lizenz | Grund |
|---|---|---|
| `firmware/avr/` (eigener Code) | **PolyForm Noncommercial 1.0.0** | passt zur Festlegung; wir besitzen das Urheberrecht → kommerzielle Zweitlizenz möglich |
| `firmware/avr/` übernommener Code | Herkunft + Lizenz im Dateikopf, `THIRD-PARTY-NOTICES.md` | siehe Übernahme-Pflichten |
| `firmware/avr/sim/` (sparsim, C) | **GPL-3.0** (simavr-Pflicht) | linkt libsimavr → ein Programm |
| `firmware/avr/sim/` Runner, Szenarien, Daten | ebenfalls GPL-3.0 (Entscheidung, einfachste Lösung) | siehe Simulator |
| `firmware/esphome/` Python/YAML (`__init__.py`, Schema) | PolyForm NC | ESPHome-Python ist MIT, erlaubt das |
| `firmware/esphome/` C++ (`.h/.cpp`) | **GPL-3.0-or-later** | wird mit GPLv3-Runtime zu einem Binary gelinkt |
| `hardware/` (Schaltplan, Gerber, BOM) | **CC BY-NC-SA 4.0** | CERN-OHL kennt kein NC |
| `mechanics/` (3D-Teile) | **CC BY-NC-SA 4.0** | Gestaltungswerk, kein Code |
| `kb/notes/` (eigene Texte) | **CC BY 4.0** (Jan entscheidet; Alternative CC BY-NC-SA) | Wissen, kein Wettbewerbsvorteil |
| `kb/_mirror/` | nicht veröffentlichen (gitignored) | Fremdrechte |

Dazu: `LICENSE` pro Bereich, SPDX-Zeile in jedem Dateikopf, `Required Notice: Copyright <Jan/Name>` (PolyForm-Mechanismus), Wording „source-available“, nie „open source“.

## PolyForm Noncommercial 1.0.0 (Kernpunkte, eigene Worte)
Quelle: [Wortlaut](https://raw.githubusercontent.com/polyformproject/polyform-licenses/1.0.0/PolyForm-Noncommercial-1.0.0.md), [Projekt](https://polyformproject.org/licenses/noncommercial/)
- Alles erlaubt (nutzen, kopieren, ändern, weitergeben) **für nichtkommerzielle Zwecke**; Weitergabe nur mit Lizenztext/URL und unseren `Required Notice:`-Zeilen.
- Privat ausdrücklich erlaubt: Hobbyprojekte, Studium, Experiment, „ohne erwartete kommerzielle Anwendung“. Gemeinnützige, Schulen, Forschung, Behörden: immer erlaubt, auch bei Finanzierung.
- Änderungen/Neues darauf: erlaubt, aber ebenfalls nur nichtkommerziell. **Kein Copyleft**: Ableitungen müssen nicht offen sein; kein Sublizenzieren (jeder Empfänger bekommt seine Lizenz direkt von uns).
- Patentlizenz für Nutzer inklusive; endet sofort, wenn Nutzer Patentklage gegen die Software erhebt.
- Verstoß: 32 Tage Heilungsfrist nach schriftlicher Mahnung, sonst Lizenzende.
- **Auslegung**: „noncommercial“ ist nur über die Beispiele definiert. Grauzonen: Vermieter mit eigenen Wohnungen, Verkauf gebauter Einzelgeräte „zum Selbstkostenpreis“, Firmenlabor-Test. Bei Zweifel fragen Nutzer uns → das ist gewollt (Zweitlizenz).
- **Nicht Open Source**: OSI-Definition Punkt 6 verbietet Einschränkung nach Einsatzfeld ([OSD](https://opensource.org/osd)). Folgen: Repo darf auf GitHub öffentlich sein (Lizenz erscheint als „Other“); Forks/Ansehen sind dort üblich, aber nicht in unserer Quelle geprüft. Distributionen/Paketquellen mit „nur OSI“-Regel (Debian, Homebrew-core) nehmen es nicht auf. Wording: „source-available“.

## ESPHome-Verträglichkeit
Quelle: [esphome LICENSE](https://raw.githubusercontent.com/esphome/esphome/dev/LICENSE) (Stand dev, geprüft): C++/Runtime (`.c .cpp .h .hpp .tcc .ino`) **GPLv3**; Python und alles Übrige **MIT**.
- GPL-FAQ: Module im selben Executable bzw. Adressraum sind **ein Programm**; Pipes/Sockets/Kommandozeile meist getrennte Programme ([FAQ MereAggregation/GPLPlugins](https://www.gnu.org/licenses/gpl-faq.en.html)). Eine External Component mit C++ wird mit der Runtime ins selbe Image gelinkt → ein Werk.
- GPL-FAQ „NoMilitary“: zusätzliche Beschränkung wie „nur nichtkommerziell“ ist mit GPL unvereinbar. **PolyForm-C++ + GPL-Runtime im verteilten Binary = unvereinbar.**
- Wann es wehtut: nur bei **Weitergabe** des Images. Wer selbst baut (ESPHome kompiliert lokal) und nur selbst nutzt, gibt nichts weiter → kein Konflikt. Wir als Urheber können eigenen Code beliebig lizenzieren, aber sobald wir (oder Dritte) ein fertiges Image verteilen, muss die C++-Komponente GPL-fähig sein.
- Vorschlag: C++-Teil der Komponente **GPL-3.0-or-later**. Preis: Dritte dürfen diese Komponente (nur sie) auch kommerziell nutzen, Quellen offenlegen. Der Kern (AVR-Firmware, Regler, Hardware) bleibt NC. Python-Teil der Komponente (MIT-Umfeld) darf PolyForm bleiben; Einfachheit spricht dafür, das ganze Verzeichnis GPL zu nehmen (Jan entscheidet).
- **AVR-Hex als Blob im ESP-Image**: anderer Chip, anderer Befehlssatz, ESP behandelt ihn als Daten und schreibt ihn per ISP; nach FAQ („getrennte Programme, gemeinsam auf einem Medium“) eher **Aggregat** → Hex darf PolyForm bleiben. **Auslegung**, nicht gerichtlich geklärt. Absicherung: Hex beim Build aus `firmware/avr` erzeugen (nicht eingecheckt), im Image-Begleittext Lizenz nennen. Wir selbst sind Urheber der Hex → eigene Images unproblematisch.

## Simulator (sparsim)
- [simavr](https://github.com/buserror/simavr): GPL-3.0 (`COPYING`); „or later“ in Dateiköpfen vor Übernahme prüfen (Annahme: nicht sicher). sparsim linkt libsimavr → **GPL-3.0**, Quelle bei Weitergabe mitliefern.
- Runner/Szenarien reden per stdin/stdout mit sparsim → nach FAQ getrennte Programme, dürften PolyForm sein. Verworfen: Mischlizenz im Verzeichnis (Aufwand ohne Nutzen; Test-Tooling ist kein Geschäftswert). Firmware-ELF als Eingabedaten ist kein Linken, bleibt PolyForm/PD.
- `ext/` (simavr, dl8dtl) bleibt gitignored; wir verteilen sie nicht.

## Übernahme-Pflichten
- **dl8dtl/sparmatic** (PD, ASM laut README CC0): keine Pflicht, Herkunft trotzdem nennen. Unsere Änderungen = PolyForm, der PD-Anteil bleibt PD. Auslegung: „Public Domain“ ist in DE nicht wirksam verzichtbar (Urheberrecht unveräußerlich); die Absicht „jede Nutzung“ gilt praktisch als einfache Nutzungsrechtseinräumung. Risiko klein; Autor (Jörg Wunsch) ggf. um CC0-Erklärung bitten. Original-Dump und `onewire-firmware` nicht übernehmen (siehe `avr-firmware-kandidaten.md`).
- **Adafruit_AVRProg** (MIT) und **opencomet-vibe** (MIT): Copyright- und Permission-Text in allen Kopien/wesentlichen Teilen behalten → Dateikopf + `THIRD-PARTY-NOTICES.md`. MIT ist GPL-kompatibel (Komponente) und mit PolyForm kombinierbar (Mischung möglich, Notice bleibt). opencomet ist KI-generiert; Urheberschaft unklar, nur MIT-Pflicht.
- GPL-Code (NerdyProjects, OpenHR20): nicht übernehmen, nur lesen (wie gehabt).

## Hardware/3D
- CERN-OHL v2 hat nur P (permissiv), W, S (Copyleft), **keine NC-Variante** ([cern-ohl](https://cern-ohl.web.cern.ch/)) → passt nicht zur Festlegung.
- CC BY-NC-SA 4.0: deckt Gestaltungswerke (Layout, Zeichnungen, STL) und kennt NC; CC rät **von Software und Hardware ab**, lizenziert **keine Patente/Marken**, erlaubt aber ausdrücklich Zweitlizenz an zahlende Kunden ([CC FAQ](https://creativecommons.org/faq/)). Auslegung: ob Gerber/Schaltplan „Werk“ im Sinne des Urheberrechts sind (Schöpfungshöhe, Gerber eher technisch). Absicherung: README-Satz „Nachbau privat erlaubt, kommerziell nur mit Lizenz von uns“.
- Alternative: PolyForm NC auch für Hardware-Dateien (Wortlaut „software“, aber nur Definition „was wir bereitstellen“). Wegen Einheitlichkeit denkbar; CC bleibt Vorschlag, weil für Nicht-Software gedacht.

## Alternativen (verworfen)
- **Commons Clause** (auf MIT/GPL gesetzt): verbietet „Sell“ von Produkten, deren Wert im Kern aus der Software kommt ([commonsclause.com](https://commonsclause.com/)); unscharf („substantially“), Hobbyist-Fall nicht ausdrücklich geregelt, kein Patentteil, nicht Open Source. PolyForm ist klarer und anwaltlich ausgearbeitet.
- **BSL** ([MariaDB FAQ](https://mariadb.com/bsl-faq-adopting/)): Produktionsnutzung per „Additional Use Grant“, wandelt nach max. 4 Jahren in GPL → verschenkt die Exklusivität später; passt zu SaaS, nicht zu Hardware-Nachbau.
- **CC BY-NC** für Code: CC rät ab (keine Patent-/Quellcode-Regeln).
- **GPL/AGPL**: erlaubt kommerziellen Vertrieb durch Dritte, widerspricht der Festlegung. Nur für C++-Komponente nötig (siehe oben).
- **Eigene Lizenz**: nicht rechtssicher, schreckt ab.

## Zweitlizenz, CLA/DCO
- Zweitlizenz „kommerziell durch uns“ geht nur, solange wir **alle** Rechte am Code halten. Fremde Beiträge unter PolyForm allein geben uns kein Recht zur Weiterlizenzierung.
- Optionen: **CLA** (Beitragende räumen uns Weiterlizenzierungsrecht ein; Bot z. B. CLA-assistant) oder **DCO** ([developercertificate.org](https://developercertificate.org/): Sign-off, bestätigt nur „darf unter der Projektlizenz eingereicht werden“ → reicht **nicht** für kommerzielle Zweitlizenz).
- Vorschlag: für `firmware/avr` und `hardware` **CLA light** (ein Satz in CONTRIBUTING: Beitrag darf von uns auch kommerziell lizenziert werden; Signed-off-by). Bis dahin: keine Fremd-PRs mergen, Ideen selbst neu schreiben. Verworfen: DCO allein (ungeeignet fürs Geschäftsmodell). GPL-Bereiche (C++-Komponente, sparsim): DCO genügt.
- Auslegung/offen: CLA-Wortlaut und DE-Wirksamkeit (Nutzungsrechtseinräumung für unbekannte Nutzungsarten, § 31a UrhG) anwaltlich prüfen lassen.

## Offene Entscheidungen (Jan)
1. C++-Komponente GPL ok? (sonst nur selbstgebaute Images, kein Image-Vertrieb)
2. Hardware CC BY-NC-SA vs. PolyForm.
3. kb/notes CC BY vs. NC.
4. Rechtsname/Copyright-Inhaber für `Required Notice`.
