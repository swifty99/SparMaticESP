# Knowledge Base — Index

Referenz für alle Arbeit. Öffentlich: eigene Notizen in `kb/notes/` mit Quell-URL. Lokal (gitignored): unveränderte Vollkopien in `kb/_mirror/`.

## Notizen
- [Sparmatic Hardware-Fakten](notes/sparmatic-hardware.md) — Modelle, MCU, LCD, Motor/Lichtschranke, Batterieerkennung, ISP/JTAG/Mini-USB, Alternativ-Firmwares.

- [Comet aktuelle Revision](notes/comet-aktuelle-revision.md) — Verfügbarkeit 2026, Controller-Belege, Lock-Bits.
- [AVR-Firmware-Kandidaten](notes/avr-firmware-kandidaten.md) — Lizenzvergleich, Comet-Pinbelegung.
- [ESP als AVR-ISP](notes/esp-avr-isp.md) — Implementierungen, Protokoll ATmega169, Elektrik.
- [Adapter-HW-Schnittstelle](notes/adapter-hw-schnittstelle.md) — Signale, Spannungen, Wake-Pins, Firmware-Auflagen.
- [simavr ATmega169P](notes/avr-simulator.md) — Abdeckung, Lücken (LCD, Timer2-async, Sleep).
- [Prüfstand](notes/pruefstand.md) — Geräte, MACs, Ports, Werkzeuge.
- [ESP32 Funk & Schlaf](notes/esp32-funk-und-schlaf.md) — H2/C6/C5, Thread/Zigbee in ESPHome, Energiebilanz.

## Primärquelle
- https://www.mikrocontroller.net/articles/Sparmatic_Heizungsthermostate — lokal: `_mirror/mikrocontroller-net/sparmatic-heizungsthermostate.md` (2026-12-10).

## Noch nicht übernommen (Quellen-Warteschlange)
| Quelle | Inhalt | Status |
| --- | --- | --- |
| https://www.mikrocontroller.net/topic/86596 | Thread Thermotronic (2007) | offen |
| https://www.mikrocontroller.net/topic/153235 | Thread Praktiker-Regler (2009), Schaltplan Zero v1, Mini-USB-Pinout | offen |
| https://www.mikrocontroller.net/topic/160462 | Thread Alternative Firmware Zero | offen |
| https://www.mikrocontroller.net/topic/237375 | Thread Comet / Zero v2 / Thermy | offen |
| https://github.com/dl8dtl/sparmatic | travelrec-Firmware (ASM + C-Port) | offen |
| https://github.com/wjroes/OpenZero | OpenZero (C, Thermy) | offen |
| https://github.com/NerdyProjects/sparmatic-zero | C, PID, nRF24 | offen |
| http://openhr20.svn.sourceforge.net/viewvc/openhr20/rfmsrc/ | OpenHR20 (RFM12, Zentrale) | offen |
| http://www.atmel.com/Images/doc8018.pdf | ATmega169P Datenblatt | offen |
| Wiki-Bilder (31 Dateien, `Datei:`-Links im Artikel) | Schaltpläne, Platinenfotos, Segment-Mapping | verlinkt, nicht gespiegelt |
