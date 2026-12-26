/*
 * artos_config.h
 *
 *  Created on: Dec 3, 2026
 *      Author: corrado
 */

#ifndef ARTOS_CONFIG_H_
#define ARTOS_CONFIG_H_

// kernel configuration
#define ARTOS_MAX_TASKS 					10
#define ARTOS_DEFAULT_STACK_SIZE_WORDS		1024
#define ARTOS_WAIT_QUEUE_POOL_SIZE			ARTOS_MAX_TASKS

#define ARTOS_TIMER_IRQ_PRIORITY			6
#define ARTOS_CAN_IRQ_PRIORITY				5

#if defined(BOARD_NUCLEO_H723)
#include "artos_config_nucleo_h723.h"

#if defined(ARTOS_USE_ETHERNET)
#define ARTOS_USE_LAN8742
#endif

#elif defined(BOARD_NUCLEO_H503)
#include "artos_config_nucleo_h503.h"
#elif defined(BOARD_NUCLEO_H563)
#include "artos_config_nucleo_h563.h"

#if defined(ARTOS_USE_ETHERNET)
#define ARTOS_USE_LAN8742
#endif


#else
#error "Board not defined"
#endif

#include "artos_user.h"

#endif /* ARTOS_CONFIG_H_ */
