/*
 * tcs34725.cpp
 *
 *  Created on: Dec 15, 2026
 *      Author: corrado
 */


#include "tcs34725.h"

#ifdef ARTOS_USE_TCS34725

void ARTOS::TCS34725::open()
{
	interface->open();
}

void ARTOS::TCS34725::set_int(bool v)
{
	if (v)
		en_reg |= 0x10;
	else
		en_reg &= 0xef;
	interface->write_registers(address, 0xa0, &en_reg, 1);
}
#endif
