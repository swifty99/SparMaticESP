#pragma once
#include <stdint.h>
#include <stdbool.h>

void commission_init(void);
void commission_event(uint16_t ev);
bool commission_busy(void);          /* true: braucht Timer0/1 → Idle statt Power-Save */
