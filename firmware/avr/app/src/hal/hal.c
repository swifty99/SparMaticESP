/* Registerwerte LCD/ADC/Timer2 nach dl8dtl/sparmatic C/comet.c ioinit() (Public Domain). */
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>
#include <util/atomic.h>
#include "hal.h"
#include "../events.h"

static volatile uint32_t ticks;

void hook_pcint_b(uint8_t pins, uint8_t changed) __attribute__((weak));
void hook_pcint_b(uint8_t pins, uint8_t changed) { (void)pins; (void)changed; }
void hook_pcint_e(uint8_t pins, uint8_t changed) __attribute__((weak));
void hook_pcint_e(uint8_t pins, uint8_t changed) { (void)pins; (void)changed; }
void hook_lcd_frame(void) __attribute__((weak));
void hook_lcd_frame(void) {}

static uint8_t last_b, last_e;

void hal_init(void)
{
	CLKPR = (1 << CLKPCE);
	CLKPR = CFG_SYSTEM_CLKPR_DIV_LOG2;

	/* Tasten, Drehgeber: Eingang mit Pull-up. Link PB1/PB2: Eingang ohne Pull-up (47 k extern, B-014). */
	DDRB = 0;
	PORTB = PIN_MASK(KEY_MENU) | PIN_MASK(KEY_TIME) | PIN_MASK(KEY_OK) | PIN_MASK(ENC_A) | PIN_MASK(ENC_B);
	DDRE = 0;
	PORTE = 0;
	DDRF = 0;
	PORTF = 0;
	DIDR0 = 0x0f;
	PRR = (1 << PRTIM1) | (1 << PRSPI) | (1 << PRUSART0);

	LCDCRB = (1 << LCDCS) | (3 << LCDMUX0) | (7 << LCDPM0);
	LCDFRR = (0 << LCDPS0) | (3 << LCDCD0);
	LCDCCR = (1 << LCDDC2) | (1 << LCDDC1) | (1 << LCDDC0) | (1 << LCDCC3) | (1 << LCDCC2) | (1 << LCDCC1);
	LCDCRA = (1 << LCDEN) | (1 << LCDIE) | (1 << LCDAB);

	ADCSRA = (1 << ADPS1) | (1 << ADPS0);

	last_b = PINB;
	last_e = PINE;
	PCMSK1 = PIN_MASK(KEY_MENU) | PIN_MASK(KEY_TIME) | PIN_MASK(KEY_OK) | PIN_MASK(ENC_A) | PIN_MASK(ENC_B)
	       | PIN_MASK(LINK_RX) | PIN_MASK(LINK_WAKE);
	PCMSK0 = PIN_MASK(REFLEX_IN) | PIN_MASK(BATT_REMOVE);
	EIMSK = (1 << PCIE1) | (1 << PCIE0);

	ASSR = (1 << AS2);
	TCCR2A = (1 << CS21) | (1 << CS20);    /* 32768 / 32 / 256 = 4 Hz */
	while (ASSR & ((1 << TCN2UB) | (1 << TCR2UB)))
		;
	TIFR2 = 0xff;
	TIMSK2 = (1 << TOIE2);
}

void hal_sleep(enum hal_sleep mode)
{
	set_sleep_mode(mode == HAL_SLEEP_PSAVE ? SLEEP_MODE_PWR_SAVE : SLEEP_MODE_IDLE);
	sleep_enable();
	sei();
	sleep_cpu();
	sleep_disable();
}

uint32_t hal_ticks(void)
{
	uint32_t t;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { t = ticks; }
	return t;
}

ISR(TIMER2_OVF_vect)
{
	ticks++;
	ev_post_isr(EV_TICK);
}

ISR(PCINT1_vect)
{
	uint8_t p = PINB, c = p ^ last_b;
	last_b = p;
	hook_pcint_b(p, c);
}

ISR(PCINT0_vect)
{
	uint8_t p = PINE, c = p ^ last_e;
	last_e = p;
	hook_pcint_e(p, c);
}

ISR(LCD_vect)
{
	hook_lcd_frame();
}

uint16_t hal_adc(uint8_t ch)
{
	PRR &= ~(1 << PRADC);
	ADMUX = (1 << REFS0) | (ch & 0x1f);
	ADCSRA |= (1 << ADEN) | (1 << ADSC);
	while (ADCSRA & (1 << ADSC))
		;
	uint16_t v = ADC;
	ADCSRA &= ~(1 << ADEN);
	PRR |= (1 << PRADC);
	return v;
}

uint16_t hal_vbat_mv(void)
{
	hal_adc(0x1e);                          /* Bandgap einschwingen lassen */
	uint16_t v = hal_adc(0x1e);
	return v ? (uint16_t)((uint32_t)CFG_ADC_BANDGAP_MV * 1024 / v) : 0;
}

void hal_lcd_seg(uint8_t reg, uint8_t bit, bool on)
{
	volatile uint8_t *r = &LCDDR0 + reg;
	if (on)
		*r |= (1 << bit);
	else
		*r &= ~(1 << bit);
}

static void lcd_fill(uint8_t v)
{
	for (volatile uint8_t *r = &LCDDR0; r <= &LCDDR18; r++)
		*r = v;
}

void hal_lcd_clear(void) { lcd_fill(0); }
void hal_lcd_all(bool on) { lcd_fill(on ? 0xff : 0); }
