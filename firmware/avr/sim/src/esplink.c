/* Link AVR ↔ ESP: Leitungsmodell PB1/PB2/PB3/RESET und ESP-Seite (Fake).
 * Elektrik: kb/notes/adapter-hw-schnittstelle.md. Alle Rechenwerte vorläufig bis zur
 * Oszi-Messung am Prototyp.
 * - PB1, PB2: Pull-up an VBAT, Kapazität C, beide Seiten Open Drain (Wired-AND).
 *   Low ideal sofort, Anstieg V(t) = VBAT·(1 − e^(−t/RC)).
 * - PB3: AVR push-pull (ideal sofort), ESP-Eingang ohne Pull-up; AVR-Eingang → Pegel hält.
 * - RESET: ESP zieht über N-MOSFET low → AVR im Reset (Anstieg beim Loslassen vernachlässigt).
 * Schwellen: ESP V_IL/V_IH gegen 3,3 V (H2-Datenblatt Tab. 5-3); zwischen beiden „x“.
 * AVR gegen VCC = VBAT, garantierte Werte ATmega169P 8018O Kap. 28.2 (S. 329):
 * VCC 1,8–2,4 V: V_IL 0,2·VCC, V_IH 0,7·VCC; 2,4–5,5 V: 0,3·VCC / 0,6·VCC.
 * Kippzeitpunkte werden als Cycle-Timer geplant, nicht pro Zyklus gerechnet. */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "sparsim.h"
#include "sim_interrupts.h"
#include "avr_ioport.h"

#define DDRB  0x24
#define PORTB 0x25

static struct {
	double c_pf, r_pu, esp_vih, esp_vil;
} L = { 50, 47e3, 2.475, 0.825 };

enum { LOW, RISE, HIGH };
static struct net {
	const char *name;
	int bit, od, report;      /* od: Open Drain mit Pull-up; report: ESP-Pegel melden */
	int esp_low, ddr, port;   /* Treiber */
	int st;                   /* LOW, RISE (ab t0), HIGH */
	avr_cycle_count_t t0;
	int esp_seen, avr_seen;   /* ESP: 0, 1, 2 = undefiniert */
	int conflict, b014;
} nets[] = {
	{ "PB1", 1, 1, 1 }, { "PB2", 2, 1, 0 }, { "PB3", 3, 0, 1 },
};
#define NNETS 3
static int inited, in_reset;

/* Ereigniswarteschlange, nach Zeit sortiert, ein simavr-Cycle-Timer für das früheste. */
enum { EV_CROSS, EV_PULL, EV_RESET };
struct ev { avr_cycle_count_t at; int kind, net, val; };
static struct ev *q;
static size_t qn, qcap;
static int in_tick;

static double tsec(avr_cycle_count_t c) { return (double)c / avr->frequency; }

static avr_cycle_count_t tick(avr_t *a, avr_cycle_count_t when, void *p);

static void rearm(void)
{
	if (in_tick)
		return;   /* tick() gibt den nächsten Termin selbst zurück */
	avr_cycle_timer_cancel(avr, tick, NULL);
	if (qn)
		avr_cycle_timer_register(avr, q[0].at > avr->cycle ? q[0].at - avr->cycle : 1, tick, NULL);
}

static void push(avr_cycle_count_t at, int kind, int net, int val)
{
	if (qn == qcap) {
		qcap = qcap ? 2 * qcap : 64;
		q = realloc(q, qcap * sizeof *q);
	}
	size_t i = qn++;
	while (i && q[i - 1].at > at) {
		q[i] = q[i - 1];
		i--;
	}
	q[i] = (struct ev){ at, kind, net, val };
}

static void drop_cross(int net)
{
	size_t j = 0;
	for (size_t i = 0; i < qn; i++)
		if (!(q[i].kind == EV_CROSS && q[i].net == net))
			q[j++] = q[i];
	qn = j;
}

static double tau(void) { return L.r_pu * L.c_pf * 1e-12; }

static double avr_vih(void) { return M.vcc < 2.4 ? 0.7 * M.vcc : 0.6 * M.vcc; }
static double avr_vil(void) { return M.vcc < 2.4 ? 0.2 * M.vcc : 0.3 * M.vcc; }

static double volt(struct net *n, avr_cycle_count_t now)
{
	if (n->st == LOW)
		return 0;
	if (n->st == HIGH)
		return M.vcc;
	return M.vcc * -expm1(-tsec(now - n->t0) / tau());
}

/* Pegel bei now setzen und künftige Schwellendurchgänge planen. */
static void apply(int k, avr_cycle_count_t now)
{
	struct net *n = &nets[k];
	double v = volt(n, now), eps = 1e-9;
	int esp = v >= L.esp_vih - eps ? 1 : v >= L.esp_vil - eps ? 2 : 0;
	if (esp != n->esp_seen) {
		n->esp_seen = esp;
		if (n->report)
			emit("%.9f esp %s=%c", tsec(now), n->name, "01x"[esp]);
	}
	if (n->od) {
		int lvl = v >= avr_vih() - eps ? 1 : v <= avr_vil() + eps ? 0 : n->avr_seen;
		if (lvl != n->avr_seen) {
			n->avr_seen = lvl;
			inputs_pin('B', n->bit, lvl);
		}
	}
	drop_cross(k);
	if (n->st == RISE) {
		double th[] = { L.esp_vil, L.esp_vih, avr_vih() };
		for (int i = 0; i < 3; i++) {
			if (th[i] >= M.vcc || v >= th[i] - eps)
				continue;   /* nie erreicht bzw. schon erreicht */
			double dt = -tau() * log1p(-th[i] / M.vcc);
			avr_cycle_count_t at = n->t0 + (avr_cycle_count_t)ceil(dt * avr->frequency);
			push(at > now ? at : now + 1, EV_CROSS, k, 0);
		}
	}
	rearm();
}

/* Treiberzustand → Leitungszustand, Konflikte melden. */
static void drive(int k, avr_cycle_count_t now)
{
	struct net *n = &nets[k];
	int pp_hi = n->ddr && n->port;
	if (n->od) {
		int low = n->esp_low || (n->ddr && !n->port);
		int conflict = pp_hi && n->esp_low;
		if (conflict && !n->conflict)
			emit("%.9f fault link %s Treiberkonflikt: AVR push-pull high, ESP zieht low", tsec(now), n->name);
		n->conflict = conflict;
		if (n->bit == 1 && pp_hi && !n->b014)
			emit("%.9f fault link PB1 push-pull high (B-014: nur Open Drain)", tsec(now));
		if (n->bit == 1)
			n->b014 = pp_hi;
		int st = low ? LOW : pp_hi ? HIGH : n->st == LOW ? RISE : n->st;
		if (st == RISE && n->st != RISE)
			n->t0 = now;
		n->st = st;
	} else if (n->ddr) {
		n->st = n->port ? HIGH : LOW;
	}
	apply(k, now);
}

static void avr_regs(uint8_t ddr, uint8_t port)
{
	for (int k = 0; k < NNETS; k++) {
		struct net *n = &nets[k];
		int d = !!(ddr & BIT(n->bit)), p = !!(port & BIT(n->bit));
		if (d != n->ddr || p != n->port) {
			n->ddr = d;
			n->port = p;
			drive(k, avr->cycle);
		}
	}
}

static void ddr_changed(struct avr_irq_t *irq, uint32_t v, void *p)
{
	(void)irq; (void)p;
	avr_regs(v, avr->data[PORTB]);   /* DDR-IRQ kommt vor dem Speichern des Registers */
}

static void port_changed(struct avr_irq_t *irq, uint32_t v, void *p)
{
	(void)irq; (void)v; (void)p;
	avr_regs(avr->data[DDRB], avr->data[PORTB]);
}

/* AVR-Reset ohne avr_reset(): der setzt Zyklenzähler und alle Cycle-Timer zurück
 * (Simulationszeit, Modelle). Register und Peripherie wie dort, Zeit läuft weiter. */
static void soft_reset(void)
{
	/* PINx behalten: externe Pegel (Tasten, Link) liegen weiter an. */
	static const uint8_t pin_reg[] = { 0x20, 0x23, 0x26, 0x29, 0x2c, 0x2f, 0x32 };
	uint8_t pins[sizeof pin_reg];
	for (size_t i = 0; i < sizeof pin_reg; i++)
		pins[i] = avr->data[pin_reg[i]];
	avr->resetting = 1;
	for (int i = 0x20; i <= avr->ioend; i++)
		avr->data[i] = 0;
	for (size_t i = 0; i < sizeof pin_reg; i++)
		avr->data[pin_reg[i]] = pins[i];
	avr->data[R_SPL] = avr->ramend & 0xff;
	avr->data[R_SPH] = avr->ramend >> 8;
	avr->pc = avr->reset_pc;
	for (int i = 0; i < 8; i++)
		avr->sreg[i] = 0;
	avr_interrupt_reset(avr);
	if (avr->reset)
		avr->reset(avr);
	for (avr_io_t *io = avr->io_port; io; io = io->next)
		if (io->reset)
			io->reset(io);
	avr->resetting = 0;
	avr_regs(0, 0);
}

static void set_reset(int on, avr_cycle_count_t now)
{
	if (on == in_reset)
		return;
	in_reset = on;
	soft_reset();
	if (on) {
		/* Halten: Schlafzustand mit I=1, damit simavr die Zeit weiterlaufen lässt;
		 * nach dem Reset ist kein Interrupt freigegeben. */
		avr->state = cpu_Sleeping;
		avr->sreg[S_I] = 1;
	} else {
		avr->state = cpu_Running;
		avr_regbit_set(avr, avr->reset_flags.extrf);
	}
	emit("%.9f esp reset %d", tsec(now), on);
}

static void handle(struct ev *e)
{
	if (e->kind == EV_CROSS) {
		apply(e->net, e->at);
	} else if (e->kind == EV_PULL) {
		nets[e->net].esp_low = e->val;
		drive(e->net, e->at);
	} else {
		set_reset(e->val, e->at);
	}
}

static avr_cycle_count_t tick(avr_t *a, avr_cycle_count_t when, void *p)
{
	(void)a; (void)p;
	in_tick = 1;
	while (qn && q[0].at <= when) {
		struct ev e = q[0];
		memmove(q, q + 1, --qn * sizeof *q);
		handle(&e);
	}
	in_tick = 0;
	return qn ? q[0].at : 0;
}

static void action(avr_cycle_count_t at, int kind, int net, int val)
{
	if (at <= avr->cycle) {
		struct ev e = { avr->cycle, kind, net, val };
		handle(&e);
		return;
	}
	push(at, kind, net, val);
	rearm();
}

static avr_cycle_count_t at_time(double t)
{
	return t < 0 ? avr->cycle : (avr_cycle_count_t)llround(t * avr->frequency);
}

static int net_index(const char *s)
{
	return !strcmp(s, "PB1") ? 0 : !strcmp(s, "PB2") ? 1 : -1;
}

/* esp pull|release PB1|PB2 [t]; esp bits PB1|PB2 <bit_s> <01…> [t]; esp reset 0|1 [t]; esp state */
void esplink_cmd(const char *line)
{
	char sub[16] = "", a[16] = "", bits[256] = "";
	double t = -1, bit_s = 0;
	sscanf(line, "%*s %15s %15s", sub, a);
	int k = net_index(a);
	if (!strcmp(sub, "pull") || !strcmp(sub, "release")) {
		sscanf(line, "%*s %*s %*s %lf", &t);
		if (k < 0)
			goto bad;
		action(at_time(t), EV_PULL, k, sub[0] == 'p');
	} else if (!strcmp(sub, "bits")) {
		if (sscanf(line, "%*s %*s %*s %lf %255s %lf", &bit_s, bits, &t) < 2 || k < 0 || bit_s <= 0)
			goto bad;
		double t0 = t < 0 ? tsec(avr->cycle) : t;
		int prev = -1;
		for (int i = 0; bits[i]; i++) {
			if (bits[i] != '0' && bits[i] != '1')
				goto bad;
			int low = bits[i] == '0';
			if (low != prev)
				action(at_time(t0 + i * bit_s), EV_PULL, k, low);
			prev = low;
		}
	} else if (!strcmp(sub, "reset")) {
		sscanf(line, "%*s %*s %*s %lf", &t);
		action(at_time(t), EV_RESET, 0, atoi(a) != 0);
	} else if (!strcmp(sub, "state")) {
		emit("%.9f esp state PB1=%c PB2=%c PB3=%c", sim_time(), "01x"[nets[0].esp_seen],
		     "01x"[nets[1].esp_seen], "01x"[nets[2].esp_seen]);
	} else {
		goto bad;
	}
	return;
bad:
	emit("err esp: %s", line);
}

int esplink_set(const char *key, const char *val)
{
	double v = strtod(val, NULL);
	if (!strcmp(key, "vbat"))
		return model_set("vcc", val);
	if (!strcmp(key, "link_c_pf"))
		L.c_pf = v;
	else if (!strcmp(key, "link_pullup_ohm"))
		L.r_pu = v;
	else if (!strcmp(key, "esp_vih"))
		L.esp_vih = v;
	else if (!strcmp(key, "esp_vil"))
		L.esp_vil = v;
	else
		return -1;
	esplink_refresh();
	return 0;
}

/* Nach Parameteränderung: Pegel neu bewerten, Durchgänge neu planen. */
void esplink_refresh(void)
{
	if (!inited)
		return;
	for (int k = 0; k < NNETS; k++)
		apply(k, avr->cycle);
}

void esplink_init(void)
{
	avr_irq_t *pb = avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('B'), 0);
	avr_irq_register_notify(pb + IOPORT_IRQ_REG_PORT, port_changed, NULL);
	avr_irq_register_notify(pb + IOPORT_IRQ_DIRECTION_ALL, ddr_changed, NULL);
	/* Start: PB1/PB2 über Pull-up geladen, PB3 offen (AVR-Eingang nach Reset) */
	for (int k = 0; k < NNETS; k++) {
		nets[k].st = nets[k].od ? HIGH : LOW;
		nets[k].esp_seen = nets[k].avr_seen = -1;
	}
	inited = 1;
	esplink_refresh();
}
