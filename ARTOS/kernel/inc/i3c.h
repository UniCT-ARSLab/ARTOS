/*
 * i3c.h
 *
 *  Created on: Dec 15, 2026
 *      Author: corrado
 */

#ifndef KERNEL_INC_I3C_H_
#define KERNEL_INC_I3C_H_

#include "stm32hal.h"
#include "artos_config.h"
#include "semaphore.h"

#ifdef ARTOS_USE_I3C
namespace ARTOS {
	class I3C {
		I3C_TypeDef * peripheral;
		int speed;
		int scl_pin, sda_pin;
		I3C_HandleTypeDef i3c_port;
		ARTOS::Mutex m;
	public:
		I3C(I3C_TypeDef * sp, int _speed, int scl, int sda)
			: peripheral(sp), speed(_speed), scl_pin(scl), sda_pin(sda)
		{ i3c_port.Instance = NULL; };
		virtual ~I3C();
		virtual void open();
//		virtual HAL_StatusTypeDef write_registers(uint16_t DevAddress, uint16_t MemAddress,
//                                    			uint8_t *pData, uint16_t Size, uint32_t Timeout = -1);
//		virtual HAL_StatusTypeDef read_registers(uint16_t DevAddress, uint16_t MemAddress,
//                                    			uint8_t *pData, uint16_t Size, uint32_t Timeout = -1);
	};
};

//#ifdef ARTOS_USE_I2C1
//extern ARTOS::I2C i2c1;
//#endif

#endif

#endif /* KERNEL_INC_I3C_H_ */
