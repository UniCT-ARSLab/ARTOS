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
		TIMER_MODE_PWM,
		TIMER_MODE_QEI
	} t_timer_mode;

	class Timer {
		TIM_TypeDef * peripheral;
		t_timer_mode mode;
		bool started;
		uint8_t pwm_configured, pwm_running;
		Semaphore period_sem;
		TIM_HandleTypeDef handle;
		volatile uint32_t periods;
		uint32_t last_period;
	public:
		uint32_t clock_hz();
		Timer(TIM_TypeDef * p);
		virtual ~Timer();
		virtual bool init(uint32_t tick_frequency, uint32_t autoreload_ticks);
		virtual bool init_pwm(uint32_t tick_frequency, uint32_t autoreload_ticks);
		virtual bool init_qei(t_gpio_spec qei_a, t_gpio_spec qei_b);
		virtual bool start();
		virtual void stop();
		virtual uint32_t get() { return peripheral->CNT; };
		virtual void set(uint32_t cnt) { peripheral->CNT = cnt; };
		virtual bool config_pwm_channel(int channel, t_gpio_spec pin);
		virtual void set_duty(int channel, uint32_t duty);
		virtual void set_duty_percentage(int channel, uint32_t duty_p);
		virtual bool start_periodic();
		virtual uint32_t wait_period();
		void irq_handler();
	};
};

#endif

#endif /* KERNEL_INC_TIMER_H_ */
