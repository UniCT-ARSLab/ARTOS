/*
 * hts221.cpp
 *
 *  Created on: Dec 15, 2026
 *      Author: corrado
 */


#include "hts221.h"

#ifdef ARTOS_USE_HTS221

void ARTOS::HTS221::open()
{
	uint8_t calib_registers[6];
	uint16_t t0_t1_out[2];
	interface->open();
	// fixme! check error
	uint8_t whoami;
	interface->read_registers(address, 0x0f, &whoami, 1);
	// whoami == 0xbc
	if (interface->read_registers(address, 0x30 | 0x80, calib_registers, 6) == HAL_OK) {
		t0_deg = (((calib_registers[5] & 3) << 8) | calib_registers[2]) / 8.0;
		t1_deg = (((calib_registers[5] & 0xc) << 6) | calib_registers[3]) / 8.0;
		interface->read_registers(address,  0x3a | 0x80, (uint8_t*)t0_t1_out, 4);
		t0_out = t0_t1_out[0];
		t1_out = t0_t1_out[1];
	}
}

#endif
