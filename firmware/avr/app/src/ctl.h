#pragma once
#include <stdint.h>
#include <stdbool.h>

void ctl_init(void);
void ctl_event(uint16_t ev);
bool ctl_busy(void);          /* true: braucht Timer0/1 → Idle statt Power-Save */

void ctl_set_target(int16_t t, bool from_link);   /* 1/100 °C; Quelle für Meldung (letzte Eingabe gewinnt) */
void ctl_set_mode(uint8_t mode);
void ctl_set_ext(int16_t t);                      /* externer Ist-Wert, startet Gültigkeitsfenster */
void ctl_set_valve(uint16_t pos);                 /* Modus ventil */
