MCU   ?= atmega169p
F_CPU ?= 1000000
AVRGCC ?= avr-gcc
OUT   := ../../build/fw
CFLAGS = -mmcu=$(MCU) -DF_CPU=$(F_CPU)UL -Os -g -Wall -Wextra -std=gnu11

$(OUT)/blink.elf: main.c | $(OUT)
	$(AVRGCC) $(CFLAGS) -o $@ $<
	avr-size $@

$(OUT):
	mkdir -p $@
