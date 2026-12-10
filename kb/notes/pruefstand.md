# Prüfstand — Geräte

Ports ändern sich beim Umstecken; Zuordnung immer über MAC (`esptool chip-id`).

| Rolle | Chip | MAC (Base) | Port (2026-12-10) | Config |
| --- | --- | --- | --- | --- |
| Thread Border Router | ESP32-C6FH4 rev 0.2, 4 MB | fc:01:2c:f6:45:d0 | `/dev/cu.usbmodem84301` | `firmware/esphome/spikes/otbr-c6.yaml` |
| Ziel-Funk (Spike) | ESP32-H2FH4 rev 0.1, 4 MB | 10:51:db:62:f9:59 | `/dev/cu.usbmodem84401` | `firmware/esphome/spikes/h2-sed.yaml` |
| AVR-Programmer | AVR Dragon | — | — | `avrdude -c dragon_isp` |
| Strommessung | µA-Messgerät (Jan) | — | — | — |

Werkzeuge: ESPHome 2026.11.2 (`uv tool`), avrdude 8.3 (Homebrew), avr-gcc 15.3.0 (`osx-cross/avr/avr-gcc@15`, keg-only: `$(brew --prefix avr-gcc@15)/bin`), avr-binutils 2.47, avr-gdb 17.2, simavr 13d4ed3 aus Quelle (`firmware/avr/sim/fetch.sh`).
Andere am Mac hängende ESP32 (6×) und CP2102 gehören nicht zum Projekt.

## Erkenntnisse H2-Spike (2026-12-10)
- Ende-zu-Ende läuft: H2 als Thread-Child (Kanal 15, PAN 0x5A11), Mac und HA im 42er-Netz erreichen ihn über OTBR (C6, WLAN Bit4Me), mDNS per SRP, API über Thread.
- OTBR muss im selben Netz wie HA/Mac hängen, sonst kommen die IPv6-Routen (RA) nicht an.
- Hängender OpenThread-Task (InstanceLock nie frei, keine Rolle) nach Wechsel/Neustart: Ursache alter Zustand im NVS. Abhilfe: `esptool erase-flash`, dann neu flashen.
- Logger auf dem H2 explizit `hardware_uart: USB_SERIAL_JTAG`, Standard ist UART0 (kein Log am USB).
- Nach dem Flashen landet der H2 per RTS-Reset oft im Download-Modus; abstecken/anstecken startet die App. `esphome logs` über USB setzt ihn ebenfalls zurück → Port direkt lesen.
- Im Light Sleep verschwindet der USB-Port; Rückweg nur über BOOT+Replug. Hub-Port kann dabei gesperrt werden (Port neu freigeben).
- Diagnose-Config `h2-awake.yaml` (ohne Sleep, loggt Thread-Rolle alle 10 s), Minimaltest `h2-hello.yaml`.
