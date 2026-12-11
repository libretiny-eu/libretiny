/* This file was auto-generated from t3-2s.json using boardgen */

#include <Arduino.h>

#ifdef LT_VARIANT_INCLUDE
#include LT_VARIANT_INCLUDE
#endif

// clang-format off
PinInfo lt_arduino_pin_info_list[PINS_COUNT] = {
	// D0: P32, PWM6
	{GPIO32, PIN_GPIO | PIN_IRQ | PIN_PWM,                                PIN_NONE, 0},
	// D1: P24, PWM4, ADC2
	{GPIO24, PIN_GPIO | PIN_IRQ | PIN_PWM | PIN_ADC,                      PIN_NONE, 0},
	// D2: P10, UART0_RX
	{GPIO10, PIN_GPIO | PIN_IRQ | PIN_UART,                               PIN_NONE, 0},
	// D3: P18, PWM0
	{GPIO18, PIN_GPIO | PIN_IRQ | PIN_PWM,                                PIN_NONE, 0},
	// D4: P11, UART0_TX
	{GPIO11, PIN_GPIO | PIN_IRQ | PIN_UART,                               PIN_NONE, 0},
	// D5: P25, PWM5, ADC1
	{GPIO25, PIN_GPIO | PIN_IRQ | PIN_PWM | PIN_ADC,                      PIN_NONE, 0},
	// D6: P36, PWM10
	{GPIO36, PIN_GPIO | PIN_IRQ | PIN_PWM,                                PIN_NONE, 0},
	// D7: P34, PWM8
	{GPIO34, PIN_GPIO | PIN_IRQ | PIN_PWM,                                PIN_NONE, 0},
	// D8: P0, UART1_TX, ADC12, I2C1_SCL, SWCLK
	{GPIO0,  PIN_GPIO | PIN_IRQ | PIN_ADC | PIN_I2C | PIN_SWD | PIN_UART, PIN_NONE, 0},
	// D9: P1, UART1_RX, ADC13, I2C1_SDA, SWDIO
	{GPIO1,  PIN_GPIO | PIN_IRQ | PIN_ADC | PIN_I2C | PIN_SWD | PIN_UART, PIN_NONE, 0},
};

PinInfo *lt_arduino_pin_gpio_map[] = {
	[0]  = &(lt_arduino_pin_info_list[8]), // GPIO0 (D8)
	[1]  = &(lt_arduino_pin_info_list[9]), // GPIO1 (D9)
	[10] = &(lt_arduino_pin_info_list[2]), // GPIO10 (D2)
	[11] = &(lt_arduino_pin_info_list[4]), // GPIO11 (D4)
	[18] = &(lt_arduino_pin_info_list[3]), // GPIO18 (D3)
	[24] = &(lt_arduino_pin_info_list[1]), // GPIO24 (D1)
	[25] = &(lt_arduino_pin_info_list[5]), // GPIO25 (D5)
	[32] = &(lt_arduino_pin_info_list[0]), // GPIO32 (D0)
	[34] = &(lt_arduino_pin_info_list[7]), // GPIO34 (D7)
	[36] = &(lt_arduino_pin_info_list[6]), // GPIO36 (D6)
};
// clang-format on
