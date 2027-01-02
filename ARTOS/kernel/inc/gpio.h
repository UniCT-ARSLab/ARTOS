/*
 * gpio.h
 *
 *  Created on: Dec 4, 2026
 *      Author: corrado
 */

#ifndef KERNEL_INC_GPIO_H_
#define KERNEL_INC_GPIO_H_

/** @file gpio.h
 *  @brief Functions to manage GPIOs.
 */

#include "stm32hal.h"

typedef uint32_t t_gpio_spec;
// bits 0-3   PORT NUMBER
// bits 4-7   PIN NUMBER
// bits 8-10  TYPE
// bit  11    PP = 0, OD = 1
// bits 16-19 AF_FUNCTION
// bits 20-22 NO/PULL_UP/PULL_DOWN
// bits 23-24 speed

/**
 * @name GPIO port name
 *  Values for the @p port argument.
 *  @{
 */
#define GPIO_A			0	///< Port A
#define GPIO_B			1	///< Port B
#define GPIO_C			2	///< Port C
#define GPIO_D			3	///< Port D
#define GPIO_E			4	///< Port E
#define GPIO_F			5	///< Port F
#define GPIO_G			6	///< Port G
#define GPIO_H			7	///< Port H
/** @} */


#define GPIO_TYPE_INPUT			0
#define GPIO_TYPE_OUTPUT 		1
#define GPIO_TYPE_ALTERNATE		2
#define GPIO_TYPE_ANALOG		3
#define GPIO_TYPE_IT_FALLING	4
#define GPIO_TYPE_IT_RISING		5

/**
 * @name GPIO pin output stage
 *  Values for the @p od argument.
 *  @{
 */
#define GPIO_PUSH_PULL		0	///< Push pull
#define GPIO_OPEN_DRAIN		1	///< Open drain
/** @} */


/**
 *  @name GPIO pull-up / pull-down
 *  Values for the @p pupd argument.
 *  @{
 */
#define GPIO_NO_PULL		0	///< No internal resistor
#define GPIO_PULL_UP		1	///< Internal pull-up
#define GPIO_PULL_DOWN		2	///< Internal pull-down
/** @} */

#define GPIO_NO_PIN			(t_gpio_spec)-1

#define	GPIO_TYPE(port,pin,typ,af,pp_od,pupd,speed)		\
		( (port) | ((pin) << 4) | ((typ) << 8) | ((af) << 16) | ((pp_od) << 11) | ((pupd) << 20) | ((speed) << 23))

/**
 * @brief Builds the specification of an input pin.
 * @param port  Port, see @ref GPIO_A, GPIO_B, ...
 * @param pin   Pin number, 0-15.
 * @param pudp    GPIO_NO_PULL or GPIO_PULL_UP or GPIO_PULL_DOWN.
 * @param speed One of the GPIO_SPEED_* values.
 * @return The GPIO pin specification.
 */
#define GPIO_INPUT(port,pin,pupd,speed)			GPIO_TYPE(port, pin, GPIO_TYPE_INPUT, 0, 0, pupd,speed)

/**
 * @brief Builds the specification of an output pin.
 * @param port  Port, see @ref GPIO_A, GPIO_B, ...
 * @param pin   Pin number, 0-15.
 * @param od    GPIO_PUSH_PULL or GPIO_OPEN_DRAIN.
 * @param speed One of the GPIO_SPEED_* values.
 * @return The GPIO pin specification.
 */
#define GPIO_OUTPUT(port,pin,od,speed)			GPIO_TYPE(port, pin, GPIO_TYPE_OUTPUT, 0, od, GPIO_NO_PULL,speed)

/**
 * @brief Builds the specification of an alternate function pin.
 * @param port  Port, see @ref GPIO_A, GPIO_B, ...
 * @param pin   Pin number, 0-15.
 * @param af	Alternate function number.
 * @param od    GPIO_PUSH_PULL or GPIO_OPEN_DRAIN.
 * @param speed One of the GPIO_SPEED_* values.
 * @return The GPIO pin specification.
 */
#define GPIO_ALTERNATE(port,pin,af,od,speed)	GPIO_TYPE(port, pin, GPIO_TYPE_ALTERNATE, af, od, GPIO_NO_PULL, speed)

/**
 * @brief Builds the specification of an analog pin.
 * @param port  Port, see @ref GPIO_A, GPIO_B, ...
 * @param pin   Pin number, 0-15.
 * @return The GPIO pin specification.
 */
#define GPIO_ANALOG(port,pin)	GPIO_TYPE(port, pin, GPIO_TYPE_ANALOG, 0, GPIO_PUSH_PULL, GPIO_NO_PULL, GPIO_SPEED_FREQ_VERY_HIGH)

/**
 * @brief Builds the specification of an input pin that triggers an event on rising edge
 * @param port  Port, see @ref GPIO_A, GPIO_B, ...
 * @param pin   Pin number, 0-15.
 * @param pudp    GPIO_NO_PULL or GPIO_PULL_UP or GPIO_PULL_DOWN.
 * @param speed One of the GPIO_SPEED_* values.
 * @return The GPIO pin specification.
 */
#define GPIO_RISING(port,pin,pupd,speed)		GPIO_TYPE(port, pin, GPIO_TYPE_IT_RISING, 0, 0, pupd,speed)

/**
 * @brief Builds the specification of an input pin that triggers an event on falling edge
 * @param port  Port, see @ref GPIO_A, GPIO_B, ...
 * @param pin   Pin number, 0-15.
 * @param pudp    GPIO_NO_PULL or GPIO_PULL_UP or GPIO_PULL_DOWN.
 * @param speed One of the GPIO_SPEED_* values.
 * @return The GPIO pin specification.
 */
#define GPIO_FALLING(port,pin,pupd,speed)		GPIO_TYPE(port, pin, GPIO_TYPE_IT_FALLING, 0, 0, pupd,speed)

#define GPIO_GET_PORT(spec)				gpio_table[(spec) & 0xf]
#define GPIO_GET_PIN(spec)				(((spec) >> 4) & 0xf)
#define GPIO_GET_TYPE(spec)				(((spec) >> 8) & 0x7)
#define GPIO_GET_AF(spec)				(((spec) >> 16) & 0xf)
#define GPIO_GET_OD(spec)				(((spec) >> 11) & 0x1)
#define GPIO_GET_SPEED(spec)			(((spec) >> 23) & 0x3)

extern GPIO_TypeDef * gpio_table [8];

/**
 *  @name GPIO speed
 *  Values for the @p speed argument.
 *  @{
 */
#if !defined(GPIO_SPEED_HIGH)
#define GPIO_SPEED_HIGH		GPIO_SPEED_FREQ_VERY_HIGH	///< Speed High
#endif

#if !defined(GPIO_SPEED_FAST)
#define GPIO_SPEED_FAST		GPIO_SPEED_FREQ_HIGH		///< Speed Fast
#endif

#if !defined(GPIO_SPEED_MEDIUM)
#define GPIO_SPEED_MEDIUM		GPIO_SPEED_FREQ_MEDIUM	///< Speed Medium
#endif

#if !defined(GPIO_SPEED_LOW)
#define GPIO_SPEED_LOW		GPIO_SPEED_FREQ_LOW			///< Speed Low
#endif
/** @} */

namespace ARTOS {
	/**
	 * @brief Configures a GPIO pin
	 * @param gp The specification of the pin to configure(see docs/GPIOs.md)
	 */
	void gpio_config(t_gpio_spec gp);

	/**
	 * @brief Writes a GPIO pin
	 * @param gp The pin specification (see docs/GPIOs.md)
	 * @param val The value to write
	 */
	void gpio_write(t_gpio_spec gp, int val);

	/**
	 * @brief Reads a GPIO pin
	 * @param gp The pin specification (see docs/GPIOs.md)
	 * @returns The value of the pin
	 */
	int gpio_read(t_gpio_spec gp);

	/**
	 * @brief Toggles a GPIO pin
	 * @param gp The pin specification (see docs/GPIOs.md)
	 */
	void gpio_toggle(t_gpio_spec gp);
};

#endif /* KERNEL_INC_GPIO_H_ */
