/*
 * timer.cpp
 *
 *  Created on: Dec 15, 2026
 *      Author: corrado
 */

#include "timer.h"

#ifdef ARTOS_USE_TIMER

// on STM32F4 the update interrupt of TIM1 is shared with TIM10
#if defined(STM32F4)
#define TIM1_UPDATE_IRQn			TIM1_UP_TIM10_IRQn
#define TIM1_UPDATE_IRQHandler		TIM1_UP_TIM10_IRQHandler
#else
#define TIM1_UPDATE_IRQn			TIM1_UP_IRQn
#define TIM1_UPDATE_IRQHandler		TIM1_UP_IRQHandler
#endif

struct s_timer_objects {
	TIM_TypeDef * tim;
	IRQn_Type irq;
	ARTOS::Timer * tim_object;
} timer_objects[] = {
		{TIM1, TIM1_UPDATE_IRQn, NULL},
		{TIM2, TIM2_IRQn, NULL},
		{TIM3, TIM3_IRQn, NULL},
		{NULL, (IRQn_Type)0, NULL}
};

static const uint32_t pwm_channels[] = {
		TIM_CHANNEL_1, TIM_CHANNEL_2, TIM_CHANNEL_3, TIM_CHANNEL_4
};


static void map_timer_object(TIM_TypeDef * tim, ARTOS::Timer * obj)
{
	int i = 0;
	while (timer_objects[i].tim != NULL) {
		if (timer_objects[i].tim == tim) {
			timer_objects[i].tim_object = obj;
			return;
		}
		i++;
	}
}


static struct s_timer_objects * find_timer_object(TIM_TypeDef * tim)
{
	int i = 0;
	while (timer_objects[i].tim != NULL) {
		if (timer_objects[i].tim == tim) {
			return &timer_objects[i];
		}
		i++;
	}
	return NULL;
}


static int channel_index(uint32_t channel)
{
	for (int i = 0; i < 4; i++) {
		if (pwm_channels[i] == channel)
			return i;
	}
	return -1;
}

static void timer_clock_config(TIM_TypeDef * tim)
{
	if (tim == TIM1)
	    __HAL_RCC_TIM1_CLK_ENABLE();
	else if (tim == TIM2)
	    __HAL_RCC_TIM2_CLK_ENABLE();
	else if (tim == TIM3)
	    __HAL_RCC_TIM3_CLK_ENABLE();
}


static bool is_apb2_timer(TIM_TypeDef * tim)
{
	return tim == TIM1
#if defined(TIM8)
		|| tim == TIM8
#endif
#if defined(TIM9)
		|| tim == TIM9
#endif
#if defined(TIM10)
		|| tim == TIM10
#endif
#if defined(TIM11)
		|| tim == TIM11
#endif
#if defined(TIM15)
		|| tim == TIM15
#endif
#if defined(TIM16)
		|| tim == TIM16
#endif
#if defined(TIM17)
		|| tim == TIM17
#endif
		;
}

ARTOS::Timer::Timer(TIM_TypeDef * p)
	: peripheral(p),mode(TIMER_MODE_NORMAL), started(false), pwm_configured(0), pwm_running(0), period_sem(0, 1)
{
	handle.Instance = NULL;
	map_timer_object(peripheral, this);
}


ARTOS::Timer::~Timer()
{
	map_timer_object(peripheral, NULL);
}


uint32_t ARTOS::Timer::clock_hz()
{
	uint32_t hclk = HAL_RCC_GetHCLKFreq();
	uint32_t pclk = is_apb2_timer(peripheral) ? HAL_RCC_GetPCLK2Freq()
	                                          : HAL_RCC_GetPCLK1Freq();
#if defined(STM32H7)
	bool timpre = (RCC->CFGR & RCC_CFGR_TIMPRE) != 0;
#elif defined(STM32H5)
	bool timpre = (RCC->CFGR1 & RCC_CFGR1_TIMPRE) != 0;
#elif defined(STM32F4)
#if defined(RCC_DCKCFGR_TIMPRE)
	bool timpre = (RCC->DCKCFGR & RCC_DCKCFGR_TIMPRE) != 0;
#else
	bool timpre = false;		// F405/F407/F415/F417
#endif
#else
#error "Unsupported STM32 family"
#endif
	uint32_t clk = pclk * (timpre ? 4 : 2);
	return (clk > hclk) ? hclk : clk;
}


bool ARTOS::Timer::init(uint32_t tick_frequency, uint32_t autoreload_ticks)
{
	mode = TIMER_MODE_NORMAL;
	timer_clock_config(peripheral);

	uint32_t psc = clock_hz() / tick_frequency;

	if (psc > 0x10000 || psc == 0) {
		// FIXME! Use an exception?
		return false;
	}

	handle.Instance = peripheral;
	handle.Init.Prescaler = psc - 1;
	handle.Init.CounterMode = TIM_COUNTERMODE_UP;
	handle.Init.Period = autoreload_ticks - 1;
	handle.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	handle.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

	assert(HAL_TIM_Base_Init(&handle) == HAL_OK);

	return true;
}

bool ARTOS::Timer::init_pwm(uint32_t tick_frequency, uint32_t autoreload_ticks)
{
	mode = TIMER_MODE_PWM;
	timer_clock_config(peripheral);

	uint32_t psc = clock_hz() / tick_frequency;

	if (psc > 0x10000 || psc == 0) {
		// FIXME! Use an exception?
		return false;
	}

	handle.Instance = peripheral;
	handle.Init.Prescaler = psc - 1;
	handle.Init.CounterMode = TIM_COUNTERMODE_UP;
	handle.Init.Period = autoreload_ticks - 1;
	handle.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	handle.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

	assert(HAL_TIM_PWM_Init(&handle) == HAL_OK);

	return true;
}

bool ARTOS::Timer::init_qei(t_gpio_spec qei_a, t_gpio_spec qei_b)
{
	mode = TIMER_MODE_QEI;
	timer_clock_config(peripheral);

	ARTOS::gpio_config(qei_a);
	ARTOS::gpio_config(qei_b);

	TIM_Encoder_InitTypeDef enc = {};

	handle.Instance = peripheral;
	handle.Init.Prescaler = 0;						// conta ogni fronte
	handle.Init.CounterMode = TIM_COUNTERMODE_UP;		// la direzione la decide l'encoder
	handle.Init.Period = 0xFFFFFFFF;					// 0xFFFF per i timer a 16 bit
	handle.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	handle.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

	enc.EncoderMode = TIM_ENCODERMODE_TI12;			// x4: tutti i fronti di A e B

	enc.IC1Polarity = TIM_ICPOLARITY_RISING;
	enc.IC1Selection = TIM_ICSELECTION_DIRECTTI;
	enc.IC1Prescaler = TIM_ICPSC_DIV1;
	enc.IC1Filter = 5;								// da 0 a 15

	enc.IC2Polarity = TIM_ICPOLARITY_RISING;
	enc.IC2Selection = TIM_ICSELECTION_DIRECTTI;
	enc.IC2Prescaler = TIM_ICPSC_DIV1;
	enc.IC2Filter = 5;

	assert(HAL_TIM_Encoder_Init(&handle, &enc) == HAL_OK);
}

bool ARTOS::Timer::start()
{
	if (handle.Instance == NULL)
		return false;
	if (started)
		return true;

	if (mode == TIMER_MODE_QEI) {
		if (HAL_TIM_Encoder_Start(&handle, TIM_CHANNEL_ALL) != HAL_OK)
			return false;

	}
	else {
		// restart the PWM channels switched off by stop()
		for (int i = 0; i < 4; i++) {
			uint8_t bit = 1 << i;
			if ((pwm_configured & bit) && !(pwm_running & bit)) {
				if (HAL_TIM_PWM_Start(&handle, pwm_channels[i]) != HAL_OK)
					return false;
				pwm_running |= bit;
			}
		}
		if (HAL_TIM_Base_Start(&handle) != HAL_OK)
			return false;
	}
	started = true;
	return true;
}


void ARTOS::Timer::stop()
{
	if (handle.Instance == NULL)
		return;

	__HAL_TIM_DISABLE_IT(&handle, TIM_IT_UPDATE);
	// the HAL stops the counter only when all the channels are off
	for (int i = 0; i < 4; i++) {
		if (pwm_running & (1 << i))
			HAL_TIM_PWM_Stop(&handle, pwm_channels[i]);
	}
	pwm_running = 0;
	if (started)
		HAL_TIM_Base_Stop(&handle);
	started = false;
}


bool ARTOS::Timer::config_pwm_channel(int channel, t_gpio_spec pin)
{

	int idx = channel_index(channel);
	if (idx < 0 || handle.Instance == NULL || mode != TIMER_MODE_PWM)
		return false;

	TIM_OC_InitTypeDef sConfigOC = {};
	sConfigOC.OCMode = TIM_OCMODE_PWM1;              // Alto finché CNT < Pulse, poi basso
	sConfigOC.Pulse = 0;                             // Duty cycle iniziale 0%
	sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;      // Polarità attiva alta
	sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
	if (HAL_TIM_PWM_ConfigChannel(&handle, &sConfigOC, channel) != HAL_OK)
		return false;
	pwm_configured |= 1 << idx;

	if (!(pwm_running & (1 << idx))) {
		if (HAL_TIM_PWM_Start(&handle, channel) != HAL_OK)
			return false;
		pwm_running |= 1 << idx;
	}
	ARTOS::gpio_config(pin);
	return true;
}

void ARTOS::Timer::set_duty(int channel, uint32_t duty)
{
	switch (channel) {
	case TIM_CHANNEL_1: handle.Instance->CCR1 = duty; break;
	case TIM_CHANNEL_2: handle.Instance->CCR2 = duty; break;
	case TIM_CHANNEL_3: handle.Instance->CCR3 = duty; break;
	case TIM_CHANNEL_4: handle.Instance->CCR4 = duty; break;
	}
}

void ARTOS::Timer::set_duty_percentage(int channel, uint32_t duty_p)
{
	uint32_t arr = handle.Instance->ARR + 1;
	uint32_t duty = arr * duty_p / 100;
	switch (channel) {
	case TIM_CHANNEL_1: handle.Instance->CCR1 = duty; break;
	case TIM_CHANNEL_2: handle.Instance->CCR2 = duty; break;
	case TIM_CHANNEL_3: handle.Instance->CCR3 = duty; break;
	case TIM_CHANNEL_4: handle.Instance->CCR4 = duty; break;
	}
}


bool ARTOS::Timer::start_periodic()
{
	struct s_timer_objects * t = find_timer_object(peripheral);
	if (t == NULL || handle.Instance == NULL)
		return false;

	stop();
	t->tim_object = this;
	periods = 0;
	last_period = 0;
	period_sem.set_value(0);

	__HAL_TIM_SET_COUNTER(&handle, 0);
	// HAL_TIM_xxx_Init() generates an update event: discard it
	__HAL_TIM_CLEAR_FLAG(&handle, TIM_FLAG_UPDATE);
	NVIC_ClearPendingIRQ(t->irq);
	HAL_NVIC_SetPriority(t->irq, ARTOS_TIMER_IRQ_PRIORITY, 0);
	HAL_NVIC_EnableIRQ(t->irq);
	__HAL_TIM_ENABLE_IT(&handle, TIM_IT_UPDATE);

	if (!start()) {
		stop();
		return false;
	}
	return true;
}

uint32_t ARTOS::Timer::wait_period()
{
	uint32_t now;
	do {
		period_sem.down();
		now = periods;
		// if now == last_period, the token belongs to a period already
		// counted in the previous call: wait again
	} while (now == last_period);
	uint32_t missed = now - last_period - 1;
	last_period = now;
	return missed;
}

void ARTOS::Timer::irq_handler()
{
	if (!__HAL_TIM_GET_FLAG(&handle, TIM_FLAG_UPDATE))
		return;
	__HAL_TIM_CLEAR_FLAG(&handle, TIM_FLAG_UPDATE);
	if (__HAL_TIM_GET_IT_SOURCE(&handle, TIM_IT_UPDATE) == RESET)
		return;
	periods = periods + 1;
	period_sem.up();
}


static void timer_irq(int index)
{
	ARTOS::Timer * t = timer_objects[index].tim_object;
	if (t != NULL)
		t->irq_handler();
	else
		// no object: clear the flag, otherwise the interrupt fires forever
		timer_objects[index].tim->SR = 0;
}

extern "C" {
	void TIM1_UPDATE_IRQHandler(void)	{ timer_irq(0); }
	void TIM2_IRQHandler(void)		{ timer_irq(1); }
	void TIM3_IRQHandler(void)		{ timer_irq(2); }
}

#endif
