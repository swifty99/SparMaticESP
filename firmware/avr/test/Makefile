# Host-Tests: jede test_*.c ist ein eigenes Programm. Quellen der Firmware-Logik
# kommen über FW_SRC dazu, sobald sie existieren.
CFLAGS  += -std=gnu11 -Wall -Wextra -Werror -g -I. -I../src
TESTS   := $(patsubst %.c,build/%,$(wildcard test_*.c))
FW_SRC  :=

test: $(TESTS)
	@for t in $(TESTS); do ./$$t || exit 1; done

build/%: %.c check.h $(FW_SRC) | build
	$(CC) $(CFLAGS) -o $@ $< $(FW_SRC)

build:
	mkdir -p $@

clean:
	rm -rf build

.PHONY: test clean
