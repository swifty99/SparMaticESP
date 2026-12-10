/* ADC-Eingänge: ADC0 Lichtschranke analog, ADC1 NTC, ADC2 Motorstrom-Shunt,
 * ADC3 obere NTC-Teilerspannung (PF3). Bandgap (1,1 V) rechnet simavr selbst. */
#include <math.h>
#include "sparsim.h"
#include "avr_adc.h"

static double pf3_volts(void)
{
	return (avr->data[0x30] & avr->data[0x31] & BIT(3)) ? M.vcc : 0;   /* DDRF & PORTF */
}

static double ntc_ohm(void)
{
	double t = M.temp_c + 273.15;
	return M.ntc_r25 * exp(M.ntc_beta * (1.0 / t - 1.0 / 298.15));
}

static void trigger(struct avr_irq_t *irq, uint32_t v, void *p)
{
	(void)irq; (void)p;
	union { avr_adc_mux_t mux; uint32_t v; } e = { .v = v };
	if (e.mux.kind != ADC_MUX_SINGLE)
		return;
	double volts = 0;
	switch (e.mux.src) {
	case 0: volts = M.vcc / 2; break;
	case 1: { double r = ntc_ohm(); volts = pf3_volts() * r / (M.ntc_r1 + r); } break;
	case 2: volts = M.vcc - motor_current() * M.shunt; break;
	case 3: volts = pf3_volts(); break;
	default: return;
	}
	avr_irq_t *adc = avr_io_getirq(avr, AVR_IOCTL_ADC_GETIRQ, 0);
	avr_raise_irq(adc + e.mux.src, (uint32_t)lround(volts * 1000));
}

void analog_init(void)
{
	avr->vcc = avr->avcc = avr->aref = (uint32_t)lround(M.vcc * 1000);
	avr_irq_register_notify(avr_io_getirq(avr, AVR_IOCTL_ADC_GETIRQ, ADC_IRQ_OUT_TRIGGER),
	                        trigger, NULL);
}
