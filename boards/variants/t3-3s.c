/* This file was auto-generated from t3-3s.json using boardgen */

#include <Arduino.h>

#ifdef LT_VARIANT_INCLUDE
#include LT_VARIANT_INCLUDE
#endif

// clang-format off
PinInfo lt_arduino_pin_info_list[PINS_COUNT] = {
	// D0: P25, PWM5, ADC1
	{GPIO25, PIN_GPIO | PIN_IRQ | PIN_PWM | PIN_ADC,                      PIN_NONE, 0},
	// D1: P48
	{GPIO48, PIN_GPIO | PIN_IRQ,                                          PIN_NONE, 0},
	// D2: P24, PWM4, ADC2
	{GPIO24, PIN_GPIO | PIN_IRQ | PIN_PWM | PIN_ADC,                      PIN_NONE, 0},
	// D3: P32, PWM6
	{GPIO32, PIN_GPIO | PIN_IRQ | PIN_PWM,                                PIN_NONE, 0},
	// D4: P34, PWM8
	{GPIO34, PIN_GPIO | PIN_IRQ | PIN_PWM,                                PIN_NONE, 0},
	// D5: P19, PWM1
	{GPIO19, PIN_GPIO | PIN_IRQ | PIN_PWM,                                PIN_NONE, 0},
	// D6: P0, UART1_TX, ADC12, I2C1_SCL, SWCLK
	{GPIO0,  PIN_GPIO | PIN_IRQ | PIN_ADC | PIN_I2C | PIN_SWD | PIN_UART, PIN_NONE, 0},
	// D7: P1, UART1_RX, ADC13, I2C1_SDA, SWDIO
	{GPIO1,  PIN_GPIO | PIN_IRQ | PIN_ADC | PIN_I2C | PIN_SWD | PIN_UART, PIN_NONE, 0},
	// D8: P36, PWM10
	{GPIO36, PIN_GPIO | PIN_IRQ | PIN_PWM,                                PIN_NONE, 0},
	// D9: P18, PWM0
	{GPIO18, PIN_GPIO | PIN_IRQ | PIN_PWM,                                PIN_NONE, 0},
	// D10: P10, UART0_RX
	{GPIO10, PIN_GPIO | PIN_IRQ | PIN_UART,                               PIN_NONE, 0},
	// D11: P11, UART0_TX
	{GPIO11, PIN_GPIO | PIN_IRQ | PIN_UART,                               PIN_NONE, 0},
};

PinInfo *lt_arduino_pin_gpio_map[] = {
	[0]  = &(lt_arduino_pin_info_list[6]),  // GPIO0 (D6)
	[1]  = &(lt_arduino_pin_info_list[7]),  // GPIO1 (D7)
	[10] = &(lt_arduino_pin_info_list[10]), // GPIO10 (D10)
	[11] = &(lt_arduino_pin_info_list[11]), // GPIO11 (D11)
	[18] = &(lt_arduino_pin_info_list[9]),  // GPIO18 (D9)
	[19] = &(lt_arduino_pin_info_list[5]),  // GPIO19 (D5)
	[24] = &(lt_arduino_pin_info_list[2]),  // GPIO24 (D2)
	[25] = &(lt_arduino_pin_info_list[0]),  // GPIO25 (D0)
	[32] = &(lt_arduino_pin_info_list[3]),  // GPIO32 (D3)
	[34] = &(lt_arduino_pin_info_list[4]),  // GPIO34 (D4)
	[36] = &(lt_arduino_pin_info_list[8]),  // GPIO36 (D8)
	[48] = &(lt_arduino_pin_info_list[1]),  // GPIO48 (D1)
};
// clang-format on
