/* Selbsttest des Gerüsts. Echte Tests folgen mit der Firmware-Logik
 * (Regelung, Protokoll, Menü) aus den Changes avr-firmware-base und avr-esp-protocol. */
#include "check.h"

int main(void)
{
	CHECK(1 + 1 == 2);
	CHECK_EQ(0x3FF - 0x3F0, 15);
	return CHECK_DONE();
}
