# Host-Tests: jede test_*.c ist ein eigenes Programm gegen reine Logikdateien
# aus ../app/src (kein hal/, kein avr/io.h). Welche Quellen ein Test braucht,
# steht in test_<name>.mk als SRC_test_<name> := ctl_logic.c learn.c
# Grund: Logik ohne Register testbar halten, je Modul eine .mk, keine Merge-Konflikte.
APP     := ../app/src
CFLAGS  += -std=gnu11 -Wall -Wextra -Werror -g -DHOST -I. -I$(APP)
TESTS   := $(patsubst %.c,build/%,$(wildcard test_*.c))

-include $(wildcard test_*.mk)

test: $(TESTS)
	@for t in $(TESTS); do ./$$t || exit 1; done

.SECONDEXPANSION:
build/%: %.c check.h $$(addprefix $(APP)/,$$(SRC_%)) | build
	$(CC) $(CFLAGS) -o $@ $< $(addprefix $(APP)/,$(SRC_$*))

build:
	mkdir -p $@

clean:
	rm -rf build

.PHONY: test clean
