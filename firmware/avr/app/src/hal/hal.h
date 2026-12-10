/* Hardware-Abstraktion: einziger Ort mit Registerzugriffen (design F3). Zahlen hier sind Registerwerte. */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "config.h"

#define PIN_SET(n)    (CFG_PIN_##n##_PORT |= (1 << CFG_PIN_##n##_BIT))
#define PIN_CLR(n)    (CFG_PIN_##n##_PORT &= ~(1 << CFG_PIN_##n##_BIT))
#define PIN_OUT(n)    (CFG_PIN_##n##_DDR |= (1 << CFG_PIN_##n##_BIT))
#define PIN_IN(n)     (CFG_PIN_##n##_DDR &= ~(1 << CFG_PIN_##n##_BIT))
#define PIN_READ(n)   ((CFG_PIN_##n##_PIN >> CFG_PIN_##n##_BIT) & 1)
#define PIN_MASK(n)   (1 << CFG_PIN_##n##_BIT)

void hal_init(void);

/* Schlaf: PSAVE = nur Timer2/LCD/PCINT (Spec power-clock), IDLE = Timer0/1 laufen (Motor, Link). */
enum hal_sleep { HAL_SLEEP_IDLE, HAL_SLEEP_PSAVE };
void hal_sleep(enum hal_sleep mode);   /* mit cli() aufrufen; kehrt mit sei() zurück */

/* Zeit: Timer2-Tick mit CFG_SYSTEM_TICK_HZ, setzt EV_TICK. */
uint32_t hal_ticks(void);

/* ADC, blockierend. Liefert 10-bit-Wert gegen AVCC (= VBAT). */
uint16_t hal_adc(uint8_t ch);
uint16_t hal_vbat_mv(void);            /* über Bandgap */

/* LCD-Rohzugriff: Register 0..18, Bit 0..7. */
void hal_lcd_seg(uint8_t reg, uint8_t bit, bool on);
void hal_lcd_clear(void);
void hal_lcd_all(bool on);

/* Hooks aus ISRs (schwach, Module überschreiben). pins = aktueller Portwert, changed = geänderte Bits. */
void hook_pcint_b(uint8_t pins, uint8_t changed);
void hook_pcint_e(uint8_t pins, uint8_t changed);
void hook_lcd_frame(void);
