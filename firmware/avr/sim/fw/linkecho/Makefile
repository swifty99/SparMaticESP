MCU    ?= atmega169p
F_CPU  ?= 8000000
AVRGCC ?= avr-gcc
OUT    := ../../build/fw
CFLAGS  = -mmcu=$(MCU) -DF_CPU=$(F_CPU)UL -Os -g -Wall -Wextra -std=gnu11

all: $(OUT)/linkecho.elf $(OUT)/linkecho-pp.elf

$(OUT)/linkecho.elf: main.c | $(OUT)
	$(AVRGCC) $(CFLAGS) -o $@ $<

$(OUT)/linkecho-pp.elf: main.c | $(OUT)
	$(AVRGCC) $(CFLAGS) -DPUSHPULL -o $@ $<

$(OUT):
	mkdir -p $@
