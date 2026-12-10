#pragma once
#include <stdint.h>
#include <stdbool.h>

void clock_init(void);
void clock_event(uint16_t ev);
bool clock_busy(void);          /* true: braucht Timer0/1 → Idle statt Power-Save */
