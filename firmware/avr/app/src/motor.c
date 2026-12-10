/* Stub aus dem Gerüst — Modul-Agent ersetzt (design F3). */
#include "motor.h"
#include "state.h"
#include "events.h"

void motor_init(void) {}
void motor_event(uint16_t ev) { (void)ev; }
bool motor_busy(void) { return false; }
