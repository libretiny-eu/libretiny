/* Copyright (c) Balázs Gyimesi 2026-11-30. */

#pragma once

#include <Arduino.h>
#include <api/HardwareSPI.h>

// SPI master on the LN882H's SPI0 (SDK hal_spi). SCK / MOSI / MISO can be routed to any AFIO pin; chip select is
// left to the sketch (a GPIO), like most Arduino cores do. The clock is APB0 (40 MHz) divided by 2 .. 256: the
// closest rate not above the one asked for is used (20 MHz .. 156.25 kHz).
// arduino::SPIClass is a typedef of HardwareSPI in the Arduino API, hence the class name.

#ifndef PIN_SPI0_SCK
#define PIN_SPI0_SCK PIN_INVALID
#endif
#ifndef PIN_SPI0_MOSI
#define PIN_SPI0_MOSI PIN_INVALID
#endif
#ifndef PIN_SPI0_MISO
#define PIN_SPI0_MISO PIN_INVALID
#endif

class SPIClassLN882H : public HardwareSPI {
  private:
	pin_size_t _sck	 = PIN_SPI0_SCK;
	pin_size_t _miso = PIN_SPI0_MISO;
	pin_size_t _mosi = PIN_SPI0_MOSI;
	bool _active	 = false;
	SPISettings _settings;
	uint32_t _clock = 0; // the rate set, Hz

	void routePins(bool enable);
	void apply(const SPISettings &settings);

  public:
	// pins: -1 / PIN_INVALID = not used (MISO for write-only, MOSI for read-only)
	bool begin(int sck, int miso, int mosi, int ss = -1);
	void begin() override;
	void end() override;

	uint8_t transfer(uint8_t data) override;
	uint16_t transfer16(uint16_t data) override;
	void transfer(void *buf, size_t count) override;
	void transferBytes(const uint8_t *out, uint8_t *in, size_t count); // out or in may be NULL
	void writeBytes(const uint8_t *data, size_t count);

	void beginTransaction(SPISettings settings) override;

	void endTransaction(void) override {}

	void setFrequency(uint32_t freq);
	void setDataMode(uint8_t mode);
	void setBitOrder(uint8_t order);

	uint32_t getClock() const {
		return _clock;
	}

	// not supported (no interrupt-driven transfers)
	void usingInterrupt(int interruptNumber) override {}

	void notUsingInterrupt(int interruptNumber) override {}

	void attachInterrupt() override {}

	void detachInterrupt() override {}
};

extern SPIClassLN882H SPI;
