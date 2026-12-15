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

void ARTOS::Timer::set_timebase(uint16_t psc, uint32_t arr)
{
	timer_clock_config(peripheral);
	handle.Instance = peripheral;
	handle.Init.Prescaler = psc;
	handle.Init.CounterMode = TIM_COUNTERMODE_UP;
	handle.Init.Period = arr;
	handle.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	handle.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

	assert(HAL_TIM_Base_Init(&handle) == HAL_OK);
}

void ARTOS::Timer::start()
{
	assert(HAL_TIM_Base_Start(&handle) == HAL_OK);
}

#endif
