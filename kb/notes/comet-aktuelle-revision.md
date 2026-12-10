# Sparmatic Comet: aktuelle Hardware-Revision (2023–2026)

Recherche 2026-12-10 · Status: **unverifiziert** (kein eigener Teardown, keine Fotos eines Neugeräts gefunden)

## Fazit

**Kaufempfehlung: bedingt ja.** Zuerst **ein** Gerät kaufen und öffnen, erst danach weitere bestellen.

- Eurotronic führt den Sparmatic Comet weiter regulär (Art.-Nr. 700012, EAN 4260012710472). Die Doku wurde 2026 aktualisiert.
- Die äußere Hardware ist laut Doku unverändert: Mini-USB-„Programmier-Port“, Stellrad, Tasten, LCD und 2×AA.
- Ich habe **keinen** Hinweis auf eine Umstellung auf einen anderen Controller oder ASIC gefunden.
- Ich habe aber auch **keinen** Teardown eines nach ca. 2020 gekauften Comet gefunden. Ob heutige Geräte noch einen ATmega169 haben, ist daher nur plausibel, nicht belegt.
- Lock-Bits: Die Originalfirmware gilt seit 2012 als nicht auslesbar (Lock-Bits gesetzt). Per ISP kann man den Chip löschen und neu flashen. Ein Backup der Originalfirmware ist damit aber nicht möglich, ein Zurück zur Originalfirmware also ausgeschlossen.

## Belege

### Produkt ist weiter erhältlich, Hardware äußerlich gleich
- Herstellerseite https://eurotronic.org/produkte/sparmatic-comet/ (abgerufen 2026-12-10):
  - Normale Produktseite ohne Auslauf-Hinweis, mit Art.-Nr. 700012 und EAN 4260012710472.
  - Die FAQ nennt einen Mini-USB-Port nur für den Progmatic-Stick.
  - Die Download-Dateinamen tragen Datumspräfixe aus 2026: Anleitung 20260827, Konformitätserklärung 09032026, Datenblatt 29062026.
- Bedienungsanleitung „Stand 2026.08, Version 1.4 / DE“, https://eurotronic.org/wp-content/uploads/2024/06/20260827_Bedienungsanleitung_Sparmatic_Comet-DE.pdf (Text lokal extrahiert):
  - Technische Daten: EAN 4260012710472, 2×1,5 V AA, M30×1,5, LCD, 84×65×54 mm, 152 g, Hub 4,3 mm.
  - Geräteansicht mit Stellrad, Batteriefach und „Programmier-Port“, der nur für den Progmatic-Stick gedacht ist.
  - Ältere Ausgabe: 20241218_…-DE.pdf (gleiche Website).
- Nachfolger: Laut Eurotronic ist der Comet Plus (Art.-Nr. 700083) die neue Designvariante bzw. der Nachfolger, https://eurotronic.org/produkte/comet-plus/ (via Suchergebnis, 2026-12-10).
  - Der Comet Plus hat ebenfalls 3 Tasten, ein Stellrad und einen seitlichen USB-Port für den Progmatic-Stick, das Display sitzt oben, https://www.homeandsmart.de/eurotronic-comet-plus-thermostat (Artikel 2019-11-15, aktualisiert 2026-06-18).
  - Zum Controller des Comet Plus habe ich keine Quelle gefunden.
  - In einem Forenthread vom 2022-09-25 fragt jemand nach dem Progmatic-Stick für den Comet Plus, ohne Hardwaredetails; dort heißt es, der Stick sei nicht mehr erhältlich: https://www.mikrocontroller.net/topic/543470
- Händler wie Galaxus und eBay listen den Sparmatic Comet 700012 weiterhin, z. B. https://www.ebay.de/p/1204762745 und https://www.galaxus.de/en/s2/product/eurotronic-sparmatic-comet-energy-saving-thermostatic-head-programmable-thermostats-37762074 (abgerufen 2026-12-10). Lagerstand und Preis habe ich nicht geprüft.

### Controller: jüngste Belege (alle ≤ 2020)
- GitHub bakeromso/Sparmatic-Comet: eigene Firmware für den „Sparmatic Comet“ mit `MCU=atmega169` im Makefile, Flashen per avrdude, Schaltplan im Repo.
  - Commits 2020-11-25 bis 2020-12-03, letzter Push 2023-10-04: https://github.com/bakeromso/Sparmatic-Comet
  - Kaufdatum und Revision des Geräts sind nicht dokumentiert.
- danman's blog, Teardown **CometBlue** (BLE-Variante, nicht der Sparmatic Comet!), 2020-12-22: ATmega169PA + Dialog DA14580, https://blog.danman.eu/?p=1632
  - Das zeigt, dass Eurotronic 2020 in der Comet-Familie noch den ATmega169PA verbaut hat.
- dl8dtl/sparmatic: Firmware-Rewrite für Comet / Zero V2 (ATmega169), Code 2018/2019, https://github.com/dl8dtl/sparmatic
- Neuere Funkmodelle (Comet Zigbee/Z-Wave, Erscheinungsdatum 2023 laut Digitec/Galaxus; Comet WiFi; Comet (Zero) Matter) sind eigene Produktlinien. Zu ihrer Hardware habe ich nichts gefunden, für dieses Projekt sind sie nicht relevant.

### Lock-Bits / Readout / ISP (historisch, 2011–2012)
- mikrocontroller.net-Thread https://www.mikrocontroller.net/topic/237375 (Abruf funktionierte):
  - 2012-02-05: Auf die Frage, ob man die Originalsoftware auslesen kann, antwortet Knut B. mit „Nein“. Die Lock-Bits sind also gesetzt.
  - 2012-09-25: Jörg W.: Ohne gesetztes OCDEN erlaubt JTAG höchstens einen Chip-Erase.
  - 2012-09-26: Jörg W.: Neu gekaufte Comets seien offenbar frühe Produktion und hätten geschraubte statt verschweißter Gehäuse. Es gab also schon damals mechanische Varianten.
  - 2011-11-12/15: Flashen über die USB-Buchse war fehleranfällig. Bei Matthias L. lag es an der Verdrahtung: ein Randpin liegt auf GND und war versehentlich mit SCK verbunden. Direkt an die Pads gelötet funktionierte es.
  - 2011-11-09: RESET liegt nicht auf der Buchse. Workaround: ein Loch über der Buchse und ein Federdraht.
  - 2011-11-06: Encoder-Unterschiede zwischen dem Comet von 2010 und der Thermy. Den Comet von 2011 hatte der Autor noch nicht getestet.
- Wiki https://www.mikrocontroller.net/articles/Sparmatic_Heizungsthermostate (Abruf 2026-12-10, kein Änderungsdatum sichtbar):
  - ATmega169PV/PA, ab Werk JTAGEN aus (HFUSE 0xD9).
  - Zuerst per ISP einen Chip-Erase ausführen, danach lässt sich JTAG aktivieren.
  - Thermy/EasyHome-Platine „Coment 01-05“ (sic), Schaltplan „REV.0.1 COMET“, Comet-Thermy-V1.5-Fotos.
  - Comet Plus und CometBlue kommen im Wiki nicht vor.

## Offene Punkte / nicht gefunden
- Kein Teardown, keine Platinenfotos und keine Datumscodes eines 2023–2026 gekauften Sparmatic Comet.
- Keine Hinweise auf andere Platinenbezeichnungen in neuen Geräten.
- Keine Angabe zum Controller des Comet Plus.
- Ob die ISP-Belegung der Mini-USB-Buchse bei aktuellen Geräten noch der Wiki-Belegung entspricht, ist offen. Unbedingt am ersten Gerät durchmessen.
- Das technische Datenblatt (Dateiname mit 29062026) habe ich nicht gelesen.

## Empfehlung für den ersten Testkauf
1. Gehäuse öffnen und den Aufdruck des Controllers sowie Platinenlabel und Datumscode fotografieren, dann hier nachtragen.
2. Mit `avrdude -p m169 -U signature` / `-U lfuse:r -U hfuse:r -U lock:r` die Signatur, die Fuses und die Lock-Bits lesen.
3. Ein Flash-Readout wird vermutlich nur 0xFF oder Müll liefern (Lock-Bits).
4. Erst danach mehrere Geräte bestellen.
