/* Ereignisschleife (design F2). Reihenfolge der Module = Reihenfolge der Auswertung. */
#include <avr/interrupt.h>
#include <util/atomic.h>
#include "hal/hal.h"
#include "events.h"
#include "state.h"
#include "persist.h"
#include "clock.h"
#include "motor.h"
#include "ctl.h"
#include "ui.h"
#include "link.h"
#include "commission.h"

volatile uint16_t g_ev;
state_t g_st;

void ev_post(uint16_t e)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { g_ev |= e; }
}

static bool busy(void)
{
	return motor_busy() || link_busy() || ui_busy() || ctl_busy() || clock_busy() || commission_busy();
}

int main(void)
{
	hal_init();
	persist_init();
	clock_init();
	motor_init();
	ctl_init();
	ui_init();
	link_init();
	commission_init();
	sei();
	for (;;) {
		cli();
		uint16_t ev = g_ev;
		g_ev = 0;
		if (!ev) {
			hal_sleep(busy() ? HAL_SLEEP_IDLE : HAL_SLEEP_PSAVE);
			continue;
		}
		sei();
		clock_event(ev);
		motor_event(ev);
		ctl_event(ev);
		link_event(ev);
		commission_event(ev);
		ui_event(ev);
	}
}
