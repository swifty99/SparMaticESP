# ESP32-C6 als ISP-Programmer für den ATmega169P(A) im Sparmatic

Recherche 2026-12-10 · Status: **unverifiziert** (Literatur/Quellcode, nichts am Gerät gemessen). Markierungen: **[belegt]** = Quelle gelesen, **[prüfen]** = aus Erinnerung oder unsicher.

## Fazit / Empfehlung

**Selbst bauen, als kleine ESPHome-External-Component mit Bit-Bang-ISP.** Eine fertige ESPHome-Komponente, die AVRs per ISP flasht, habe ich nicht gefunden. Der einzige Treffer, `npnicholson/ESPHome-AVRISP` (MIT), ist ein leeres Repo mit einem einzigen Commit (2024-12-06): https://github.com/npnicholson/ESPHome-AVRISP. Das ISP-Protokoll ist klein (ca. 10 Befehle à 4 Byte), deshalb lohnt sich kein Port eines ganzen Programmers.

- **Als Vorlage für die Programmierlogik:** Adafruit_AVRProg (MIT, Bit-Bang oder HW-SPI, Fuses, Chip-Erase, Page-Write, Verify) https://github.com/adafruit/Adafruit_AVRProg. Daneben Nick Gammons Atmega_Hex_Uploader (MIT-artig, standalone, Bit-Bang, Fuses/Lock, Hex von SD) https://github.com/nickgammon/arduino_sketches/tree/master/Atmega_Hex_Uploader.
- **Optional, falls avrdude über WLAN gewünscht:** ESP_AVRISP (ArduinoISP-Port, STK500v1 über TCP, ESP32/ESP8266, BSD-Verweis) https://github.com/lbernstone/ESP_AVRISP. Nützlich für Entwicklung und Debug, für OTA aus HA aber nicht nötig.
- **Warum Bit-Bang:** Der GP-SPI des C6 kommt rechnerisch nicht unter ca. 39–78 kHz (Begründung unten). Für den Erstkontakt reicht das nicht, deshalb Bit-Bang mit 2–5 kHz. Danach wahlweise Bit-Bang mit ca. 100 kHz oder HW-SPI.
- **OTA-Ablauf:** HA/HTTP liefert ein `.bin` (≤ 16 KB) → ESP lädt es komplett ins RAM und prüft CRC/SHA → RESET low → Programming Enable → Signatur `1E 94 05` prüfen → Chip Erase → 128 Pages schreiben → Verify → Fuses nur gegen eine Whitelist → RESET loslassen.
- **Elektrik:** ESP und AVR möglichst an **dieselbe Schiene** hängen. RESET über einen **N-MOSFET (open drain)** ziehen. Ohne gemeinsame Schiene drohen Pegel- und Back-Powering-Probleme (Abschnitt 3).
- **JTAG:** Weglassen. Es gibt keine fertige ESP-Lösung, JTAG bringt fürs Flashen nichts gegenüber ISP, und JTAGEN kostet Strom und Port-F-Pins.

## 1. Bestehende Implementierungen

| Projekt | Art | Plattform | Lizenz | Reife | Nutzbar für uns |
| --- | --- | --- | --- | --- | --- |
| [ESP8266AVRISP](https://github.com/esp8266/Arduino/tree/master/libraries/ESP8266AVRISP) (esp8266-Core) | ArduinoISP über TCP (STK500v1, `avrdude -c avrisp -P net:host:port` [prüfen]), HW-SPI (HSPI), Default 300 kHz (`AVRISP_SPI_FREQ 300e3`) | ESP8266 Arduino | BSD-Verweis (Randall Bohn / Kiril Zyapkov) | im Core gepflegt | nur als Referenz |
| [lbernstone/ESP_AVRISP](https://github.com/lbernstone/ESP_AVRISP) | dasselbe, auf ESP32 verallgemeinert | ESP32/ESP8266 Arduino | keine LICENSE-Datei, BSD-Verweis | 2 Commits (2019), 90★ | Basis, falls avrdude-over-TCP gewünscht. HW-SPI kommt nicht auf 20 kHz → SPI-Teil durch Bit-Bang ersetzen |
| [tab4moji/ESPAVRISP](https://github.com/tab4moji/ESPAVRISP) | MicroPython-Port davon, TCP-Port 328 | ESP8266/ESP32 | keine eigene | 6 Commits | nein |
| [longpth/HTTP_ESP8266AVRISP](https://github.com/longpth/HTTP_ESP8266AVRISP) | wie oben, aber per HTTP-Upload | ESP8266 | BSD-2 | 3★, 2022 | Idee: Hex per HTTP |
| [Subhajitdas298/WiFi_AVRISP](https://github.com/Subhajitdas298/WiFi_AVRISP) | WLAN-AVRISP | ESP8266 | GPL-3 | klein, nicht angesehen [prüfen] | nein (GPL) |
| [esp-link](https://github.com/jeelabs/esp-link) | WLAN-Serial-Bridge mit STK500v1-**Bootloader**-Upload (Hex per HTTP) | ESP8266 | GPL-3 [prüfen] | etabliert, alt | nein: braucht einen seriellen Bootloader, kein ISP |
| [laukik-hase/OTA_update_AVR_using_ESP32](https://github.com/laukik-hase/OTA_update_AVR_using_ESP32) | OTA über **UART/STK500-Bootloader**, nicht ISP | ESP-IDF ≥ 4.0 | MIT | 7 Commits, 52★ | ESP-IDF-Struktur als Vorlage für Webupload/Partition |
| [adafruit/Adafruit_AVRProg](https://github.com/adafruit/Adafruit_AVRProg) | Standalone-Library: Bit-Bang oder HW-SPI, `readSignature`, `eraseChip`, `readFuses/programFuses`, `writeImage`, `verifyImage`, Fuses mit 10 kHz, Flash mit 1 MHz | Arduino (Host beliebig) | MIT | 87 Commits, CI | **beste Vorlage** (ohne Timeout in `busyWait`, ohne Retry bei Programming Enable → ergänzen) |
| [nickgammon Atmega_Hex_Uploader](https://github.com/nickgammon/arduino_sketches/tree/master/Atmega_Hex_Uploader) | Standalone: Hex von SD, Fuses/Lock ändern, `USE_BIT_BANGED_SPI true`, Signaturtabelle | Arduino AVR | MIT-artig (Copyright 2012 Nick Gammon) | ausgereift (v1.37) | gute Referenz für Ablauf/Fehlerfälle |
| [sparkfun/SparkFun_AVR_ISP_Programming_Library](https://github.com/sparkfun/SparkFun_AVR_ISP_Programming_Library) | basiert auf Gammon | Arduino | LICENSE.md, Typ nicht geprüft | 12 Commits | Alternative |
| [npnicholson/ESPHome-AVRISP](https://github.com/npnicholson/ESPHome-AVRISP) | „ESPHome hosted socket-based AVR ISP“ | ESPHome | MIT | **leer** (nur README) | nein |

Was **nicht** gefunden wurde: eine ESPHome-Komponente oder ein ESP-IDF-Component, das AVRs per ISP flasht. ESPHome hat nur `update: esp32_hosted` für ESP-Koprozessoren: https://esphome.io/components/update/esp32_hosted/. Gesucht wurde per gh-Suche und Websuche, das Ergebnis ist also nicht erschöpfend.

## 2. Technik: Serial Programming ATmega169P/PA

Quellen:
- ATmega169P-Datenblatt, Kapitel „Memory Programming“ → „Serial Downloading“ / „Serial Programming Instruction Set“ / „Serial Programming Characteristics“. Produktseite: https://www.microchip.com/en-us/product/ATmega169P. Der direkte PDF-Download bei Microchip war gesperrt (403), nur die Kurzfassung ist erreichbar: https://ww1.microchip.com/downloads/en/DeviceDoc/doc8018.pdf. Kapitelnummer [prüfen].
- Die Befehls-Bitmuster und Zeiten unten stammen aus avrdude.conf (Teile `m169`, `m169p`, `m169pa`) **[belegt]**: https://github.com/avrdudes/avrdude/blob/main/src/avrdude.conf.in

**Eckdaten [belegt avrdude.conf]:** Signatur `1E 94 05` (169, 169P und 169PA gleich; 169A = `1E 94 11`). Flash 16 KB, **Page 128 Byte = 64 Wörter**, 128 Pages. EEPROM 512 B, Page 4 B. Werks-Fuses: lfuse `0x62`, hfuse `0x99`, efuse `0xFF` (Maske `0x0F`). Beim Sparmatic ab Werk hfuse `0xD9` (JTAGEN aus), siehe `sparmatic-hardware.md`.

**Befehle (4 Byte, MSB first, SPI Mode 0):**

| Funktion | Bytes | Bemerkung |
| --- | --- | --- |
| Programming Enable | `AC 53 00 00` | Byte 3 der Antwort muss `0x53` sein, sonst out of sync |
| Chip Erase | `AC 80 00 00` | löscht Flash+EEPROM (EEPROM nicht bei EESAVE), Lock-Bits zurück [prüfen] |
| Poll RDY/BSY | `F0 00 00 00` | Bit 0 der Antwort = 1 → busy |
| Load Flash Page low/high | `40 00 aa ii` / `48 00 aa ii` | aa = Wortadresse in der Page (6 Bit), **low vor high** |
| Write Flash Page | `4C ah al 00` | Wortadresse der Page |
| Read Flash low/high | `20 ah al oo` / `28 ah al oo` | Wortadresse |
| Read/Write EEPROM | `A0 0a aa oo` / `C0 0a aa ii` | |
| Read Signature | `30 00 0a oo` | a = 0..2 |
| Read lfuse/hfuse/efuse/lock | `50 00 00 oo` / `58 08 00 oo` / `50 08 00 oo` / `58 00 00 oo` | |
| Write lfuse/hfuse/efuse/lock | `AC A0 00 ii` / `AC A8 00 ii` / `AC A4 00 ii` / `AC E0 00 ii` | |

**Wartezeiten [belegt avrdude.conf, entsprechen tWD_*]:**

| Vorgang | Zeit | Parameter |
| --- | --- | --- |
| Flash-Page | 4,5 ms | tWD_FLASH |
| EEPROM | 3,6 ms bei 169P/PA, 9 ms beim alten 169 | tWD_EEPROM |
| Chip Erase | 9 ms | tWD_ERASE |
| Fuse/Lock | 4,5 ms | tWD_FUSE |

Alternativ RDY/BSY pollen. Ein Timeout gehört trotzdem dazu.

**Einstiegssequenz (Datenblatt-Algorithmus, sinngemäß; bei Gammon/Adafruit identisch umgesetzt):**
1. SCK = 0, RESET = 0.
2. Positiven RESET-Puls von ≥ 2 CPU-Takten geben.
3. **≥ 20 ms warten**: Gammon `delay(25); // wait at least 20 mS`.
4. Programming Enable senden. Kommt kein `0x53` zurück: RESET-Puls wiederholen und neu versuchen (einige Versuche).

**SCK-Grenze [belegt Microchip-ISP-Doku, Datenblatt]:** SCK-Low und SCK-High je > 2 CPU-Takte (für f_ck < 12 MHz), also **f_SCK < f_ck/4**. Kurzbeleg: https://onlinedocs.microchip.com/oxy/GUID-EE00BF20-2F37-4A8A-B685-B91173F8915D-en-US-14/GUID-27F0E9E7-8C1A-4512-9AF8-28BCBDCC86DF.html

Zu den Takten:
- **Werks-lfuse 0x62:** 8 MHz RC / CKDIV8 = 1 MHz → bis 250 kHz möglich.
- **Wiki-Wert:** Das Wiki verlangt beim Erstkontakt ≤ 20 kHz. Das deutet auf eine langsamere Takteinstellung der Original-Fuses hin. Die Ursache ist unbekannt [prüfen]. Falls die Original-Firmware den Systemtakt aus einem 32,768-kHz-Quarz bezieht, wäre die Grenze sogar < 8,2 kHz.
- **Nach Umflashen:** dl8dtl/C läuft mit `F_CPU=8E6` (CKDIV8 aus), sparmatic-zero mit 1 MHz.
- **Empfehlung:** Erstkontakt mit **≤ 4 kHz**, dann lfuse lesen und den Takt passend anheben.

**Bit-Bang bei niedrigem Takt:** Das geht problemlos. ISP ist rein synchron, und eine Untergrenze für SCK gibt es nicht. Der AVR tastet MOSI an der steigenden Flanke ab, MISO wechselt an der fallenden. Jitter durch FreeRTOS- oder WiFi-Interrupts verlängert nur einzelne Phasen, und das ist unkritisch.

Dauer grob: Flash schreiben = 16384 Load-Befehle + 128 Page-Writes, Lesen = 16384 Read-Befehle, jeweils 32 Bit pro Befehl.

| SCK | Schreiben bzw. Lesen von 16 KB |
| --- | --- |
| 4 kHz | ca. 130 s |
| 100 kHz | ca. 5 s |

In ESPHome nicht im `loop()` blockieren, die Warnung kommt ab ca. 30 ms. Stattdessen eigener FreeRTOS-Task oder Arbeit in Häppchen pro Loop.

**Warum HW-SPI nicht reicht (rechnerisch):** Der C6-GP-SPI-Teiler hat `CLKDIV_PRE` mit 4 Bit und `CLKCNT_N` mit 6 Bit, zusammen also max. ÷1024 (Registerdefinition: https://docs.rs/crate/esp32c6/0.12.0/source/src/spi2/clock.rs). Bei 80 MHz ergibt das ca. 78 kHz, bei XTAL 40 MHz ca. 39 kHz als Untergrenze [prüfen, Taktquelle].

**Fuse-Sicherheit:**
- Fuse-Schreiben nur gegen eine Whitelist (z. B. lfuse `0x62`/`0xE2`, hfuse `0x99`/`0xD9`).
- Externe Taktquelle per CKSEL oder SPIEN aus würde ISP aussperren. Rettung dann nur per HV-Parallel bzw. JTAG, falls an.
- Lock-Bits der Originalfirmware: Ob sie gesetzt sind, ist unbekannt. Gelockt liest man nur Datenmüll [prüfen].

## 3. Elektrik

- **ESP32-C6 braucht 3,0–3,6 V** [prüfen, Datenblatt https://documentation.espressif.com/esp32-c6_datasheet_en.pdf]. 2×AA mit 2,2–3,2 V reichen also nicht ohne Boost/Buck-Boost.
- **Am einfachsten:** AVR und ESP hängen an derselben geregelten 3,3-V-Schiene. Der ATmega169PV läuft von 1,8 bis 5,5 V. Dann sind keine Levelshifter nötig, und es gibt kein Back-Powering.
  - Nebeneffekt: Die Batterie-Entnahme-Erkennung und die Batteriespannungsmessung des AVR sehen dann die Boost-Spannung. Das muss im Konzept berücksichtigt werden.
- **Getrennte Schienen (AVR direkt an der Batterie, ESP am Boost):**
  - ESP-Ausgänge mit 3,3 V an einen AVR mit 2,2 V Versorgung überschreiten V_CC + 0,5 V (abs. max.) und speisen über die Clamp-Dioden in den AVR ein [prüfen, Datenblatt].
  - Umgekehrt erreicht MISO bei V_CC(AVR) = 2,2 V nicht sicher das V_IH des ESP von ca. 0,75·VDD = 2,5 V [prüfen].
  - Abhilfe: Pegelwandler mit zwei Versorgungen (z. B. 74LVC1T45/2T45 oder SN74AXC-Familie mit Ioff/Partial-Power-Down) oder zumindest Serienwiderstände von 1–4,7 kΩ.
- **Back-Powering bei stromlosem ESP:** Die GPIOs des ESP haben ESD-Dioden nach VDD. Treibt der AVR PB1–3 high, versorgt er den ESP teilweise mit. Ein interner oder externer Pull-up an RESET kann über die Diode nach unten gezogen werden, sodass der AVR im Reset hängen bleibt.
  - Gegenmittel: **RESET nur über einen N-MOSFET mit Gate-Pulldown** ziehen (ESP aus → FET sperrt).
  - ISP-Leitungen mit Serienwiderstand anbinden.
  - AVR-Firmware lässt PB1–3 als Eingänge ohne Pull-up, solange sie nicht kommuniziert. Das macht dl8dtl bereits so, abgesehen vom MOSI-Pull-up.
- **RESET:** Er liegt beim Comet nicht auf der Mini-USB-Buchse (siehe `sparmatic-hardware.md`). Der ESP braucht also einen eigenen Draht zum Reset-Pad. Interner Pull-up 30–60 kΩ [prüfen]. Ein externer 10-kΩ-Pull-up ist üblich, die Abwägung mit dem Ruhestrom ist hier unkritisch.
- **Was an PB1/PB2/PB3 hängt [belegt Quellcode, Gerät unverifiziert]:**
  - Port B trägt beim Comet/Thermy die Tasten und den Drehgeber: PB0 = „+“/Drehgeber, PB7 = „−“/Drehgeber, PB4 = Menu, PB5 = Time, PB6 = OK. Quelle: OpenZero `Controls.h` https://github.com/wjroes/OpenZero/blob/master/OpenZero/Controls/Controls.h und sparmatic-zero `bootloader.c`.
  - **PB1–3 (SCK/MOSI/MISO) sind ansonsten frei** und gehen nur auf die ISP-/Mini-USB-Buchse.
  - Das LCD nutzt Port A/C/D/G, nicht Port B [prüfen, Pinout].
  - **PB0 = SS** ist der Drehgeber. Das ist relevant für HW-SPI im AVR (Abschnitt 4).

## 4. ISP-Leitungen im Betrieb als Datenlink

Dafür gibt es **Vorbilder im Sparmatic-Umfeld [belegt]:**

- **dl8dtl/sparmatic, C-Port** (Public Domain), https://github.com/dl8dtl/sparmatic/blob/master/C/comet.c und `defines.h`: `Soft_SPI` auf PB1 = SCK, PB2 = MOSI, PB3 = MISO (Abschnitt „ExternalPeripheral“).
  - Der AVR ist Master. Er zieht MOSI zum Aufwecken der externen Peripherie auf low und schiebt dann 8 Byte Telemetrie hinaus: SetTemp, TempInt, FuzzyVal, Position, RegWay.
  - Danach geht MOSI zurück auf Eingang mit Pull-up.
  - Die Assembler-Variante enthält außerdem `RFM12_S868.inc`, also ein Funkmodul an denselben Pins.
- **NerdyProjects/sparmatic-zero** (GPLv2), https://github.com/NerdyProjects/sparmatic-zero: **Hardware-SPI** auf PB1–3 für ein nRF24L01. Dazu gibt es einen **eigenen Funk-Bootloader** (`src/bootloader/`), also Self-Programming per SPM über diese Leitungen. Der Kommentar im Code nennt PB0 = SS als Taste/Drehgeber.

**Folgerung für uns:**
- Der AVR bleibt **SPI-Master per Bit-Bang**, der ESP ist Slave. Eine Wake-Flanke auf MOSI oder eine eigene IRQ-Leitung weckt den ESP aus dem Light-/Deep-Sleep. Alternativ pollt der ESP über eine zusätzliche „Request“-Leitung.
- **HW-SPI des AVR als Slave scheidet praktisch aus:** SS = PB0 ist der Drehgeber.
- **HW-SPI als Master ist heikel:** Zieht der Drehgeber SS (als Eingang) auf low, fällt MSTR zurück in den Slave-Modus. Das ist eine bekannte AVR-Eigenschaft [prüfen, wie sparmatic-zero das löst].
- **UART auf diesen Pins:** Nur als Soft-UART. Der Hardware-USART liegt auf PE0/PE1, und PE0 ist beim Sparmatic die Batterie-Entnahme-Erkennung.
- **Kollisionsregel:** Solange der ESP RESET hält, ist der AVR still. Ansonsten müssen ESP-Pins hochohmig sein, solange der AVR treibt.

## 5. JTAG vom ESP aus (kurz)

- Gefunden habe ich nichts, das AVR-JTAG-Programmierung vom ESP aus per Bit-Bang macht. Es gibt nur Host-Tools für fertige JTAG-ICE: AVaRICE https://github.com/avrf0/avarice, avrdude `-c jtag1/jtag2`.
- Selbst bauen ginge: Die JTAG-Programmier-Instruktionen (PROG_ENABLE, PROG_COMMANDS, PROG_PAGELOAD/READ) stehen im Datenblatt-Kapitel „Programming via the JTAG Interface“.
- Der Aufwand ist aber deutlich größer als bei ISP, es gibt keinen Mehrwert fürs Flashen, und **JTAG belegt PF4–PF7 (ADC4–7)**. Ab Werk ist JTAGEN aus. Eingeschaltet kostet es Ruhestrom (Pull-ups/TAP) [prüfen].
- → Nicht verfolgen. Höchstens als Debug-Hilfe mit einem echten JTAG-ICE am Labortisch.

## Offene Punkte (am Gerät klären)
1. Original-Fuses und Lock-Bits per ISP bei ≤ 4 kHz auslesen. Daraus ergibt sich der Grund für das 20-kHz-Limit.
2. Pinbelegung der Mini-USB-Buchse (SCK/MISO vertauscht je nach Modell) und Lage des Reset-Pads messen.
3. Versorgungskonzept festlegen (gemeinsame 3,3-V-Schiene vs. getrennt). Danach Levelshifter und Back-Powering-Schutz festlegen.
