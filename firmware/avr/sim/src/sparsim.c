/* sparsim — Sparmatic-Comet-Simulator auf Basis von simavr (GPL-3.0).
 * Lädt ein unverändertes ATmega169P-Image und modelliert die Comet-Peripherie.
 * Ausgabe: eine Zeile pro Ereignis, "<sim-sekunden> <quelle> <wert>". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include "sim_avr.h"
#include "sim_elf.h"
#include "sim_gdb.h"
#include "avr_ioport.h"
#include "avr_timer.h"

static avr_t *avr;

/* simavr @13d4ed3 registriert den Kern nicht (CONFIG_MEGA169 vs. CONFIG_MEGA169P
 * in sim_core_decl.h) → Kern direkt über sein Symbol holen. */
extern avr_kind_t mega169p;

double sim_time(void)
{
	return (double)avr->cycle / avr->frequency;
}

static void pin_changed(struct avr_irq_t *irq, uint32_t value, void *param)
{
	(void)irq;
	printf("%.6f pin %s=%u\n", sim_time(), (const char *)param, value);
}

static void watch_pin(char port, int bit)
{
	char *name = malloc(4);
	snprintf(name, 4, "P%c%d", port, bit);
	avr_irq_register_notify(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ(port), bit),
	                        pin_changed, name);
}

/* Ohne GDB keine Echtzeit-Bremse: SLEEP springt sofort zum nächsten Ereignis. */
static void sleep_fast(avr_t *a, avr_cycle_count_t how_long)
{
	(void)a; (void)how_long;
}

static void usage(const char *argv0)
{
	fprintf(stderr,
	        "usage: %s [-f F_CPU] [-t sekunden] [-g gdb-port] firmware.elf\n"
	        "  -f  CPU-Takt in Hz (Default 1000000)\n"
	        "  -t  Simulationszeit, danach Ende (Default: endlos)\n"
	        "  -g  GDB-Server, CPU startet angehalten\n", argv0);
	exit(2);
}

int main(int argc, char **argv)
{
	uint32_t f_cpu = 1000000;
	double t_end = 0;
	int gdb_port = 0;
	int opt;
	while ((opt = getopt(argc, argv, "f:t:g:")) != -1) {
		switch (opt) {
		case 'f': f_cpu = strtoul(optarg, NULL, 0); break;
		case 't': t_end = strtod(optarg, NULL); break;
		case 'g': gdb_port = atoi(optarg); break;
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

	/* Timer2 asynchron am 32,768-kHz-Uhrenquarz (simavr: nur virtueller Takt). */
	float f_tosc = 32768.0f;
	uint8_t on = 1;
	avr_ioctl(avr, AVR_IOCTL_TIMER_SET_FREQCLK('2'), &f_tosc);
	avr_ioctl(avr, AVR_IOCTL_TIMER_SET_VIRTCLK('2'), &on);

	watch_pin('E', 6);
	watch_pin('E', 7);

	if (gdb_port) {
		avr->gdb_port = gdb_port;
		avr->state = cpu_Stopped;
		avr_gdb_init(avr);
	} else {
		avr->sleep = sleep_fast;
	}

	for (;;) {
		int state = avr_run(avr);
		if (state == cpu_Done || state == cpu_Crashed) {
			printf("%.6f cpu %s\n", sim_time(), state == cpu_Done ? "done" : "crashed");
			break;
		}
		if (t_end > 0 && sim_time() >= t_end)
			break;
	}
	avr_terminate(avr);
	return 0;
}
