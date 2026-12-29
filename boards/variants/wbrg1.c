/* WBRG1 (RTL8721CSM) - pins from the Tuya datasheet, functions from the
 * AmebaD SDK pin maps. */

#include <Arduino.h>

#ifdef LT_VARIANT_INCLUDE
#include LT_VARIANT_INCLUDE
#endif

// clang-format off
PinInfo lt_arduino_pin_info_list[PINS_COUNT] = {
	// D0: PA7, LOG_TX
	{7u,  PIN_GPIO | PIN_IRQ | PIN_UART,                     PIN_NONE, 0},
	// D1: PA8, LOG_RX
	{8u,  PIN_GPIO | PIN_IRQ | PIN_UART,                     PIN_NONE, 0},
	// D2: PA12, PWM, SERIAL2_TX
	{12u, PIN_GPIO | PIN_IRQ | PIN_PWM | PIN_UART,           PIN_NONE, 0},
	// D3: PA13, PWM, SERIAL2_RX
	{13u, PIN_GPIO | PIN_IRQ | PIN_PWM | PIN_UART,           PIN_NONE, 0},
	// D4: PA16, SERIAL1_RTS
	{16u, PIN_GPIO | PIN_IRQ | PIN_UART,                     PIN_NONE, 0},
	// D5: PA17, SERIAL1_CTS
	{17u, PIN_GPIO | PIN_IRQ | PIN_UART,                     PIN_NONE, 0},
	// D6: PA18, SERIAL1_TX
	{18u, PIN_GPIO | PIN_IRQ | PIN_UART,                     PIN_NONE, 0},
	// D7: PA19, SERIAL1_RX
	{19u, PIN_GPIO | PIN_IRQ | PIN_UART,                     PIN_NONE, 0},
	// D8: PA25, PWM, I2C_SCL
	{25u, PIN_GPIO | PIN_IRQ | PIN_PWM | PIN_I2C,            PIN_NONE, 0},
	// D9: PA26, PWM, I2C_SDA
	{26u, PIN_GPIO | PIN_IRQ | PIN_PWM | PIN_I2C,            PIN_NONE, 0},
	// D10: PA27, SWD_DATA
	{27u, PIN_GPIO | PIN_IRQ,                                PIN_NONE, 0},
	// D11: PA28, PWM
	{28u, PIN_GPIO | PIN_IRQ | PIN_PWM,                      PIN_NONE, 0},
	// D12: PB1, A4
	{33u, PIN_GPIO | PIN_IRQ | PIN_ADC,                      PIN_NONE, 0},
	// D13: PB4, A0, PWM
	{36u, PIN_GPIO | PIN_IRQ | PIN_ADC | PIN_PWM,            PIN_NONE, 0},
	// D14: PB5, A1, PWM, I2C_SCL
	{37u, PIN_GPIO | PIN_IRQ | PIN_ADC | PIN_PWM | PIN_I2C,  PIN_NONE, 0},
	// D15: PB6, A2, I2C_SDA
	{38u, PIN_GPIO | PIN_IRQ | PIN_ADC | PIN_I2C,            PIN_NONE, 0},
	// D16: PB7, A3, PWM
	{39u, PIN_GPIO | PIN_IRQ | PIN_ADC | PIN_PWM,            PIN_NONE, 0},
	// D17: PB22, PWM
	{54u, PIN_GPIO | PIN_IRQ | PIN_PWM,                      PIN_NONE, 0},
	// D18: PB23, PWM
	{55u, PIN_GPIO | PIN_IRQ | PIN_PWM,                      PIN_NONE, 0},
};
// clang-format on

// Maps a GPIO number to its PinInfo; indices not listed stay NULL.
PinInfo *lt_arduino_pin_gpio_map[PINS_GPIO_MAX + 1] = {
	[7]	 = &(lt_arduino_pin_info_list[0]),	// D0
	[8]	 = &(lt_arduino_pin_info_list[1]),	// D1
	[12] = &(lt_arduino_pin_info_list[2]),	// D2
	[13] = &(lt_arduino_pin_info_list[3]),	// D3
	[16] = &(lt_arduino_pin_info_list[4]),	// D4
	[17] = &(lt_arduino_pin_info_list[5]),	// D5
	[18] = &(lt_arduino_pin_info_list[6]),	// D6
	[19] = &(lt_arduino_pin_info_list[7]),	// D7
	[25] = &(lt_arduino_pin_info_list[8]),	// D8
	[26] = &(lt_arduino_pin_info_list[9]),	// D9
	[27] = &(lt_arduino_pin_info_list[10]), // D10
	[28] = &(lt_arduino_pin_info_list[11]), // D11
	[33] = &(lt_arduino_pin_info_list[12]), // D12
	[36] = &(lt_arduino_pin_info_list[13]), // D13
	[37] = &(lt_arduino_pin_info_list[14]), // D14
	[38] = &(lt_arduino_pin_info_list[15]), // D15
	[39] = &(lt_arduino_pin_info_list[16]), // D16
	[54] = &(lt_arduino_pin_info_list[17]), // D17
	[55] = &(lt_arduino_pin_info_list[18]), // D18
};

void lt_init_variant() {
	// no board-specific init
}
