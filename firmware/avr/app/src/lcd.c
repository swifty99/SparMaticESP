#include <avr/pgmspace.h>
#include "lcd.h"
#include "hal/hal.h"

#define DECI 10 /* hw */

static void seg(const lcd_seg_t *p, bool on)
{
	hal_lcd_seg(pgm_read_byte(&p->reg), pgm_read_byte(&p->bit), on);
}

static void put_code(uint8_t pos, uint16_t code)
{
	for (uint8_t i = 0; i < LCD_DIGIT_SEGS; i++)
		seg(&lcd_digit_seg[pos][i], (code >> i) & 1);
}

static uint16_t code_of(char c)
{
	uint8_t u = (uint8_t)c;
	if (u < LCD_FONT_FIRST || u > LCD_FONT_LAST)
		return 0;
	return pgm_read_word(&lcd_font[u - LCD_FONT_FIRST]);
}

void lcd_text(const char *s)
{
	for (uint8_t i = 0; i < LCD_DIGITS; i++)
		put_code(i, *s ? code_of(*s++) : 0);
	lcd_point(false);
	lcd_colon(false);
}

void lcd_temp(int16_t centi)
{
	bool neg = centi < 0;
	uint16_t d = (uint16_t)(neg ? -centi : centi) / DECI;   /* Zehntel */
	uint16_t whole = d / DECI;
	char t[LCD_DIGITS + 1] = { 0 };
	t[0] = neg ? '-' : (whole >= DECI ? (char)('0' + whole / DECI) : ' ');
	t[1] = (char)('0' + whole % DECI);
	t[2] = (char)('0' + d % DECI);   /* hw */
	lcd_text(t);
	put_code(LCD_DIGITS - 1, LCD_CHAR_DEGREE);
	lcd_point(true);
}

void lcd_sym(enum lcd_sym s, bool on) { seg(&lcd_sym_seg[s], on); }
void lcd_point(bool on) { hal_lcd_seg(lcd_point_seg.reg, lcd_point_seg.bit, on); }
void lcd_colon(bool on) { hal_lcd_seg(lcd_colon_seg.reg, lcd_colon_seg.bit, on); }

void lcd_bar(uint8_t n)
{
	for (uint8_t i = 0; i < LCD_BAR_SEGS; i++)
		seg(&lcd_bar_seg[i], i < n);
}
