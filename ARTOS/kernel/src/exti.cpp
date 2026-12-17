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
	__set_PRIMASK(primask);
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

#endif
