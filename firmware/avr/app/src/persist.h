#pragma once
#include <stdint.h>
#include <stdbool.h>

void persist_init(void);
void persist_event(uint16_t ev);
bool persist_busy(void);          /* true: braucht Timer0/1 → Idle statt Power-Save */
