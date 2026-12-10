/* LCD-Controller (fehlt in simavr): LCDDR0–19 als Rohbild ausgeben, wenn es sich
 * zwischen zwei Frames geändert hat; Start-of-Frame-Interrupt (LCD_vect) erzeugen.
 * Segment-Dekodierung macht der Runner aus einer Datendatei. */
#include <string.h>
#include "sparsim.h"
#include "sim_interrupts.h"

#define LCDCRA 0xE4
#define LCDCRB 0xE5
#define LCDFRR 0xE6
#define LCDDR0 0xEC
#define LCD_N  20
#define LCD_vect_num 22

static avr_int_vector_t vec = {
	.vector = LCD_vect_num,
	.enable = { .reg = LCDCRA, .bit = 3, .mask = 1 },   /* LCDIE */
	.raised = { .reg = LCDCRA, .bit = 4, .mask = 1 },   /* LCDIF */
};
static uint8_t shown[LCD_N];
static int shown_valid;

void lcd_dump(void)
{
	char hex[LCD_N * 2 + 1];
	for (int i = 0; i < LCD_N; i++)
		snprintf(hex + 2 * i, 3, "%02x", avr->data[LCDDR0 + i]);
	emit("%.6f lcd %s", sim_time(), hex);
}

/* Framefrequenz nach Datenblatt: f = 32768 / (K · N · (D+1)), K = 8 bei 1/4 Duty */
static double frame_hz(void)
{
	static const int n[8] = { 16, 64, 128, 256, 512, 1024, 2048, 4096 };
	uint8_t frr = avr->data[LCDFRR];
	int mux = avr->data[LCDCRB] >> 4 & 3;
	int k = mux == 1 ? 4 : mux == 2 ? 6 : 8;   /* Static 8, 1/2 4, 1/3 6, 1/4 8 */
	return 32768.0 / (k * n[frr >> 4 & 7] * ((frr & 7) + 1));
}

static avr_cycle_count_t frame(avr_t *a, avr_cycle_count_t when, void *p)
{
	(void)a; (void)p;
	int enabled = avr->data[LCDCRA] & 0x80;
	if (enabled) {
		if (!shown_valid || memcmp(shown, avr->data + LCDDR0, LCD_N)) {
			memcpy(shown, avr->data + LCDDR0, LCD_N);
			shown_valid = 1;
			lcd_dump();
		}
		avr_raise_interrupt(avr, &vec);
	}
	return when + avr_usec_to_cycles(avr, 1e6 / (enabled ? frame_hz() : 64));
}

void lcd_init(void)
{
	avr_register_vector(avr, &vec);
	avr_cycle_timer_register_usec(avr, 15625, frame, NULL);
}
