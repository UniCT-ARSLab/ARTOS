/*
 * i2c.h
 *
 *  Created on: Dec 12, 2026
 *      Author: corrado
 */

#ifndef KERNEL_INC_I2C_H_
#define KERNEL_INC_I2C_H_

#include "stm32hal.h"
#include "artos_config.h"

#ifdef ARTOS_USE_I2C
namespace ARTOS {
	class I2C {
		I2C_TypeDef * peripheral;
		int baud_rate;
		int scl_pin, sda_pin;
		I2C_HandleTypeDef i2c_port;
	public:
		I2C(I2C_TypeDef * sp, int speed, int scl, int sda);
		virtual void open();
	};
};


#endif /* KERNEL_INC_I2C_H_ */
