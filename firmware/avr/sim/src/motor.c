/* Motor (H-Brücke PE6 = zu, PE7 = auf), Lichtschranke (LED PE2, Ausgang PE1/PE3)
 * und Motorstrom. Antrieb zählt nur, wenn Pin Ausgang UND high ist (DDR & PORT);
 * der Startton (Timer0, kurze Wechselpulse) bewegt daher praktisch nichts. */
#include "sparsim.h"
#include "avr_ioport.h"

enum { STOP = 0, OPEN = 1, CLOSE = 2, SHORT = 3 };
static int drive = STOP;
static double phase;          /* Bruchteil bis zum nächsten Impuls */
static double t_last;
static int sensor_level = 1;  /* Ausgang Lichtschranke: 1 = frei */
static const char *dir_name[] = { "stop", "open", "close", "short" };
static int reported = STOP;   /* zuletzt gemeldeter Zustand */
static double t_change;

/* Zustände kürzer als 2 ms (Startton) werden nicht gemeldet. */
#define SETTLE_US 2000

static int driven(int bit)
{
	return (avr->data[0x2d] & avr->data[0x2e]) >> bit & 1;   /* DDRE & PORTE */
}

static int at_end(void)
{
	return (drive == OPEN && (M.pos <= 0 || M.jam)) || (drive == CLOSE && (M.pos >= M.pos_max || M.jam));
}

double motor_current(void)
{
	if (drive != OPEN && drive != CLOSE)
		return 0;
	if (at_end())
		return M.i_stall;
	if (M.pos <= M.pos_contact)
		return M.i_free;
	double load = (double)(M.pos - M.pos_contact) / (M.pos_max - M.pos_contact);
	return M.i_free + load * (M.i_stall - M.i_free);
}

static void set_sensor(int level)
{
	if (level == sensor_level)
		return;
	sensor_level = level;
	inputs_pin('E', M.sensor_pin, level);
}

/* Fortschritt seit t_last; je Impuls eine fallende und steigende Flanke. */
static void advance(void)
{
	double now = sim_time();
	double dt = now - t_last;
	t_last = now;
	if ((drive != OPEN && drive != CLOSE) || at_end())
		return;
	phase += dt * M.pulse_hz;
	while (phase >= 1.0 && !at_end()) {
		phase -= 1.0;
		M.pos += drive == CLOSE ? 1 : -1;
	}
	if (at_end())
		phase = 0;
	/* Schlitzscheibe: erste Hälfte der Periode dunkel (low), nur bei LED an */
	set_sensor(driven(2) && phase < 0.5 ? 0 : 1);
}

static avr_cycle_count_t tick(avr_t *a, avr_cycle_count_t when, void *p)
{
	(void)a; (void)p;
	advance();
	if (drive != OPEN && drive != CLOSE)
		return 0;
	return when + avr_usec_to_cycles(avr, 1e6 / M.pulse_hz / 8);
}

static avr_cycle_count_t settled(avr_t *a, avr_cycle_count_t when, void *p)
{
	(void)a; (void)when; (void)p;
	if (drive != reported) {
		reported = drive;
		emit("%.6f motor %s pos=%d", t_change, dir_name[drive], M.pos);
	}
	return 0;
}

static void port_changed(struct avr_irq_t *irq, uint32_t v, void *p)
{
	(void)irq; (void)v; (void)p;
	advance();
	int nd = driven(7) * OPEN | driven(6) * CLOSE;
	if (!driven(2))
		set_sensor(1);
	if (nd == drive)
		return;
	if (nd == SHORT)
		emit("%.6f fault motor PE6+PE7 gleichzeitig high", sim_time());
	int was_running = drive == OPEN || drive == CLOSE;
	drive = nd;
	t_change = sim_time();
	avr_cycle_timer_cancel(avr, settled, NULL);
	avr_cycle_timer_register_usec(avr, SETTLE_US, settled, NULL);
	if (!was_running && (drive == OPEN || drive == CLOSE))
		avr_cycle_timer_register(avr, 1, tick, NULL);
}

void motor_init(void)
{
	avr_irq_t *base = avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('E'), 0);
	avr_irq_register_notify(base + IOPORT_IRQ_REG_PORT, port_changed, NULL);
	avr_irq_register_notify(base + IOPORT_IRQ_DIRECTION_ALL, port_changed, NULL);
	inputs_pin('E', M.sensor_pin, 1);
}
