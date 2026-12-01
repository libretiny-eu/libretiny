/* Copyright (c) Etienne Le Cousin 2025-01-19. */

#include <ArduinoPrivate.h>

#ifndef PIN_ADC1
#define PIN_ADC1 -1
#endif
#ifndef PIN_ADC2
#define PIN_ADC2 -1
#endif
#ifndef PIN_ADC3
#define PIN_ADC3 -1
#endif
#ifndef PIN_ADC4
#define PIN_ADC4 -1
#endif
#ifndef PIN_ADC5
#define PIN_ADC5 -1
#endif
#ifndef PIN_ADC6
#define PIN_ADC6 -1
#endif
#ifndef PIN_ADC7
#define PIN_ADC7 -1
#endif

const uint32_t adc_channels[] = {
	-1,
	PIN_ADC1,
	PIN_ADC2,
	PIN_ADC3,
	PIN_ADC4,
	PIN_ADC5,
	PIN_ADC6,
	PIN_ADC7,
};

static adc_ch_t pinToAdcCh(uint32_t gpio) {
	for (uint8_t i = 0; i < ADC_CH_NUM; i++) {
		if (adc_channels[i] == gpio)
			return (adc_ch_t)(1 << i);
	}
	return ADC_CH0;
}

uint16_t analogReadVoltage(pin_size_t pinNumber) {
	uint16_t ret = 0;
	pinCheckGetInfo(pinNumber, PIN_ADC, 0);

	hal_gpio_pin_mode_set(GPIO_GET_BASE(pin->gpio), GPIO_GET_PIN(pin->gpio), GPIO_MODE_ANALOG);

	adc_ch_t ch = pinToAdcCh(pin->gpio);
	adc_init_t_def adc_init;

	memset(&adc_init, 0, sizeof(adc_init_t_def));
	adc_init.adc_ch				 = ch;
	adc_init.adc_conv_mode		 = ADC_CONV_MODE_CONTINUE;
	adc_init.adc_presc			 = 80;
	adc_init.adc_ov_smp_ratio	 = ADC_OVER_SAMPLING_RATIO_X8;
	adc_init.adc_ov_smp_ratio_en = ADC_OVER_SAMPLING_EN_STATUS_BIT0;
	hal_adc_init(ADC_BASE, &adc_init);

	hal_adc_en(ADC_BASE, HAL_ENABLE);

	hal_adc_start_conv(ADC_BASE);

	while (hal_adc_get_conv_status(ADC_BASE, ch) == 0)
		;

	ret = hal_adc_get_data(ADC_BASE, ch);

	hal_adc_clr_conv_status(ADC_BASE, ch);

	return (uint16_t)(3700UL * ret / 4095);
}

uint16_t analogReadMaxVoltage(pin_size_t pinNumber) {
	return 3300;
}

/* PWM
 *
 * LN882H has six advanced timers with two outputs (A, B) each. Output n (0..11) is
 * ADV_TIMER_PWM0 + n in the AFIO matrix and can be routed to any AFIO-capable pin
 * (PA00..PA12, PB03..PB09). Timer n / 2 drives it; even n use output A, odd n use output B.
 *
 * Timer clock is APB0 (40 MHz with the default SetSysClock()). In up-counting mode the
 * period is (load + 2) counts and the output is high for (compare) counts, with both
 * outputs inverted, as in the SDK PWM driver (ln_drv_pwm.c). The prescaler divides by
 * 1..64, load is 16 bits.
 *
 * Both outputs of a timer share its period. A pin is only given an output on a timer that
 * is free or already runs at the requested period, so a pin never changes another pin's
 * frequency. 0 % and 100 % are driven as steady GPIO levels (timer output disconnected).
 */

#define PWM_TIMERS	   6
#define PWM_CHANNELS   (PWM_TIMERS * 2)
#define PWM_DIV_MAX	   64	 // divider is (div + 1), div is a 6-bit field
#define PWM_COUNTS_MIN 2	 // period of load = 0
#define PWM_COUNTS_MAX 65536 // load = 65534, keeps compare (< counts) within 16 bits

static const uint32_t pwmTimerBase[PWM_TIMERS] = {
	ADV_TIMER_0_BASE,
	ADV_TIMER_1_BASE,
	ADV_TIMER_2_BASE,
	ADV_TIMER_3_BASE,
	ADV_TIMER_4_BASE,
	ADV_TIMER_5_BASE,
};

static PinInfo *pwmChannelPin[PWM_CHANNELS];
static uint32_t pwmTimerPeriod[PWM_TIMERS]; // microseconds, 0 = timer not configured
static uint32_t pwmTimerCounts[PWM_TIMERS]; // timer counts per period
static uint32_t pwmNoChannelWarned;			// GPIO bit mask: "no free channel" logged for the pin

static void pwmChannelEnable(uint8_t channel, hal_en_t en) {
	uint32_t base = pwmTimerBase[channel / 2];
	if (channel % 2)
		hal_adv_tim_b_en(base, en);
	else
		hal_adv_tim_a_en(base, en);
}

static void pwmChannelCompare(uint8_t channel, uint16_t compare) {
	uint32_t base = pwmTimerBase[channel / 2];
	if (channel % 2)
		hal_adv_tim_set_comp_b(base, compare);
	else
		hal_adv_tim_set_comp_a(base, compare);
}

static bool pwmTimerConfigure(uint8_t timer, uint32_t periodUs) {
	uint64_t total = (uint64_t)hal_clock_get_apb0_clk() * periodUs / 1000000;
	uint32_t div   = (total + PWM_COUNTS_MAX - 1) / PWM_COUNTS_MAX;
	if (div < 1)
		div = 1;
	if (div > PWM_DIV_MAX) {
		LT_W("PWM period %u us too long, using the longest possible", (unsigned)periodUs);
		div = PWM_DIV_MAX;
	}
	uint32_t counts = (total + div / 2) / div;
	if (counts > PWM_COUNTS_MAX)
		counts = PWM_COUNTS_MAX;
	if (counts < PWM_COUNTS_MIN) {
		LT_W("PWM period %u us too short", (unsigned)periodUs);
		return false;
	}

	// only called while the other output of this timer is unused
	adv_tim_init_t_def init;
	memset(&init, 0, sizeof(init));
	init.adv_tim_cnt_mode	= ADV_TIMER_CNT_MODE_INC;
	init.adv_tim_cha_inv_en = ADV_TIMER_CHA_INV_EN;
	init.adv_tim_chb_inv_en = ADV_TIMER_CHB_INV_EN;
	init.adv_tim_clk_div	= div - 1;
	init.adv_tim_load_value = counts - 2;
	hal_adv_tim_init(pwmTimerBase[timer], &init);

	pwmTimerPeriod[timer] = periodUs;
	pwmTimerCounts[timer] = counts;
	return true;
}

static int8_t pwmChannelAlloc(uint32_t periodUs) {
	// a free output on a timer already running at this period
	for (uint8_t timer = 0; timer < PWM_TIMERS; timer++) {
		if (pwmTimerPeriod[timer] != periodUs)
			continue;
		for (uint8_t channel = timer * 2; channel < timer * 2 + 2; channel++) {
			if (!pwmChannelPin[channel])
				return channel;
		}
	}
	// a timer with both outputs free
	for (uint8_t timer = 0; timer < PWM_TIMERS; timer++) {
		if (!pwmChannelPin[timer * 2] && !pwmChannelPin[timer * 2 + 1])
			return timer * 2;
	}
	return -1;
}

void pwmRelease(PinInfo *pin, PinData *data) {
	uint8_t channel	   = data->pwmChannel;
	uint8_t timer	   = channel / 2;
	uint32_t base	   = GPIO_GET_BASE(pin->gpio);
	gpio_pin_t gpioPin = GPIO_GET_PIN(pin->gpio);

	hal_gpio_pin_afio_en(base, gpioPin, HAL_DISABLE);
	hal_gpio_pin_direction_set(base, gpioPin, GPIO_INPUT);
	pwmChannelEnable(channel, HAL_DISABLE);

	pwmChannelPin[channel] = NULL;
	data->pwmRunning	   = false;
	if (!pwmChannelPin[timer * 2] && !pwmChannelPin[timer * 2 + 1])
		pwmTimerPeriod[timer] = 0;
}

void analogWrite(pin_size_t pinNumber, int value) {
	pinCheckGetData(pinNumber, PIN_PWM, );

	if (_analogWritePeriod <= 0) {
		LT_W("Invalid PWM period %d us", _analogWritePeriod);
		return;
	}
	uint32_t periodUs = _analogWritePeriod;

	// GPIO can't be used together with PWM
	pinRemoveMode(pin, PIN_GPIO | PIN_IRQ);

	uint32_t base	   = GPIO_GET_BASE(pin->gpio);
	gpio_pin_t gpioPin = GPIO_GET_PIN(pin->gpio);

	if (pinEnabled(pin, PIN_PWM)) {
		uint8_t channel = data->pwmChannel;
		uint8_t timer	= channel / 2;
		if (pwmTimerPeriod[timer] != periodUs) {
			if (pwmChannelPin[channel ^ 1]) {
				// the other output runs at the old period: move to another timer
				pinRemoveMode(pin, PIN_PWM);
			} else {
				// sole user of the timer: reconfigure it in place. The HAL cannot reset the
				// counter; if it is above the new load value, the first period may run on to
				// the 16-bit wrap (at most 65536 * div / APB0, ~105 ms at the longest period)
				// before the new period starts. The pin keeps its last level meanwhile.
				if (data->pwmRunning) {
					// hold the last level of the pin while the timer is stopped
					if (hal_gpio_pin_input_read(base, gpioPin))
						hal_gpio_pin_set(base, gpioPin);
					else
						hal_gpio_pin_reset(base, gpioPin);
					hal_gpio_pin_direction_set(base, gpioPin, GPIO_OUTPUT);
					hal_gpio_pin_afio_en(base, gpioPin, HAL_DISABLE);
					data->pwmRunning = false;
				}
				pwmChannelEnable(channel, HAL_DISABLE);
				if (!pwmTimerConfigure(timer, periodUs)) {
					pinRemoveMode(pin, PIN_PWM);
					return;
				}
			}
		}
	}

	if (!pinEnabled(pin, PIN_PWM)) {
		int8_t channel = pwmChannelAlloc(periodUs);
		if (channel < 0) {
			// log once per pin, not on every call (callers such as ESPHome write often)
			if (!(pwmNoChannelWarned & (1UL << pin->gpio)))
				LT_W("No free PWM channel for pin %u at %u us", pinNumber, (unsigned)periodUs);
			pwmNoChannelWarned |= 1UL << pin->gpio;
			return;
		}
		uint8_t timer = channel / 2;
		if (pwmTimerPeriod[timer] != periodUs && !pwmTimerConfigure(timer, periodUs))
			return;

		// start as a steady low output, digital mode, no pull
		gpio_init_t_def gpio;
		memset(&gpio, 0, sizeof(gpio));
		gpio.pin   = gpioPin;
		gpio.pull  = GPIO_PULL_NONE;
		gpio.speed = GPIO_NORMAL_SPEED;
		gpio.mode  = GPIO_MODE_DIGITAL;
		gpio.dir   = GPIO_OUTPUT;
		hal_gpio_pin_reset(base, gpioPin);
		hal_gpio_init(base, &gpio);
		hal_gpio_pin_afio_en(base, gpioPin, HAL_DISABLE);
		hal_gpio_pin_afio_select(base, gpioPin, (afio_function_t)(ADV_TIMER_PWM0 + channel));

		pwmChannelPin[channel] = pin;
		data->pwmChannel	   = channel;
		data->pwmRunning	   = false;
		pinEnable(pin, PIN_PWM);
		pwmNoChannelWarned &= ~(1UL << pin->gpio);
	}

	uint8_t channel = data->pwmChannel;
	uint32_t counts = pwmTimerCounts[channel / 2];
	int res			= _analogWriteResolution;
	uint32_t max	= res <= 0 ? 0 : res >= 32 ? UINT32_MAX : (1UL << res) - 1;
	uint32_t compare;
	if (value <= 0)
		compare = 0;
	else if ((uint32_t)value >= max)
		compare = counts;
	else
		compare = ((uint64_t)value * counts + max / 2) / max;

	if (compare == 0 || compare >= counts) {
		// 0 % or 100 %: steady level, timer output disconnected
		if (compare)
			hal_gpio_pin_set(base, gpioPin);
		else
			hal_gpio_pin_reset(base, gpioPin);
		if (data->pwmRunning) {
			hal_gpio_pin_direction_set(base, gpioPin, GPIO_OUTPUT);
			hal_gpio_pin_afio_en(base, gpioPin, HAL_DISABLE);
			pwmChannelEnable(channel, HAL_DISABLE);
			data->pwmRunning = false;
		}
		return;
	}

	pwmChannelCompare(channel, compare);
	if (!data->pwmRunning) {
		pwmChannelEnable(channel, HAL_ENABLE);
		// switches the pin to input, then to the timer output
		hal_gpio_pin_afio_en(base, gpioPin, HAL_ENABLE);
		data->pwmRunning = true;
	}
}
