/*
 * hts221.cpp
 *
 *  Created on: Dec 15, 2026
 *      Author: corrado
 */


#include "hts221.h"
#include "task.h"

#ifdef ARTOS_USE_HTS221

#define HTS221_REG_WHO_AM_I		0x0f
#define HTS221_REG_AV_CONF		0x10
#define HTS221_REG_CTRL1		0x20
#define HTS221_REG_CTRL2		0x21
#define HTS221_REG_STATUS		0x27
#define HTS221_REG_DATA			0x28	// H_OUT (2 bytes), T_OUT (2 bytes)
#define HTS221_REG_CALIB		0x30	// 0x30 .. 0x3f

#define HTS221_AUTO_INCREMENT	0x80
#define HTS221_WHO_AM_I_VALUE	0xbc
#define HTS221_AV_CONF_DEFAULT	0x1b	// 16 temperature and 32 humidity samples

#define HTS221_CTRL1_PD			0x80	// 1 = active
#define HTS221_CTRL1_BDU		0x04	// do not update output while reading it
#define HTS221_CTRL2_HEATER		0x02
#define HTS221_CTRL2_ONE_SHOT	0x01
#define HTS221_STATUS_READY		0x03	// new humidity and new temperature

#define HTS221_I2C_TIMEOUT		100

static inline int16_t to_int16(const uint8_t * p)
{
	return (int16_t)(p[0] | (p[1] << 8));
}

bool ARTOS::HTS221::read_regs(uint8_t reg, uint8_t * data, int len)
{
	if (len > 1)
		reg |= HTS221_AUTO_INCREMENT;
	return interface->read_registers(address, reg, data, len, HTS221_I2C_TIMEOUT) == HAL_OK;
}

bool ARTOS::HTS221::write_reg(uint8_t reg, uint8_t val)
{
	return interface->write_registers(address, reg, &val, 1, HTS221_I2C_TIMEOUT) == HAL_OK;
}

bool ARTOS::HTS221::read_calibration()
{
	uint8_t c[16];
	if (!read_regs(HTS221_REG_CALIB, c, sizeof(c)))
		return false;

	float h0_rh = c[0] / 2.0f;							// 0x30
	float h1_rh = c[1] / 2.0f;							// 0x31
	float t0_deg = (((c[5] & 0x03) << 8) | c[2]) / 8.0f;	// 0x35, 0x32
	float t1_deg = (((c[5] & 0x0c) << 6) | c[3]) / 8.0f;	// 0x35, 0x33
	int h0_out = to_int16(&c[6]);						// 0x36
	int h1_out = to_int16(&c[10]);						// 0x3a
	int t0_out = to_int16(&c[12]);						// 0x3c
	int t1_out = to_int16(&c[14]);						// 0x3e

	if (h0_out == h1_out || t0_out == t1_out)
		return false;	// invalid calibration, avoid division by zero

	h_slope = (h1_rh - h0_rh) / (h1_out - h0_out);
	h_offset = h0_rh - h_slope * h0_out;
	t_slope = (t1_deg - t0_deg) / (t1_out - t0_out);
	t_offset = t0_deg - t_slope * t0_out;
	return true;
}

bool ARTOS::HTS221::open(t_hts221_rate _rate)
{
	uint8_t whoami = 0;

	ready = false;
	heater = false;
	rate = _rate;
	interface->open();

	if (!read_regs(HTS221_REG_WHO_AM_I, &whoami, 1) || whoami != HTS221_WHO_AM_I_VALUE)
		return false;
	if (!read_calibration())
		return false;

	// power down before changing the configuration
	if (!write_reg(HTS221_REG_CTRL1, 0) ||
		!write_reg(HTS221_REG_CTRL2, 0) ||
		!write_reg(HTS221_REG_AV_CONF, HTS221_AV_CONF_DEFAULT) ||
		!write_reg(HTS221_REG_CTRL1, HTS221_CTRL1_PD | HTS221_CTRL1_BDU | rate))
		return false;

	ready = true;
	return true;
}

void ARTOS::HTS221::close()
{
	if (!ready)
		return;
	set_heater(false);
	write_reg(HTS221_REG_CTRL1, 0);
	ready = false;
}

bool ARTOS::HTS221::set_heater(bool on)
{
	if (!ready || !write_reg(HTS221_REG_CTRL2, on ? HTS221_CTRL2_HEATER : 0))
		return false;
	heater = on;
	return true;
}

bool ARTOS::HTS221::read(float & temperature, float & humidity, uint32_t timeout)
{
	uint8_t status, d[4];

	if (!ready)
		return false;

	if (rate == HTS221_ONE_SHOT) {
		uint8_t ctrl2 = HTS221_CTRL2_ONE_SHOT | (heater ? HTS221_CTRL2_HEATER : 0);
		if (!write_reg(HTS221_REG_CTRL2, ctrl2))
			return false;
	}

	uint32_t start = ARTOS::GetTicks();
	while (true) {
		if (!read_regs(HTS221_REG_STATUS, &status, 1))
			return false;
		if ((status & HTS221_STATUS_READY) == HTS221_STATUS_READY)
			break;
		if (ARTOS::GetTicks() - start >= timeout)
			return false;
		ARTOS::Delay(5);
	}

	if (!read_regs(HTS221_REG_DATA, d, sizeof(d)))
		return false;

	humidity = h_offset + h_slope * to_int16(&d[0]);
	temperature = t_offset + t_slope * to_int16(&d[2]);

	// the linear interpolation can slightly exceed the physical range
	if (humidity < 0) humidity = 0;
	if (humidity > 100) humidity = 100;
	return true;
}

#endif
