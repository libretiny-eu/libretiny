/* Copyright (c) Balázs Gyimesi 2026-11-30. */

#include "SPI.h"

#include <ArduinoPrivate.h>

#include <hal/hal_clock.h>

#include "spi_hw.h"

#define SPI_TIMEOUT_US 10000 // one byte at the slowest clock (156.25 kHz) takes 51 us
#define SPI_BR_MIN	   1	 // divider codes of the SDK: 1 = APB0 / 2 .. 8 = APB0 / 256
#define SPI_BR_MAX	   8

SPIClassLN882H SPI;

static bool pinUsable(pin_size_t pinNumber) {
	return pinNumber != PIN_INVALID && pinInfo(pinNumber) != NULL;
}

static void routePin(pin_size_t pinNumber, afio_function_t func, bool enable) {
	if (!pinUsable(pinNumber))
		return;
	PinInfo *pin	   = pinInfo(pinNumber);
	uint32_t base	   = GPIO_GET_BASE(pin->gpio);
	gpio_pin_t gpioPin = GPIO_GET_PIN(pin->gpio);
	if (enable) {
		// take the pin from GPIO / PWM / IRQ use first, then hand it to SPI0
		pinRemoveMode(pin, PIN_GPIO | PIN_PWM | PIN_IRQ);
		hal_gpio_pin_afio_select(base, gpioPin, func);
		hal_gpio_pin_afio_en(base, gpioPin, HAL_ENABLE);
	} else {
		hal_gpio_pin_afio_en(base, gpioPin, HAL_DISABLE);
		hal_gpio_pin_direction_set(base, gpioPin, GPIO_INPUT);
	}
}

void SPIClassLN882H::routePins(bool enable) {
	routePin(_sck, SPI0_CLK, enable);
	routePin(_mosi, SPI0_MOSI, enable);
	routePin(_miso, SPI0_MISO, enable);
}

bool SPIClassLN882H::begin(int sck, int miso, int mosi, int ss) {
	(void)ss; // chip select: a GPIO driven by the sketch
	if (_active)
		end();
	_sck  = sck < 0 ? PIN_INVALID : (pin_size_t)sck;
	_miso = miso < 0 ? PIN_INVALID : (pin_size_t)miso;
	_mosi = mosi < 0 ? PIN_INVALID : (pin_size_t)mosi;
	if (!pinUsable(_sck)) {
		LT_E("SPI: no SCK pin");
		return false;
	}
	routePins(true);
	_active = true;
	apply(_settings);
	return true;
}

void SPIClassLN882H::begin() {
	begin(_sck == PIN_INVALID ? -1 : _sck, _miso == PIN_INVALID ? -1 : _miso, _mosi == PIN_INVALID ? -1 : _mosi);
}

void SPIClassLN882H::end() {
	if (!_active)
		return;
	spi_hw_disable();
	routePins(false);
	_active = false;
}

void SPIClassLN882H::apply(const SPISettings &settings) {
	_settings = settings;
	if (!_active)
		return;

	// the smallest divider (2 .. 256) whose rate is not above the one asked for
	uint32_t apb0 = hal_clock_get_apb0_clk();
	uint32_t freq = settings.getClockFreq();
	uint8_t br	  = SPI_BR_MIN;
	while (br < SPI_BR_MAX && apb0 / (1UL << br) > freq)
		br++;
	_clock = apb0 / (1UL << br);

	SPIMode mode = settings.getDataMode();
	spi_hw_config(
		br,
		mode == SPI_MODE2 || mode == SPI_MODE3,
		mode == SPI_MODE1 || mode == SPI_MODE3,
		settings.getBitOrder() == LSBFIRST
	);
	LT_D("SPI: %lu Hz requested, divider %u = %lu Hz, mode %u", freq, 1U << br, _clock, mode);
}

void SPIClassLN882H::beginTransaction(SPISettings settings) {
	if (settings != _settings || !_clock)
		apply(settings);
}

void SPIClassLN882H::setFrequency(uint32_t freq) {
	apply(SPISettings(freq, _settings.getBitOrder(), _settings.getDataMode()));
}

void SPIClassLN882H::setDataMode(uint8_t mode) {
	apply(SPISettings(_settings.getClockFreq(), _settings.getBitOrder(), (SPIMode)mode));
}

void SPIClassLN882H::setBitOrder(uint8_t order) {
	apply(SPISettings(_settings.getClockFreq(), (BitOrder)order, _settings.getDataMode()));
}

// one byte both ways; time-outs keep a stuck peripheral from hanging the caller
static bool spiWait(int (*flag)(void)) {
	uint32_t start = micros();
	while (!flag()) {
		if (micros() - start > SPI_TIMEOUT_US)
			return false;
	}
	return true;
}

uint8_t SPIClassLN882H::transfer(uint8_t data) {
	if (!_active)
		return 0;
	if (!spiWait(spi_hw_txe))
		return 0;
	spi_hw_send(data);
	if (!spiWait(spi_hw_rxne))
		return 0;
	return spi_hw_recv();
}

uint16_t SPIClassLN882H::transfer16(uint16_t data) {
	bool msb   = _settings.getBitOrder() != LSBFIRST;
	uint8_t hi = transfer(msb ? data >> 8 : data & 0xFF);
	uint8_t lo = transfer(msb ? data & 0xFF : data >> 8);
	return msb ? (hi << 8 | lo) : (lo << 8 | hi);
}

void SPIClassLN882H::transferBytes(const uint8_t *out, uint8_t *in, size_t count) {
	for (size_t i = 0; i < count; i++) {
		uint8_t r = transfer(out ? out[i] : 0xFF);
		if (in)
			in[i] = r;
	}
	spi_hw_wait_idle();
}

void SPIClassLN882H::transfer(void *buf, size_t count) {
	transferBytes((const uint8_t *)buf, (uint8_t *)buf, count);
}

void SPIClassLN882H::writeBytes(const uint8_t *data, size_t count) {
	transferBytes(data, NULL, count);
}
