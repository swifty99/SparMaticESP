/* Minimal-Firmware für den Simulator-Rohbau (Task 1.3):
 * Timer2 asynchron am 32,768-kHz-Quarz, Overflow jede Sekunde,
 * PE6 toggelt pro Sekunde, Sekundenzähler für GDB-Breakpoints. */
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>

volatile uint16_t seconds;

ISR(TIMER2_OVF_vect)
{
	seconds++;
	PINE = _BV(PE6); /* Schreiben auf PIN toggelt den Ausgang */
}

int main(void)
{
	DDRE |= _BV(PE6);
	ASSR = _BV(AS2);                      /* Timer2 vom TOSC-Quarz */
	TCCR2A = _BV(CS22) | _BV(CS20);       /* /128: 32768/128/256 = 1 Hz */
	while (ASSR & (_BV(TCN2UB) | _BV(TCR2UB)))
		;
	TIFR2 = _BV(TOV2);
	TIMSK2 = _BV(TOIE2);
	set_sleep_mode(SLEEP_MODE_PWR_SAVE);
	sei();
	for (;;)
		sleep_mode();
}
