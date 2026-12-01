/* Copyright (c) Etienne Le Cousin 2025-05-04. */

#include <sdk_private.h>

#include <FreeRTOS.h>
#include <semphr.h>

// The ADC is shared: this task reads channel 0 (temperature) every second,
// analogRead() (arduino/src/wiring_analog.c) reads the pin channels.
// Both run the same continuous-conversion set-up, guarded by this mutex, which
// lt_init_family() creates before any task runs.
static SemaphoreHandle_t adc_mutex = NULL;

// longest wait for a conversion while holding the mutex (as in analogRead())
#define ADC_TIMEOUT_MS 20

void ln_adc_init(void) {
	adc_mutex = xSemaphoreCreateMutex();
}

void ln_adc_lock(void) {
	if (adc_mutex)
		xSemaphoreTake(adc_mutex, portMAX_DELAY);
}

void ln_adc_unlock(void) {
	if (adc_mutex)
		xSemaphoreGive(adc_mutex);
}

/**
 * @brief Add a channel to the running ADC (or start it with this channel).
 * Must be called with the ADC locked. Every caller uses the same parameters,
 * so adding a channel does not change the conversion set-up of the others.
 */
void ln_adc_add_channel(adc_ch_t ch)
{
	adc_init_t_def adc_init;

	memset(&adc_init, 0, sizeof(adc_init_t_def));
	adc_init.adc_ch  = ch; // hal_adc_init() adds it to the selected channels
	adc_init.adc_conv_mode = ADC_CONV_MODE_CONTINUE;
	adc_init.adc_presc = 0xFF;
	adc_init.adc_ov_smp_ratio = ADC_OVER_SAMPLING_RATIO_X8;
	adc_init.adc_ov_smp_ratio_en = ADC_OVER_SAMPLING_EN_STATUS_BIT0;
	hal_adc_init(ADC_BASE, &adc_init);

	hal_adc_en(ADC_BASE, HAL_ENABLE);

	hal_adc_start_conv(ADC_BASE);
}

uint16_t cal_adc_read(adc_ch_t ch)
{
	// on a time-out the previous value is returned: the calibration only follows slow changes
	static uint16_t read_adc = 0;

	ln_adc_lock();
	// bounded: analogRead() waits for this mutex, so a stopped ADC must not hold it forever
	TickType_t start = xTaskGetTickCount();
	while (hal_adc_get_conv_status(ADC_BASE, ch) == 0) {
		if (xTaskGetTickCount() - start > pdMS_TO_TICKS(ADC_TIMEOUT_MS)) {
			ln_adc_unlock();
			return read_adc;
		}
	}

	read_adc = hal_adc_get_data(ADC_BASE, ch);

	hal_adc_clr_conv_status(ADC_BASE,ch);
	ln_adc_unlock();

	return read_adc;
}

void cal_temp_app_task_entry()
{
	int8_t cap_comp = 0;
	uint16_t adc_val = 0;

	if (NVDS_ERR_OK == ln_nvds_get_xtal_comp_val((uint8_t *)&cap_comp)) {
		if ((uint8_t)cap_comp == 0xFF) {
			cap_comp = 0;
		}
	}

	ln_adc_lock();
	ln_adc_add_channel(ADC_CH0);
	ln_adc_unlock();

	wifi_temp_cal_init(cal_adc_read(ADC_CH0), cap_comp);

	while (1)
	{
		OS_MsDelay(1000);

		adc_val = cal_adc_read(ADC_CH0);
		wifi_do_temp_cal_period(adc_val);
	}
}
