/*
 * exti.cpp
 *
 *  Created on: Dec 16, 2026
 *      Author: corrado
 */

#include "artos_config.h"
#include "exti.h"
#include "scheduler.h"


t_exti_mask ARTOS::exti_wait(t_exti_mask mask)
{
    uint32_t primask = __get_PRIMASK();
	__disable_irq();
	Task_Event_Block_I(mask);
	__DSB();
	__set_PRIMASK(primask);
	__ISB();
	return mask;
}

#if defined(STM32H5)

#define HANDLER(num) \
	extern "C" void EXTI ## num ## _IRQHandler(void) \
	{ \
		HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_##num); \
	Task_Event_WakeUp_I(EVT_EXTI##num); \
	}

HANDLER(0);
HANDLER(1);
HANDLER(2);
HANDLER(3);
HANDLER(4);
HANDLER(5);
HANDLER(6);
HANDLER(7);
HANDLER(8);
HANDLER(9);
HANDLER(10);
HANDLER(11);
HANDLER(12);
HANDLER(13);
HANDLER(14);
HANDLER(15);

//extern "C" void EXTI13_IRQHandler(void)
//{
//	HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_13);
//	Task_Event_WakeUp_I(EVT_EXTI13);
//}
#elif defined(STM32H7) || defined(STM32F4)

#define HANDLER(num) \
	extern "C" void EXTI ## num ## _IRQHandler(void) \
	{ \
		HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_##num); \
	}


HANDLER(0);
HANDLER(1);
HANDLER(2);
HANDLER(3);
HANDLER(4);

extern "C" void EXTI9_5_IRQHandler(void)
{
	HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_5);
	HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_6);
	HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_7);
	HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_8);
	HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_9);
}

extern "C" void EXTI15_10_IRQHandler(void)
{
	HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_10);
	HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_11);
	HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_12);
	HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_13);
	HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_14);
	HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_15);
}

#define CASE(pin) 	case GPIO_PIN_##pin: Task_Event_WakeUp_I(EVT_EXTI##pin);break;

extern "C" void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	switch(GPIO_Pin) {
	CASE(0);
	CASE(1);
	CASE(2);
	CASE(3);
	CASE(4);
	CASE(5);
	CASE(6);
	CASE(7);
	CASE(8);
	CASE(9);
	CASE(10);
	CASE(11);
	CASE(12);
	CASE(13);
	CASE(14);
	CASE(15);
	}
}

#endif
