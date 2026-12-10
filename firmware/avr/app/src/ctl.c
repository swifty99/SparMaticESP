/* Stub aus dem Gerüst — Modul-Agent ersetzt (design F3). */
#include "ctl.h"
#include "state.h"
#include "events.h"

void ctl_init(void) {}
void ctl_event(uint16_t ev) { (void)ev; }
bool ctl_busy(void) { return false; }
