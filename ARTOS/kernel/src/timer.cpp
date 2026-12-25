/*
 * timer.cpp
 *
 *  Created on: Dec 15, 2026
 *      Author: corrado
 */

#include "timer.h"

#ifdef ARTOS_USE_TIMER

struct s_timer_objects {
	TIM_TypeDef * tim;
	ARTOS::Timer * tim_object;
} timer_objects[] = {
		{TIM1, NULL},
		{TIM2, NULL},
		{TIM3, NULL},
		{NULL, NULL}
};

static void map_timer_object(TIM_TypeDef * tim, ARTOS::Timer * obj)
{
	int i = 0;
	while (timer_objects[i].tim != NULL) {
		if (timer_objects[i].tim == tim) {
			timer_objects[i].tim_object = obj;
			return;
		}
	}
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
	: peripheral(p),mode(TIMER_MODE_NORMAL), started(false)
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

	uint32_t psc = clock_hz() / tick_frequency - 1;

	if (psc >= 0x10000) {
		// FIXME! Use an exception?
		return false;
	}

	handle.Instance = peripheral;
	handle.Init.Prescaler = psc;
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

	uint32_t psc = clock_hz() / tick_frequency - 1;

	if (psc >= 0x10000) {
		// FIXME! Use an exception?
		return false;
	}

	handle.Instance = peripheral;
	handle.Init.Prescaler = psc;
	handle.Init.CounterMode = TIM_COUNTERMODE_UP;
	handle.Init.Period = autoreload_ticks - 1;
	handle.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	handle.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

	assert(HAL_TIM_PWM_Init(&handle) == HAL_OK);

	return true;
}

void ARTOS::Timer::start()
{
	if (started)
		return;
	started = true;
	assert(HAL_TIM_Base_Start(&handle) == HAL_OK);
}

void ARTOS::Timer::config_pwm_channel(int channel, t_gpio_spec pin)
{
	TIM_OC_InitTypeDef sConfigOC = {0};
	sConfigOC.OCMode = TIM_OCMODE_PWM1;              // Alto finché CNT < Pulse, poi basso
	sConfigOC.Pulse = 0;                           // Duty cycle 50% (500 / 1000)
	sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;      // Polarità attiva alta
	sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
	HAL_TIM_PWM_ConfigChannel(&handle, &sConfigOC, channel);
	HAL_TIM_PWM_Start(&handle, channel);
	ARTOS::gpio_config(pin);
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
	uint32_t arr = handle.Instance->ARR;
	uint32_t duty = arr * duty_p / 100;
	switch (channel) {
	case TIM_CHANNEL_1: handle.Instance->CCR1 = duty; break;
	case TIM_CHANNEL_2: handle.Instance->CCR2 = duty; break;
	case TIM_CHANNEL_3: handle.Instance->CCR3 = duty; break;
	case TIM_CHANNEL_4: handle.Instance->CCR4 = duty; break;
	}
}

#endif
