/* sparsim — gemeinsame Schnittstelle der Comet-Peripheriemodelle. */
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include "sim_avr.h"
#include "sim_cycle_timers.h"
#include "sim_time.h"

#define BIT(n) (1u << (n))

extern avr_t *avr;

double sim_time(void);
void emit(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

/* Modellparameter: Werte aus Literatur/dl8dtl, vorläufig bis zur Messung am Comet. */
struct model {
	double vcc;            /* V, Batteriespannung = AVCC */
	double temp_c;         /* Raumtemperatur am NTC */
	double ntc_r25;        /* Ohm */
	double ntc_beta;       /* K */
	double ntc_r1;         /* Ohm, oberer Teilerwiderstand an PF3 */
	double shunt;          /* Ohm, Motorstrom-Shunt (High-Side, ADC2) */
	double i_free;         /* A, Leerlaufstrom Motor */
	double i_stall;        /* A, Blockierstrom */
	double pulse_hz;       /* Lichtschranken-Impulse pro Sekunde bei Fahrt */
	int pos_max;           /* Impulse von Endlage offen bis Endlage zu */
	int pos_contact;       /* Impuls, ab dem der Ventilstößel Last bringt */
	int pos;               /* aktuelle Position, 0 = ganz offen */
	int sensor_pin;        /* Lichtschranken-Ausgang PEx (1 oder 3, revisionsabhängig) */
	int trace_pins;        /* 1: jeden Pinwechsel loggen */
	double tick;           /* s Wanduhr zwischen "<t> time"-Meldungen im Echtzeitmodus, 0 = aus */
	int jam;               /* 1: Getriebe blockiert, keine Impulse, Blockierstrom */
};
extern struct model M;

int model_set(const char *key, const char *val);

void motor_init(void);
double motor_current(void);
void analog_init(void);
void inputs_init(void);
void inputs_pin(char port, int bit, int level);
void inputs_press(const char *key, double secs);
void inputs_encoder(int steps);
void lcd_init(void);
void sleep_init(void);
void sleep_wake_check(void);
extern avr_cycle_count_t sleep_frozen_cycles;
void lcd_dump(void);
void esplink_init(void);
void esplink_cmd(const char *line);
int esplink_set(const char *key, const char *val);
void esplink_refresh(void);
