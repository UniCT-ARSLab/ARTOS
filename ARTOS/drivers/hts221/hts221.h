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

	// output data rate (values of ODR bits in CTRL_REG1)
	typedef enum {
		HTS221_ONE_SHOT = 0,	// a measure is started by each read()
		HTS221_1_HZ,
		HTS221_7_HZ,
		HTS221_12_5_HZ
	} t_hts221_rate;

	class HTS221 {
		I2C * interface;
		uint8_t address;
		t_hts221_rate rate;
		bool ready, heater;
		// calibration: value = offset + slope * raw
		float t_slope, t_offset;
		float h_slope, h_offset;
		bool read_regs(uint8_t reg, uint8_t * data, int len);
		bool write_reg(uint8_t reg, uint8_t val);
		bool read_calibration();
	public:
		HTS221(ARTOS::I2C * _if)
			: interface(_if), address(HTS221_DEFAULT_ADDRESS), rate(HTS221_1_HZ),
			  ready(false), heater(false),
			  t_slope(0), t_offset(0), h_slope(0), h_offset(0) { };
		virtual ~HTS221() { };
		virtual bool open(t_hts221_rate _rate = HTS221_1_HZ);
		virtual void close();
		// wait for a new sample and read it (degrees Celsius, % RH).
		// It must be called from a task
		virtual bool read(float & temperature, float & humidity, uint32_t timeout = 1500);
		virtual bool set_heater(bool on);
	};
};
#endif


#endif /* DRIVERS_HTS221_HTS221_H_ */
