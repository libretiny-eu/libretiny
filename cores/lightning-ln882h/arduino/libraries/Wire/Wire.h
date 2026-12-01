/* Copyright (c) Etienne Le Cousin 2025-01-19. */

#pragma once

#include <Arduino.h>
#include <HardwareI2C.h>
#include <api/RingBuffer.h>

#define Wire1 Wire

#define WIRE_HAS_END	  1
#define WIRE_DEFAULT_FREQ 100000

using arduino::RingBuffer;

class TwoWire : public HardwareI2C {
  private:
	bool _active	 = false; // bus set up by begin()
	bool _holdingBus = false; // last transfer ended without STOP (next one is a repeated START)
	bool _txBegun	 = false; // between beginTransmission() and endTransmission()
	bool _txOverflow = false; // write() found the TX buffer full
	uint8_t _txAddr	 = 0;
	bool _inSetPins	 = false;

	RingBuffer _rxBuf;
	RingBuffer _txBuf;

	void routePins(bool enable);
	void applyClock();
	uint8_t waitFlag(uint8_t flag, bool checkNack);
	uint8_t startTransfer(uint8_t address, bool read);
	void stopTransfer(bool stopBit);
	void recover();

  public:
	TwoWire();
	TwoWire(int8_t sda, int8_t scl);
	~TwoWire();

	bool setPins(int8_t sda, int8_t scl);

	bool begin(int8_t sda, int8_t scl, uint32_t frequency = 0);
	bool begin(uint8_t address, int8_t sda, int8_t scl, uint32_t frequency = 0);
	bool end();

	bool setClock(uint32_t freq);

	void beginTransmission(uint8_t address);
	uint8_t endTransmission(bool stopBit);

	size_t requestFrom(uint8_t address, size_t len, bool stopBit);
	size_t write(uint8_t data);
	size_t write(const uint8_t *data, size_t len);

	// Wire.write(0x10) passes an int: resolve it as on AVR / ESP Arduino
	inline size_t write(int data) {
		return write((uint8_t)data);
	}

	inline size_t write(unsigned int data) {
		return write((uint8_t)data);
	}

	inline size_t write(long data) {
		return write((uint8_t)data);
	}

	inline size_t write(unsigned long data) {
		return write((uint8_t)data);
	}

	int available();
	int read();
	int peek();
	void flush();

	using HardwareI2C::begin;
	using HardwareI2C::endTransmission;
	using HardwareI2C::requestFrom;
	using HardwareI2C::write;
	using Print::write;
};

#ifdef PIN_WIRE0_SDA
extern TwoWire Wire;
#endif
#ifdef PIN_WIRE1_SDA
extern TwoWire Wire1;
#endif
