/* Copyright (c) Kuba Szczodrzyński 2023-02-27. */

#include <libretiny.h>
#include <sdk_private.h>

// read by WiFi init, which has to re-enable the watchdog after func_init_extended()
uint32_t lt_wdt_timeout = 0;

bool lt_wdt_enable(uint32_t timeout) {
	wdt_ctrl(WCMD_SET_PERIOD, &timeout);
	wdt_ctrl(WCMD_POWER_UP, NULL);
	lt_wdt_timeout = timeout;
	return true;
}

void lt_wdt_disable() {
	wdt_ctrl(WCMD_POWER_DOWN, NULL);
	lt_wdt_timeout = 0;
}

void lt_wdt_feed() {
	wdt_ctrl(WCMD_RELOAD_PERIOD, NULL);
}
