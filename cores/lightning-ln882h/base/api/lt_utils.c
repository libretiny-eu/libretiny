/* Copyright (c) Balázs Gyimesi 2026-11-27. */

#include <libretiny.h>
#include <sdk_private.h>

#include <hal/hal_trng.h>

#include <FreeRTOS.h>
#include <semphr.h>

// The SDK states no time for one 128-bit block: its TRNG demo and ln_generate_random_mac()
// wait without a limit. This limit only catches a TRNG that never finishes: each poll is a
// function call and a peripheral read, so 2 000 000 polls take roughly 100-250 ms at 160 MHz,
// orders of magnitude more than a ring-oscillator TRNG should need for 128 bits.
#define TRNG_POLL_LIMIT 2000000UL
// tries per block; before every retry the TRNG is reset and set up again
#define TRNG_TRIES		3

// Locking: tasks take trng_mutex (created by ln_trng_init() during lt_init_family(), before
// any task runs), so a task waits for another task's block. A caller that cannot block (an
// ISR, or a task while the scheduler is suspended or not started yet) does not take the
// mutex; trng_busy, set by whoever is inside a block, keeps it from interleaving with that
// block: when the TRNG is busy, such a caller does not touch it (lt_rand_bytes() then uses
// rand() for that call and reports it, from an ISR at its next call outside one;
// mbedtls_hardware_poll() fails). The TRNG is only used from ISRs if someone calls
// lt_rand_bytes() there; nothing in LibreTiny or ESPHome does.
static SemaphoreHandle_t trng_mutex	  = NULL;
static volatile bool trng_busy		  = false;
static volatile uint32_t trng_skipped = 0; // ISR calls that used rand(), not logged yet
static bool trng_ready				  = false;

void ln_trng_init(void) {
	trng_mutex = xSemaphoreCreateMutex();
}

static bool trng_can_block(void) {
	return __get_IPSR() == 0 && xTaskGetSchedulerState() == taskSCHEDULER_RUNNING;
}

// mark the TRNG busy, unless it already is (atomic against interrupts)
static bool trng_claim(void) {
	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	bool claimed = !trng_busy;
	trng_busy	 = true;
	__set_PRIMASK(primask);
	return claimed;
}

static void trng_setup(void) {
	// same set-up as the SDK TRNG driver demo (ln_drv_trng.c) and ln_generate_random_mac()
	trng_init_t_def trng_init;
	memset(&trng_init, 0, sizeof(trng_init));
	trng_init.trng_fast_mode_en_status = TRNG_FAST_MODE_DIS;
	trng_init.trng_gap				   = 10;
	hal_trng_init(TRNG_BASE, &trng_init);
	trng_ready = true;
}

static bool trng_block(uint32_t block[4]) {
	hal_trng_en(TRNG_BASE, HAL_ENABLE);
	uint32_t polls = 0;
	// the enable bit clears itself at the end of the block, then the done flag is read
	// (reading it clears it), as in ln_generate_random_mac()
	while (hal_trng_get_en_status(TRNG_BASE)) {
		if (++polls > TRNG_POLL_LIMIT)
			return false;
	}
	while (!hal_trng_get_it_flag(TRNG_BASE, TRNG_IT_FLAG_TRNG_DONE)) {
		if (++polls > TRNG_POLL_LIMIT)
			return false;
	}
	block[0] = hal_trng_get_data_0_31(TRNG_BASE);
	block[1] = hal_trng_get_data_32_63(TRNG_BASE);
	block[2] = hal_trng_get_data_64_95(TRNG_BASE);
	block[3] = hal_trng_get_data_96_127(TRNG_BASE);
	return true;
}

/**
 * @brief Fill buf from the hardware TRNG (SDK hal_trng). Must be called with the TRNG claimed.
 *
 * @return number of bytes filled; less than len only if the TRNG failed TRNG_TRIES times in a row
 */
static size_t trng_fill(uint8_t *buf, size_t len) {
	size_t done = 0;
	while (done < len) {
		uint32_t block[4];
		uint8_t tries = 0;
		if (!trng_ready)
			trng_setup();
		while (!trng_block(block)) {
			// stuck: reset the block (also clears a late done flag) and set it up again
			hal_trng_en(TRNG_BASE, HAL_DISABLE);
			hal_trng_deinit();
			trng_ready = false;
			if (++tries >= TRNG_TRIES)
				return done;
			trng_setup();
		}
		size_t chunk = MIN(len - done, sizeof(block));
		memcpy(buf + done, block, chunk);
		done += chunk;
	}
	return done;
}

/**
 * @brief Read random bytes from the TRNG with the locking described above.
 *
 * @return number of bytes filled; 0 if a caller that cannot block found the TRNG busy
 */
static size_t trng_read(uint8_t *buf, size_t len) {
	bool locked = false;
	if (trng_can_block()) {
		locked = trng_mutex && xSemaphoreTake(trng_mutex, portMAX_DELAY) == pdTRUE;
		if (!locked)
			return 0;
	}
	size_t done = 0;
	if (trng_claim()) {
		done	  = trng_fill(buf, len);
		trng_busy = false;
	}
	if (locked)
		xSemaphoreGive(trng_mutex);
	return done;
}

void lt_rand_bytes(uint8_t *buf, size_t len) {
	size_t done	 = trng_read(buf, len);
	bool can_log = __get_IPSR() == 0;
	if (can_log && trng_skipped) {
		uint32_t primask = __get_PRIMASK();
		__disable_irq();
		uint32_t skipped = trng_skipped;
		trng_skipped	 = 0;
		__set_PRIMASK(primask);
		LT_E("TRNG: %u earlier call(s) from an ISR got bytes from rand(), NOT random", (unsigned)skipped);
	}
	if (done == len)
		return;
	// lt_rand_bytes() has no error return: as a last resort fill the rest from rand(), loudly
	if (can_log)
		LT_E("TRNG failed or busy: %u of %u bytes from rand(), NOT random", (unsigned)(len - done), (unsigned)len);
	else
		trng_skipped++; // no logging from an ISR; reported by the next call outside one
	for (size_t i = done; i < len; i++) {
		buf[i] = rand();
	}
}

/**
 * @brief mbedTLS entropy source (MBEDTLS_ENTROPY_HARDWARE_ALT). Fails instead of falling back.
 */
int mbedtls_hardware_poll(void *data, unsigned char *output, size_t len, size_t *olen) {
	(void)data;
	if (trng_read(output, len) != len) {
		*olen = 0;
		return -0x003C; // MBEDTLS_ERR_ENTROPY_SOURCE_FAILED
	}
	*olen = len;
	return 0;
}
