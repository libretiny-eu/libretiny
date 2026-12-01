/* Copyright (c) Etienne Le Cousin 2025-01-19. */

#include <libretiny.h>
#include <sdk_private.h>

// The WDT runs from its own ~32 kHz clock; with TOP = n it times out after
// 2^(8 + n) cycles (SDK hal_wdt.h: TOP 0 = 7 ms ... TOP 15 = 262 s).
#define WDT_CLOCK_HZ 32000

bool lt_wdt_enable(uint32_t timeout) {
	// smallest TOP whose period is not shorter than the requested timeout
	uint64_t cycles				  = (uint64_t)timeout * WDT_CLOCK_HZ / 1000;
	wdt_top_value_t wdt_top_value = 0;
	while (wdt_top_value < 15 && (0x100ULL << wdt_top_value) < cycles)
		wdt_top_value++;

	wdt_init_t_def wdt_init;
	memset(&wdt_init, 0, sizeof(wdt_init));
	// mode 0: reset on the first time-out (mode 1 raises WDT_IRQn first and
	// resets only on the second one, which doubled the timeout and left the CPU
	// spinning in the default WDT_IRQHandler meanwhile)
	wdt_init.wdt_rmod = WDT_RMOD_0;
	wdt_init.wdt_rpl  = WDT_RPL_32_PCLK;
	wdt_init.top	  = wdt_top_value;

	NVIC_DisableIRQ(WDT_IRQn);
	hal_wdt_init(WDT_BASE, &wdt_init);

	/* Watchdog enable (also unmasks its reset output) */
	hal_wdt_en(WDT_BASE, HAL_ENABLE);

	/* Start feeding */
	hal_wdt_cnt_restart(WDT_BASE);

	return true;
}

void lt_wdt_disable() {
	// disable the counter and mask its reset output (hal_wdt_en), then reset
	// the block and gate its clock off
	hal_wdt_en(WDT_BASE, HAL_DISABLE);
	hal_wdt_deinit();
}

void lt_wdt_feed() {
	hal_wdt_cnt_restart(WDT_BASE);
}
