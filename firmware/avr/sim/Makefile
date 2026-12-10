# Sparmatic-Simulator. Voraussetzung: ./fetch.sh (holt simavr nach ext/).
SIMAVR  := ext/simavr/simavr
UNAME   := $(shell uname)
ifeq ($(UNAME),Darwin)
 BREW    := $(shell brew --prefix)
 AVRBIN  := $(shell brew --prefix avr-gcc@15)/bin/avr-
 SIMOPTS := HOMEBREW_PREFIX=$(BREW) AVR=$(AVRBIN)
 CFLAGS  += -I$(BREW)/include -I$(BREW)/include/libelf
 LDFLAGS += -L$(BREW)/lib
else
 AVRBIN  := avr-
endif
SIMOBJ  := $(SIMAVR)/obj-$(shell $(CC) -dumpmachine)
LIBSIM  := $(SIMOBJ)/libsimavr.a
CFLAGS  += -O2 -g -Wall -std=gnu11 -I$(SIMAVR)/sim
LDLIBS  += -lelf -lm

all: build/sparsim fw

$(LIBSIM):
	$(MAKE) -C $(SIMAVR) $(SIMOPTS) RELEASE=1 libsimavr

build/sparsim: $(wildcard src/*.c src/*.h) $(LIBSIM) | build
	$(CC) $(CFLAGS) -o $@ $(filter %.c,$^) $(LIBSIM) $(LDFLAGS) $(LDLIBS)

fw: build/fw/comet.elf
	$(MAKE) -C fw/blink AVRGCC=$(AVRBIN)gcc
	$(MAKE) -C fw/psave AVRGCC=$(AVRBIN)gcc
	$(MAKE) -C fw/linkecho AVRGCC=$(AVRBIN)gcc
	$(MAKE) -C ../app AVRBIN=$(AVRBIN)

# dl8dtl C/ unverändert, wie im Original-Makefile (8 MHz)
build/fw/comet.elf: ext/dl8dtl/C/comet.c ext/dl8dtl/C/defines.h | build
	mkdir -p build/fw
	$(AVRBIN)gcc -Os -gdwarf-3 -std=gnu99 -mmcu=atmega169p -Iext/dl8dtl/C -Wall -Wextra -DF_CPU=8E6 -o $@ $< -lm

test: all
	uv run pytest -q
	uv run python tools/coverage.py

# lange Szenarien (slow: true, Stunden/Tage Simulationszeit)
test-slow: all
	uv run pytest -q -m slow

coverage:
	uv run python tools/coverage.py

build:
	mkdir -p $@

clean:
	rm -rf build

.PHONY: all fw test test-slow coverage clean
