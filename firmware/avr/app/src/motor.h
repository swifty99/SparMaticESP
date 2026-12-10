#pragma once
#include <stdint.h>
#include <stdbool.h>

void motor_init(void);
void motor_event(uint16_t ev);
bool motor_busy(void);          /* true: braucht Timer0/1 → Idle statt Power-Save */

void motor_goto(uint16_t pos);      /* Ziel in Flanken ab zu */
void motor_adapt(void);             /* Adaption neu starten */
