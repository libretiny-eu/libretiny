/* Copyright (c) Etienne Le Cousin 2025-01-19. */

#include <ArduinoPrivate.h>

#include "Wire.h"

extern "C" {
#include <hal/hal_clock.h>
}

// I2C master on the SDK's hal_i2c (an STM32F1-style I2C block), polled.
// Any AFIO-capable pin can carry SDA / SCL.

#define WAIT_OK		 0
#define WAIT_NACK	 1
#define WAIT_TIMEOUT 2

#ifdef PIN_WIRE0_SDA
// Wire object associated to I2C0 interface.
TwoWire Wire(PIN_WIRE0_SDA, PIN_WIRE0_SCL);
#endif

TwoWire::TwoWire() {
	_timeout = 50;
}

TwoWire::TwoWire(int8_t sda, int8_t scl) {
	_timeout = 50;
	_sda	 = sda;
	_scl	 = scl;
}

TwoWire::~TwoWire() {}

static bool pinUsable(int8_t pinNumber) {
	if (pinNumber < 0)
		return false;
	PinInfo *pin = pinInfo(pinNumber);
	return pin && pinSupported(pin, PIN_I2C);
}

void TwoWire::routePins(bool enable) {
	const int8_t pins[]				  = {_sda, _scl};
	const afio_function_t functions[] = {I2C0_SDA, I2C0_SCL};
	for (uint8_t i = 0; i < 2; i++) {
		PinInfo *pin = pinInfo(pins[i]);
		if (!pin)
			continue;
		uint32_t base	   = pin->gpio >> 4 ? GPIOB_BASE : GPIOA_BASE;
		gpio_pin_t gpioPin = (gpio_pin_t)(1 << (pin->gpio & 0xF));
		if (enable) {
			// digital input buffer on (the pin may have been in analog mode); the internal
			// pull-up helps short buses, external pull-ups are still recommended
			hal_gpio_pin_mode_set(base, gpioPin, GPIO_MODE_DIGITAL);
			hal_gpio_pin_pull_set(base, gpioPin, GPIO_PULL_UP);
			hal_gpio_pin_afio_select(base, gpioPin, functions[i]);
			hal_gpio_pin_afio_en(base, gpioPin, HAL_ENABLE);
		} else {
			hal_gpio_pin_afio_en(base, gpioPin, HAL_DISABLE);
			hal_gpio_pin_pull_set(base, gpioPin, GPIO_PULL_NONE);
		}
	}
}

bool TwoWire::setPins(int8_t sda, int8_t scl) {
	// return true when changing pins on initialized I2C
	if (_inSetPins)
		return true;
	// check if pins are provided and usable
	if (!pinUsable(sda) || !pinUsable(scl) || sda == scl) {
		LT_E("I2C pins SDA=%d, SCL=%d invalid", sda, scl);
		return false;
	}
	if (sda == _sda && scl == _scl && _active)
		return true;

	// restart I2C if changing pins
	// this will never be called from begin()
	if (_active) {
		_inSetPins = true;
		end();
		_sda = sda;
		_scl = scl;
		begin();
		_inSetPins = false;
		return true;
	}
	_sda = sda;
	_scl = scl;
	return true;
}

void TwoWire::applyClock() {
	// fast-mode timing with Tlow / Thigh = 16 / 9: SCL period = 25 * CCR peripheral clocks
	// (SDK I2C driver: ccr = apb0 / 25 / f; APB0 = 40 MHz gives 1.6 MHz / f)
	uint32_t apb0 = hal_clock_get_apb0_clk();
	uint32_t ccr  = (apb0 + 25 * _freq - 1) / (25 * _freq); // round up: never faster than asked
	if (ccr < 1)
		ccr = 1;
	if (ccr > 2047)
		ccr = 2047;

	i2c_init_t_def init;
	memset(&init, 0, sizeof(init));
	init.i2c_peripheral_clock_freq = 4; // SDK default ("for filtering")
	init.i2c_master_mode_sel	   = I2C_FM_MODE;
	init.i2c_fm_mode_duty_cycle	   = I2C_FM_MODE_DUTY_CYCLE_2;
	init.i2c_ccr				   = ccr;
	init.i2c_trise				   = 0xF; // SDK recommended value

	hal_i2c_en(I2C_BASE, HAL_DISABLE);
	hal_i2c_init(I2C_BASE, &init);
	hal_i2c_en(I2C_BASE, HAL_ENABLE);
	LT_D("I2C: %lu Hz requested, CCR %lu = %lu Hz", _freq, ccr, apb0 / 25 / ccr);
}

bool TwoWire::begin(int8_t sda, int8_t scl, uint32_t frequency) {
	if (_active)
		return true;
	// set private i2c pins
	if (!setPins(sda, scl))
		return false;
	// use default frequency
	if (!frequency)
		frequency = WIRE_DEFAULT_FREQ;
	_freq = frequency;

	routePins(true);
	// the SDK's init sequence: configure and enable, no state-machine reset (the block
	// starts from a full reset: at boot, and after end(), which calls hal_i2c_deinit())
	applyClock();
	_active		= true;
	_holdingBus = false;
	return true;
}

bool TwoWire::begin(uint8_t address, int8_t sda, int8_t scl, uint32_t frequency) {
	// slave mode would need the I2C interrupt and onReceive()/onRequest() support
	LT_E("I2C slave mode is not supported");
	return false;
}

bool TwoWire::end() {
	if (!_active)
		return true;
	if (_holdingBus)
		hal_i2c_master_stop(I2C_BASE);
	hal_i2c_en(I2C_BASE, HAL_DISABLE);
	hal_i2c_deinit();
	routePins(false);
	_active		= false;
	_holdingBus = false;
	return true;
}

bool TwoWire::setClock(uint32_t freq) {
	if (!freq)
		return false;
	_freq = freq;
	if (_active)
		applyClock();
	return true;
}

uint8_t TwoWire::waitFlag(uint8_t flag, bool checkNack) {
	unsigned long start = millis();
	while (!hal_i2c_get_status_flag(I2C_BASE, (i2c_status_flag_t)flag)) {
		if (checkNack && hal_i2c_get_status_flag(I2C_BASE, I2C_STATUS_FLAG_AF))
			return WAIT_NACK;
		if (hal_i2c_get_status_flag(I2C_BASE, I2C_STATUS_FLAG_ARLO) ||
			hal_i2c_get_status_flag(I2C_BASE, I2C_STATUS_FLAG_BERR))
			return WAIT_TIMEOUT;
		if (millis() - start > _timeout)
			return WAIT_TIMEOUT;
	}
	return WAIT_OK;
}

void TwoWire::recover() {
	// stop whatever is going on and reset the state machine (clears error flags), then
	// configure the block again: on an STM32-style I2C the reset may also clear the
	// configuration, and setting it again costs nothing
	hal_i2c_master_stop(I2C_BASE);
	hal_i2c_clr_status_flag(I2C_BASE, I2C_STATUS_FLAG_AF);
	hal_i2c_clr_status_flag(I2C_BASE, I2C_STATUS_FLAG_ARLO);
	hal_i2c_clr_status_flag(I2C_BASE, I2C_STATUS_FLAG_BERR);
	hal_i2c_master_reset(I2C_BASE);
	applyClock();
	_holdingBus = false;
}

// Returns an endTransmission() code: 0 = address ACKed, 2 = address NACKed, 4 = bus error / time-out.
uint8_t TwoWire::startTransfer(uint8_t address, bool read) {
	if (_holdingBus) {
		// repeated START: the SDK resets the state machine first ("the bus can not
		// run start operation" otherwise); the lines stay as they are, so the next
		// START is a repeated one on the wire
		hal_i2c_master_reset(I2C_BASE);
		_holdingBus = false;
	} else {
		unsigned long start = millis();
		while (hal_i2c_get_status_flag(I2C_BASE, I2C_STATUS_FLAG_BUSY)) {
			if (millis() - start > _timeout) {
				LT_W("I2C bus busy");
				recover();
				return 4;
			}
		}
	}

	// START (returns at once, completion is polled below with the time-out)
	hal_i2c_master_start(I2C_BASE, 0);
	if (waitFlag(I2C_STATUS_FLAG_SB, false) != WAIT_OK) {
		recover();
		return 4;
	}

	// 7-bit address, R/W in bit 0
	hal_i2c_master_send_data(I2C_BASE, (uint8_t)((address << 1) | (read ? 1 : 0)));
	switch (waitFlag(I2C_STATUS_FLAG_ADDR, true)) {
		case WAIT_OK: {
			// The LN882H sets ADDR when the address byte is out, also when it is NACKed: AF
			// follows with the ACK bit (the SDK's own address scan waits 1 ms after ADDR before
			// it checks AF). Taking ADDR alone as the ACK sent data after a NACKed address and
			// made scans find absent devices (seen on the bus with a C3 capture, 2026-11-30).
			// Watch AF for two bit times (the clock is held low after the ACK until ADDR is
			// cleared, so the wait costs nothing on the wire).
			uint32_t waitUs = 2000000 / _freq + 2;
			uint32_t t0		= micros();
			while ((uint32_t)(micros() - t0) < waitUs) {
				if (hal_i2c_get_status_flag(I2C_BASE, I2C_STATUS_FLAG_AF)) {
					hal_i2c_clr_status_flag(I2C_BASE, I2C_STATUS_FLAG_AF);
					hal_i2c_master_stop(I2C_BASE);
					return 2;
				}
			}
			return 0;
		}
		case WAIT_NACK:
			hal_i2c_clr_status_flag(I2C_BASE, I2C_STATUS_FLAG_AF);
			hal_i2c_master_stop(I2C_BASE);
			return 2;
		default:
			recover();
			return 4;
	}
}

void TwoWire::stopTransfer(bool stopBit) {
	if (stopBit)
		hal_i2c_master_stop(I2C_BASE);
	_holdingBus = !stopBit;
}

void TwoWire::beginTransmission(uint8_t address) {
	_txAddr		= address;
	_txBegun	= true;
	_txOverflow = false;
	_txBuf.clear();
}

// Errors:
//  0 : Success
//  1 : Data too long
//  2 : NACK on transmit of address
//  3 : NACK on transmit of data
//  4 : Other error
uint8_t TwoWire::endTransmission(bool stopBit) {
	if (!_active || !_txBegun)
		return 4;
	_txBegun = false;
	if (_txOverflow) {
		_txBuf.clear();
		return 1;
	}

	uint8_t ret = startTransfer(_txAddr, false);
	if (ret) {
		_txBuf.clear();
		return ret;
	}
	// clear ADDR (read SR1 then SR2)
	hal_i2c_clear_sr(I2C_BASE);

	bool sent = false;
	while (_txBuf.available()) {
		uint8_t wait = waitFlag(I2C_STATUS_FLAG_TXE, true);
		if (wait == WAIT_OK) {
			hal_i2c_master_send_data(I2C_BASE, (uint8_t)_txBuf.read_char());
			sent = true;
			continue;
		}
		_txBuf.clear();
		if (wait == WAIT_NACK) {
			hal_i2c_clr_status_flag(I2C_BASE, I2C_STATUS_FLAG_AF);
			hal_i2c_master_stop(I2C_BASE);
			return 3;
		}
		recover();
		return 4;
	}
	if (sent) {
		// wait until the last byte (and its ACK) is on the wire
		uint8_t wait = waitFlag(I2C_STATUS_FLAG_BTF, true);
		if (wait == WAIT_NACK) {
			hal_i2c_clr_status_flag(I2C_BASE, I2C_STATUS_FLAG_AF);
			hal_i2c_master_stop(I2C_BASE);
			return 3;
		}
		if (wait != WAIT_OK) {
			recover();
			return 4;
		}
	}
	stopTransfer(stopBit);
	return 0;
}

size_t TwoWire::requestFrom(uint8_t address, size_t len, bool stopBit) {
	_rxBuf.clear();
	if (!_active || !len)
		return 0;
	if (len > SERIAL_BUFFER_SIZE)
		len = SERIAL_BUFFER_SIZE;
	// A read always ends with STOP, whatever stopBit says: the master receiver clocks the
	// next byte as soon as one is read, until STOP (or START) is set, and the SDK has no
	// sequence that keeps the bus after a read. A repeated START *before* a read
	// (endTransmission(false), then requestFrom()) works.
	(void)stopBit;

	if (!_holdingBus) {
		// In master-receiver mode the LN882H flags no NACK of the address (AF stays 0, measured
		// with the raw HAL: ADDR comes 9 bit times after START either way), so a read from an
		// absent device clocked in 0xFF bytes. Address the device for writing first, where a
		// NACK shows, then go on with a repeated START (as after endTransmission(false)).
		if (startTransfer(address, false))
			return 0;
		hal_i2c_clear_sr(I2C_BASE); // clear ADDR; nothing to send
		_holdingBus = true;
	}
	if (startTransfer(address, true))
		return 0;

	// The steps below that end the transfer must follow the previous step within one
	// byte time (the next byte is already on the wire), so they run with interrupts
	// masked; each masked section is a few register accesses.
	uint32_t primask;

	// ACK every byte but the last one. Set after startTransfer(): the state-machine reset
	// before a repeated START may clear it (the SDK sets it after the reset as well). A
	// single byte is NACKed: ACK off before ADDR is cleared.
	hal_i2c_ack_en(I2C_BASE, len > 1 ? HAL_ENABLE : HAL_DISABLE);
	primask = __get_PRIMASK();
	__disable_irq();
	// clear ADDR (read SR1 then SR2), then read DR once to drop a stale byte, as the SDK does
	hal_i2c_clear_sr(I2C_BASE);
	hal_i2c_master_recv_data(I2C_BASE);
	if (len == 1)
		// a single byte: STOP right after ADDR is cleared
		hal_i2c_master_stop(I2C_BASE);
	__set_PRIMASK(primask);

	size_t count = 0;
	while (count < len) {
		if (waitFlag(I2C_STATUS_FLAG_RXNE, false) != WAIT_OK) {
			recover();
			_rxBuf.clear();
			return 0;
		}
		primask = __get_PRIMASK();
		__disable_irq();
		uint8_t data = hal_i2c_master_recv_data(I2C_BASE);
		if (count == len - 2) {
			// the second-last byte was just read: NACK the last one and STOP after it
			hal_i2c_ack_en(I2C_BASE, HAL_DISABLE);
			hal_i2c_master_stop(I2C_BASE);
		}
		__set_PRIMASK(primask);
		_rxBuf.store_char(data);
		count++;
	}
	_holdingBus = false;
	return count;
}

size_t TwoWire::write(uint8_t data) {
	if (!_txBegun)
		return 0;
	if (_txBuf.isFull()) {
		_txOverflow = true;
		return 0;
	}
	_txBuf.store_char(data);
	return 1;
}

size_t TwoWire::write(const uint8_t *data, size_t len) {
	for (size_t i = 0; i < len; i++) {
		if (!write(data[i]))
			return i;
	}
	return len;
}

int TwoWire::available() {
	return _rxBuf.available();
}

int TwoWire::read() {
	return _rxBuf.read_char();
}

int TwoWire::peek() {
	return _rxBuf.peek();
}

void TwoWire::flush() {}
