# Design

## Context

Referenzgerät Sparmatic Comet (ATmega169P, Pins siehe `kb/notes/avr-firmware-kandidaten.md`), Funk ESP32-H2 (Festlegung Jan), 2×AA. Fakten aus `kb/notes/` sind Literatur; Messung am Gerät steht aus (Tasks 1–3).

Relevante Randbedingungen:
- PB1–3 gehen nur auf die ISP-/Mini-USB-Buchse; PB0 (SS) ist der Drehgeber → HW-SPI am AVR unbrauchbar. HW-USART liegt auf PE0/PE1, PE0 ist die Entnahme-Erkennung.
- RESET liegt nicht auf der Buchse.
- Alle ESP32 brauchen 3,0–3,6 V; 2×AA fallen bis ~2,2 V.
- ESPHome: OpenThread seit 2025.6, Light Sleep (`power_management`) seit 2026.11; Deep Sleep erzwingt Thread-Rejoin (12–45 s).

## Goals / Non-Goals

**Goals:**
- Eine Architektur, gegen die AVR-Firmware, ESPHome-Komponenten und Adapterplatine unabhängig entwickelt werden können.
- Jede Festlegung mit verworfenen Alternativen, damit spätere Änderungen begründet sind.

**Non-Goals:**
- Nachrichtenformat im Detail (Change `avr-esp-protocol`).
- Elektronik der Adapterplatine: entsteht in PCB-dev. Hardware-Infos (Pins, Spannungen, Signale) kommen von dort und werden hier als Firmware-Schnittstelle übernommen.
- Regelalgorithmus (PI/Fuzzy) — Teil der AVR-Firmware.

## Decisions

### D1 AVR regelt, ESP vermittelt
AVR behält komplette Aktorik und den Regelkreis; ESP ist Funkbrücke + Programmer; HA liefert Sollwert, Modus, optional Ist-Temperatur oder Ventilstellung (Spec `device-roles`). Das ist die „Mischung“: lokale Regelung ist immer da, HA kann bis zur Ventilstellung übersteuern, mit Timeout zurück.
- Verworfen: ESP regelt (ESP müsste öfter wach sein, Gerät ohne Funk wertlos). HA regelt direkt (Funkausfall = Heizung steht).

### D2 Datenlink: Soft-UART auf PB2/PB3, 9600 Bd
- PB3 (MISO) = AVR TX → ESP RX; PB2 (MOSI) = ESP TX → AVR RX (PCINT weckt AVR). PB1 (SCK) bleibt Reserve als Wake-/Attention-Leitung.
- ESP wird über UART-/GPIO-Wake aus Light Sleep geholt; AVR sendet vor der Nachricht eine Weck-Präambel und wartet auf Bereitschaft.
- Zeilenprotokoll mit Prüfsumme nach Vorbild opencomet-vibe (MIT) → ESPHome-`uart` nutzbar.
- Verworfen: Soft-SPI mit AVR als Master (dl8dtl-Muster) — ESP als SPI-Slave im Light Sleep aufwendig, keine ESPHome-Komponente. HW-SPI/HW-USART am AVR — Pinkonflikte (PB0, PE0). Extra Leitungen — erfordern mehr Eingriffe am Comet.

### D3 ISP per Bit-Bang im ESP, AVR-Firmware im ESP-Image
- Eigene ESPHome-External-Component; Programmierlogik nach Adafruit_AVRProg (MIT). Erstkontakt ≤ 4 kHz, nach Fuse-Lesen ~100 kHz.
- AVR-Hex wird beim ESPHome-Build ins ESP-Image eingebettet. ESP-OTA bringt so automatisch die passende AVR-Version; Flashen nach Versionsvergleich, ausgelöst per HA-Button.
- Verworfen: HW-SPI des H2 (Teiler nicht tief genug für Erstkontakt). STK500 über TCP (nur Entwicklerkomfort, kein Nutzer-Update). Hex per HTTP laden (braucht Server). AVR-Bootloader (16 KB knapp, ISP ist ohnehin da). JTAG (keine Implementierung, belegt PF4–7).

### D4 Getrennte Versorgung: Comet an VBAT, ESP an eigenem 3,3-V-Wandler
Firmware-Sicht; Elektronik liegt bei PCB-dev (Änderung Jan 2026-12-10, ersetzt die gemeinsame Schiene).
- Comet bleibt unverändert an 2×AA: AVR, LCD und Motor an VBAT (2,0–3,2 V). Der Adapter greift VBAT/GND nur ab und erzeugt 3,3 V für den ESP.
- Kein Pegelwandler. Folgen für die Firmware:
  - ESP → AVR (PB2, im ISP auch PB1/SCK und MOSI) nur Open Drain; High kommt über externe Pull-ups an VBAT. Der ESP darf diese Leitungen nie push-pull high treiben. Der UART-TX läuft im Open-Drain-Modus.
  - AVR → ESP (PB3, PB1 als Wake) direkt. Unter VBAT ≈ 2,5 V ist der High-Pegel für den ESP nicht garantiert → Link dort unzuverlässig; der AVR warnt vorher und regelt danach autonom weiter.
  - RESET Open Drain über N-MOSFET.
- Batterie: AVR misst per Bandgap wie im Original, der ESP misst zusätzlich über einen schaltbaren Teiler. Entnahme erkennt der Comet selbst wie im Original.
- ISP-Takt durch Pull-up-RC begrenzt; die Obergrenze wird am Prüfstand ermittelt.
- Verworfen: gemeinsame 3,3-V-Schiene für alles (Eingriff in den Comet, Motor am Adapterwandler).

### D5 Thread-MTD mit Light Sleep
- ESPHome `openthread` als Minimal/Sleepy End Device + `power_management` (Auto-Light-Sleep), Mindestversion ESPHome 2026.11. Native API über IPv6 → Climate-Entity, OTA, Logs. Wartungsmodus setzt Poll-Periode auf 0.
- Verworfen: Zigbee (ESPHome ohne Climate und ohne OTA). Matter/ESP-IDF eigen (kein ESPHome). Deep Sleep (Rejoin).

## Risks / Trade-offs

- [Thread-SED in ESPHome jung, Light-Sleep-Strom des H2 ungemessen] → Spike auf H2-Devkit mit µA-Messung (Task 2), bevor die Platine festgelegt wird; Fallback C6.
- [Comet-Revision 2026 unbekannt, Original-FW gelockt, kein Backup] → ein Gerät, erst lesen, Fotos, dann entscheiden (Task 1).
- [Link versagt bei niedriger VBAT (< ≈ 2,5 V)] → Batteriewarnung vorher, AVR regelt autonom (D1).
- [Open-Drain + Pull-up begrenzt ISP- und UART-Flanken] → Takt am Prüfstand ermitteln.
- [Lichtschranke PE1 oder PE3] → am Gerät messen (Task 1).
- [Wake über UART verliert erstes Zeichen] → Präambel + Bereitschafts-Handshake (D2), im Spike prüfen (Task 3).

## Migration Plan

Neues Projekt, keine Migration. Original-Comet bleibt bis zum ersten Flashen unverändert; ab dann kein Rückweg zur Originalfirmware (gelockt).

## Open Questions

- Konkretes Poll-Intervall und Link-Timeout — ergeben sich aus der Energiemessung, ändern die Architektur nicht.
