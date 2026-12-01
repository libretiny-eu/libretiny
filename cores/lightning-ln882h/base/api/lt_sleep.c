/* Copyright (c) Balázs Gyimesi 2026-12-01. */

#include <libretiny.h>
#include <sdk_private.h>

#include <hal/hal_ext.h>
#include <hal/hal_misc.h>

// Deep sleep is the SDK's FROZEN_SLEEP: everything but the always-on (AWO) domain is powered down, and a wake-up
// starts the chip again from ROM. Wake-up sources: the AWO sleep timer and the eight EXT interrupt pins
// (datasheet 6.6: PA00..PA03, PA05..PA07, PB09; edge or level).
//
// The wake-up interrupts must be enabled in the NVIC as well: the WIC wakes the core from deep sleep only for
// interrupts the NVIC would take (the SDK's own sleep timer set-up, soc_sleep_timer_config() in ln_pm.c, does the
// same for RFSLP_IRQn). Without that the chip never wakes up.
//
// Nothing written before the sleep survives it (RAM, the AWO idle register, the RTC and EXT set-up are all reset);
// what does survive is the AWO's measured sleep time (i_real_sleep_time, ns). A power-on and a reset through CEN clear
// it, a software reboot keeps it: a "power-on" with a non-zero sleep time is a wake-up from deep sleep. The timer is
// armed for every sleep (its maximum when only pins wake up), so that the sleep time is always measured.

#define LN_SLEEP_MAX_NS	   0x7FFFFFFFFFFFULL // 47-bit sleep timer, about 39 hours
#define LN_SLEEP_IRQ_RFSLP (1u << 3)		 // NVIC ISER0 bits: RFSLP_IRQn = 3, EXT_IRQn = 1
#define LN_SLEEP_IRQ_EXT   (1u << 1)

static uint64_t sleep_ns	   = 0; // 0: no timer wake-up requested
static uint32_t wake_pins	   = 0; // LibreTiny pin numbers (= GPIO numbers: PAn = n, PBn = 16 + n)
static uint32_t wake_high_pins = 0;
static uint32_t floating_pins  = 0;

// the EXT interrupt line of a GPIO, -1 for a pin that cannot wake up the chip
static int8_t ext_line(uint32_t gpio) {
	switch (gpio) {
		case PA_0:
			return EXT_INT_SENSE_0;
		case PA_1:
			return EXT_INT_SENSE_1;
		case PA_2:
			return EXT_INT_SENSE_2;
		case PA_3:
			return EXT_INT_SENSE_3;
		case PA_5:
			return EXT_INT_SENSE_4;
		case PA_6:
			return EXT_INT_SENSE_5;
		case PA_7:
			return EXT_INT_SENSE_6;
		case PB_9:
			return EXT_INT_SENSE_7;
		default:
			return -1;
	}
}

void lt_deep_sleep_config_gpio(uint32_t gpio_index_map, bool on_high) {
	for (uint32_t i = 0; i < 32; i++) {
		if (!(gpio_index_map & (1u << i)))
			continue;
		if (ext_line(i) < 0) {
			LT_W("Pin %lu cannot wake up the LN882H from deep sleep (only PA00..PA03, PA05..PA07, PB09)", i);
			gpio_index_map &= ~(1u << i);
		}
	}
	wake_pins |= gpio_index_map;
	if (on_high)
		wake_high_pins |= gpio_index_map;
	else
		wake_high_pins &= ~gpio_index_map;
}

void lt_deep_sleep_unset_gpio(uint32_t gpio_index_map) {
	wake_pins &= ~gpio_index_map;
	wake_high_pins &= ~gpio_index_map;
}

void lt_deep_sleep_keep_floating_gpio(uint32_t gpio_index_map, bool enabled) {
	if (enabled)
		floating_pins |= gpio_index_map;
	else
		floating_pins &= ~gpio_index_map;
}

void lt_deep_sleep_config_timer(uint32_t sleep_duration) {
	uint64_t ns = (uint64_t)sleep_duration * 1000000ULL;
	sleep_ns	= ns > LN_SLEEP_MAX_NS ? LN_SLEEP_MAX_NS : ns;
}

uint32_t lt_deep_sleep_get_slept_ms() {
	uint64_t ns = hal_misc_awo_get_i_real_sleep_time_h();
	ns			= (ns << 32) | hal_misc_awo_get_i_real_sleep_time_l();
	return (uint32_t)(ns / 1000000ULL);
}

void lt_deep_sleep_enter() {
	uint32_t irqs = LN_SLEEP_IRQ_RFSLP;
	uint64_t ns	  = sleep_ns ? sleep_ns : LN_SLEEP_MAX_NS;

	lt_wdt_disable();

	// the wake-up pins: digital inputs, a pull towards the idle level unless kept floating, a level-triggered EXT line
	for (uint32_t i = 0; i < 32; i++) {
		if (!(wake_pins & (1u << i)))
			continue;
		bool high		   = wake_high_pins & (1u << i);
		uint32_t base	   = (i >> 4) ? GPIOB_BASE : GPIOA_BASE;
		gpio_pin_t gpioPin = (gpio_pin_t)(1u << (i & 0xF));
		hal_gpio_pin_afio_en(base, gpioPin, HAL_DISABLE);
		hal_gpio_pin_mode_set(base, gpioPin, GPIO_MODE_DIGITAL);
		hal_gpio_pin_direction_set(base, gpioPin, GPIO_INPUT);
		if (!(floating_pins & (1u << i)))
			hal_gpio_pin_pull_set(base, gpioPin, high ? GPIO_PULL_DOWN : GPIO_PULL_UP);
		hal_ext_init((ext_int_sense_t)ext_line(i), high ? EXT_INT_HIGH_LEVEL : EXT_INT_LOW_LEVEL, HAL_ENABLE);
		irqs |= LN_SLEEP_IRQ_EXT;
	}

	// the sleep timer, in ns (the hardware counts them from the calibrated 32 kHz RC clock)
	hal_misc_awo_set_o_cpu_sleep_counter_bp(0);
	hal_misc_awo_set_o_cpu_sleep_time_l((uint32_t)ns);
	hal_misc_awo_set_o_cpu_sleep_time_h((uint16_t)((ns >> 32) & 0x7FFF));
	hal_misc_awo_set_o_cpu_sleep_inten(1);

	__disable_irq();
	NVIC_ClearPendingIRQ(RFSLP_IRQn);
	NVIC_ClearPendingIRQ(EXT_IRQn);
	NVIC->ISER[0] = irqs;
	ln_pm_sleep_frozen();
	__DSB();
	__WFI();
	__ISB();

	// not reached: a wake-up from FROZEN_SLEEP starts from ROM; if the core ever returns here, restart cleanly
	lt_reboot();
}
