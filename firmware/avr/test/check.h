/* Minimales Test-Gerüst für Host-Tests der Firmware-Logik (ohne AVR).
 * Eine Testdatei = ein Programm; Rückgabewert 0 = bestanden. */
#pragma once
#include <stdio.h>

static int check_failed, check_count;

#define CHECK(cond) do { check_count++; if (!(cond)) { check_failed++; \
	fprintf(stderr, "%s:%d: CHECK(%s) fehlgeschlagen\n", __FILE__, __LINE__, #cond); } } while (0)
#define CHECK_EQ(a, b) do { long long _a = (a), _b = (b); check_count++; if (_a != _b) { check_failed++; \
	fprintf(stderr, "%s:%d: %s = %lld, erwartet %lld\n", __FILE__, __LINE__, #a, _a, _b); } } while (0)
#define CHECK_DONE() (printf("%s: %d/%d ok\n", __FILE__, check_count - check_failed, check_count), check_failed != 0)
