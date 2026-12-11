/* This file was auto-generated from t3-e2.json using boardgen */

#include <Arduino.h>

#ifdef LT_VARIANT_INCLUDE
#include LT_VARIANT_INCLUDE
#endif

// clang-format off
PinInfo lt_arduino_pin_info_list[PINS_COUNT] = {
	// D0: P41, UART2_TX
	{GPIO41, PIN_GPIO | PIN_IRQ | PIN_UART,                               PIN_NONE, 0},
	// D1: P40, UART2_RX
	{GPIO40, PIN_GPIO | PIN_IRQ | PIN_UART,                               PIN_NONE, 0},
	// D2: P18, PWM0
	{GPIO18, PIN_GPIO | PIN_IRQ | PIN_PWM,                                PIN_NONE, 0},
	// D3: P19, PWM1
	{GPIO19, PIN_GPIO | PIN_IRQ | PIN_PWM,                                PIN_NONE, 0},
	// D4: P48
	{GPIO48, PIN_GPIO | PIN_IRQ,                                          PIN_NONE, 0},
	// D5: P24, PWM4, ADC2
	{GPIO24, PIN_GPIO | PIN_IRQ | PIN_PWM | PIN_ADC,                      PIN_NONE, 0},
	// D6: P25, PWM5, ADC1
	{GPIO25, PIN_GPIO | PIN_IRQ | PIN_PWM | PIN_ADC,                      PIN_NONE, 0},
	// D7: ADC4, P28
	{GPIO28, PIN_GPIO | PIN_IRQ | PIN_ADC,                                PIN_NONE, 0},
	// D8: P32, PWM6
	{GPIO32, PIN_GPIO | PIN_IRQ | PIN_PWM,                                PIN_NONE, 0},
	// D9: P34, PWM8
	{GPIO34, PIN_GPIO | PIN_IRQ | PIN_PWM,                                PIN_NONE, 0},
	// D10: P36, PWM10
	{GPIO36, PIN_GPIO | PIN_IRQ | PIN_PWM,                                PIN_NONE, 0},
	// D11: P1, UART1_RX, ADC13, I2C1_SDA, SWDIO
	{GPIO1,  PIN_GPIO | PIN_IRQ | PIN_ADC | PIN_I2C | PIN_SWD | PIN_UART, PIN_NONE, 0},
	// D12: P0, UART1_TX, ADC12, I2C1_SCL, SWCLK
	{GPIO0,  PIN_GPIO | PIN_IRQ | PIN_ADC | PIN_I2C | PIN_SWD | PIN_UART, PIN_NONE, 0},
	// D13: P12, ADC14, DP
	{GPIO12, PIN_GPIO | PIN_IRQ | PIN_ADC,                                PIN_NONE, 0},
	// D14: P13, ADC15, DN
	{GPIO13, PIN_GPIO | PIN_IRQ | PIN_ADC,                                PIN_NONE, 0},
	// D15: P10, UART0_RX
	{GPIO10, PIN_GPIO | PIN_IRQ | PIN_UART,                               PIN_NONE, 0},
	// D16: P11, UART0_TX
	{GPIO11, PIN_GPIO | PIN_IRQ | PIN_UART,                               PIN_NONE, 0},
	// D17: P14, SCK, I2C1_SCL
	{GPIO14, PIN_GPIO | PIN_IRQ | PIN_I2C | PIN_SPI,                      PIN_NONE, 0},
	// D18: P15, CS, I2C1_SDA
	{GPIO15, PIN_GPIO | PIN_IRQ | PIN_I2C | PIN_SPI,                      PIN_NONE, 0},
	// D19: P16, MOSI
	{GPIO16, PIN_GPIO | PIN_IRQ | PIN_SPI,                                PIN_NONE, 0},
	// D20: P17, MISO
	{GPIO17, PIN_GPIO | PIN_IRQ | PIN_SPI,                                PIN_NONE, 0},
};

PinInfo *lt_arduino_pin_gpio_map[] = {
	[0]  = &(lt_arduino_pin_info_list[12]), // GPIO0 (D12)
	[1]  = &(lt_arduino_pin_info_list[11]), // GPIO1 (D11)
	[10] = &(lt_arduino_pin_info_list[15]), // GPIO10 (D15)
	[11] = &(lt_arduino_pin_info_list[16]), // GPIO11 (D16)
	[12] = &(lt_arduino_pin_info_list[13]), // GPIO12 (D13)
	[13] = &(lt_arduino_pin_info_list[14]), // GPIO13 (D14)
	[14] = &(lt_arduino_pin_info_list[17]), // GPIO14 (D17)
	[15] = &(lt_arduino_pin_info_list[18]), // GPIO15 (D18)
	[16] = &(lt_arduino_pin_info_list[19]), // GPIO16 (D19)
	[17] = &(lt_arduino_pin_info_list[20]), // GPIO17 (D20)
	[18] = &(lt_arduino_pin_info_list[2]),  // GPIO18 (D2)
	[19] = &(lt_arduino_pin_info_list[3]),  // GPIO19 (D3)
	[24] = &(lt_arduino_pin_info_list[5]),  // GPIO24 (D5)
	[25] = &(lt_arduino_pin_info_list[6]),  // GPIO25 (D6)
	[28] = &(lt_arduino_pin_info_list[7]),  // GPIO28 (D7)
	[32] = &(lt_arduino_pin_info_list[8]),  // GPIO32 (D8)
	[34] = &(lt_arduino_pin_info_list[9]),  // GPIO34 (D9)
	[36] = &(lt_arduino_pin_info_list[10]), // GPIO36 (D10)
	[40] = &(lt_arduino_pin_info_list[1]),  // GPIO40 (D1)
	[41] = &(lt_arduino_pin_info_list[0]),  // GPIO41 (D0)
	[48] = &(lt_arduino_pin_info_list[4]),  // GPIO48 (D4)
};
// clang-format on
