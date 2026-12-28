/*
 * lsm6dso.cpp
 *
 *  Created on: Dec 28, 2026
 *      Author: corrado
 */



#include "lsm6dso.h"
#include "task.h"

#ifdef ARTOS_USE_LSM6DSO

#define LSM6DSO_REG_WHO_AM_I	0x0f
#define LSM6DSO_REG_CTRL1_XL	0x10
#define LSM6DSO_REG_CTRL2_G		0x11
#define LSM6DSO_REG_CTRL3_C		0x12
#define LSM6DSO_REG_CTRL9_XL	0x18
#define LSM6DSO_REG_STATUS		0x1e
#define LSM6DSO_REG_TEMP		0x20	// 2 bytes
#define LSM6DSO_REG_DATA		0x22	// gyro x,y,z then acc x,y,z (12 bytes)

#define LSM6DSO_WHO_AM_I_VALUE	0x6c

#define LSM6DSO_CTRL3_SW_RESET	0x01
#define LSM6DSO_CTRL3_IF_INC	0x04	// auto increment of the register address
#define LSM6DSO_CTRL3_BDU		0x40	// do not update output while reading it
#define LSM6DSO_CTRL9_NO_I3C	0xe2	// default value + I3C disabled
#define LSM6DSO_STATUS_READY	0x03	// new acceleration and new angular rate

#define LSM6DSO_I2C_TIMEOUT		100

static inline int16_t to_int16(const uint8_t * p)
{
	return (int16_t)(p[0] | (p[1] << 8));
}

// g/LSB, the index is t_lsm6dso_acc_range
static const float acc_scales[] = { 0.061e-3f, 0.488e-3f, 0.122e-3f, 0.244e-3f };

// dps/LSB, the index is t_lsm6dso_gyro_range (3 and 5 are not valid)
static const float gyro_scales[] = { 8.75e-3f, 4.375e-3f, 17.5e-3f, 0, 35e-3f, 0, 70e-3f };

bool ARTOS::LSM6DSO::read_regs(uint8_t reg, uint8_t * data, int len)
{
	return interface->read_registers(address, reg, data, len, LSM6DSO_I2C_TIMEOUT) == HAL_OK;
}

bool ARTOS::LSM6DSO::write_reg(uint8_t reg, uint8_t val)
{
	return interface->write_registers(address, reg, &val, 1, LSM6DSO_I2C_TIMEOUT) == HAL_OK;
}

bool ARTOS::LSM6DSO::reset()
{
	uint8_t ctrl3;

	if (!write_reg(LSM6DSO_REG_CTRL3_C, LSM6DSO_CTRL3_SW_RESET | LSM6DSO_CTRL3_IF_INC))
		return false;
	// the bit is cleared by the sensor at the end of the reset
	for (int i = 0; i < 20; i++) {
		if (read_regs(LSM6DSO_REG_CTRL3_C, &ctrl3, 1) && !(ctrl3 & LSM6DSO_CTRL3_SW_RESET))
			return true;
	}
	return false;
}

bool ARTOS::LSM6DSO::open(t_lsm6dso_rate rate, t_lsm6dso_acc_range acc_range,
						  t_lsm6dso_gyro_range gyro_range)
{
	uint8_t whoami = 0;

	ready = false;
	gyro_offset = {0, 0, 0};
	acc_scale = acc_scales[acc_range];
	gyro_scale = gyro_scales[gyro_range];
	interface->open();

	if (!read_regs(LSM6DSO_REG_WHO_AM_I, &whoami, 1) || whoami != LSM6DSO_WHO_AM_I_VALUE)
		return false;

	if (!reset() ||
		!write_reg(LSM6DSO_REG_CTRL9_XL, LSM6DSO_CTRL9_NO_I3C) ||
		!write_reg(LSM6DSO_REG_CTRL3_C, LSM6DSO_CTRL3_BDU | LSM6DSO_CTRL3_IF_INC) ||
		!write_reg(LSM6DSO_REG_CTRL1_XL, (rate << 4) | (acc_range << 2)) ||
		!write_reg(LSM6DSO_REG_CTRL2_G, (rate << 4) | (gyro_range << 1)))
		return false;

	ready = true;
	return true;
}

void ARTOS::LSM6DSO::close()
{
	if (!ready)
		return;
	write_reg(LSM6DSO_REG_CTRL1_XL, 0);		// power down
	write_reg(LSM6DSO_REG_CTRL2_G, 0);
	ready = false;
}

bool ARTOS::LSM6DSO::read(t_vector3 & acc, t_vector3 & gyro, uint32_t timeout)
{
	uint8_t status, d[12];

	if (!ready)
		return false;

	uint32_t start = ARTOS::GetTicks();
	while (true) {
		if (!read_regs(LSM6DSO_REG_STATUS, &status, 1))
			return false;
		if ((status & LSM6DSO_STATUS_READY) == LSM6DSO_STATUS_READY)
			break;
		if (ARTOS::GetTicks() - start >= timeout)
			return false;
		ARTOS::Delay(1);
	}

	if (!read_regs(LSM6DSO_REG_DATA, d, sizeof(d)))
		return false;

	gyro.x = to_int16(&d[0]) * gyro_scale - gyro_offset.x;
	gyro.y = to_int16(&d[2]) * gyro_scale - gyro_offset.y;
	gyro.z = to_int16(&d[4]) * gyro_scale - gyro_offset.z;
	acc.x = to_int16(&d[6]) * acc_scale;
	acc.y = to_int16(&d[8]) * acc_scale;
	acc.z = to_int16(&d[10]) * acc_scale;
	return true;
}

bool ARTOS::LSM6DSO::read_temperature(float & temperature)
{
	uint8_t d[2];

	if (!ready || !read_regs(LSM6DSO_REG_TEMP, d, sizeof(d)))
		return false;
	temperature = 25.0f + to_int16(d) / 256.0f;
	return true;
}

bool ARTOS::LSM6DSO::calibrate_gyro(int samples)
{
	t_vector3 acc, gyro, sum = {0, 0, 0};

	if (!ready || samples <= 0)
		return false;

	// the gyroscope needs some time after the power on
	ARTOS::Delay(100);
	t_vector3 old_offset = gyro_offset;
	gyro_offset = {0, 0, 0};
	for (int i = 0; i < samples; i++) {
		if (!read(acc, gyro)) {
			gyro_offset = old_offset;
			return false;
		}
		sum.x += gyro.x;
		sum.y += gyro.y;
		sum.z += gyro.z;
	}
	gyro_offset = {sum.x / samples, sum.y / samples, sum.z / samples};
	return true;
}

#endif
