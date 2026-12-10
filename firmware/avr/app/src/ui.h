#pragma once
#include <stdint.h>
#include <stdbool.h>

void ui_init(void);
void ui_event(uint16_t ev);
bool ui_busy(void);          /* true: braucht Timer0/1 → Idle statt Power-Save */
