# Offene AVR-Firmware für den Sparmatic Comet: Kandidaten

Recherche 2026-12-10. Status: **unverifiziert**. Die Repos wurden nur gelesen (nicht gebaut, nicht geflasht). Pin-Angaben sind nicht am Gerät gemessen.

## Empfehlung

1. **Basis: [dl8dtl/sparmatic](https://github.com/dl8dtl/sparmatic), Verzeichnis `C/`** (C-Port von Jörg Wunsch, nach Knut Ballhauses ASM).
   - Einziger vollständiger Code, der ausdrücklich für den **Sparmatic Comet / Zero V2** geschrieben ist.
   - Lizenz: **Public Domain** (ASM laut README CC0, C laut Dateikopf "Placed into the Public Domain"). Wir können also unter beliebiger eigener Lizenz forken.
   - Haken: Es gibt keine LICENSE-Datei. Beim Fork CC0 bzw. Unlicense ausdrücklich dazuschreiben und die Herkunft nennen.
   - Haken: Der Code ist ein einziger 3260-Zeilen-Monolith (`comet.c`) im ASM-Stil (Statusflags in GPIOR, globale Variablen). Er sollte in Module zerlegt werden.
2. **Vorlage für die ESP-Anbindung: [DavidoTek/opencomet-vibe](https://github.com/DavidoTek/opencomet-vibe)** (MIT).
   - Moderne, modulare Neuimplementierung (ca. 2700 Zeilen C, avr-gcc/Makefile) für den Nachfolger **Comet Blue** (ebenfalls ATmega169PA, gleiches LCD-Glas).
   - Bringt einen UART auf den ISP-Pads (PB2/PB3), ein Zeilenprotokoll mit Prüfsumme und eine ESPHome-Komponente mit. Das ist genau unser Koprozessor-Muster.
   - Haken: KI-generiert ("vibe"), nur 1 Commit (2026-11-23), ein Autor. Pins sind für den Comet Blue geprüft, für den Comet nicht.
   - MIT erlaubt Übernahme mit Copyright-Hinweis.
   - Option: opencomet als Gerüst nehmen und Comet-spezifisches (Lichtschranke, Regler, Menü, Adaption) aus dl8dtl einbauen. Lizenzrechtlich sauber (PD + MIT).
3. **GPL-Code nur als Lesereferenz**, wenn wir nicht GPL-2.0 werden wollen: NerdyProjects (nRF24-Anbindung), OpenHR20 / Janesak (RFM12, PID, Protokoll).

**Nicht übernehmen:**
- `sparmatic/original/flash.bin|hex` in dl8dtl: Dump der Originalfirmware, urheberrechtlich geschützt.
- `sparmatic/onewire-firmware` in dl8dtl: hat keine Lizenzangabe.
- Alles ohne Lizenz (siehe Tabelle).

## Vergleich

| Repo | Lizenz (SPDX) | Letzte Commits | Hardware | Toolchain | Größe | Features | Funk/Koprozessor | Qualität |
|---|---|---|---|---|---|---|---|---|
| [dl8dtl/sparmatic](https://github.com/dl8dtl/sparmatic) | PD / CC0-1.0 (nur README und Dateiköpfe, keine LICENSE-Datei) | 2019-01 | **Comet, Zero V2** (ASM zusätzlich "V3 Thermostat" M169PA) | `C/`: avr-gcc + Makefile (atmega169p, 8 MHz); ASM: AVR Studio | C 3,3k + ASM 7,2k Zeilen | 14-Seg-LCD-Tabelle, Bargraph/Symbole; Adaption mit Lichtschranke und Motorstrom; PID-Parameter (P/I/D) plus Fuzzy; Wochenprogramme; Batterie-Entnahme-Erkennung (PE0) mit Notabschaltung; Power-Save-Sleep, Pullups vor Sleep aus | Soft-SPI auf PB1–3 ("Sniffer"/USB-Pads) mit Wake-Low auf MOSI; RFM12-Include auskommentiert | funktional, aber monolithisch und mit ASM-Altlasten |
| [bakulapal/sparmatic_](https://github.com/bakulapal/sparmatic_) (Kopie von dl8dtl, kein GitHub-Fork) | wie dl8dtl (PD) | 2020-03 | Comet, V3 | Atmel Studio 7 + C | C Comet 3,3k / V3 4,1k Zeilen | V3-C-Variante zusätzlich mit **Batteriemessung per Bandgap**, Lichtschranke auf PE3 | externes Interface auf PB2/PB3 (V3) | wie dl8dtl |
| [DavidoTek/opencomet-vibe](https://github.com/DavidoTek/opencomet-vibe) | **MIT** | 2026-11 | **Comet Blue** (ATmega169PA); Pins aus dem Comet abgeleitet | avr-gcc, Makefile, USBasp | ca. 2,7k Zeilen + ESPHome | LCD-Map, Motor/Endlage über Puls-Timeout, NTC, Bandgap-Batterie, Fenster-offen, keine Zeitprogramme | **UART 9600 Halbduplex auf PB2/PB3, ESPHome-Bridge** | modular und dokumentiert (wiring.md, lcd.md, protocol.md), aber jung und ungetestet |
| [NerdyProjects/sparmatic-zero](https://github.com/NerdyProjects/sparmatic-zero) | GPL-2.0-only (LICENSE) – laut README mit Fremdcode (MIRF, r0cket, Bootloader-Schnipsel) | 2012-09, eingestellt | Sparmatic Zero (Pins = Comet) | avr-gcc + Makefile, eigener Bootloader | ca. 2,7k Zeilen | LCD-Treiber mit Segmenttabellen, Motor mit Strom-Endlage, NTC, PI-Regler, Bandgap-VCC | **nRF24L01** an HW-SPI PB1–3, IRQ PE3, CE PF7 (JTAG aus), CSN PE4 | ordentlich modular, Basisfunktionen |
| [bakeromso/Sparmatic-Comet](https://github.com/bakeromso/Sparmatic-Comet) | Unlicense – **aber `lcd.c/h` aus NerdyProjects (GPL-2.0)**, Lizenzkonflikt | 2023-10 | **Comet** (mit Schaltplan-SVG und LCD-Belegungsbild) | avr-gcc + Makefile, VS Code | ca. 0,9k Zeilen | Motor-Min/Max, Encoder, LCD; NTC, Tasten und Batterie fehlen noch | geplant: Soft-Serial | Frühstadium |
| [Janesak1977/SparmaticZERO](https://github.com/Janesak1977/SparmaticZERO) | GPL-2.0-or-later (Dateiköpfe, OpenHR20-Derivat) | 2016-02, 1 Commit | "Sparmatic Comet (based on OpenHR20)" | AVR Studio (.aps) + Makefile | ca. 8,9k Zeilen | OpenHR20-Funktionsumfang (PID, Motor-Kalibrierung, Batterie, Menüs) | RFM12 (Soft-SPI auf PF/PE, mehrere Verdrahtungsvarianten), XTEA/CMAC | OpenHR20-Qualität, Anpassung nicht dokumentiert |
| [OpenHR20/OpenHR20](https://github.com/OpenHR20/OpenHR20) ([SourceForge-Original](https://sourceforge.net/projects/openhr20/)) | GPL-2.0-or-later (`src/license.txt`, Dateiköpfe) | Code 2020-04 (Push 2021); Fork joker-mik +127 Commits (2026) | HR20, HR25, Thermotronic, **kein Sparmatic/Comet** | avr-gcc + Makefile | ca. 14,5k Zeilen inkl. Master/Tools | ausgereift: PID, Kalibrierung, Batterie, Fenster-offen, Watch/Debug | RFM12 mit Master, CMAC-Authentifizierung, auch wired UART | beste Codebasis der Familie, aber fremde Hardware |
| [wjroes/OpenZero](https://github.com/wjroes/OpenZero) (+ 6 Forks, z. B. gnbl +4 Commits) | **keine** → nicht forkbar | 2012-03 | Sparmatic Zero / Thermy | Atmel Studio (.cproj) | ca. 2,1k Zeilen | Grundgerüst LCD, Ventil, Tasten, RTC | nein | unfertig |
| [kiwi77/hr20](https://github.com/kiwi77/hr20) | keine | 2010 | HR20, Thermy, Sparmatic Basic/Zero | Ethersex-Modul | klein | – | – | nicht eigenständig |
| [techniker/OpenSPARmat](https://github.com/techniker/OpenSPARmat) | keine | 2011, nur README | – | – | – | – | – | leer |

## Pin-Zuordnung Comet (ATmega169P), aus den Quellen

**Primärquellen:**
- dl8dtl: [`C/defines.h` Z. 21–53](https://github.com/dl8dtl/sparmatic/blob/master/C/defines.h#L21-L53) (Pin-Makros).
- dl8dtl: [`C/comet.c` Z. 633–663](https://github.com/dl8dtl/sparmatic/blob/master/C/comet.c#L633-L663) (`ioinit`, mit Port-Kommentaren je Bit).
- dl8dtl: `comet.c` Z. 535 ff. (Lichtschranke, Batterie-ISR), Z. 1607 ff. (Tasten/Encoder), Z. 856–871 (NTC), Z. 3093 (Motorstrom).
- dl8dtl: LCD-Segmenttabelle in `comet.c` Z. 389–393 ff.

**Gegenprüfungen:**
- NerdyProjects: `src/keys.h` Z. 21–25, `src/motor.c` Z. 18–30, `src/ntc.c` Z. 12–16, `src/main.c` Z. 21/28–29, LCD-Tabellen in `src/lcd.c` Z. 75–91.
- bakeromso: `firmware/include/const.h`.
- opencomet: `firmware/src/board.h` und `docs/wiring.md` (Pin-Tabelle mit Status, H-Brücken-Beschreibung).

| Funktion | Pin | Bemerkung |
|---|---|---|
| Motor "öffnen" | PE7 | H-Brücke aus Einzeltransistoren, aktiv high. **Nie PE6 und PE7 gleichzeitig high** (Kurzschluss). |
| Motor "schließen" | PE6 | aktiv high |
| Lichtschranke LED (Versorgung) | PE2 | in allen Quellen gleich |
| Lichtschranke Ausgang (digital, PCINT) | **PE1 oder PE3 – unklar** | PE1 in dl8dtl-C (Comet), NerdyProjects, OpenZero und Janesak. PE3 in bakeromso (Comet), dl8dtl `onewire-firmware`, bakulapal V3 und opencomet (Comet Blue, dort gemessen). Vermutlich je nach Revision verschieden → **am eigenen Gerät messen**. |
| Lichtschranke analog | PF0 / ADC0 | laut dl8dtl-Kommentar |
| Motorstrom | PF2 / ADC2 | Shunt ca. 2,2 Ω auf der High-Side; Strom ∝ (1023 − ADC) |
| NTC-Messwert | PF1 / ADC1 | Spannungsteiler |
| NTC-Teilerversorgung | PF3 | Ausgang, nur zur Messung high; zusätzlich als ADC3 für die obere Teilerspannung gelesen |
| Batteriespannung | kein Pin | Bandgap (1,1 V) gegen AVCC messen (ADMUX-Kanal 0x1E); kein Teiler vorhanden |
| Batterie-Entnahme-Erkennung | PE0 | PCINT; dl8dtl sichert dann Zeit und Ventilstand ins EEPROM und schläft ("1M_0V" laut Kommentar) |
| Taste MENU | PB4 | gegen GND, interner Pullup |
| Taste TIME/CLOCK | PB5 | gegen GND, Pullup |
| Taste OK | PB6 | gegen GND, Pullup |
| Drehgeber A / B | PB7 / PB0 | gegen GND; dl8dtl schaltet die Pullups vor dem Sleep ab, um bis zu ca. 150 µA zu sparen |
| ISP / Sniffer-Pads | PB1 SCK, PB2 MOSI, PB3 MISO | dl8dtl: Soft-SPI zur externen Peripherie. opencomet: UART RX = PB2, TX = PB3. **Naheliegender ESP32-C6-Anschluss.** |
| Header J1 / frei | PE3, PE4, PE5 | dl8dtl-Kommentar: PE3 = AIN1, PE4 = SCL (Header), PE5 = optionale Hintergrundbeleuchtung. NerdyProjects nutzt PE4 als nRF-CSN und PE3 als IRQ. |
| JTAG | PF4–PF7 | per Fuse abschaltbar; danach als GPIO nutzbar (NerdyProjects: PF7 = nRF-CE) |
| LCD | PA0–PA3 = COM0–3; SEG0–24 auf PA4–7, PC, PD, PG0–4 | 4 COM × 25 SEG, 1/4 Duty, 1/3 Bias, Takt vom 32,768-kHz-Quarz (TOSC). Ziffer/Segment → LCDDR-Bit: Tabellen in dl8dtl (`LCD_Segment_Table`) und opencomet (`docs/lcd.md`, `lcd_layout.md`). Belegungsbild: dl8dtl `sparmatic/docs/SparmaticComet_LCD_Segment_Belegung.jpg`. |

**Widersprüche in den Quellen:**
- Die Tastenreihenfolge im `ioinit`-Kommentar von dl8dtl passt nicht zur Bitmaske in `ReadButtons`. Die Maske (und alle anderen Repos) ergeben MENU = PB4, TIME = PB5, OK = PB6.
- Die Symbolnamen der LCD-Icons unterscheiden sich zwischen den Quellen (Batterie/Koffer, Thermometer/Batterie). Laut opencomet sind Bargraph und Icons nicht einzeln geprüft.

## Weitere Quellen

- Forum-Thread (Schaltplan, Fotos): https://www.mikrocontroller.net/topic/237375
- Wiki: https://www.mikrocontroller.net/articles/Sparmatic_Heizungsthermostate
- OpenHR20-Wiki: https://www.mikrocontroller.net/articles/Heizungssteuerung_mit_Honeywell_HR20
- ESP32 + RFM12 als OpenHR20-Master (GPL-3.0, Konzeptreferenz): https://github.com/MorpheusDe97/ESP32-OpenHR20
