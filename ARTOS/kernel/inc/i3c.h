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
		virtual HAL_StatusTypeDef read(I3C_PrivateTypeDef *aPrivateDescriptor, I3C_XferTypeDef *aContextBuffers);
		virtual HAL_StatusTypeDef write(I3C_PrivateTypeDef *aPrivateDescriptor, I3C_XferTypeDef *aContextBuffers);
		virtual HAL_StatusTypeDef assign_dynamic_address(uint8_t address);
	};
};

#ifdef ARTOS_USE_I3C1
extern ARTOS::I3C i3c1;
#endif

#endif

#endif /* KERNEL_INC_I3C_H_ */
