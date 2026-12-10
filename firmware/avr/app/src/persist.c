/* Stub aus dem Gerüst — Modul-Agent ersetzt (design F3). */
#include "persist.h"
#include "state.h"
#include "events.h"

void persist_init(void) {}
void persist_event(uint16_t ev) { (void)ev; }
bool persist_busy(void) { return false; }
