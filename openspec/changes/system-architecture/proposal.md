# Proposal

## Why

Bevor Firmware, Adapterplatine und Mechanik entstehen, braucht das Projekt verbindliche Systemgrenzen: wer regelt, wie AVR und ESP32-H2 verbunden sind, wie Strom fließt und wie der AVR per Funk neue Firmware bekommt. Ohne diese Festlegung entwerfen PCB, AVR- und ESPHome-Firmware gegeneinander.

## What Changes

- Rollenverteilung AVR (ATmega169P im Comet) ↔ ESP32-H2 ↔ Home Assistant, inkl. Betriebsmodi und Verhalten ohne Funk.
- Physische und logische Verbindung AVR ↔ ESP über die ISP-Leitungen (PB1–3) + RESET.
- AVR-Programmierung durch den ESP (ISP), inkl. Erstkontakt, Verifikation, Wiederherstellbarkeit.
- Energieversorgung: 2×AA → Buck-Boost → gemeinsame 3,3-V-Schiene, Batteriemessung, Entnahme-Erkennung, Energiebudget.
- Funkanbindung: Thread (Sleepy End Device) mit ESPHome-native-API, Climate-Entity, OTA, Logs.

## Capabilities

### New Capabilities
- `device-roles`: Aufgaben von AVR, ESP und HA; Betriebsmodi; Verhalten bei Funkausfall.
- `avr-esp-link`: Leitungen, Wecken, Protokoll-Eigenschaften und Buszugriffsregeln zwischen AVR und ESP.
- `avr-programming`: Lesen, Löschen, Schreiben und Verifizieren des AVR durch den ESP.
- `power-supply`: Versorgungskette, Spannungs-/Entnahme-Überwachung, Energiebudget.
- `radio-integration`: Thread-Anbindung, HA-Entities, OTA und Diagnose über Funk.

### Modified Capabilities
(keine)

## Impact

- Legt die Anforderungen für `firmware/avr` und `firmware/esphome` fest. Elektronik entsteht in PCB-dev; deren Hardware-Infos fließen hierher.
- Grundlage: `kb/notes/` (Hardware-Fakten, Firmware-Kandidaten, ESP-ISP, Funk & Schlaf). Werte sind Literatur, Messung am Comet folgt.
