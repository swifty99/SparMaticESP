/* Stub aus dem Gerüst — Modul-Agent ersetzt (design F3). */
#include "ui.h"
#include "state.h"
#include "events.h"
#include "lcd.h"

void ui_init(void) { lcd_text("----"); }
void ui_event(uint16_t ev) { (void)ev; }
bool ui_busy(void) { return false; }
