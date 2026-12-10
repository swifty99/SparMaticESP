# Link-Protokoll AVR ↔ ESP32-H2

Recherche 2026-12-10, **unverifiziert** (Doku, Quellcode, Rechnung; nichts gemessen). Rahmen: D2 (Soft-UART PB2/PB3, 9600 Bd, PB1 Wake), D4, [adapter-hw-schnittstelle.md](adapter-hw-schnittstelle.md), Spec `avr-esp-link`.

## Fakten

**AVR (ATmega169P/PV, [doc8018 Rev. P](https://ww1.microchip.com/downloads/en/DeviceDoc/doc8018.pdf))**
- Speed Grade: 169PV 0–4 MHz ab 1,8 V, 0–8 MHz ab 2,7 V, linear dazwischen (§28.3); 169P 0–8 MHz erst ab 2,7 V. Comet-Familie: 169PV/PA ([comet-aktuelle-revision.md](comet-aktuelle-revision.md)); PA-Datenblatt nicht geprüft.
- Ab Werk interner RC 8 MHz mit CKDIV8 → 1 MHz (§8.3). RC-Genauigkeit: Werk ±10 % (3 V, 25 °C), Nutzer-Kalibrierung ±1 % bei fester Spannung/Temperatur (Tab. 28-2).
- Start-up aus Power-down/Power-save mit internem RC: 6 CK (Tab. 8-4).
- V_IH = 0,7·VCC (VCC 1,8–2,4 V), 0,6·VCC (2,4–5,5 V); interne Pull-ups 20–50 k (§28.2).
- dl8dtl `C/Makefile`: `F_CPU=8E6`. opencomet-vibe: 8 MHz RC / 2 = 4 MHz (`main.c`), Soft-UART 9600 Bd 8N1 halbduplex, Start-bit-PCINT weckt aus Power-save, Timer0 tastet in Bitmitte, während Empfang Idle-Sleep; OSCCAL-Kalibrierung gegen 32-kHz-Timer2 (`clock.c`); ASCII-Zeilen mit XOR-Prüfsumme, Host-Timeout 500 ms, 3 Wiederholungen ([Repo @42b3950](https://github.com/DavidoTek/opencomet-vibe), MIT, `docs/protocol.md`).
- Gemessen mit avr-gcc 15, `-Os`, 169P (eigener Build): opencomet `uart.o` 792 B Flash + 184 B RAM, `clock.o` 352 B, `proto.o` (ASCII-Parser) 2809 B.
- avr-libc `util/crc16.h`: `_crc8_ccitt_update` (Poly 0x07) und `_crc_ibutton_update` (0x31) vorhanden ([Doku](https://avrdudes.github.io/avr-libc/avr-libc-user-manual/group__util__crc.html)).

**ESP32-H2** (ESP-IDF master @2ef4b3a, 2026-12-09; [Sleep Modes](https://docs.espressif.com/projects/esp-idf/en/latest/esp32h2/api-reference/system/sleep_modes.html), [Power Management](https://docs.espressif.com/projects/esp-idf/en/latest/esp32h2/api-reference/system/power_management.html))
- UART-Wake (4 Modi) gibt es nur im Light Sleep und ist **ungültig mit `PM_POWER_DOWN_PERIPHERAL_IN_LIGHT_SLEEP`**; auch ohne das gilt „nicht jedes Zeichen wird empfangen“. Normaler GPIO-Wake ist mit abgeschalteter Peripherie ebenfalls nicht verfügbar (`sleep_modes.c` warnt).
- Mit abgeschalteter Peripherie bleibt **EXT1 auf GPIO 8–14** (GPIO7 nicht herausgeführt), Pegel je Pin wählbar; Signal ≥ 3 RTC-Slow-Takte halten (≈ 22 µs bei RC_SLOW 136 kHz, ≈ 92 µs bei XTAL32K) (`esp_sleep.h`, `soc_caps.h`). → GPIO10 (PB3) und GPIO11 (PB1) taugen als Wake.
- ESPHome `power_management` schaltet `power_down_peripherals` bei Light Sleep standardmäßig ein (H2 hat TOP-Domain); keine Komponente für Wake-Quellen; im Schlaf keine Interrupts, Interrupt-Latenz bis ≈ 40 µs ([Doku](https://esphome.io/components/power_management/esp32_power_management/)).
- Wake-Zeitkonstanten H2 (`port/esp32h2/private_include/pmu_param.h`): Analog 154 µs, XTAL 250 µs, REGDMA-Restore 480 µs (TOP aus), PLL 50 µs. Keine dokumentierte Gesamtlatenz.
- UART-Treiber: PM-Lock (`APB_FREQ_MAX`) nur bei TX/`wait_tx_done`, **nicht beim Empfang** (`uart.c`). ESPHome-Loop ruft Komponenten standardmäßig alle 16 ms (`application.h`).
- **Fallstrick:** Mit `ESP_SLEEP_GPIO_RESET_WORKAROUND` (Default y auf H2) setzt `uart_set_pin` für TX und RX einen **internen Sleep-Pull-up** (`uart.c`); R_PU typ. 45 k (H2-Datenblatt v1.3 Tab. 5-3). Widerspricht der Auflage „kein interner Pull-up an GPIO0/10/11“.
- ESPHome-UART (ESP-IDF) übernimmt `open_drain` am TX-Pin (`uart_component_esp_idf.cpp`, lokaler Klon 2026-07).

## Rechnung: Anstieg über 47 k Pull-up an VBAT

t = τ · ln(1 / (1 − V_th/VBAT)), τ = 47 k · C. AVR-Schwelle relativ (0,7 bzw. 0,6·VBAT), ESP-Schwelle fest 2,475 V.

| C | τ | AVR liest PB1/PB2 (VBAT 2,0 / ≥ 2,5 V) | ESP liest PB1 (VBAT 2,5 / 3,2 V) |
| --- | --- | --- | --- |
| 20 pF | 0,94 µs | 1,13 / 0,86 µs | 4,3 / 1,4 µs |
| 50 pF | 2,35 µs | 2,83 / 2,15 µs | 10,8 / 3,5 µs |
| 100 pF | 4,70 µs | 5,66 / 4,31 µs | 21,6 / 7,0 µs |

Bei VBAT < 2,475 V erreicht PB1 die ESP-Schwelle nie; PB3 (push-pull) ebenso nicht. PB3-Flanken sind schnell (kein RC).

Async-Budget (Abtastung Bitmitte, letzter Abtastpunkt Stoppbit bei 9,5 T): 9,5·|Δf|·T + t_r + Jitter < 0,5 T.
- 9600 Bd: T = 104,2 µs, t_r ≤ 5,7 µs (5,4 % T). Ohne Jitter Δf ≤ 4,7 %; mit 10 µs ISR-Jitter (10 Takte bei 1 MHz) Δf ≤ 3,7 %. Werks-RC (±10 %) reicht nicht → OSCCAL-Kalibrierung Pflicht.
- RC-Grenze allein (t_r ≤ 10 % T bei 100 pF): T ≥ 57 µs → ≤ 17,5 kBd.
- Max. F_CPU 169PV bei 2,0 V: 4 + (8/1,8)·(2,0 − 1,8) = 4,9 MHz → 8 MHz (dl8dtl) liegt unter 2,7 V außerhalb der Spezifikation, 4 MHz (opencomet) im Bereich.
- ESP-Wake-Hardware ≈ 154 + 250 + 480 + 50 ≈ 0,93 ms (Summe der Konstanten, Software-Restore und Loop-Takt kommen dazu) → AVR muss auf ESP-Bereitschaft warten, Größenordnung ms bis einige 10 ms.
- Strom während Low: VBAT/47 k ≤ 68 µA je Leitung; Ruhepegel daher immer „losgelassen“.

## Interpretation / Empfehlung

**Physik: async Soft-UART nach D2 (9600 Bd 8N1, ESP Master).** Rechnung zeigt genug Reserve; opencomet liefert erprobte Struktur (Start-bit-PCINT + Timer0 + OSCCAL). Voraussetzungen: OSCCAL gegen Timer2 vor jeder Sitzung bzw. periodisch, F_CPU ≤ 4 MHz (Festlegung F_CPU gehört zur AVR-Basis, nicht zum Link). Sync bleibt Ausweichweg (unten).

**Wake-Ablauf**
- ESP → AVR: ESP hält NO_LIGHT_SLEEP-Lock, sendet Weckbyte 0xFF (nur Startbit low) auf PB2 → PCINT weckt AVR (6 CK), AVR startet Empfänger, verwirft alles bis SOF. Pause `link_wake_gap_us`, dann Rahmen. AVR antwortet auf PB3. Erste Nachricht geht nicht verloren, weil sie nie das Weckzeichen ist.
- AVR → ESP: AVR zieht PB1 low (DDR=1, PORT=0) → EXT1 (GPIO11, low) weckt ESP → ESP nimmt Lock, sendet Weckbyte + `POLL` → AVR lässt PB1 los, antwortet mit seinen Daten. AVR sendet nie unaufgefordert → keine Kollision im Halbduplex. Ohne POLL nach `link_attn_timeout_ms`: PB1 loslassen, später mit Backoff erneut.
- ESP gibt Lock nach letzter Antwort frei. ESP pollt zusätzlich periodisch (`link_poll_interval_s`).

**Rahmen (binär):** `SOF 0x7E | LEN | TYPE | SEQ | Payload (LEN) | CRC8` (CRC-8 Poly 0x07 über LEN…Payload, `_crc8_ccitt_update`). Begründung: opencomet-ASCII-Parser allein 2,8 KB, binär mit festen Feldern deutlich kleiner (Schätzung, nicht gemessen); CRC8 erkennt Bündelfehler besser als XOR. **Weicht von D2 „Zeilenprotokoll“ ab → braucht Jans Ja**; sonst ASCII nach opencomet mit CRC statt XOR.

**Nachrichtentypen (Mindestinhalt Spec)**
- ESP→AVR: `HELLO` (Protokollversion), `POLL`, `SET` (Sollwert, Modus, Ventilvorgabe), `EXT_TEMP` (optional), `TIME` (Uhrzeit).
- AVR→ESP: `HELLO_R` (Protokoll- + AVR-FW-Version), `STATUS` (Ist-Temp, Sollwert, Modus, Ventilstellung, Batterie mV, Fehlerstatus, Flag „Ereignis offen“), `ACK` (SEQ).
- Jede ESP-Anfrage bekommt genau eine Antwort; Verbindungsaufbau = `HELLO` nach Reset/Wiederkehr.

**Fehlerbehandlung**
- CRC/Länge falsch → still verwerfen (Spec). ESP wiederholt nach `link_resp_timeout_ms` bis `link_retries` mit gleicher SEQ; AVR erkennt doppelte SEQ und schickt die letzte Antwort erneut, ohne neu anzuwenden.
- Empfänger-Timeout im AVR (Timer2-Tick) setzt Zustand zurück; Leitung dauerhaft low (z. B. ESP stromlos) → PCINT dieser Leitung sperren, später prüfen.
- Niedrige VBAT: ESP misst VBAT an GPIO1, AVR per Bandgap. Unter `link_vbat_min_mv` schaltet ESP EXT1 auf GPIO11 ab (sonst droht Dauer-Wake, weil „high“ als low gelesen wird) und AVR zieht PB1 nicht mehr; AVR regelt autonom (D4). Zusätzlich Wake-Sturm-Schutz: N Wakes ohne gültigen Rahmen → EXT1 für eine Zeit aus. CRC-Fehlerzähler im `STATUS`.
- RESET aktiv (ISP) → Link ruht, ESP sendet nichts.

**ESPHome-Seite:** eigene External Component (ohnehin nötig: EXT1-Konfiguration, NO_LIGHT_SLEEP-Lock beim Empfang, Rahmen/Climate). ESPHome-`uart` mit TX `open_drain` nutzbar, aber danach `gpio_sleep_set_pull_mode(..., GPIO_FLOATING)` für GPIO0/10/11 setzen oder Workaround abschalten (prüfen, was ESPHome erlaubt). Im Spike messen: Wake-Latenz, Pegel an GPIO0 im Schlaf.

**Ausweichweg (nicht verworfen): synchron, ESP taktet PB1.** Start/Stopp wie I²C (PB2 fällt/steigt bei PB1 high), AVR schiebt PB3 im PCINT-ISR. Vorteile: keine Baud-Genauigkeit, kein Timer0, kein OSCCAL, Thread-Interrupts dehnen nur den Takt; AVR-Code geschätzt wenige 100 B. Nachteile: ESP bit-bangt (CPU blockiert, ≈ 25 ms je 32-B-Rahmen bei 10 kHz, Schätzung), PB1 dient Takt und Attention → Arbitrierung nötig; Abweichung von D2. Wechsel, falls async im Spike zweimal scheitert.

**Verworfen**
- UART-Wake des H2: mit abgeschalteter Peripherie ungültig, erstes Zeichen nicht garantiert.
- Manchester: taktrückgewinnend, aber ESP bräuchte RMT-RX + Dekoder, AVR Timer-Decoding → mehr Code beidseitig ohne Vorteil gegenüber sync.
- HW-SPI/USART/USI am AVR: SPI braucht PB0 (Drehgeber) als SS, USART auf PE0/PE1, USI auf Port E (D2).
- AVR-Wake über PB3-Break statt PB1: möglich (GPIO10 ist EXT1), stört aber UART-RX des ESP; PB1 laut D2 frei.
- 8 MHz CPU: außerhalb Speed Grade unter 2,7 V (169PV).

## Parameter für die Konfigurationsdatei

| Name | Wert | Beleg |
| --- | --- | --- |
| `link_baud` | 9600 | D2; t_r ≤ 5,4 % T (Rechnung oben) |
| `link_frame_sof` | 0x7E | Entwurf |
| `link_crc8_poly` | 0x07, Init 0x00 | avr-libc `_crc8_ccitt_update` |
| `link_wake_byte` | 0xFF, 1 Byte | Entwurf (nur Startbit low) |
| `link_wake_gap_us` | offen | AVR-Wake + Empfängerstart bei F_CPU, messen |
| `link_attn_timeout_ms` | offen | ESP-Wake ≥ 0,93 ms HW + Loop (16 ms), messen |
| `link_resp_timeout_ms` | offen | opencomet nutzt 500 ms (Vorbild, kein Beleg) |
| `link_retries` | offen | opencomet 3 (Vorbild) |
| `link_poll_interval_s` | offen | Energiebilanz, Jan |
| `link_vbat_min_mv` | ≥ 2475 + Marge offen | H2 V_IH = 0,75·3,3 V |
| `link_osccal_interval_s` | offen | RC-Drift über VBAT/Temperatur messen |
| `link_wake_storm_max` | offen | — |
| `link_payload_max` | offen | ergibt sich aus Nachrichtentypen |
