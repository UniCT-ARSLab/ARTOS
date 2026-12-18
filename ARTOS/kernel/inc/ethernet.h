/*
 * ethernet.h
 *
 *  Created on: Dec 18, 2026
 *      Author: corrado
 */

#ifndef KERNEL_INC_ETHERNET_H_
#define KERNEL_INC_ETHERNET_H_

#include "artos_config.h"

#if defined(ARTOS_USE_ETHERNET)

#include "stm32h7xx_hal.h"
#include "lwip/netif.h"


namespace ARTOS {
	class Ethernet {
		ETH_TypeDef * peripheral;
		ETH_HandleTypeDef ethernet_port;
		struct netif netif;
	public:
		Ethernet(ETH_TypeDef * eth) : peripheral(eth) { ethernet_port.Instance = NULL; };
		HAL_StatusTypeDef open(uint8_t *mac_addr);
		ETH_HandleTypeDef & get_handle() { return ethernet_port; };
	};
};

extern ARTOS::Ethernet ethernet;

#endif


#endif /* KERNEL_INC_ETHERNET_H_ */
