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
LDLIBS  += -lelf

all: build/sparsim fw

$(LIBSIM):
	$(MAKE) -C $(SIMAVR) $(SIMOPTS) RELEASE=1 libsimavr

build/sparsim: src/*.c src/*.h $(LIBSIM) | build
	$(CC) $(CFLAGS) -o $@ $(filter %.c,$^) $(LIBSIM) $(LDFLAGS) $(LDLIBS)

fw:
	$(MAKE) -C fw/blink AVR=$(dir $(AVRBIN))

build:
	mkdir -p $@

clean:
	rm -rf build

.PHONY: all fw clean
