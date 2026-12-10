MCU   ?= atmega169p
F_CPU ?= 1000000
AVR   ?= $(shell command -v avr-gcc >/dev/null 2>&1 && echo || echo $(shell brew --prefix avr-gcc@15 2>/dev/null)/bin/)
OUT   := ../../build/fw
CFLAGS = -mmcu=$(MCU) -DF_CPU=$(F_CPU)UL -Os -g -Wall -Wextra -std=gnu11

$(OUT)/blink.elf: main.c | $(OUT)
	$(AVR)avr-gcc $(CFLAGS) -o $@ $<
	avr-size $@

$(OUT):
	mkdir -p $@
