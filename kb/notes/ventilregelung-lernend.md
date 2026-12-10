# Ventilregelung, lernend — Recherche (2026-12-10)

Ziel: Regler für die neue AVR-Firmware, der selten fährt, Stellungen merkt und Raum/Heizkörper anlernt (LEDGER, Festlegungen Nachtrag). Fakten mit Quelle, Interpretation getrennt. Zahlen fremder Projekte sind deren Werte, keine Festlegung für uns.

## Fakten

**openHR20** (`src/controller.c`, LGPL ≥ 2, https://github.com/OpenHR20/OpenHR20/blob/master/src/controller.c)
- Läuft auf ATmega169 (HR20). PI ohne D-Anteil, dazu ein quadratischer P-Term; Festkomma mit Faktor 256, Fehler in 1/100 °C, auf ±12 °C begrenzt.
- Rechnet nur alle `PID_interval`·5 s oder sofort bei Sollwechsel. Anti-Windup ist aufwendig: Integrator-„Credit“, Sperre nach Soll-/Ventilwechsel, Rücknahme des Integrators, wenn der Fehler nicht fällt.
- Fahrten spart vor allem `valve_hysteresis` (kleine Änderungen werden verworfen). `valveHistory[]` ist ein Zeitverlauf, **nicht** nach Temperatur geordnet; Stellungen werden nicht gelernt.
- Boost: bei großem Sollsprung Ventil auf `valve_max`/`valve_min`, bis der Fehler unter eine Schwelle fällt.

**OpenTRV** (OTRadioLink, Apache-2.0, https://github.com/opentrv/OTRadioLink/blob/master/content/OTRadioLink/utility/OTRadValve_ModelledRadValveState.h, Konstanten in `OTRadValve_Parameters.h`)
- Takt 1/min, Temperatur in 1/16 °C, Ventil in %. Kein PID, sondern eine Regelsammlung:
  - nicht fahren, wenn sich die Temperatur schon in die richtige Richtung bewegt;
  - nach einem Öffnen das Schließen eine Zeit lang sperren und umgekehrt (`ANTISEEK_VALVE_RECLOSE/REOPEN_DELAY`);
  - Mindesthub je Korrektur (`TRV_MIN_SLEW_PC`), „glacial“ = 1 %/Tick;
  - schnell öffnen nur bei großem Fehler oder Benutzereingriff.
- Messfilter: Bei Sprüngen > 3/16 °C zwischen Minuten schaltet ein Mittelwertfilter ein. Laut Kommentar ist das typisch für einen Sensor nahe am Heizkörper.
- Bekannte Grenzen: Ventilschwellen sind feste Annahmen (`MIN_REALLY_OPEN` 15 %, `SAFER_OPEN` 50 %, `MODERATELY_OPEN` 67 %). Es gibt kein Lernen der Kennlinie. Das Band oben ist bewusst breiter, weil am Heizkörper „Überschwingen“ gemessen wird.
- Zählt die kumulierte Ventilbewegung als Maß für Batterie/Lärm; Annahme ~600 %/Tag.
- Motor: Koppelnavigation (Dead Reckoning) mit periodischer Neukalibrierung am Anschlag (`OTRadValve_CurrentSenseValveMotorDirect.h`).

**Homematic/eQ-3**
- PI-Regler. Zusätzlich lernt er je Temperaturdifferenz einen Öffnungsgrad: bei 1 K heute 30 %, morgen 17 %. Ziel ist, Nachheizen/Überheizen zu vermeiden. Der Lernstand geht beim Batteriewechsel verloren. https://media.elv.com/file/2017_06_05_hm_know_how_teil24.pdf
- Ein Wärmestau am Einbauort erfordert einen Wandthermostat (ebd.).
- „Regelalgorithmus 2.0“ (Firmware 2026): Er dosiert den Durchfluss feiner und lernt über Tage eine „Aufheizkurve“. Ziel ist das TÜV-Zertifikat für automatischen hydraulischen Abgleich. Nutzer melden träges Wiederaufheizen nach dem Lüften, eQ-3 verweist auf Boost. https://www.mobiflip.de/homematic-ip-wie-ein-update-meinen-heizkomfort-ruiniert-hat/

**Danfoss Ally / tado / Bosch**
- Ally: PID plus „adaptive learning“. Das lernt nur die Vorheizzeit aus 7 Tagen, keine Kennlinie. Eine Adaptionsfahrt hält das Ventil zuerst 60 min zu. https://assets.danfoss.com/documents/367874/AU417130778872en-000102.pdf
- Ally schätzt eine nicht beschreibbare `load_estimate` (Heizlast). Mit „radiator covered“ ignoriert es den internen Sensor, dann braucht es einen externen Sensor. https://dresden-elektronik.github.io/deconz-rest-doc/devices/danfoss/etrv0100_thermostat
- tado: nur fester Offset oder externer Sensor. https://help.tado.com/en/articles/8911726 — Ein fester Offset passt nicht, weil die Abweichung mit Außen- und Heizkörpertemperatur wandert. https://github.com/martinmeinke/tado_adaptive_offset
- Software-Abgleich bei tado und Bosch: Er lernt aus dem Aufheizverhalten den Durchflussbedarf je Heizkörper und begrenzt den Hub. Der Algorithmus ist nicht veröffentlicht. https://www.mobiflip.de/tado-startet-softwarebasierten-hydraulischen-abgleich/ , https://www.bosch-homecomfort.com/de/de/wohngebaeude/unternehmen/presse/hydraulischer-abgleich-ganz-automatisch/

**Ventilkennlinie**
- Ein Wachs-/Flüssigkeitskopf bewegt die Spindel um etwa 0,22 mm/K. Bei Soll ist das Ventil nur minimal offen. https://www.sbz-monteur.de/sites/default/files/sbzm_pdf/file_281489.pdf
- Ventile sind für einen P-Bereich von 2 K ausgelegt, das sind ca. 0,45 mm Hub. Bei vollem Hub fließt höchstens ~30 % mehr als der Nenndurchfluss (Resideo V2000FX, laut Suchauszug; PDF hier nicht abrufbar): https://homecomfort-techlit.resideo.com/emeadocuments/pim%20-%20renamed/v2000fx-pd-en0h2113ge23.pdf
- Daraus folgt: Der Regelbereich liegt im ersten halben Millimeter nach dem Öffnungspunkt, der Rest des Hubs bringt wenig.
- kv wird bei 1 K/2 K angegeben, z. B. 0,46/0,92 m³/h (DN15, ein Katalog). https://heinze.de/m2/94/65394/etc/96/46984696.pdf
- Strecke nichtlinear: Bei kleinem Durchfluss hat der Heizkörper hohe Verstärkung und große Zeitkonstante. Ein fest eingestellter TRV-Regler schwingt dann bei geringer Last; bei Volllast ist er zu träge. Abhilfe: Gain-Scheduling oder ein adaptiver Regler. Tahersima/Stoustrup/Rasmussen, CDC 2011, DOI 10.1109/CDC.2011.6161216; https://vbn.aau.dk/da/publications/eliminating-oscillations-in-trv-controlled-hydronic-radiators

**ATmega169P**: EEPROM 512 B, ≥ 100 000 Schreib-/Löschzyklen; Flash 10 000 (Datenblatt 8018, s. `sparmatic-hardware.md`). Motorstrom über Shunt an ADC2 messbar, Position über Lichtschranken-Flanken (~380 bis „zu“) (ebd.).

## Interpretation (eigene)
- Das Stellglied ist hoch nichtlinear und hat eine Totzone. Prozentregler (openHR20, OpenTRV) verschenken Auflösung im Bereich bis zum Öffnungspunkt und sind darüber zu grob. Das Lernziel Nr. 1 ist der **Öffnungspunkt in Flanken**. Danach wird in Flanken relativ zu ihm geregelt.
- Den Öffnungspunkt kann man auf zwei Wegen finden:
  - (a) Der Motorstrom steigt, wenn der Stößel den Ventilstift berührt (Federkraft). Das ist eine Hypothese, am Prüfstand messen.
  - (b) Thermisch: Ab welcher Stellung steigt die NTC-Temperatur nach einer Wartezeit? Das ist langsam, gilt aber unabhängig von der Mechanik.
- Was Batterie spart, ist das Verhalten **zwischen** den Korrekturen. Bewährt ist eine Kombination aus Totband, Trendprüfung (nicht fahren, wenn sich der Fehler schon abbaut), Sperrzeit nach jeder Fahrt (≥ Totzeit der Strecke) und Mindestschritt (OpenTRV). Ein I-Anteil erzwingt dagegen ständige Kleinkorrekturen.
- „Stellungen merken“ heißt: Haltestellung als Feedforward. Nach einem Sollwechsel oder Fenster-zu fährt der Regler direkt auf die gelernte Haltestellung, statt sie per Regler neu zu suchen. Das entspricht dem eQ-3-Lernen „Öffnung je Differenz“.
- Die Haltestellung hängt von Vorlauf- und Außentemperatur ab. Beide kennt der AVR nicht. Mögliche Ersatzgrößen:
  - Index nach einer vom ESP gelieferten Außentemperatur (falls vorhanden), sonst ein einziger gleitender Wert;
  - optional die NTC-Anstiegsrate nach dem Öffnen als Maß für den Vorlauf.
- NTC am Gerät: Während das Ventil offen ist, misst er zu warm, abhängig von Stellung und Heizdauer. Ein fester Offset reicht nicht (tado). Lernbar ist der Bias als Funktion der Stellung, aber nur mit Referenz. Den externen Ist-Wert vom ESP nutzt die Firmware dann zum Kalibrieren des Bias, nicht nur zum Ersetzen. Ohne Referenz bleibt nur ein konfigurierbarer Bias plus ein breiteres Band nach oben (OpenTRV).
- Totzeit und Anstieg pro Haltestellung lassen sich aus jedem Aufheizvorgang schätzen (Schrittantwort ist gratis). Das genügt für die Vorausschau „rechtzeitig zurücknehmen“; ein volles MPC ist nicht nötig.

## Vorschlag Stufe 1 — einfach, ohne Lernen
Zustände:
- `HALTEN`: |e| im Totband, oder e baut sich schon ab → keine Fahrt.
- `KORRIGIEREN`: ein Schritt in Flanken, Schrittweite ∝ e, mindestens Mindestschritt; danach `WARTEN`.
- `WARTEN`: Sperrzeit, Richtungsumkehr extra gesperrt.
- `ANFAHREN`: großer Sollsprung → `boost_pos` bis e < Schwelle, dann zurück auf die Haltestellung.
- `FENSTER`: Temperatursturz → zu, Wiederöffnen gesperrt.
- `ZU`: Soll unter Frostgrenze.

Messung: NTC gefiltert (gleitendes Mittel), e = Soll − (T_ntc − ntc_bias). Position in Flanken (uint16) relativ zum Öffnungspunkt aus der Konfiguration. Festkomma: Temperatur int16 in 1/16 °C oder 1/100 °C; nur Integer-Multiplikation und Shifts.
Haltestellung = letzte Stellung, bei der `HALTEN` länger als `hold_learn_min` war. Sie liegt nur im RAM (erste Form des Merkens).

## Vorschlag Stufe 2 — lernend
Gelernte Größen (EEPROM, geschrieben nur bei Änderung > Schwelle und höchstens nach `ee_write_min_interval`; Ring/Wear-Leveling; Batterie-raus-Speicherung reicht für ~10 B):
- `open_point` (uint16 Flanken): Öffnungspunkt, aus Stromanstieg und/oder thermischem Test, regelmäßig nachgelernt.
- `hold_pos[N]` (uint8 Flanken über `open_point`): Haltestellung je Außentemperatur-Bin vom ESP, sonst N = 1; Update als EMA.
- `dead_time`, `rise_rate[N]` (uint8): Totzeit und Anstieg aus Aufheizvorgängen (EMA). Daraus ergeben sich die Sperrzeit (≥ Totzeit) und der Zeitpunkt, die `ANFAHREN`-Stellung zurückzunehmen.
- `ntc_bias_a/b` (int8): Bias = a + b·Stellung, gelernt nur bei gültigem externem Ist-Wert.

Regel: Feedforward = `hold_pos[bin]`. Die Rückführung arbeitet nur noch kleine Korrekturen wie in Stufe 1 ab und aktualisiert danach `hold_pos`. Grob ~50 B RAM, < 32 B EEPROM.

## Parameter für die Konfigurationsdatei (Startwerte offen, Jan setzt)
`ctl_period`, `deadband_low`, `deadband_high` (oben breiter wegen NTC), `min_step_flanks`, `step_gain`, `lockout_min`, `reverse_lockout_min`, `boost_pos`, `boost_exit_err`, `window_drop`, `window_drop_time`, `window_lockout`, `frost_temp`, `ntc_filter_len`, `ntc_bias` (Stufe-1-Wert), `open_point_default`, `valve_max_flanks`, `hold_learn_min`, `learn_alpha` (EMA), `ee_write_min_interval`, `ee_change_thresh`, `ext_sensor_timeout`, `learn_enable` (abschaltbar), `bins_out_temp` (Grenzen). Referenz für Größenordnungen: OpenTRV-Konstanten (oben), nicht übernommen.

## Verworfen
- Klassischer PID/PI als Kern: Der I-Anteil erzwingt viele Kleinfahrten und braucht viel Anti-Windup-Logik (openHR20). Bei der nichtlinearen Strecke passt eine feste Verstärkung nicht für alle Lasten (Tahersima).
- Volles MPC/Kalman: Modell, Prognose und Matrizen sprengen Flash/RAM, und ohne Vorlauf-/Außendaten fehlt die Grundlage.
- Auf/Zu-Takten (PWM): Viele Motorfahrten pro Stunde; OpenTRV nutzt das nur für E-Heizkörper.
- Regeln in % des Gesamthubs mit festen Schwellen (OpenTRV): ignoriert den Öffnungspunkt, schlechte Auflösung im wirksamen ersten mm.
- Fester NTC-Offset als einzige Kompensation: Die Abweichung wandert mit Last (tado).
- Fuzzy/NN: zu wenig Daten, schwer prüfbar.

## Offen (Prüfstand)
- Ist der Stromanstieg am Öffnungspunkt (Stößel trifft Ventilstift) am Shunt messbar?
- Flanken pro mm (Getriebe): bestimmt die Auflösung im 0,5-mm-Regelbereich.
