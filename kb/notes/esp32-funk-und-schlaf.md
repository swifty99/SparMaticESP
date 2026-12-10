# ESP32-H2/C6/C5 als Funkmodul: Thread/Zigbee, Schlafmodi, Energiebilanz

Recherche 2026-12-10. Status: **unverifiziert** (Literatur, Doku und PR-Texte; nichts am eigenen Aufbau gemessen).
Stand ESPHome: 2026.11.2 (stable), 2026.12.0b2 (Beta) ([Releases](https://github.com/esphome/esphome/releases)). Der lokale Klon `/Volumes/Ext1T/repos/esphome` steht auf 2026-07-20 (2026.8.0-dev) und ist damit veraltet. Die Versionsangaben unten habe ich per GitHub-API an den Release-Tags geprüft.

## Fazit / Empfehlung

1. **ESP32-H2 ist der beste Kandidat, C6 die Ausweichlösung, C5 kommt nicht in Frage.** Der H2 ist für 802.15.4 gebaut: TX bei 0 dBm 36 mA (C6 119, C5 138), RX 25 mA (C6 74, C5 78), Light-Sleep 25 µA (C6 35, C5 60). Pro Funkereignis braucht er damit etwa ein Drittel der Energie. WLAN fehlt ihm, das wird hier aber nicht gebraucht (OTA und Logs laufen über Thread, siehe §7). Alle drei verlangen **3,0–3,6 V**. Für 2×AA ist deshalb ein **Buck-Boost-Wandler Pflicht** (z.B. TPS63900, 75 nA Iq).
2. **Thread statt Zigbee.** Gemeint ist OpenThread als `MTD` mit `poll_period` (Sleepy End Device), zusammen mit `power_management` (Auto-Light-Sleep, ab 2026.11) und `api: keepalive` (ab 2026.12). HA bekommt die Entities über die native API, auch eine echte `climate`-Entity. **OTA und Logs laufen ebenfalls über Thread/IPv6.** Bei Zigbee auf dem ESP32 gibt es upstream nur sensor/binary_sensor/switch/number und **kein OTA über Zigbee**. Ein H2 mit Zigbee ließe sich also nur per Kabel aktualisieren.
3. **Kein Deep Sleep, sondern Light Sleep.** Nach jedem Deep Sleep bootet der Chip neu und muss sich wieder ins Thread-Netz einbinden, danach baut HA die API-Verbindung neu auf. Laut Community dauert das oft **12–45 s** oder länger, und Entities werden „unavailable“. Bei einem Wake alle 1–5 min ergibt das Hunderte µA bis mA im Mittel. Mit Light Sleep und SED hat Upstream auf einem C6 **≈105 µA im Mittel** gemessen (Poll alle 180 s), das Minimum lag bei ≈70 µA. Für den H2 schätze ich **≈50–70 µA** (eigene Schätzung, nicht gemessen).
4. **Machbarkeit:** Über 7 Monate braucht der C6 ≈540 mAh bei 3,3 V, der H2 geschätzt ≈250–360 mAh. Das ist etwa ⅓ bzw. ¼ der nutzbaren Energie von 2×AA. **Eine Heizperiode ist machbar**, beim C6 aber knapp, weil Motor, AVR und LCD dieselben Zellen leeren. Den größten Anteil hat der Ruhestrom im Light Sleep, nicht das Funken.
5. Offene Punkte zum Messen: die echte Light-Sleep-Grundlast auf der eigenen Platine (ohne LDO/LED/USB), ob der GPIO-Wake vom AVR im Auto-Light-Sleep funktioniert, wie stabil der H2 unter Light Sleep läuft, und wie groß die Firmware mit OpenThread und API wird. Deshalb das 4-MB-Modul nehmen.

## 1. ESPHome + OpenThread (H2/C6/C5)

| Punkt | Stand | Quelle |
| --- | --- | --- |
| Erstmals enthalten | 2025.6.0 (PR #7506, gemergt 2025-06-11; im Tag 2025.6.0 vorhanden, in 2025.5.0 nicht) | [PR #7506](https://github.com/esphome/esphome/pull/7506) |
| Chips | ESP32-C5, C6, H2, H4, H21, S31 (ESP-IDF ≥ 5.5.5), außerdem nRF52840 (Zephyr) | [Doku openthread](https://esphome.io/components/openthread/) |
| Gerätetyp | `device_type: FTD` (Standard, REED) oder `MTD` | ebd. |
| SED | `MTD` mit `poll_period > 0` → `rx-on-when-idle = false`; zur Laufzeit änderbar mit `openthread.set_poll_period` | ebd.; Code `openthread.cpp` (`mRxOnWhenIdle = poll_period_ == 0`) |
| SSED/CSL | **nicht unterstützt**, im Code steht `TODO: Add support for synchronized sleepy end devices (SSED)` (auch in 2026.12.0b2) | [openthread/__init__.py @2026.12.0b2](https://github.com/esphome/esphome/blob/2026.12.0b2/esphome/components/openthread/__init__.py) |
| OTA | funktioniert nicht, solange `poll_period > 0` ist; vorher per Action auf 0 setzen | [Doku openthread](https://esphome.io/components/openthread/) |
| WLAN gleichzeitig | `CONFLICTS_WITH = ["wifi"]` (außer Border-Router-Modus, experimentell ab 2026.11) | Code; [Blog 2026.11](https://esphome.io/changelog/2026.11.0/) |
| Weg nach HA | ESPHome **native API über IPv6/Thread**. Der Border Router ist Pflicht, die Discovery läuft über SRP/mDNS. `network: enable_ipv6: true` ist erforderlich | [Doku openthread](https://esphome.io/components/openthread/) |
| Auto-Light-Sleep | neue Komponente `power_management: - platform: esp32_power_management, enable_light_sleep: true`, **ab 2026.11.0** | [PR #12325](https://github.com/esphome/esphome/pull/12325), [Doku](https://github.com/esphome/esphome.io/blob/main/src/content/docs/components/power_management/esp32_power_management.mdx) |
| API-Keepalive | `api: keepalive:` 60 s–1 h, braucht ein aktuelles aioesphomeapi in HA, **ab 2026.12.0** (derzeit Beta) | [PR #22705](https://github.com/esphome/esphome/pull/22705) |
| Deep Sleep + Light Sleep | laut Doku nicht kombinieren: „nicht validiert, nicht getestet“ | [Doku esp32_power_management](https://github.com/esphome/esphome.io/blob/main/src/content/docs/components/power_management/esp32_power_management.mdx) |
| Wake-Quellen im Light Sleep | ESPHome bietet dafür **keine Komponente** („no companion component for wake-up sources“). Wie ein GPIO-Interrupt vom AVR das Gerät weckt, ist **ungeklärt/testen** | ebd. |
| USB | Ist ein USB-Host an USB-Serial/JTAG angeschlossen, blockiert das den Light Sleep | ebd. |
| Latenz | Befehle aus HA kommen erst beim nächsten Poll an. HA zeigt bei langem `poll_period` springende Schalter, dazu gibt es eine offene Diskussion | [Discussion #3952](https://github.com/orgs/esphome/discussions/3952) |

**Deep Sleep mit Thread in der Praxis:**
- Ein ESP32-H2 mit ESPHome 2025.7, MTD und Deep Sleep im 3-min-Takt antwortete 2–5 s nach dem Wake auf Ping. Daten kamen erst nach ≈12–26 s in HA an, das Script wartete bis zu 60 s auf `api.connected` („45 s klappt in ~80 %“). Eine 18650-Zelle war nach ≈2 Monaten leer. ([HA-Community](https://community.home-assistant.io/t/esp32-h2-thread-with-deep-sleep-for-cheap-esp32-battery-sensors/919132))
- Ein ESP32-C6 mit MTD und Deep Sleep zeigte nach jedem Wake „unavailable“-Entities, und Befehle, die während des Schlafs kamen, gingen verloren. Als Workaround wurde PM/Light Sleep empfohlen. ([HA-Community](https://community.home-assistant.io/t/esphome-thread-deep-sleep-unavailable-entities-weird-behavior/960959))
- Eine feste Zahl für die Rejoin-Zeit nach Deep Sleep habe ich nicht gefunden. Die Berichte lassen auf **Sekunden für das Thread-Attach und 10–60 s bis zur API-Verbindung** schließen (unverifiziert).

## 2. ESPHome + Zigbee (H2/C6/C5)

| Punkt | Stand | Quelle |
| --- | --- | --- |
| Upstream ESP32 | Komponente `zigbee` für ESP32 (H2, C6, C5, …) **ab 2026.5.0** (PR #11553: binary_sensor), dann sensor (#16026); esp-zigbee-sdk 2.0.5 | [PR #11553](https://github.com/esphome/esphome/pull/11553), [Doku zigbee](https://esphome.io/components/zigbee/), [Blog 2026.11](https://esphome.io/changelog/2026.11.0/) |
| Entity-Typen ESP32 | binary_sensor, sensor, switch, number, **kein climate/Thermostat-Cluster** | [Doku zigbee](https://esphome.io/components/zigbee/) |
| SED auf ESP32 | `sleepy: true`, `polling_interval` (Standard 3 s, max 1 h), **ab 2026.11.0** | [PR #20487](https://github.com/esphome/esphome/pull/20487) |
| Poll-Grenze | `polling_interval` sollte **≤ 7 s** bleiben, wenn der Koordinator das Gerät erreichen soll (z.B. für Sollwerte) | [Doku zigbee](https://esphome.io/components/zigbee/) (laut Suchergebnis-Zusammenfassung, nicht wörtlich geprüft) |
| Deep Sleep + Zigbee-Wakeup | nur nRF52 (PR #13950) | [PR #13950](https://github.com/esphome/esphome/pull/13950) |
| Reife | Doku: H2 „scheint zuverlässiger als C6“ | [Doku zigbee](https://esphome.io/components/zigbee/) |
| External luar123/zigbee_esphome | aktiv (letzter Push 2026-12-05, ~600 Sterne), SDK 2.0 (Breaking: Rejoin nötig). Beliebige Cluster/Attribute möglich, „Deep-sleep should work“, Router/SED, WLAN-Koexistenz auf C5/C6 | [Repo](https://github.com/luar123/zigbee_esphome) |
| Rejoin nach Deep Sleep (Arduino/esp-zigbee) | 12–22 s mit mehreren „Commissioning failed“-Retries (XIAO C6) | [arduino-esp32 #11328](https://github.com/espressif/arduino-esp32/discussions/11328) |

Messvergleich auf derselben Hardware (nRF52840, also **nicht ESP32**): Zigbee-SED 24,4 µA, Thread-MTD ohne API-Client 15,5 µA, Thread mit API und Standard-Keepalive 77,9 µA, Thread mit `keepalive: 5min` 17,3 µA ([PR #22705](https://github.com/esphome/esphome/pull/22705)). Für ESP32 mit Zigbee-SED habe ich **keine veröffentlichten Messwerte** gefunden.

## 3. Matter-over-Thread (ESP-Matter), kurz

- ESP-Matter unterstützt ICD (SIT/LIT) auf C6/H2 ([Espressif-Webinar-Folien](https://dl.espressif.com/public/Webinar_4_Updates_and_Developments.pdf), unverifiziert). In HA läuft das über die Matter-Integration, ESPHome entfällt dann. Die Firmware wäre eigener ESP-IDF/C++-Code.
- In einem Seeed-Forum gibt es Berichte über Verbindungsabbrüche mit Matter/Thread auf einem XIAO C6, auf dem H2 lief es stabil ([Seeed-Forum](https://forum.seeedstudio.com/t/problems-with-light-sleep-monitoring-and-battery-power-on-xiao-esp32-c6/284364)).
- Bewertung: mehr Aufwand, Commissioning und Fabric-Handling kommen dazu. Das lohnt sich nur, wenn das Gerät auch ohne HA laufen soll.

## 4. Datenblattwerte H2 vs. C6 vs. C5

Quellen: [ESP32-H2 Datasheet v1.3](https://documentation.espressif.com/esp32-h2_datasheet_en.pdf) (Tab. 5-2, 5-7, 5-8, 5-9), [ESP32-C6 Datasheet v1.6](https://documentation.espressif.com/esp32-c6_datasheet_en.pdf) (Tab. 5-2, 5-9, 5-10, 5-11), [ESP32-C5 Datasheet v1.5](https://documentation.espressif.com/esp32-c5_datasheet_en.pdf) (Tab. 5-2, 5-10, 5-11, 5-12). Gemessen bei 3,3 V und 25 °C, TX bei 100 % Duty.

| Größe | ESP32-H2 | ESP32-C6 | ESP32-C5 |
| --- | --- | --- | --- |
| Funk | 802.15.4 + BLE | 802.15.4 + BLE + WLAN 2,4 GHz | 802.15.4 + BLE + WLAN 2,4/5 GHz |
| CPU / SRAM | RISC-V 96 MHz / 320 KB (+4 KB LP) | RISC-V 160 MHz / 512 KB | RISC-V 240 MHz / 384 KB (Vorwissen, unverifiziert) |
| VDD empfohlen (min/typ/max) | 3,0 / 3,3 / 3,6 V (auch VBAT) | 3,0 / 3,3 / 3,6 V | 3,0 / 3,3 / 3,6 V |
| Deep-Sleep (RTC-Timer + LP-Mem an) | 7 µA | 7 µA | 12 µA |
| Light-Sleep, CPU/Funk/Peripherie aus | **25 µA** | 35 µA | 60 µA |
| Light-Sleep, Peripherie-Takte aus | 85 µA | 180 µA | 250 µA |
| Power-off | 1 µA | 1 µA | 2 µA |
| Modem-Sleep, CPU idle (niedrigster Takt) | 3 mA @32 MHz | 14 mA @80 MHz | 8 mA @40 MHz |
| 802.15.4 RX | **25 mA** | 74 mA | 78 mA |
| 802.15.4 TX @ 0 dBm | **36 mA** | 119 mA | 138 mA |
| 802.15.4 TX @ max | 140 mA (20 dBm) | 305 mA (20 dBm) | 337 mA (20 dBm) |
| Modul | ESP32-H2-MINI-1(-H4S), 4 MB Flash | ESP32-C6-MINI-1 u.a. | ESP32-C5-WROOM-1 u.a. |

- **Versorgung:** Das gilt auch für den H2. 2×AA Alkali (3,0 V frisch, 2,2 V am Ende) liegt die meiste Zeit **unter der Spezifikation**, also braucht auch der H2 einen Wandler. Manche Bastler betreiben ihn direkt am Akku (eine Li-Ion-Zelle mit ≥3 V, [HA-Community](https://community.home-assistant.io/t/esp32-h2-thread-with-deep-sleep-for-cheap-esp32-battery-sensors/919132)). Das lässt sich nicht auf 2×AA übertragen. Es braucht deshalb einen Buck-Boost, z.B. [TI TPS63900](https://www.ti.com/product/TPS63900): 1,8–5,5 V Eingang, 75 nA Iq, > 90 % Wirkungsgrad bei 10 µA, > 400 mA bei VIN ≥ 2 V. Pufferkondensator für TX-Spitzen vorsehen. TX-Leistung klein halten (0 dBm oder weniger).
- **Boot-/Wake-Energie:** Espressif nennt für H2/C6 keine Boot-Zeit pro Wake. Die IDF-Messanleitung enthält nur Beispielwerte eines ESP32-S3-Moduls (8,14 µA Deep Sleep, ≈24 mA aktiv) ([ESP-IDF Current Consumption Measurement](https://docs.espressif.com/projects/esp-idf/en/latest/esp32c6/api-guides/current-consumption-measurement-modules.html)). **Eigene Messung nötig.**
- **Reale C6-Messung (Upstream):** ESP32-C6 FireBeetle als OpenThread-SED, Poll alle 180 s, Main-Loop alle 30 s, 3,4 V am PPK2: **≈105 µA Mittel über 1 h, ≈70 µA zwischen den Sendungen** ([PR #12325](https://github.com/esphome/esphome/pull/12325)). In dieser Messung war die API-Keepalive-Optimierung noch nicht enthalten.
- Board-Einfluss (ESP32-H2 SuperMini): 488 µA unverändert, ≈17 µA nach Entfernen von LED/LDO/Lader ([HA-Community](https://community.home-assistant.io/t/esp32-h2-thread-with-deep-sleep-for-cheap-esp32-battery-sensors/919132)). Ein fertiges Dev-Board ist also kein Maßstab.

## 5. Grobe Energiebilanz 2×AA

Annahmen (eigene Schätzung). Die Deep-Sleep-Zeilen gelten für den C6. Beim H2 wäre RX etwa ⅓ davon, Deep Sleep bliebe aber auch dort zu teuer. 2×AA ≈ 2500 mAh bei ≈1,2 V mittlerer Zellspannung ≈ 6 Wh. Mit Buck-Boost-Wirkungsgrad ~85 % bleiben ≈ 5 Wh, das entspricht **≈ 1500 mAh bei 3,3 V**. Heizperiode ≈ 7 Monate ≈ 5100 h. Rechnerisch darf der Gesamtmittelstrom (ESP + AVR + LCD + Motor) bei 3,3 V also höchstens ≈ 290 µA betragen.

| Szenario | Annahme | ESP-Mittelstrom | mAh / 7 Monate | Machbar? |
| --- | --- | --- | --- | --- |
| A: Deep Sleep, Wake alle 5 min, native API | 15 s wach bei ~60 mA (Attach + API) | ≈ 3 mA | ≈ 15 000 | nein |
| A′: Deep Sleep, Wake alle 5 min, optimistisch | 3 s wach bei ~40 mA | ≈ 400 µA | ≈ 2 000 | nein |
| A″: wie A′, Wake jede Minute | 3 s bei 40 mA | ≈ 2 mA | ≈ 10 000 | nein |
| B: Light Sleep + SED, Poll 180 s (gemessen, PR #12325) | — | ≈ 105 µA | ≈ 540 | ja, knapp (~⅓ Budget) |
| C: wie B, Boden ≈70 µA, Keepalive 5 min, Poll 60–300 s | Schätzung | ≈ 75–90 µA | ≈ 380–460 | ja |
| D: **H2**, Light Sleep + SED, Keepalive 5 min | Schätzung: Datenblatt-Boden 25 µA (C6: 35), Funk ⅓ | ≈ 50–70 µA | ≈ 250–360 | ja, mit Reserve |

Was am meisten verbraucht:
- Bei Deep Sleep ist es die **Wachzeit pro Zyklus**: Boot, Thread-Attach, Warten auf die HA-API, alles mit RX an (74 mA). 10 s RX kosten so viel wie ~5 h Light Sleep.
- Bei Light Sleep ist es der **Ruhestrom-Boden** (C6: 35 µA laut Datenblatt, real ≈70 µA). Dazu kommen die Main-Loop-Wakes und, ohne `keepalive`, der API-Keepalive (auf nRF52 ≈62 µA, [PR #22705](https://github.com/esphome/esphome/pull/22705)). Die Polls selbst fallen kaum ins Gewicht.

## 6. Empfehlung

| Frage | Empfehlung | Begründung |
| --- | --- | --- |
| Chip | **H2**, Fallback C6 | geringster Funk- und Light-Sleep-Strom. WLAN wird nicht gebraucht, OTA läuft über Thread. Die ESPHome-Zigbee-Doku nennt den H2 „zuverlässiger als C6“. Der C5 schneidet in jeder Zahl schlechter ab |
| Thread vs. Zigbee | **Thread (MTD/SED)** | native API mit allen Entity-Typen inkl. climate, OTA und Logs über IPv6. Zigbee-ESP32-SED gibt es erst seit 2026.11, ohne Messwerte, ohne Thermostat-Cluster und ohne OTA upstream |
| Schlafmodus | **Auto-Light-Sleep** (`power_management`), kein Deep Sleep | Deep Sleep mit Rejoin und API-Aufbau verbraucht mehr Energie und erzeugt „unavailable“ in HA |
| ESPHome-Version | **≥ 2026.12.0** (Keepalive), mindestens 2026.11.0 (PM) | siehe §1 |
| Hardware | Buck-Boost (TPS63900 o.ä.) auf 3,3 V, Modul ESP32-H2-MINI-1-H4S (4 MB), keine LDO/LED/USB-UART-Last, TX ≤ 0 dBm | VDD-Minimum 3,0 V. Mit 4 MB passen zwei OTA-Slots |
| Zu messen | Light-Sleep-Boden auf eigener Platine, AVR-GPIO-Wake im Light Sleep, Stabilität, Firmwaregröße | Doku: ohne `power_down_peripherals` stürzte ein C6-Devkit nach < 1 min ab |

## 7. ESP32-H2 im Detail

| Punkt | Stand | Quelle |
| --- | --- | --- |
| ESPHome-Support | Variante `esp32h2`, nur mit **ESP-IDF** (Arduino-Unterstützung nicht geprüft). OpenThread wie beim C6 seit 2025.6.0, Zigbee seit 2026.5.0, Zigbee-SED seit 2026.11.0, PM/Light-Sleep seit 2026.11.0 | [Doku openthread](https://esphome.io/components/openthread/), [Doku zigbee](https://esphome.io/components/zigbee/), [PR #12325](https://github.com/esphome/esphome/pull/12325) |
| Deep Sleep | wird unterstützt, Wake-Pins für ext1 sind GPIO 7–14 (laut Code im lokalen Klon). Ein Nutzer brauchte 2026-01 einen Fork für H2-Deep-Sleep mit ext1 an GPIO 10. Für dieses Projekt ohnehin nicht empfohlen | `esphome/components/deep_sleep/__init__.py`; [HA-Community](https://community.home-assistant.io/t/esp32-h2-thread-with-deep-sleep-for-cheap-esp32-battery-sensors/919132) |
| Light-Sleep-Stabilität | die PM-Doku nennt H2 bei `power_down_peripherals` und Frequenzen (32-MHz-Quarz). Eigene H2-Messwerte von Upstream habe ich nicht gefunden | [Doku esp32_power_management](https://github.com/esphome/esphome.io/blob/main/src/content/docs/components/power_management/esp32_power_management.mdx) |
| Speicher | 320 KB SRAM, Flash im Modul 2 oder 4 MB. **4 MB nehmen**: zwei OTA-App-Slots plus NVS. Der AVR-Hex (ATmega169: 16 KB Flash, 512 B EEPROM) passt locker ins RAM oder in eine eigene Flash-Partition. Wie groß ESPHome mit OpenThread und API auf dem H2 wird, ist **ungemessen** | Datenblatt H2; [Sparmatic-Notiz](sparmatic-hardware.md) |
| Modul/Preis | ESP32-H2-MINI-1-H4S (4 MB, PCB-Antenne): Mouser ≈ 3,82 $ bei 1 Stück, DigiKey 3,71 $ bzw. 2,36 $ ab 1950 Stück. Das ältere `-H4` ist bei DigiKey „not recommended for new design“. LCSC: `-1U-H4` (ext. Antenne) ≈ 5,33 $ | [DigiKey H4S](https://www.digikey.com/en/products/detail/espressif-systems/ESP32-H2-MINI-1-H4S/27524837), [DigiKey H4](https://www.digikey.com/en/products/detail/espressif-systems/ESP32-H2-MINI-1-H4/21264381), [LCSC C22470215](https://lcsc.com/product-detail/image/ESP32-H2-MINI-1U-H4_C22470215.html) (Preise per Suche erfasst, Stand 2026-12, vor Bestellung prüfen) |

**OTA und Logging ohne WLAN:**
- **Thread:** Die ESPHome-Doku nennt ausdrücklich, dass OTA über Thread funktioniert. Die native API (Logs, Entities) läuft über IPv6 via Border Router, und die Discovery über SRP/mDNS ([Doku openthread](https://esphome.io/components/openthread/)). Ein Dashboard- oder CLI-Upload sollte deshalb funktionieren, sobald der HA-Host das Thread-Präfix routet (unverifiziert). Bei SED-Betrieb muss vorher `openthread.set_poll_period: 0s` gesetzt werden, z.B. über einen Schalter „OTA-Modus“. Bei 250 kbit/s und ~1,5 MB Firmware dauert ein Update grob einige Minuten (Schätzung) und kostet dabei ~25 mA RX.
- **Zigbee:** Upstream ESPHome bietet kein OTA über Zigbee. luar123 führt den ZCL-OTA-Cluster unter „Not planned“ ([Repo](https://github.com/luar123/zigbee_esphome)) und nutzt auf C5/C6 kurz WLAN für OTA. Auf dem H2 hieße Zigbee: **Update nur per USB/UART**. Das ist ein weiteres starkes Argument für Thread.
- Fallback für beide: USB-Serial/JTAG des H2 am Servicestecker. Solange ein USB-Host verbunden ist, blockiert das allerdings den Light Sleep.
