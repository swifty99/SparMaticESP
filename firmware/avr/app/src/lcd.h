/* Text/Symbole/Balken auf dem Comet-LCD, Tabellen aus font.h (design F5). */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "font.h"

void lcd_text(const char *s);           /* 4 Zeichen, linksbündig */
void lcd_temp(int16_t centi);           /* z. B. "21.5°" */
void lcd_sym(enum lcd_sym s, bool on);
void lcd_bar(uint8_t n);                /* 0..LCD_BAR_SEGS Segmente */
void lcd_point(bool on);
void lcd_colon(bool on);
