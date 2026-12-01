/* Copyright (c) Etienne Le Cousin 2024-02-17. */

#include <ArduinoPrivate.h>

void pinMode(pin_size_t pinNumber, PinMode pinMode) {
	pinCheckGetData(pinNumber, PIN_GPIO, );

	if (pinEnabled(pin, PIN_GPIO) && data->gpioMode == pinMode)
		return;

	// GPIO can't be used together with PWM
	pinRemoveMode(pin, PIN_PWM);

	gpio_init_t_def *gpio = data->gpio;
	if (!gpio) {
		// allocate memory if pin not used before
		data->gpio = gpio = malloc(sizeof(gpio_init_t_def));
		pinEnable(pin, PIN_GPIO);
	}

	gpio->pin		= GPIO_GET_PIN(pinNumber);
	gpio->speed		= GPIO_NORMAL_SPEED;
	gpio->mode		= GPIO_MODE_DIGITAL;
	data->gpio_base = GPIO_GET_BASE(pinNumber);
	data->gpioMode	= pinMode;

	switch (pinMode) {
		case INPUT:
			gpio->dir  = GPIO_INPUT;
			gpio->pull = GPIO_PULL_NONE;
			break;
		case INPUT_PULLDOWN:
			gpio->dir  = GPIO_INPUT;
			gpio->pull = GPIO_PULL_DOWN;
			break;
		case INPUT_PULLUP:
			gpio->dir  = GPIO_INPUT;
			gpio->pull = GPIO_PULL_UP;
			break;
		case OUTPUT:
			gpio->dir  = GPIO_OUTPUT;
			gpio->pull = GPIO_PULL_NONE;
			break;
		case OUTPUT_OPENDRAIN:
			// emulated: released (input) for HIGH, driven low (output 0) for LOW;
			// release the pin before clearing the latch, so that a pin that was an
			// output driving HIGH does not pulse low on the bus
			hal_gpio_pin_direction_set(data->gpio_base, gpio->pin, GPIO_INPUT);
			hal_gpio_pin_reset(data->gpio_base, gpio->pin);
			gpio->dir  = GPIO_INPUT;
			gpio->pull = GPIO_PULL_NONE;
			break;
		default:
			return;
	}

	// take the pin back from any peripheral routed to it (UART, I2C, PWM, ...)
	if (data->gpio_base == GPIOA_BASE ? IS_GPIOA_AFIO(gpio->pin) : IS_GPIOB_AFIO(gpio->pin))
		hal_gpio_pin_afio_en(data->gpio_base, gpio->pin, HAL_DISABLE);

	hal_gpio_init(data->gpio_base, gpio);
}

void digitalWrite(pin_size_t pinNumber, PinStatus status) {
	pinCheckGetData(pinNumber, PIN_GPIO, );
	pinSetOutputPull(pin, data, pinNumber, status);
	if (data->gpioMode == OUTPUT_OPENDRAIN) {
		// HIGH: release the line (input); LOW: drive it low (latch 0, output)
		if (!status)
			hal_gpio_pin_reset(data->gpio_base, data->gpio->pin);
		hal_gpio_pin_direction_set(data->gpio_base, data->gpio->pin, status ? GPIO_INPUT : GPIO_OUTPUT);
		return;
	}
	if (status)
		hal_gpio_pin_set(data->gpio_base, data->gpio->pin);
	else
		hal_gpio_pin_reset(data->gpio_base, data->gpio->pin);
}

PinStatus digitalRead(pin_size_t pinNumber) {
	pinCheckGetData(pinNumber, PIN_GPIO, LOW);
	// an open-drain pin stays as it is: read the line level from the input register
	if (!(pinEnabled(pin, PIN_GPIO) && data->gpioMode == OUTPUT_OPENDRAIN))
		pinSetInputMode(pin, data, pinNumber);
	return hal_gpio_pin_input_read(data->gpio_base, data->gpio->pin);
}
