/* Copyright (c) Etienne Le Cousin 2025-01-19. */

#include <ArduinoPrivate.h>

#ifndef PIN_ADC1
#define PIN_ADC1 -1
#endif
#ifndef PIN_ADC2
#define PIN_ADC2 -1
#endif
#ifndef PIN_ADC3
#define PIN_ADC3 -1
#endif
#ifndef PIN_ADC4
#define PIN_ADC4 -1
#endif
#ifndef PIN_ADC5
#define PIN_ADC5 -1
#endif
#ifndef PIN_ADC6
#define PIN_ADC6 -1
#endif
#ifndef PIN_ADC7
#define PIN_ADC7 -1
#endif

const uint32_t adc_channels[] = {
	-1,
	PIN_ADC1,
	PIN_ADC2,
	PIN_ADC3,
	PIN_ADC4,
	PIN_ADC5,
	PIN_ADC6,
	PIN_ADC7,
};

// ADC full scale: the SDK's measured table ("LN882H peripheral notes", ADC)
// gives ~1120 counts per volt (3.3 V -> 3744), i.e. 4095 counts ~ 3.7 V
#define ADC_FULL_SCALE_MV 3700
// conversions of all selected channels take well below this
#define ADC_TIMEOUT_MS	  20

// base/fixups/wifi_cal.c: the temperature-calibration task shares the ADC
extern void ln_adc_lock(void);
extern void ln_adc_unlock(void);
extern void ln_adc_add_channel(adc_ch_t ch);

static uint8_t adc_enabled_channels = 0;
static uint32_t adc_irq_warned		= 0; // GPIO bit mask: "pin has an interrupt" logged for the pin

static adc_ch_t pinToAdcCh(uint32_t gpio) {
	for (uint8_t i = 1; i < ADC_CH_NUM; i++) {
		if (adc_channels[i] == gpio)
			return (adc_ch_t)(1 << i);
	}
	return 0;
}

uint16_t analogReadVoltage(pin_size_t pinNumber) {
	pinCheckGetInfo(pinNumber, PIN_ADC, 0);

	adc_ch_t ch = pinToAdcCh(pin->gpio);
	if (!ch)
		return 0;

	// analog mode switches the pin's digital input buffer off, which an attached interrupt
	// needs: refuse instead of silently breaking the interrupt (log once per pin)
	if (pinEnabled(pin, PIN_IRQ)) {
		if (!(adc_irq_warned & (1UL << pin->gpio)))
			LT_W("analogRead(%u): pin has an interrupt attached, detach it first", pinNumber);
		adc_irq_warned |= 1UL << pin->gpio;
		return 0;
	}

	// the pin stops being a GPIO or PWM output (pinMode() / digitalRead() set it up again later)
	pinRemoveMode(pin, PIN_GPIO | PIN_PWM);
	hal_gpio_pin_mode_set(GPIO_GET_BASE(pin->gpio), GPIO_GET_PIN(pin->gpio), GPIO_MODE_ANALOG);

	ln_adc_lock();
	if (!(adc_enabled_channels & ch)) {
		// first read of this channel: add it to the running ADC, once
		ln_adc_add_channel(ch);
		adc_enabled_channels |= ch;
	}

	// discard a result that may predate the channel set-up, wait for a fresh one
	hal_adc_clr_conv_status(ADC_BASE, ch);
	unsigned long start = millis();
	bool done			= false;
	while (!(done = hal_adc_get_conv_status(ADC_BASE, ch)) && millis() - start < ADC_TIMEOUT_MS) {}
	uint32_t raw = done ? hal_adc_get_data(ADC_BASE, ch) : 0;
	hal_adc_clr_conv_status(ADC_BASE, ch);
	ln_adc_unlock();

	if (!done) {
		LT_W("ADC conversion timed out (pin %u)", pinNumber);
		return 0;
	}
	// hal_adc_get_data() applies the eFuse calibration and can wrap below zero
	if (raw > 4095)
		raw = raw > 0x8000 ? 0 : 4095;
	return (uint16_t)(ADC_FULL_SCALE_MV * raw / 4095);
}

uint16_t analogReadMaxVoltage(pin_size_t pinNumber) {
	return ADC_FULL_SCALE_MV;
}
