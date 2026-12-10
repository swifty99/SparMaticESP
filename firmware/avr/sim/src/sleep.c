/* Schlafmodi des ATmega169P (SMCR SM2:0) über simavr, das nur einen Schlaf kennt.
 * Beim Einschlafen werden die Cycle-Timer der gestoppten Module aus der Warteschlange
 * genommen, beim Aufwachen um die Schlafdauer verschoben wieder eingetragen; Timer
 * zählen danach dort weiter, wo sie standen. Taktdomänen laut Datenblatt ATmega169P,
 * „Power Management and Sleep Modes“: außer Idle steht clkIO (Timer0/1), clkADC läuft
 * nur in ADC Noise Reduction, Timer2 läuft nur asynchron (AS2) in Power-save und ADC NR. */
#include <string.h>
#include "sparsim.h"
#include "avr_timer.h"

#define SMCR 0x53
#define ASSR 0xB6
#define AS2  BIT(3)
enum { SM_IDLE = 0, SM_ADCNR = 1, SM_PSAVE = 3 };

static avr_io_t *timer[3], *adc;
static void (*chained)(avr_t *, avr_cycle_count_t);

static struct { void *param; avr_cycle_timer_t cb; avr_cycle_count_t when; } frozen[MAX_CYCLE_TIMERS];
static int nfrozen, asleep;
static avr_cycle_count_t t_sleep;
avr_cycle_count_t sleep_frozen_cycles; /* Summe der Schlafzeit mit angehaltenen Timern */

static int stopped(void *param, int sm)
{
	if (sm == SM_IDLE)
		return 0;
	if (param == timer[0] || param == timer[1])
		return 1;
	if (param == adc)
		return sm != SM_ADCNR;
	if (param == timer[2])
		return !((sm == SM_PSAVE || sm == SM_ADCNR) && (avr->data[ASSR] & AS2));
	return 0;
}

static void freeze(void)
{
	int sm = avr->data[SMCR] >> 1 & 7;
	nfrozen = 0;
	for (avr_cycle_timer_slot_p t = avr->cycle_timers.timer; t; t = t->next)
		if (t->param && stopped(t->param, sm)) {
			frozen[nfrozen].param = t->param;
			frozen[nfrozen].cb = t->timer;
			frozen[nfrozen].when = t->when;
			nfrozen++;
		}
	for (int n = 0; n < nfrozen; n++)
		avr_cycle_timer_cancel(avr, frozen[n].cb, frozen[n].param);
	t_sleep = avr->cycle;
	asleep = 1;
}

void sleep_wake_check(void)
{
	if (!asleep || avr->state == cpu_Sleeping)
		return;
	asleep = 0;
	avr_cycle_count_t d = avr->cycle - t_sleep;
	sleep_frozen_cycles += nfrozen ? d : 0;
	for (int t = 0; t < 3; t++)
		for (int n = 0; n < nfrozen; n++)
			if (timer[t] && frozen[n].param == timer[t]) {
				((avr_timer_t *)timer[t])->tov_base += d;
				break;
			}
	for (int n = 0; n < nfrozen; n++)
		avr_cycle_timer_register(avr, frozen[n].when + d - avr->cycle, frozen[n].cb, frozen[n].param);
	nfrozen = 0;
}

static void sleep_hook(avr_t *a, avr_cycle_count_t how_long)
{
	if (!asleep)
		freeze();
	if (chained)
		chained(a, how_long);
}

void sleep_init(void)
{
	for (avr_io_t *io = avr->io_port; io; io = io->next) {
		if (!strcmp(io->kind, "timer")) {
			char n = ((avr_timer_t *)io)->name;
			if (n >= '0' && n <= '2')
				timer[n - '0'] = io;
		} else if (!strcmp(io->kind, "adc")) {
			adc = io;
		}
	}
	chained = avr->sleep;
	avr->sleep = sleep_hook;
}
