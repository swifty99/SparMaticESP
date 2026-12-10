/* sparsim — Sparmatic-Comet-Simulator auf Basis von simavr (GPL-3.0).
 * Lädt ein unverändertes ATmega169P-Image und modelliert die Comet-Peripherie.
 * Ausgabe: eine Zeile pro Ereignis, "<sim-sekunden> <quelle> <werte>".
 * Mit -i liest er Befehle zeilenweise von stdin (Protokoll: README.md). */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include <poll.h>
#include <time.h>
#include <unistd.h>
#include "sparsim.h"
#include "sim_elf.h"
#include "sim_gdb.h"
#include "avr_ioport.h"
#include "avr_timer.h"

avr_t *avr;

/* simavr @13d4ed3 registriert den Kern nicht (CONFIG_MEGA169 vs. CONFIG_MEGA169P
 * in sim_core_decl.h) → Kern direkt über sein Symbol holen. */
extern avr_kind_t mega169p;

struct model M = {
	.vcc = 3.0,
	.temp_c = 21.0,
	.ntc_r25 = 100e3,       /* kb/notes/sparmatic-hardware.md */
	.ntc_beta = 3990,       /* aus dl8dtl NTCIntTable (0 °C: 340,9 kΩ) */
	.ntc_r1 = 120e3,        /* dl8dtl Calc_Temperature: Verhältnis × 12000 */
	.shunt = 2.2,           /* kb/notes/avr-firmware-kandidaten.md */
	.i_free = 0.020,        /* vorläufig */
	.i_stall = 0.150,       /* vorläufig */
	.pulse_hz = 60,         /* vorläufig */
	.pos_max = 380,         /* kb/notes/sparmatic-hardware.md: Ventil ~380 Flanken */
	.pos_contact = 250,     /* vorläufig */
	.pos = 150,
	.sensor_pin = 1,        /* dl8dtl-C: PE1 */
};

double sim_time(void)
{
	return (double)avr->cycle / avr->frequency;
}

void emit(const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	vprintf(fmt, ap);
	va_end(ap);
	putchar('\n');
}

int model_set(const char *key, const char *val)
{
	double v = strtod(val, NULL);
	struct { const char *k; double *d; int *i; } t[] = {
		{ "vcc", &M.vcc }, { "temp", &M.temp_c }, { "ntc_r25", &M.ntc_r25 },
		{ "ntc_beta", &M.ntc_beta }, { "ntc_r1", &M.ntc_r1 }, { "shunt", &M.shunt },
		{ "i_free", &M.i_free }, { "i_stall", &M.i_stall }, { "pulse_hz", &M.pulse_hz },
		{ "pos_max", NULL, &M.pos_max }, { "pos_contact", NULL, &M.pos_contact },
		{ "pos", NULL, &M.pos }, { "sensor_pin", NULL, &M.sensor_pin },
		{ "trace_pins", NULL, &M.trace_pins }, { "tick", &M.tick }, { "jam", NULL, &M.jam },
	};
	for (size_t n = 0; n < sizeof t / sizeof *t; n++) {
		if (strcmp(key, t[n].k))
			continue;
		if (t[n].d)
			*t[n].d = v;
		else
			*t[n].i = (int)v;
		if (!strcmp(key, "vcc"))
			avr->vcc = avr->avcc = avr->aref = (uint32_t)(v * 1000 + 0.5);
		esplink_refresh();
		return 0;
	}
	return esplink_set(key, val);
}

static void pin_changed(struct avr_irq_t *irq, uint32_t value, void *param)
{
	(void)irq;
	if (M.trace_pins)
		emit("%.6f pin %s=%u", sim_time(), (const char *)param, value);
}

static void watch_port(char port)
{
	for (int bit = 0; bit < 8; bit++) {
		char *name = malloc(4);
		snprintf(name, 4, "P%c%d", port, bit);
		avr_irq_register_notify(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ(port), bit),
		                        pin_changed, name);
	}
}

/* Ohne GDB keine Echtzeit-Bremse: SLEEP springt sofort zum nächsten Ereignis. */
static avr_cycle_count_t slept;

static void sleep_fast(avr_t *a, avr_cycle_count_t how_long)
{
	(void)a;
	slept += how_long;
}

static double wall(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec + ts.tv_nsec * 1e-9;
}

/* Stoppmarke: ein SLEEP springt höchstens bis zur Zielzeit, nicht darüber hinaus. */
static avr_cycle_count_t stop_mark(avr_t *a, avr_cycle_count_t when, void *p)
{
	(void)a; (void)when; (void)p;
	return 0;
}

/* Simuliert bis zur absoluten Zeit t, höchstens bis zur Wanduhrzeit wall_end (0 = ohne);
 * 0 = CPU läuft weiter, 1 = beendet/abgestürzt. */
static int run_until(double t, double wall_end)
{
	avr_cycle_count_t target = t < 1e12 ? (avr_cycle_count_t)(t * avr->frequency + 0.5) : ~0ull;
	avr_cycle_timer_cancel(avr, stop_mark, NULL);
	if (target != ~0ull && target > avr->cycle)
		avr_cycle_timer_register(avr, target - avr->cycle, stop_mark, NULL);
	for (unsigned n = 1; avr->cycle < target; n++) {
		int state = avr_run(avr);
		sleep_wake_check();
		if (state == cpu_Done || state == cpu_Crashed) {
			emit("%.6f cpu %s pc=%04x", sim_time(), state == cpu_Done ? "done" : "crashed", avr->pc);
			return 1;
		}
		if (wall_end && !(n & 1023) && wall() > wall_end)
			break;
	}
	avr_cycle_timer_cancel(avr, stop_mark, NULL);
	return 0;
}

/* Echtzeitmodus: Simulationszeit = t0_sim + (Wanduhr - t0_wall) × factor (0 = so schnell wie möglich). */
#define RT_SLICE 0.01 /* s Wanduhr pro Rechenscheibe: so schnell werden Befehle im Lauf angenommen */
static struct {
	int on, paused;
	double factor, t0_sim, t0_wall, stop_at, next_tick;
} rt = { .stop_at = 1e300 };

static void rt_anchor(void)
{
	rt.t0_sim = sim_time();
	rt.t0_wall = wall();
}

/* Eine Scheibe Echtzeit; -1 = CPU beendet, 0 = Zielzeit erreicht, 1 = im Rückstand. */
static int rt_step(void)
{
	double now = wall();
	double target = rt.factor > 0 ? rt.t0_sim + (now - rt.t0_wall) * rt.factor : 1e300;
	if (target > rt.stop_at)
		target = rt.stop_at;
	if (sim_time() < target && run_until(target, now + RT_SLICE))
		return -1;
	if (M.tick > 0 && now >= rt.next_tick) {
		emit("%.6f time", sim_time());
		rt.next_tick = now + M.tick;
	}
	if (sim_time() >= rt.stop_at) {
		rt.paused = 1;
		rt.stop_at = 1e300;
		emit("%.6f paused", sim_time());
	}
	return sim_time() < target;
}

/* Ein Befehl; 1 = Ende (quit oder CPU beendet). */
static int command(const char *line)
{
	char cmd[32] = "", a[64] = "", b[64] = "";
	if (sscanf(line, "%31s %63s %63s", cmd, a, b) < 1 || cmd[0] == '#')
		return 0;
	{ /* Block hält die Einrückung des früheren Schleifenrumpfs (kleiner Diff) */
		if (!strcmp(cmd, "run")) {
			if (rt.on) {
				rt.stop_at = sim_time() + strtod(a, NULL);
				rt.paused = 0;
				rt_anchor();
			} else if (run_until(sim_time() + strtod(a, NULL), 0)) {
				return 1;
			}
		} else if (!strcmp(cmd, "realtime")) {
			if (!strcmp(a, "off")) {
				rt.on = 0;
			} else if (!strcmp(a, "max") || strtod(a, NULL) > 0) {
				rt.on = 1;
				rt.factor = strcmp(a, "max") ? strtod(a, NULL) : 0;
				rt_anchor();
			} else {
				emit("err Faktor %s", a);
				return 0;
			}
		} else if (!strcmp(cmd, "pause")) {
			rt.paused = 1;
		} else if (!strcmp(cmd, "resume")) {
			rt.paused = 0;
			rt_anchor();
		} else if (!strcmp(cmd, "set")) {
			if (model_set(a, b))
				emit("err unbekannter Parameter %s", a);
		} else if (!strcmp(cmd, "press")) {
			inputs_press(a, b[0] ? strtod(b, NULL) : 0.2);
		} else if (!strcmp(cmd, "enc")) {
			inputs_encoder(atoi(a));
		} else if (!strcmp(cmd, "pin") && strlen(a) == 3 && a[0] == 'P') {
			inputs_pin(a[1], a[2] - '0', atoi(b));
		} else if (!strcmp(cmd, "lcd")) {
			lcd_dump();
		} else if (!strcmp(cmd, "peek")) {
			unsigned addr = strtoul(a, NULL, 0), n = b[0] ? strtoul(b, NULL, 0) : 1;
			char hex[3 * 64 + 1] = "";
			for (unsigned i = 0; i < n && i < 64 && addr + i <= avr->ramend; i++)
				snprintf(hex + 3 * i, 4, " %02x", avr->data[addr + i]);
			emit("%.6f peek 0x%03x%s", sim_time(), addr, hex);
		} else if (!strcmp(cmd, "stats")) {
			emit("%.6f stats cycles=%llu slept=%llu frozen=%llu", sim_time(),
			     (unsigned long long)avr->cycle, (unsigned long long)slept,
			     (unsigned long long)sleep_frozen_cycles);
		} else if (!strcmp(cmd, "pos")) {
			emit("%.6f pos %d max=%d contact=%d", sim_time(), M.pos, M.pos_max, M.pos_contact);
		} else if (!strcmp(cmd, "esp")) {
			esplink_cmd(line);
		} else if (!strcmp(cmd, "quit")) {
			return 1;
		} else {
			emit("err unbekannter Befehl %s", cmd);
			return 0;
		}
	}
	emit("ok %.6f", sim_time());
	return 0;
}

/* Liest Befehle zeilenweise (poll statt stdio-Puffer), damit sie auch im Echtzeitlauf ankommen. */
static void command_loop(void)
{
	char buf[4096];
	size_t len = 0;
	int behind = 0;
	for (;;) {
		char *nl;
		while ((nl = memchr(buf, '\n', len))) {
			*nl = 0;
			if (command(buf))
				return;
			len -= nl + 1 - buf;
			memmove(buf, nl + 1, len);
		}
		if (len == sizeof buf)
			len = 0; /* überlange Zeile verwerfen */
		int running = rt.on && !rt.paused;
		struct pollfd pfd = { .fd = 0, .events = POLLIN };
		int ready = poll(&pfd, 1, !running ? -1 : behind ? 0 : (int)(RT_SLICE * 1000));
		if (ready > 0) {
			ssize_t k = read(0, buf + len, sizeof buf - len);
			if (k <= 0)
				return;
			len += k;
		}
		if (running && (behind = rt_step()) < 0)
			return;
	}
}

static void usage(const char *argv0)
{
	fprintf(stderr,
	        "usage: %s [-f F_CPU] [-t sekunden | -i] [-r faktor|max] [-g gdb-port] [-s key=wert]... firmware.elf\n"
	        "  -f  CPU-Takt in Hz (Default 1000000)\n"
	        "  -t  Simulationszeit, danach Ende (Default: endlos)\n"
	        "  -i  Befehle von stdin (run/set/press/enc/pin/esp/lcd/pos/peek/stats/quit)\n"
	        "  -g  GDB-Server, CPU startet angehalten\n"
	        "  -r  Echtzeit ab Start: Faktor (1 = Wanduhr) oder max, impliziert -i\n"
	        "  -s  Modellparameter setzen, z. B. -s temp=18 -s trace_pins=1\n", argv0);
	exit(2);
}

int main(int argc, char **argv)
{
	uint32_t f_cpu = 1000000;
	double t_end = 0;
	int gdb_port = 0, interactive = 0;
	char *sets[32];
	int nsets = 0;
	int opt;
	const char *rt_arg = NULL;
	while ((opt = getopt(argc, argv, "f:t:g:ir:s:")) != -1) {
		switch (opt) {
		case 'f': f_cpu = strtoul(optarg, NULL, 0); break;
		case 't': t_end = strtod(optarg, NULL); break;
		case 'g': gdb_port = atoi(optarg); break;
		case 'i': interactive = 1; break;
		case 'r': rt_arg = optarg; interactive = 1; break;
		case 's': if (nsets < 32) sets[nsets++] = optarg; break;
		default: usage(argv[0]);
		}
	}
	if (optind != argc - 1)
		usage(argv[0]);

	elf_firmware_t fw = {0};
	if (elf_read_firmware(argv[optind], &fw)) {
		fprintf(stderr, "ELF nicht lesbar: %s\n", argv[optind]);
		return 1;
	}
	avr = mega169p.make();
	avr->log = LOG_ERROR;
	avr_init(avr);
	avr_load_firmware(avr, &fw);
	avr->frequency = f_cpu;
	setvbuf(stdout, NULL, _IOLBF, 0);

	for (int n = 0; n < nsets; n++) {
		char *eq = strchr(sets[n], '=');
		if (!eq)
			usage(argv[0]);
		*eq = 0;
		if (model_set(sets[n], eq + 1)) {
			fprintf(stderr, "unbekannter Parameter %s\n", sets[n]);
			return 2;
		}
	}

	/* Timer2 asynchron am 32,768-kHz-Uhrenquarz (simavr: nur virtueller Takt). */
	float f_tosc = 32768.0f;
	uint8_t on = 1;
	avr_ioctl(avr, AVR_IOCTL_TIMER_SET_FREQCLK('2'), &f_tosc);
	avr_ioctl(avr, AVR_IOCTL_TIMER_SET_VIRTCLK('2'), &on);

	watch_port('B');
	watch_port('E');
	analog_init();
	inputs_init();
	esplink_init();
	motor_init();
	lcd_init();

	if (gdb_port) {
		avr->gdb_port = gdb_port;
		avr->state = cpu_Stopped;
		avr_gdb_init(avr);
	} else {
		avr->sleep = sleep_fast;
	}
	sleep_init();

	if (rt_arg) {
		rt.on = 1;
		rt.factor = strcmp(rt_arg, "max") ? strtod(rt_arg, NULL) : 0;
		rt_anchor();
	}

	if (interactive)
		command_loop();
	else
		run_until(t_end > 0 ? t_end : 1e300, 0);
	avr_terminate(avr);
	return 0;
}
