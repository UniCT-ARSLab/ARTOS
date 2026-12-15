/*
 * hts221.h
 *
 *  Created on: Dec 15, 2026
 *      Author: corrado
 */

#ifndef DRIVERS_HTS221_HTS221_H_
#define DRIVERS_HTS221_HTS221_H_

#include "artos_config.h"
#include "i2c.h"

#ifdef ARTOS_USE_HTS221
#define HTS221_DEFAULT_ADDRESS	(0x5f << 1)

namespace ARTOS {
	class HTS221 {
		I2C * interface;
		uint8_t address;
		float t0_deg, t1_deg;
		int t0_out, t1_out;
	public:
		HTS221(ARTOS::I2C * _if) : interface(_if), address(HTS221_DEFAULT_ADDRESS) { };
		virtual ~HTS221() { };
		virtual void open();
	};
};
#endif


#endif /* DRIVERS_HTS221_HTS221_H_ */
