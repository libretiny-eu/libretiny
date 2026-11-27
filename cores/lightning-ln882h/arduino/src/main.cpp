/* Copyright (c) Etienne Le Cousin 2024-02-17. */

#include <ArduinoPrivate.h>

extern "C" {

extern void cal_temp_app_task_entry();

#define MAIN_TASK_STACK_SIZE	 8192
#define TEMP_APP_TASK_STACK_SIZE 1024

static OS_Thread_t g_mainTask_thread;
static OS_Thread_t g_temp_cal_thread;

void lt_init_arduino() {
	// Every AFIO-capable pin (PA00..PA12, PB03..PB09) can carry any of the 12 PWM outputs.
	// Board definitions cannot express a PWM role without a fixed channel number, so the pins
	// are marked here.
	for (uint32_t i = 0; i < PINS_COUNT; i++) {
		PinInfo *pin = &lt_arduino_pin_info_list[i];
		if (pin->gpio <= PA_12 || (pin->gpio >= PB_3 && pin->gpio <= PB_9))
			pin->supported |= PIN_PWM;
	}

#if LT_AUTO_DOWNLOAD_REBOOT && LT_ARD_HAS_SERIAL && LT_HW_UART0
	// initialize auto-download-reboot parser
	Serial0.begin(115200);
#endif
}

bool startMainTask() {
	OS_Status ret = OS_ThreadCreate(
		&g_mainTask_thread,
		"main",
		(OS_ThreadEntry_t)mainTask,
		NULL,
		OS_PRIORITY_BELOW_NORMAL,
		MAIN_TASK_STACK_SIZE
	);

	if (ret != OS_OK)
		return false;

	ret = OS_ThreadCreate(
		&g_temp_cal_thread,
		"TempCal",
		(OS_ThreadEntry_t)cal_temp_app_task_entry,
		NULL,
		OS_PRIORITY_BELOW_NORMAL,
		TEMP_APP_TASK_STACK_SIZE
	);

	if (ret != OS_OK) {
		return false;
	}

	OS_ThreadStartScheduler();
	return true;
}

void wait_for_debug() {
	while (((CoreDebug->DHCSR) & CoreDebug_DHCSR_C_DEBUGEN_Msk) == 0) {
		asm("nop");
	}
	delay(1000);
}

} // extern "C"
