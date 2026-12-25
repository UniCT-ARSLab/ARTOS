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
		bool started;
		TIM_HandleTypeDef handle;
	public:
		uint32_t clock_hz();
		Timer(TIM_TypeDef * p);
		virtual ~Timer();
		virtual bool init(uint32_t tick_frequency, uint32_t autoreload_ticks);
		virtual bool init_pwm(uint32_t tick_frequency, uint32_t autoreload_ticks);
		virtual void start();
		virtual uint32_t get() { return peripheral->CNT; };
		virtual void set(uint32_t cnt) { peripheral->CNT = cnt; };
		virtual void config_pwm_channel(int channel, t_gpio_spec pin);
		virtual void set_duty(int channel, uint32_t duty);
		virtual void set_duty_percentage(int channel, uint32_t duty_p);
	};
};

#endif

#endif /* KERNEL_INC_TIMER_H_ */
