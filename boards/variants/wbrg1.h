/* WBRG1 (RTL8721CSM) - pins from the Tuya datasheet, functions from the
 * AmebaD SDK pin maps. PA_n = n, PB_n = 32 + n. */

#pragma once

// clang-format off

// Pins
// ----
#define PINS_COUNT         19 // Total GPIO count
#define NUM_DIGITAL_PINS   19 // Digital inputs/outputs
#define NUM_ANALOG_INPUTS  5  // ADC inputs
#define NUM_ANALOG_OUTPUTS 0  // PWM & DAC outputs
#define PINS_GPIO_MAX      55 // Last usable GPIO number

// Analog pins
// -----------
#define PIN_A0	 36u // PB4
#define PIN_A1	 37u // PB5
#define PIN_A2	 38u // PB6
#define PIN_A3	 39u // PB7
#define PIN_A4	 33u // PB1
#define PIN_ADC0 36u // PB4
#define PIN_ADC1 37u // PB5
#define PIN_ADC2 38u // PB6
#define PIN_ADC3 39u // PB7
#define PIN_ADC4 33u // PB1
#define PINS_ADC {36u, 37u, 38u, 39u, 33u}

// Serial ports
// ------------
// LOG_UART on PA7 (TX) / PA8 (RX) is the console and download port.
#define HAS_SERIAL0 1
#define HAS_SERIAL1 1
#define HAS_SERIAL2 1

#define PIN_SERIAL0_TX 7u  // PA7
#define PIN_SERIAL0_RX 8u  // PA8
#define PINS_SERIAL0_TX {7u}
#define PINS_SERIAL0_RX {8u}
// UART0 ("TX0/RX0") on PA18 (TX) / PA19 (RX).
#define PIN_SERIAL1_TX 18u // PA18
#define PIN_SERIAL1_RX 19u // PA19
#define PINS_SERIAL1_TX {18u}
#define PINS_SERIAL1_RX {19u}
// LP UART ("TX1/RX1") on PA12 (TX) / PA13 (RX).
#define PIN_SERIAL2_TX 12u // PA12
#define PIN_SERIAL2_RX 13u // PA13
#define PINS_SERIAL2_TX {12u}
#define PINS_SERIAL2_RX {13u}

#define SERIAL_INTERFACES_COUNT 3

// Pin names
// ---------
#define PIN_PA7  7u
#define PIN_PA8  8u
#define PIN_PA12 12u
#define PIN_PA13 13u
#define PIN_PA16 16u
#define PIN_PA17 17u
#define PIN_PA18 18u
#define PIN_PA19 19u
#define PIN_PA25 25u
#define PIN_PA26 26u
#define PIN_PA27 27u
#define PIN_PA28 28u
#define PIN_PB1  33u
#define PIN_PB4  36u
#define PIN_PB5  37u
#define PIN_PB6  38u
#define PIN_PB7  39u
#define PIN_PB22 54u
#define PIN_PB23 55u

// Pin function macros
// -------------------
#define PINS_GPIO {7u, 8u, 12u, 13u, 16u, 17u, 18u, 19u, 25u, 26u, 27u, 28u, 33u, 36u, 37u, 38u, 39u, 54u, 55u}

// clang-format on
