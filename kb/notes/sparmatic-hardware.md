# Sparmatic / Thermy — Hardware-Fakten

Eigene Zusammenfassung. Quelle, wenn nicht anders angegeben: [mikrocontroller.net – Sparmatic Heizungsthermostate](https://www.mikrocontroller.net/articles/Sparmatic_Heizungsthermostate) (abgerufen 2026-12-10; Abschnitt in Klammern). Lokale Vollkopie: `kb/_mirror/` (nicht im Repo).
Status: Literatur, nicht am eigenen Gerät verifiziert.

## Familie (Modelle)
Hersteller Eurotronic; gleiche Plattform unter mehreren Namen: Sparmatic Basic/Premium (ex Thermotronic), Zero v1/v2, Comet, Thermy (Aldi, auch „EasyHome“), Rotheigner (Hornbach, = Thermy V3). (Modelle)
Zwei Beschaltungsfamilien: (1) Zero alt, (2) Zero neu / Comet / Thermy. (Modelle)

| Modell | Bedienung | MCU | Öffnen | Debug-Zugang |
| --- | --- | --- | --- | --- |
| Zero v1 (alt) | 5 Tasten vorn | ATmega169 | Schrauben | JTAG-Pinheader hinter Batterie |
| Zero v2 (neu) | 5 Tasten oben | ATmega169PA | Rastnasen | 2×3 Testpads hinter Batteriekontakten: „+“-Seite JTAG, andere Seite ISP |
| Comet / Thermy V1.5–V2 | 3 Tasten + Drehgeber | ATmega169PV/PA | Rastnasen/Stifte | Mini-USB (ISP ohne Reset), JTAG-Pads |
| Thermy V3 / Rotheigner | 3 Tasten + Drehgeber | ATmega169PA | — | wie Zero v2, Abweichungen an Port E/F |

## Kern
- ATmega169(P)V/PA: 16 KB Flash, 1 KB SRAM, 512 B EEPROM, integrierter LCD-Treiber. (Hardware) Datenblatt: http://www.atmel.com/Images/doc8018.pdf
- 32,768-kHz-Uhrenquarz an TOSC; dient auch als LCD-Takt. (Hardware, Display)
- Temperatursensor: NTC 100 k @ 25 °C. (Hardware)
- Versorgung: 2× AA Alkali. 100-µF-Elko puffert ~2 s nach Batterieentnahme (bis 1,8 V). (Versorgung, Batterieerkennung)

## LCD
- 4 Stellen 14-Segment + Bargraph + Symbole; „neues“ Display ab Zero/Comet 2010. (Display)
- Betrieb: async Takt vom 32-kHz-Quarz, 1/3 Bias, 1/4 Duty (COM0–3), SEG0–24, Frame 128 Hz, Low-Power-Waveform. Registerwerte LCDCRB/LCDFRR/LCDCCR/LCDCRA: siehe Mirror. (Display)
- Segment-Mapping als Bild: `Datei:SparmaticComet_SegmentMapping.png`. (Display)

## Aktor
- DC-Motor, Anlauf ~1 V; 20 mA Leerlauf, 120 mA blockiert (bei 3,2 V). Ansteuerung über H-Brücke. (Stellmotor, Entwurf)
- Getriebe: 6 Stirnräder + Trapezgewindespindel auf den Ventilstößel. (Stellmotor)
- Position: Reflexlichtschranke auf erstem Zahnrad, zählt Flanken. Innerer Anschlag (offen) = Impulse bleiben aus. Äußere Endlage (zu) = Ventil, ~380 Flanken, **kein** mechanischer Anschlag → ohne Ventil fällt die Spindel heraus. (Positionserkennung)
- Motorstrom: Shunt 2,2 Ω an ADC2/PF2, Spannung per Parallel-Diode begrenzt. (Stromaufnahme)

## Batterie-Entnahme-Erkennung
- Pin E0 (ältere Generationen): 0 → 1 bei Entnahme. Im Sleep dafür Motor-Pins und Lichtschranken-Versorgung auf Eingang ohne Pull-up. (Batterieerkennung)
- 3. Generation (weiße Platine): Pin E5; Pull-up kurz einschalten, liest 1 → Batterien raus, sofort Verbraucher aus und EEPROM schreiben (Energie reicht ~10 Byte). (Batterieerkennung)

## Programmierung
- Mini-B-USB-Buchse = ISP-Signale, **kein USB**, **kein Reset**. Kabel/Stecker müssen modifiziert werden. (Programmieradapter)
- Pinbelegung umstritten: Variante 1 (1 VCC, 2 SCK?, 3 MOSI, 4 MISO?, 5 GND); Aldi-Thermy und Comet-Schaltplan mit umgekehrter Nummerierung und SCK/MISO vertauscht. → **am Gerät messen.** (Pinbelegung)
- Reset beim Zero: Pad auf Platinenrückseite (Federkontakt). (Reset)
- JTAG ab Werk aus (High Fuse 0xD9 statt 0x99) → erster Zugriff nur per ISP: Chip Erase, dann JTAGEN setzen. (JTAG)
- ISP beim ersten Kontakt ≤ 20 kHz (Werks-Takt), danach 100 kHz; Programmer muss 2,7 V Target-Spannung können. (travelrec/ISP-Verbindung)

## Bestehende Funk-Ansätze
- RFM12 per SPI als Huckepackplatine; Eagle-Dateien im Forum. (Funkmodul)
- NerdyProjects/sparmatic-zero: nRF24. openHR20: RFM12 + Verschlüsselung + Zentrale. (Firmware/Alternativ)

## Alternative Firmwares
| Projekt | Sprache | Hardware | Notiz |
| --- | --- | --- | --- |
| [dl8dtl/sparmatic](https://github.com/dl8dtl/sparmatic) (travelrec) | ASM + C-Port | Zero | PWM-Motor, Fenster-offen manuell, Batteriewarnung |
| [wjroes/OpenZero](https://github.com/wjroes/OpenZero) | C | Thermy | alle HW-Funktionen, rudimentäre Regelung |
| [NerdyProjects/sparmatic-zero](https://github.com/NerdyProjects/sparmatic-zero) | C | Thermy | PID, nRF24, eingestellt |
| [openHR20](http://openhr20.svn.sourceforge.net/viewvc/openhr20/rfmsrc/) | C | HR20, Thermy V1 | 7-Segment; neues Display bräuchte Portierung |

## Forenthreads (Detailquellen)
- https://www.mikrocontroller.net/topic/86596 — Thermotronic (2007)
- https://www.mikrocontroller.net/topic/153235 — Praktiker-Regler, Schaltplan Zero v1 (2009)
- https://www.mikrocontroller.net/topic/160462 — Alternative Firmware Zero (2009)
- https://www.mikrocontroller.net/topic/237375 — Comet / Zero v2 / Thermy (2011)
