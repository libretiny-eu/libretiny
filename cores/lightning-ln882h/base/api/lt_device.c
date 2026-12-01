/* Copyright (c) Etienne Le Cousin 2024-03-03. */

#include <libretiny.h>
#include <sdk_private.h>

void lt_get_device_mac(uint8_t *mac) {
	ln_fotp_get_mac_val(mac);
}

void lt_reboot() {
	ln_chip_reboot();
	while (1) {}
}

lt_reboot_reason_t lt_get_reboot_reason() {
	chip_reboot_cause_t reason = ln_chip_get_reboot_cause();
	switch (reason) {
		case CHIP_REBOOT_POWER_ON:
			// a wake-up from deep sleep (FROZEN_SLEEP) starts from ROM like a power-on; only the sleep time the AWO
			// measured tells them apart (a power-on clears it, lt_sleep.c). The chip does not record whether the
			// timer or a pin woke it up: SLEEP_RTC stands for both, lt_deep_sleep_get_slept_ms() gives the time slept
			if (lt_deep_sleep_get_slept_ms())
				return REBOOT_REASON_SLEEP_RTC;
			return REBOOT_REASON_POWER;
		case CHIP_REBOOT_SOFTWARE:
			return REBOOT_REASON_SOFTWARE;
		case CHIP_REBOOT_WATCHDOG:
			return REBOOT_REASON_WATCHDOG;
		default:
			return REBOOT_REASON_UNKNOWN;
	}
}
