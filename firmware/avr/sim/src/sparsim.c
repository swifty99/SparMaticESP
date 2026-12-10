/* sparsim — Sparmatic-Comet-Simulator auf Basis von simavr (GPL-3.0).
 * Lädt ein unverändertes ATmega169P-Image und modelliert die Comet-Peripherie.
 * Ausgabe: eine Zeile pro Ereignis, "<sim-sekunden> <quelle> <werte>".
 * Mit -i liest er Befehle zeilenweise von stdin (Protokoll: README.md). */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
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
		{ "trace_pins", NULL, &M.trace_pins },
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

/* Simuliert bis zur absoluten Zeit t; 0 = CPU läuft weiter, 1 = beendet/abgestürzt. */
static int run_until(double t)
{
	while (sim_time() < t) {
		int state = avr_run(avr);
		if (state == cpu_Done || state == cpu_Crashed) {
			emit("%.6f cpu %s pc=%04x", sim_time(), state == cpu_Done ? "done" : "crashed", avr->pc);
			return 1;
		}
	}
	return 0;
}

static void command_loop(void)
{
	char line[256];
	while (fgets(line, sizeof line, stdin)) {
		char cmd[32] = "", a[64] = "", b[64] = "";
		if (sscanf(line, "%31s %63s %63s", cmd, a, b) < 1 || cmd[0] == '#')
			continue;
		if (!strcmp(cmd, "run")) {
			if (run_until(sim_time() + strtod(a, NULL)))
				break;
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
			emit("%.6f stats cycles=%llu slept=%llu", sim_time(),
			     (unsigned long long)avr->cycle, (unsigned long long)slept);
		} else if (!strcmp(cmd, "pos")) {
			emit("%.6f pos %d", sim_time(), M.pos);
		} else if (!strcmp(cmd, "esp")) {
			esplink_cmd(line);
		} else if (!strcmp(cmd, "quit")) {
			break;
		} else {
			emit("err unbekannter Befehl %s", cmd);
			continue;
		}
		emit("ok %.6f", sim_time());
	}
}

static void usage(const char *argv0)
{
	fprintf(stderr,
	        "usage: %s [-f F_CPU] [-t sekunden | -i] [-g gdb-port] [-s key=wert]... firmware.elf\n"
	        "  -f  CPU-Takt in Hz (Default 1000000)\n"
	        "  -t  Simulationszeit, danach Ende (Default: endlos)\n"
	        "  -i  Befehle von stdin (run/set/press/enc/pin/esp/lcd/pos/peek/stats/quit)\n"
	        "  -g  GDB-Server, CPU startet angehalten\n"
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
	while ((opt = getopt(argc, argv, "f:t:g:is:")) != -1) {
		switch (opt) {
		case 'f': f_cpu = strtoul(optarg, NULL, 0); break;
		case 't': t_end = strtod(optarg, NULL); break;
		case 'g': gdb_port = atoi(optarg); break;
		case 'i': interactive = 1; break;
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

	if (interactive)
		command_loop();
	else
		run_until(t_end > 0 ? t_end : 1e300);
	avr_terminate(avr);
	return 0;
}
