/* Ereigniswort (design F2): ISRs posten, main verteilt. */
#pragma once
#include <stdint.h>

enum {
	EV_TICK      = 1 << 0,  /* Timer2, CFG_SYSTEM_TICK_HZ */
	EV_SECOND    = 1 << 1,  /* von clock aus EV_TICK abgeleitet */
	EV_KEY       = 1 << 2,  /* Taste/Drehgeber: ui liest Details */
	EV_MOTOR     = 1 << 3,  /* Motor: Flanke, Stopp, Fehler */
	EV_LINK_RX   = 1 << 4,  /* vollständige Zeile empfangen */
	EV_LINK_WAKE = 1 << 5,  /* ESP weckt (PB1/PB2) */
	EV_BATT_OUT  = 1 << 6,  /* Batterieentnahme */
	EV_MEASURE   = 1 << 7,  /* neue Temperatur in g_st */
	EV_TARGET    = 1 << 8,  /* Sollwert/Modus geändert */
	EV_REPORT    = 1 << 9,  /* AVR hat etwas zu melden → link weckt ESP */
	EV_LCD_FRAME = 1 << 10,
};

extern volatile uint16_t g_ev;

static inline void ev_post_isr(uint16_t e) { g_ev |= e; }
void ev_post(uint16_t e);
