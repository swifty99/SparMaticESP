# Neue AVR-Firmware (Change avr-firmware-v1). Ergebnis: ../sim/build/fw/app.elf für sparsim.
UNAME := $(shell uname)
ifeq ($(UNAME),Darwin)
 AVRBIN ?= $(shell brew --prefix avr-gcc@15)/bin/avr-
else
 AVRBIN ?= avr-
endif
SIZE   ?= $(or $(shell command -v avr-size),$(AVRBIN)size)
PY     := uv run -q --project ../sim python
GEN    := build/gen
SRC    := $(shell find src -name '*.c')
OUT    := ../sim/build/fw/app.elf
CFLAGS := -Os -g -std=gnu11 -mmcu=atmega169p -Wall -Wextra -Werror -ffunction-sections -fdata-sections \
          -I$(GEN) -Isrc
LDFLAGS:= -Wl,--gc-sections

all: $(OUT)

$(GEN)/config.h $(GEN)/cfg_rt.h: config.yaml tools/genconfig.py
	$(PY) tools/genconfig.py config.yaml $(GEN)

$(GEN)/font.h: ../sim/data/lcd-comet.json tools/genfont.py
	@mkdir -p $(GEN)
	$(PY) tools/genfont.py $< $@

lint: $(SRC) $(shell find src -name '*.h')
	$(PY) tools/lint_literals.py src

$(OUT): $(SRC) $(shell find src -name '*.h') $(GEN)/config.h $(GEN)/cfg_rt.h $(GEN)/font.h | lint
	@mkdir -p $(dir $@)
	$(AVRBIN)gcc $(CFLAGS) $(LDFLAGS) -o $@ $(SRC)
	$(SIZE) $@

clean:
	rm -rf build $(OUT)

.PHONY: all lint clean
