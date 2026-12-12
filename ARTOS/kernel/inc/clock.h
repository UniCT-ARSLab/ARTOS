/*
 * clock.h
 *
 *  Created on: Nov 30, 2026
 *      Author: corrado
 */

#ifndef KERNEL_INC_CLOCK_H_
#define KERNEL_INC_CLOCK_H_

#include "stm32hal.h"

#ifdef __cplusplus
 extern "C" {
#endif

void SystemClock_Config(void);

#if defined(STM32H7) && defined(STM32H723xx)
extern uint32_t sysclk;
extern uint32_t hclk;
extern uint32_t pclk1;
extern uint32_t pclk2;
#endif

#ifdef __cplusplus
 };
#endif


#endif /* KERNEL_INC_CLOCK_H_ */
