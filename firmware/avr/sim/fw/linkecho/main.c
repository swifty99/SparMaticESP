/* Test-Firmware für das Link-Leitungsmodell (Task 5.1):
 * PCINT10 auf PB2 (ESP → AVR); jede Flanke wird auf PB3 (push-pull) und PB1
 * (Open Drain: PORT = 0, DDR umschalten, B-014) gespiegelt.
 * -DPUSHPULL: PB1 und PB2 push-pull high — absichtlicher Regelverstoß für die fault-Tests. */
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>

ISR(PCINT1_vect)
{
	if (PINB & _BV(PB2)) {
		PORTB |= _BV(PB3);
		DDRB &= ~_BV(PB1);
	} else {
		PORTB &= ~_BV(PB3);
		DDRB |= _BV(PB1);
	}
}

int main(void)
{
#ifdef PUSHPULL
	PORTB = _BV(PB1) | _BV(PB2) | _BV(PB3);
	DDRB = _BV(PB1) | _BV(PB2) | _BV(PB3);
#else
	PORTB = _BV(PB3);
	DDRB = _BV(PB3);
	PCMSK1 = _BV(PCINT10);
	EIMSK = _BV(PCIE1);
#endif
	set_sleep_mode(SLEEP_MODE_IDLE);
	sei();
	for (;;)
		sleep_mode();
}
