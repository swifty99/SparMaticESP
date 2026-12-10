/* Stub aus dem Gerüst — Modul-Agent ersetzt (design F3). */
#include "clock.h"
#include "state.h"
#include "events.h"

void clock_init(void) {}
void clock_event(uint16_t ev) { (void)ev; }
bool clock_busy(void) { return false; }
