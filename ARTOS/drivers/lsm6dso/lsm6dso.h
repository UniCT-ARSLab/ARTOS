/*
 * lsm6dso.h
 *
 *  Created on: Dec 28, 2026
 *      Author: corrado
 */

#ifndef DRIVERS_LSM6DSO_LSM6DSO_H_
#define DRIVERS_LSM6DSO_LSM6DSO_H_


#include "artos_config.h"
#include "i2c.h"

#ifdef ARTOS_USE_LSM6DSO
#define LSM6DSO_ADDRESS_HIGH	(0x6b << 1)		// SA0 pin = 1
#define LSM6DSO_ADDRESS_LOW		(0x6a << 1)		// SA0 pin = 0

namespace ARTOS {

	// output data rate, the same for accelerometer and gyroscope
	// (values of ODR bits in CTRL1_XL and CTRL2_G)
	typedef enum {
		LSM6DSO_12_5_HZ = 1,
		LSM6DSO_26_HZ,
		LSM6DSO_52_HZ,
		LSM6DSO_104_HZ,
		LSM6DSO_208_HZ,
		LSM6DSO_416_HZ,
		LSM6DSO_833_HZ
	} t_lsm6dso_rate;

	// accelerometer full scale (values of FS bits in CTRL1_XL)
	typedef enum {
		LSM6DSO_2_G = 0,
		LSM6DSO_16_G,
		LSM6DSO_4_G,
		LSM6DSO_8_G
	} t_lsm6dso_acc_range;

	// gyroscope full scale (values of FS bits in CTRL2_G)
	typedef enum {
		LSM6DSO_250_DPS = 0,
		LSM6DSO_125_DPS = 1,
		LSM6DSO_500_DPS = 2,
		LSM6DSO_1000_DPS = 4,
		LSM6DSO_2000_DPS = 6
	} t_lsm6dso_gyro_range;

	typedef struct {
		float x, y, z;
	} t_vector3;

	class LSM6DSO {
		I2C * interface;
		uint8_t address;
		bool ready;
		float acc_scale, gyro_scale;	// value of one LSB, in g and in dps
		t_vector3 gyro_offset;
		bool read_regs(uint8_t reg, uint8_t * data, int len);
		bool write_reg(uint8_t reg, uint8_t val);
		bool reset();
	public:
		LSM6DSO(ARTOS::I2C * _if, uint8_t _address = LSM6DSO_ADDRESS_HIGH)
			: interface(_if), address(_address), ready(false),
			  acc_scale(0), gyro_scale(0), gyro_offset{0, 0, 0} { };
		virtual ~LSM6DSO() { };
		virtual bool open(t_lsm6dso_rate rate = LSM6DSO_104_HZ,
						  t_lsm6dso_acc_range acc_range = LSM6DSO_2_G,
						  t_lsm6dso_gyro_range gyro_range = LSM6DSO_250_DPS);
		virtual void close();
		// wait for a new sample and read it (acceleration in g, angular
		// rate in degrees/s). It must be called from a task
		virtual bool read(t_vector3 & acc, t_vector3 & gyro, uint32_t timeout = 200);
		// degrees Celsius, internal temperature of the chip
		virtual bool read_temperature(float & temperature);
		// measure the gyroscope offset, then subtracted by read().
		// The sensor must stand still. It must be called from a task
		virtual bool calibrate_gyro(int samples = 100);
	};
};
#endif


#endif /* DRIVERS_LSM6DSO_LSM6DSO_H_ */
