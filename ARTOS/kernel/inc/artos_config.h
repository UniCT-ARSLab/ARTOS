/*
 * artos_config.h
 *
 *  Created on: Dec 3, 2026
 *      Author: corrado
 */

#ifndef ARTOS_CONFIG_H_
#define ARTOS_CONFIG_H_

#define ARTOS_VERSION						"1.0.0.alpha"

// kernel configuration
#define ARTOS_MAX_TASKS 					16
#define ARTOS_DEFAULT_STACK_SIZE_WORDS		1024
#define ARTOS_WAIT_QUEUE_POOL_SIZE			ARTOS_MAX_TASKS

#define ARTOS_SYSTICK_IRQ_PRIORITY			0xFE
#define ARTOS_PENDSV_IRQ_PRIORITY			0xFF

#define ARTOS_ETH_IRQ_PRIORITY				5
#define ARTOS_TIMER_IRQ_PRIORITY			6
#define ARTOS_CAN_IRQ_PRIORITY				5

#define ARTOS_USE_SYSLOG
#define ARTOS_SYSLOG_MSG_LEN			80
#define ARTOS_SYSLOG_QUEUE_SIZE			10

#if defined(BOARD_NUCLEO_H723)
#include "artos_config_nucleo_h723.h"

#elif defined(BOARD_NUCLEO_H503)
#include "artos_config_nucleo_h503.h"
#elif defined(BOARD_NUCLEO_H563)
#include "artos_config_nucleo_h563.h"

#elif defined(BOARD_NUCLEO_H753)
#include "artos_config_nucleo_h753.h"

#elif defined(BOARD_NUCLEO_F401)
#include "artos_config_nucleo_f401.h"

#else
#error "Board not defined"
#endif

#include "artos_user.h"

// after artos_user.h, because Ethernet is enabled there
#if defined(ARTOS_USE_ETHERNET)
#define ARTOS_USE_LAN8742
#endif



#endif /* ARTOS_CONFIG_H_ */
