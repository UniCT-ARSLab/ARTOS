/*
 * drivers.h
 *
 *  Created on: Dec 15, 2026
 *      Author: corrado
 */

#ifndef DRIVERS_INC_DRIVERS_H_
#define DRIVERS_INC_DRIVERS_H_

#include "artos_config.h"

#ifdef ARTOS_USE_TCS34725
#include "../tcs34725/tcs34725.h"
#endif

#ifdef ARTOS_USE_HTS221
#include "../hts221/hts221.h"
#endif

#ifdef ARTOS_USE_VL53L9CX
#include "../vl53l9cx/vl53l9cx.h"
#endif

#ifdef ARTOS_USE_LSM6DSO
#include "../lsm6dso/lsm6dso.h"
#endif

#endif /* DRIVERS_INC_DRIVERS_H_ */
