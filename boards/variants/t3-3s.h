/* This file was auto-generated from t3-3s.json using boardgen */

#pragma once

// clang-format off

// Pins
// ----
#define PINS_COUNT         12 // Total GPIO count
#define NUM_DIGITAL_PINS   12 // Digital inputs/outputs
#define NUM_ANALOG_INPUTS  4  // ADC inputs
#define NUM_ANALOG_OUTPUTS 7  // PWM & DAC outputs
#define PINS_GPIO_MAX      48 // Last usable GPIO number

// Wire Interfaces
// ---------------
#define PIN_WIRE1_SCL  0u // GPIO0
#define PIN_WIRE1_SDA  1u // GPIO1
#define PINS_WIRE1_SCL {0u}
#define PINS_WIRE1_SDA {1u}

// Serial ports
// ------------
#define PIN_SERIAL0_RX  10u // GPIO10
#define PIN_SERIAL0_TX  11u // GPIO11
#define PIN_SERIAL1_RX  1u  // GPIO1
#define PIN_SERIAL1_TX  0u  // GPIO0
#define PINS_SERIAL0_RX {10u}
#define PINS_SERIAL0_TX {11u}
#define PINS_SERIAL1_RX {1u}
#define PINS_SERIAL1_TX {0u}

// Pin function macros
// -------------------
#define PIN_ADC1  25u // GPIO25
#define PIN_ADC2  24u // GPIO24
#define PIN_ADC12 0u  // GPIO0
#define PIN_ADC13 1u  // GPIO1
#define PIN_P0    0u  // GPIO0
#define PIN_P1    1u  // GPIO1
#define PIN_P10   10u // GPIO10
#define PIN_P11   11u // GPIO11
#define PIN_P18   18u // GPIO18
#define PIN_P19   19u // GPIO19
#define PIN_P24   24u // GPIO24
#define PIN_P25   25u // GPIO25
#define PIN_P32   32u // GPIO32
#define PIN_P34   34u // GPIO34
#define PIN_P36   36u // GPIO36
#define PIN_P48   48u // GPIO48
#define PIN_PWM0  18u // GPIO18
#define PIN_PWM1  19u // GPIO19
#define PIN_PWM4  24u // GPIO24
#define PIN_PWM5  25u // GPIO25
#define PIN_PWM6  32u // GPIO32
#define PIN_PWM8  34u // GPIO34
#define PIN_PWM10 36u // GPIO36
#define PIN_RX0   10u // GPIO10
#define PIN_RX1   1u  // GPIO1
#define PIN_SCL1  0u  // GPIO0
#define PIN_SDA1  1u  // GPIO1
#define PIN_TX0   11u // GPIO11
#define PIN_TX1   0u  // GPIO0

// Port availability
// -----------------
#define HAS_SERIAL0             1
#define HAS_SERIAL1             1
#define HAS_WIRE1               1
#define SERIAL_INTERFACES_COUNT 2
#define WIRE_INTERFACES_COUNT   1

// Arduino pin names
// -----------------
#define PIN_D0  25u // GPIO25
#define PIN_D1  48u // GPIO48
#define PIN_D2  24u // GPIO24
#define PIN_D3  32u // GPIO32
#define PIN_D4  34u // GPIO34
#define PIN_D5  19u // GPIO19
#define PIN_D6  0u  // GPIO0
#define PIN_D7  1u  // GPIO1
#define PIN_D8  36u // GPIO36
#define PIN_D9  18u // GPIO18
#define PIN_D10 10u // GPIO10
#define PIN_D11 11u // GPIO11
#define PIN_A0  25u // GPIO25
#define PIN_A1  24u // GPIO24
#define PIN_A2  0u  // GPIO0
#define PIN_A3  1u  // GPIO1

// Static pin names
// ----------------
static const unsigned char A0 = PIN_A0;
static const unsigned char A1 = PIN_A1;
static const unsigned char A2 = PIN_A2;
static const unsigned char A3 = PIN_A3;
static const unsigned char D0 = PIN_D0;
static const unsigned char D1 = PIN_D1;
static const unsigned char D2 = PIN_D2;
static const unsigned char D3 = PIN_D3;
static const unsigned char D4 = PIN_D4;
static const unsigned char D5 = PIN_D5;
static const unsigned char D6 = PIN_D6;
static const unsigned char D7 = PIN_D7;
static const unsigned char D8 = PIN_D8;
static const unsigned char D9 = PIN_D9;
static const unsigned char D10 = PIN_D10;
static const unsigned char D11 = PIN_D11;
