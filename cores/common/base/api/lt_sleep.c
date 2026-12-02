/* Copyright (c) Peter Sarkozi 2023-06-17. */

#include "lt_sleep.h"

__attribute__((weak)) void lt_deep_sleep_config_gpio(uint32_t gpio_index_map, bool on_high);

__attribute__((weak)) void lt_deep_sleep_unset_gpio(uint32_t gpio_index_map);

__attribute__((weak)) void lt_deep_sleep_keep_floating_gpio(uint32_t gpio_index_map, bool on_high);

__attribute__((weak)) void lt_deep_sleep_config_timer(uint32_t sleep_duration);

__attribute__((weak)) void lt_deep_sleep_enter();

__attribute__((weak)) bool lt_light_sleep_allow(bool allow) {
	return false;
}

__attribute__((weak)) uint32_t lt_light_sleep_caps() {
	return 0;
}

__attribute__((weak)) lt_sleep_status_t lt_light_sleep_enter(const lt_sleep_config_t *config, uint32_t *wake_reason) {
	return LT_SLEEP_NOT_SUPPORTED;
}

__attribute__((weak)) bool lt_light_sleep_pin_valid(int pin) {
	return false;
}

__attribute__((weak)) lt_sleep_lock_t lt_sleep_lock_create(const char *name) {
	return NULL;
}

__attribute__((weak)) bool lt_sleep_lock_acquire(lt_sleep_lock_t lock) {
	return true;
}

__attribute__((weak)) bool lt_sleep_lock_release(lt_sleep_lock_t lock) {
	return true;
}

__attribute__((weak)) bool lt_wifi_set_sleep_interval(uint8_t interval, uint8_t listen_interval) {
	return false;
}

__attribute__((weak)) bool lt_uart_set_rx_enabled(uint8_t port, bool enabled) {
	return false;
}

__attribute__((weak)) bool lt_uart_wait_tx_done(uint8_t port, uint32_t timeout_ms) {
	return false;
}

__attribute__((weak)) bool lt_uart_is_idle(uint8_t port) {
	return false;
}

__attribute__((weak)) uint32_t lt_uart_activity(uint8_t port) {
	return 0;
}
