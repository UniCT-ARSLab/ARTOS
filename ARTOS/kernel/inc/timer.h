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
#include "gpio.h"

#ifdef ARTOS_USE_TIMER

namespace ARTOS {

	typedef enum {
		TIMER_MODE_NORMAL,
		TIMER_MODE_PWM
	} t_timer_mode;

	class Timer {
		TIM_TypeDef * peripheral;
		t_timer_mode mode;
		TIM_HandleTypeDef handle;
	public:
		Timer(TIM_TypeDef * p) : peripheral(p),mode(TIMER_MODE_NORMAL) { handle.Instance = NULL; };
		virtual ~Timer();
		virtual void init(uint16_t psc, uint32_t arr);
		virtual void init_pwm(uint16_t psc, uint32_t arr);
		virtual void start();
		virtual uint32_t get() { return peripheral->CNT; };
		virtual void set(uint32_t cnt) { peripheral->CNT = cnt; };
		virtual void config_pwm_channel(int channel, t_gpio_spec pin);
		virtual void set_duty(int channel, uint32_t duty);
	};
};

#endif

#endif /* KERNEL_INC_TIMER_H_ */
