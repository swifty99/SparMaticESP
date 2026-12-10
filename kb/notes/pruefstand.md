# Prüfstand — Geräte

Ports ändern sich beim Umstecken; Zuordnung immer über MAC (`esptool chip-id`).

| Rolle | Chip | MAC (Base) | Port (2026-12-10) | Config |
| --- | --- | --- | --- | --- |
| Thread Border Router | ESP32-C6FH4 rev 0.2, 4 MB | fc:01:2c:f6:45:d0 | `/dev/cu.usbmodem84301` | `firmware/esphome/spikes/otbr-c6.yaml` |
| Ziel-Funk (Spike) | ESP32-H2FH4 rev 0.1, 4 MB | 10:51:db:62:f9:59 | `/dev/cu.usbmodem84401` | `firmware/esphome/spikes/h2-sed.yaml` |
| AVR-Programmer | AVR Dragon | — | — | `avrdude -c dragon_isp` |
| Strommessung | µA-Messgerät (Jan) | — | — | — |

Werkzeuge: ESPHome 2026.11.2 (`uv tool`), avrdude 8.3 (Homebrew).
Andere am Mac hängende ESP32 (6×) und CP2102 gehören nicht zum Projekt.
