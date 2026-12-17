/*
 * gpio.h
 *
 *  Created on: Dec 4, 2026
 *      Author: corrado
 */

#ifndef KERNEL_INC_GPIO_H_
#define KERNEL_INC_GPIO_H_

#include "stm32hal.h"

typedef uint32_t t_gpio_spec;
// bits 0-3   PORT NUMBER
// bits 4-7   PIN NUMBER
// bits 8-10  TYPE
// bit  11    PP = 0, OD = 1
// bits 16-19 AF_FUNCTION
// bits 20-22 NO/PULL_UP/PULL_DOWN

#define GPIO_A			0
#define GPIO_B			1
#define GPIO_C			2
#define GPIO_D			3
#define GPIO_E			4
#define GPIO_F			5
#define GPIO_G			6
#define GPIO_H			7

#define GPIO_TYPE_INPUT			0
#define GPIO_TYPE_OUTPUT 		1
#define GPIO_TYPE_ALTERNATE		2
#define GPIO_TYPE_ANALOG		3
#define GPIO_TYPE_IT_FALLING	4
#define GPIO_TYPE_IT_RISING		5

#define GPIO_PUSH_PULL		0
#define GPIO_OPEN_DRAIN		1

#define GPIO_NO_PULL		0
#define GPIO_PULL_UP		1
#define GPIO_PULL_DOWN		2

#define GPIO_NO_PIN			(t_gpio_spec)-1

#define	GPIO_TYPE(port,pin,typ,af,pp_od,pupd)		\
		( (port) | ((pin) << 4) | ((typ) << 8) | ((af) << 16) | ((pp_od) << 11) | ((pupd) << 20) )

#define GPIO_INPUT(port,pin,pupd)		GPIO_TYPE(port, pin, GPIO_TYPE_INPUT, 0, 0, pupd)
#define GPIO_OUTPUT(port,pin,od)		GPIO_TYPE(port, pin, GPIO_TYPE_OUTPUT, 0, od, GPIO_NO_PULL)
#define GPIO_ALTERNATE(port,pin,af,od)	GPIO_TYPE(port, pin, GPIO_TYPE_ALTERNATE, af, od, GPIO_NO_PULL)
#define GPIO_ANALOG(port,pin)			GPIO_TYPE(port, pin, GPIO_TYPE_ANALOG, 0, GPIO_NO_PULL)
#define GPIO_RISING(port,pin,pupd)		GPIO_TYPE(port, pin, GPIO_TYPE_IT_RISING, 0, 0, pupd)
#define GPIO_FALLING(port,pin,pupd)		GPIO_TYPE(port, pin, GPIO_TYPE_IT_FALLING, 0, 0, pupd)

#define GPIO_GET_PORT(spec)				gpio_table[(spec) & 0xf]
#define GPIO_GET_PIN(spec)				(((spec) >> 4) & 0xf)
#define GPIO_GET_TYPE(spec)				(((spec) >> 8) & 0x7)
#define GPIO_GET_AF(spec)				(((spec) >> 16) & 0xf)
#define GPIO_GET_OD(spec)				(((spec) >> 11) & 0x1)

extern GPIO_TypeDef * gpio_table [8];

namespace ARTOS {
	void gpio_config(t_gpio_spec gp);
	void gpio_write(t_gpio_spec gp, int val);
	int gpio_read(t_gpio_spec gp);
	void gpio_toggle(t_gpio_spec gp);
};

#endif /* KERNEL_INC_GPIO_H_ */
