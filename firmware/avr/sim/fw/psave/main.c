/* Test-Firmware Schlafmodi: Timer0 läuft (/8, Overflow-ISR zählt), Timer2 asynchron
 * weckt jede Sekunde. PB4 = 1 (Default, Pullup): Power-save, PB4 = 0: Idle.
 * Ergebnis in Registern: GPIOR1/2 = Timer0-Overflows (16 Bit), GPIOR0 = Sekunden. */
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>

ISR(TIMER0_OVF_vect)
{
	if (++GPIOR1 == 0)
		GPIOR2++;
}

ISR(TIMER2_OVF_vect)
{
	GPIOR0++;
}

int main(void)
{
	PORTB |= _BV(PB4);
	ASSR = _BV(AS2);
	TCCR2A = _BV(CS22) | _BV(CS20);       /* 32768/128/256 = 1 Hz */
	while (ASSR & (_BV(TCN2UB) | _BV(TCR2UB)))
		;
	TIFR2 = _BV(TOV2);
	TIMSK2 = _BV(TOIE2);
	TCCR0A = _BV(CS01);                   /* Normal, /8 */
	TIMSK0 = _BV(TOIE0);
	sei();
	for (;;) {
		set_sleep_mode(PINB & _BV(PB4) ? SLEEP_MODE_PWR_SAVE : SLEEP_MODE_IDLE);
		sleep_mode();
	}
}
