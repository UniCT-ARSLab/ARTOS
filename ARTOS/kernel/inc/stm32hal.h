/*
 * stm32hal.h
 *
 *  Created on: Nov 30, 2026
 *      Author: corrado
 */

#ifndef KERNEL_INC_STM32HAL_H_
#define KERNEL_INC_STM32HAL_H_

#ifdef STM32H7
#include "stm32h7xx.h"
#include "stm32h7xx_hal.h"
#elif defined(STM32H5)
#include "stm32h5xx.h"
#include "stm32h5xx_hal.h"
#elif defined(STM32F4)
#include "stm32f4xx.h"
#include "stm32f4xx_hal.h"
#else
#error "Target CPU not defined"
#endif

#endif /* KERNEL_INC_STM32HAL_H_ */
