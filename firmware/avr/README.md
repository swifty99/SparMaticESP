# AVR-Firmware

`app/` ist die neue Firmware (Change `openspec/changes/avr-firmware-v1`). `sim/` ist sparsim, `test/` enthält die Host-Unit-Tests.

```sh
make -C app            # config.yaml → build/gen/*.h, Lint, ../sim/build/fw/app.elf
make -C sim test       # Szenarien gegen comet (dl8dtl) und app
```

- Parameter stehen nur in `app/config.yaml`. Der Lint lehnt Zahlenliterale im Code ab (Spec `firmware-config`).
- Modulgrenzen: siehe design F3. Registerzugriffe gibt es nur in `app/src/hal/`.
- Takt 4 MHz (CLKPR). Szenarien setzen deshalb `f_cpu: 4000000`, weil simavr CLKPR nicht nachbildet.
