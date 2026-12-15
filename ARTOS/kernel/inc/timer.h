/*
 * timer.h
 *
 *  Created on: Dec 15, 2026
 *      Author: corrado
 */

#ifndef KERNEL_INC_TIMER_H_
#define KERNEL_INC_TIMER_H_

#include "stm32hal.h"
#include "artos_config.h"
#include "semaphore.h"

#ifdef ARTOS_USE_TIMER

namespace ARTOS {
	class Timer {
		TIM_TypeDef * peripheral;
		TIM_HandleTypeDef handle;
	public:
		Timer(TIM_TypeDef * p) : peripheral(p) { handle.Instance = NULL; };
		virtual ~Timer();
		virtual void set_timebase(uint16_t psc, uint32_t arr);
		virtual void start();
		virtual uint32_t get() { return peripheral->CNT; };
		virtual void set(uint32_t cnt) { peripheral->CNT = cnt; };
	};
};

#endif

#endif /* KERNEL_INC_TIMER_H_ */
