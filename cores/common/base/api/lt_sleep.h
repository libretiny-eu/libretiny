/* Copyright (c) Peter Sarkozi 2023-06-17. */

#pragma once

#include <libretiny.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Enable GPIO Wakeup from Deep Sleep.
 *
 * @param gpio_index_map bitMap of the pins we should wake up on
 * @param on_high whether to wake up on High or Low state
 */
void lt_deep_sleep_config_gpio(uint32_t gpio_index_map, bool on_high);

/**
 * @brief Disable GPIO Wakeup on given pins
 *
 * @param gpio_index_map bitMap of the pins we should disable wake up on
 */
void lt_deep_sleep_unset_gpio(uint32_t gpio_index_map);

/**
 * @brief Configure GPIO pins to be kept floating
 *
 * This prevents pins from being configured as pullup/pulldown, based on
 * the configured wake-up mode (low/high), upon entering deep sleep.
 * This is important, as some-low power devices may be unable to ever
 * overcome the internal pull strength and change the level. One example
 * of such device is a magnetic door sensor that must be able to wake on
 * level change in both directions.
 *
 * @param gpio_index_map bitMap of the pins to set/unset as floating
 * @param enabled whether to set pins to floating or roll back to default mode
 */
void lt_deep_sleep_keep_floating_gpio(uint32_t gpio_index_map, bool enabled);

/**
 * @brief Set a sleep timer to wake up the device
 * @param sleep_duration the time in milliseconds to sleep
 */
void lt_deep_sleep_config_timer(uint32_t sleep_duration);

/**
 * @brief Start deep sleep
 */
void lt_deep_sleep_enter();

/**
 * @brief Allow or forbid light sleep while the system is idle.
 *
 * In light sleep the CPU stops whenever no task is ready to run, until the next
 * timer, interrupt or WiFi beacon. RAM and peripherals keep their state, and
 * the WiFi station stays connected (use WiFi power saving as well).
 * Light sleep is forbidden after boot.
 *
 * @param allow whether light sleep is allowed
 * @return false if the chip does not support light sleep
 */
bool lt_light_sleep_allow(bool allow);

/** @brief lt_light_sleep_allow() works: the chip sleeps by itself while idle. */
#define LT_SLEEP_CAP_AUTO		(1u << 0)
/** @brief lt_light_sleep_enter() works: the chip sleeps on request. */
#define LT_SLEEP_CAP_ENTER		(1u << 1)
/** @brief The WiFi station stays connected while the chip sleeps. */
#define LT_SLEEP_CAP_KEEPS_WIFI (1u << 2)

/**
 * @brief Light sleep modes the chip supports.
 *
 * @return LT_SLEEP_CAP_* bits; 0 if the chip does not support light sleep
 */
uint32_t lt_light_sleep_caps();

/** @brief Wake reasons of lt_light_sleep_enter() */
#define LT_WAKE_TIMER (1u << 0)
#define LT_WAKE_PIN	  (1u << 1)
#define LT_WAKE_WIFI  (1u << 2)
#define LT_WAKE_OTHER (1u << 31) //!< any other source, e.g. a software or internal event; may come with others

typedef enum {
	LT_SLEEP_OK = 0,		//!< the chip slept; the wake reason is set
	LT_SLEEP_NOT_SUPPORTED, //!< the chip cannot sleep on request
	LT_SLEEP_PIN_INVALID,	//!< the pin cannot wake the chip
	LT_SLEEP_PIN_BUSY,		//!< the pin is used otherwise, or at its wake level (checked again after commit)
	LT_SLEEP_REFUSED,		//!< the commit callback or the SDK refused to sleep
	LT_SLEEP_FAILED,		//!< any other error (wake timer, power management)
} lt_sleep_status_t;

typedef struct {
	uint32_t timer_ms;		   //!< wake up this long after the call; always armed. The chip may clamp it to its range
	int pin;				   //!< wake pin (GPIO number), or -1
	bool pin_high;			   //!< wake on a rising edge, else on a falling edge
	bool (*commit)(void *arg); //!< called right before entry, with the wake sources armed; false refuses. May be NULL
	void *arg;				   //!< argument of commit
} lt_sleep_config_t;

/**
 * @brief Sleep now, until the timer, the pin or received WiFi data wakes the chip.
 *
 * RAM and peripherals keep their state. With LT_SLEEP_CAP_KEEPS_WIFI, the WiFi station stays connected.
 *
 * @param config wake sources
 * @param wake_reason LT_WAKE_* bits, set when LT_SLEEP_OK is returned; with LT_SLEEP_REFUSED, the source that
 * refused, if known (e.g. LT_WAKE_WIFI: the WiFi driver was still delivering data), else 0. May be NULL
 * @return result
 */
lt_sleep_status_t lt_light_sleep_enter(const lt_sleep_config_t *config, uint32_t *wake_reason);

/**
 * @brief Check if a pin can wake the chip from lt_light_sleep_enter().
 *
 * @param pin GPIO number
 */
bool lt_light_sleep_pin_valid(int pin);

typedef void *lt_sleep_lock_t;

/**
 * @brief Create a lock that keeps the chip awake while it is held, also against a sleep that has already begun.
 *
 * @param name name for debugging
 * @return the lock; NULL if the chip has no such locks (acquire and release then do nothing and return true).
 * On a chip that has them, NULL means the lock could not be created, and acquire and release return false.
 */
lt_sleep_lock_t lt_sleep_lock_create(const char *name);

/**
 * @brief Hold the lock: the chip does not sleep until it is released. Safe to call from any task.
 *
 * @return false if the lock could not be taken
 */
bool lt_sleep_lock_acquire(lt_sleep_lock_t lock);

/**
 * @brief Release the lock.
 *
 * @return false on error
 */
bool lt_sleep_lock_release(lt_sleep_lock_t lock);

/**
 * @brief Set how often the WiFi receiver wakes up while the chip sleeps.
 *
 * @param interval wake up for every n-th beacon (counted in DTIM periods on chips that know the DTIM period
 * of the access point, e.g. XR806; in beacons on others, e.g. BK7236), 1 = every one
 * @param listen_interval listen interval; 0 = the chip default. A chip that cannot use another than its default
 * returns false
 * @return false if the chip does not support it
 */
bool lt_wifi_set_sleep_interval(uint8_t interval, uint8_t listen_interval);

/**
 * @brief Turn the UART receiver on or off, e.g. while a sleeping peer puts noise on the line. Safe in an ISR.
 *
 * @return false if the chip does not support it
 */
bool lt_uart_set_rx_enabled(uint8_t port, bool enabled);

/**
 * @brief Wait until the UART has sent every byte, e.g. a log line before sleeping.
 *
 * @return false on timeout, or if the chip does not support it
 */
bool lt_uart_wait_tx_done(uint8_t port, uint32_t timeout_ms);

/**
 * @brief Check if the UART line and its receive buffer are idle. Safe in an ISR.
 *
 * @return false if busy, or if the chip does not support it
 */
bool lt_uart_is_idle(uint8_t port);

/**
 * @brief Count of UART activity: bytes sent and received, and line errors. Safe in an ISR.
 *
 * Compare two values to see if there was activity in between.
 *
 * @return the count; 0 if the chip does not support it
 */
uint32_t lt_uart_activity(uint8_t port);

#ifdef __cplusplus
} // extern "C"
#endif
