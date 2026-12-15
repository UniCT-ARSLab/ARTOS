/*
 * tcs34725.h
 *
 *  Created on: Dec 15, 2026
 *      Author: corrado
 */

#ifndef DRIVERS_TCS34725_TCS34725_H_
#define DRIVERS_TCS34725_TCS34725_H_

#include "artos_config.h"
#include "i2c.h"

#ifdef ARTOS_USE_TCS34725
#define TCS34725_DEFAULT_ADDRESS	(0x29 << 1)

namespace ARTOS {
	class TCS34725 {
		I2C * interface;
		uint8_t address;
		uint8_t en_reg;
	public:
		TCS34725(ARTOS::I2C * _if) : interface(_if), address(TCS34725_DEFAULT_ADDRESS), en_reg(0) { };
		virtual ~TCS34725() { };
		virtual void open();
		virtual void set_int(bool v);
	};
};
#endif


#endif /* DRIVERS_TCS34725_TCS34725_H_ */
