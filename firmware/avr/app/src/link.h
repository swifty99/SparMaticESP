#pragma once
#include <stdint.h>
#include <stdbool.h>

void link_init(void);
void link_event(uint16_t ev);
bool link_busy(void);          /* true: braucht Timer0/1 → Idle statt Power-Save */
