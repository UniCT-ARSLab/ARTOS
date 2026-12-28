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

#include "stm32hal.h"
#if !defined(ETH)
#error "ARTOS_USE_ETHERNET: this MCU has no Ethernet peripheral"
#endif

#include "lwip/netif.h"

#include "task.h"
#include "ethernet_phy.h"

namespace ARTOS {
	class Ethernet {
		ETH_TypeDef * peripheral;
		ETH_HandleTypeDef ethernet_port;
		struct netif netif;
		uint8_t mac_addr[6];
	public:
		Ethernet(ETH_TypeDef * eth) : peripheral(eth) { ethernet_port.Instance = NULL; };
		virtual HAL_StatusTypeDef open(uint8_t *_mac_addr);
		virtual void start();
		virtual void stop();
		virtual void wait_network();
		virtual ETH_HandleTypeDef & get_handle() { return ethernet_port; };
		virtual struct netif & get_interface() { return netif; };
		virtual uint8_t * get_macaddr() { return mac_addr; };
	};
	void network_init();
};



class EthLinkTask : public ARTOS::Task {
	bool ethernet_started;
	EthernetLinkState current_link;
public:
	EthLinkTask() : ARTOS::Task(2048), ethernet_started(false), current_link(EthernetLinkState::DOWN) { };
	void run() override;
};

class EthRxTask : public ARTOS::Task {
public:
	EthRxTask() : ARTOS::Task(2048) { };
	void run() override;
};

extern ARTOS::Ethernet ethernet;
extern EthLinkTask eth_link_task;
extern EthRxTask eth_rx_task;
#endif


#endif /* KERNEL_INC_ETHERNET_H_ */
