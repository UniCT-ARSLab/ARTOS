/*
 * timer.cpp
 *
 *  Created on: Dec 15, 2026
 *      Author: corrado
 */

#include "timer.h"

#ifdef ARTOS_USE_TIMER

static void timer_clock_config(TIM_TypeDef * tim)
{
	if (tim == TIM1)
	    __HAL_RCC_TIM1_CLK_ENABLE();
	else if (tim == TIM2)
	    __HAL_RCC_TIM2_CLK_ENABLE();
	else if (tim == TIM3)
	    __HAL_RCC_TIM3_CLK_ENABLE();
}

ARTOS::Timer::~Timer()
{
}

void ARTOS::Timer::init(uint16_t psc, uint32_t arr)
{
	mode = TIMER_MODE_NORMAL;
	timer_clock_config(peripheral);
	handle.Instance = peripheral;
	handle.Init.Prescaler = psc;
	handle.Init.CounterMode = TIM_COUNTERMODE_UP;
	handle.Init.Period = arr;
	handle.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	handle.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

	assert(HAL_TIM_Base_Init(&handle) == HAL_OK);
}

void ARTOS::Timer::init_pwm(uint16_t psc, uint32_t arr)
{
	mode = TIMER_MODE_PWM;
	timer_clock_config(peripheral);
	handle.Instance = peripheral;
	handle.Init.Prescaler = psc;
	handle.Init.CounterMode = TIM_COUNTERMODE_UP;
	handle.Init.Period = arr;
	handle.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	handle.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

	assert(HAL_TIM_PWM_Init(&handle) == HAL_OK);
}

void ARTOS::Timer::start()
{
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

#endif
