/* Tasten (gegen GND, Pullup): MENU PB4, TIME PB5, OK PB6.
 * Drehgeber A PB7 / B PB0, eine Raste = halber Quadraturzyklus (dl8dtl ReadButtons).
 * Batterie-Entnahme-Erkennung PE0: low = Batterie drin. */
#include <string.h>
#include "sparsim.h"
#include "avr_ioport.h"

/* Externer Treiber am Pin. In simavr als "external" gemeldet, sonst überschreibt
 * der interne Pullup den Pegel bei jedem PORT-Schreibzugriff (avr_ioport_update_irqs). */
static uint8_t ext_mask['G' - 'A' + 1], ext_value['G' - 'A' + 1];

void inputs_pin(char port, int bit, int level)
{
	int n = port - 'A';
	ext_mask[n] |= BIT(bit);
	ext_value[n] = level ? ext_value[n] | BIT(bit) : ext_value[n] & ~BIT(bit);
	avr_ioport_external_t e = { .name = port, .mask = ext_mask[n], .value = ext_value[n] };
	avr_ioctl(avr, AVR_IOCTL_IOPORT_SET_EXTERNAL(port), &e);
	avr_raise_irq(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ(port), bit), level);
}

static avr_cycle_count_t release(avr_t *a, avr_cycle_count_t when, void *p)
{
	(void)a; (void)when;
	int bit = (int)(intptr_t)p;
	inputs_pin('B', bit, 1);
	emit("%.6f key PB%d released", sim_time(), bit);
	return 0;
}

void inputs_press(const char *key, double secs)
{
	int bit = !strcmp(key, "menu") ? 4 : !strcmp(key, "time") ? 5 : !strcmp(key, "ok") ? 6 : -1;
	if (bit < 0) {
		emit("err unbekannte Taste %s", key);
		return;
	}
	inputs_pin('B', bit, 0);
	emit("%.6f key %s pressed", sim_time(), key);
	avr_cycle_timer_register_usec(avr, (uint32_t)(secs * 1e6), release, (void *)(intptr_t)bit);
}

/* Quadraturfolge (A,B): 11 → 01 → 00 → 10 → 11 */
static const uint8_t quad[4][2] = { {1, 1}, {0, 1}, {0, 0}, {1, 0} };
static int enc_state, enc_todo;

static avr_cycle_count_t enc_tick(avr_t *a, avr_cycle_count_t when, void *p)
{
	(void)a; (void)p;
	if (!enc_todo)
		return 0;
	int dir = enc_todo > 0 ? 1 : -1;
	enc_todo -= dir;
	enc_state = (enc_state + dir + 4) & 3;
	inputs_pin('B', 7, quad[enc_state][0]);
	inputs_pin('B', 0, quad[enc_state][1]);
	return when + avr_usec_to_cycles(avr, 5000);   /* 5 ms je Flanke */
}

void inputs_encoder(int steps)
{
	int idle = enc_todo == 0;
	enc_todo += steps * 2;
	emit("%.6f encoder %+d", sim_time(), steps);
	if (idle)
		avr_cycle_timer_register(avr, 1, enc_tick, NULL);
}

/* Auflage B-014: PB1 ist Open Drain (Pull-up 47 k an VBAT). DDR und PORT beide 1
 * = push-pull high = Treiberkonflikt, sobald der ESP low zieht. */
static void portb_changed(struct avr_irq_t *irq, uint32_t v, void *p)
{
	(void)irq; (void)v; (void)p;
	static int bad;
	int now = avr->data[0x24] & avr->data[0x25] & BIT(1);   /* DDRB & PORTB */
	if (now && !bad)
		emit("%.6f fault link PB1 push-pull high (B-014: nur Open Drain)", sim_time());
	bad = now;
}

void inputs_init(void)
{
	avr_irq_t *pb = avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('B'), 0);
	avr_irq_register_notify(pb + IOPORT_IRQ_REG_PORT, portb_changed, NULL);
	avr_irq_register_notify(pb + IOPORT_IRQ_DIRECTION_ALL, portb_changed, NULL);
	for (int bit = 4; bit <= 7; bit++)
		inputs_pin('B', bit, 1);
	inputs_pin('B', 0, 1);
	inputs_pin('E', 0, 0);
}
