/*
 * ethernet.cpp
 *
 *  Created on: Dec 17, 2026
 *      Author: corrado
 */

#include "artos_config.h"

#if defined(ARTOS_USE_ETHERNET)

#include <string.h>
#include "ethernet.h"
#include "ethernet_phy.h"
#include "ethernet_dma.h"
#include "gpio.h"

#include "lwip/etharp.h"
#include "lwip/pbuf.h"
#include "lwip/tcpip.h"
#include "lwip/netif.h"
#include "lwip/ip4_addr.h"

//#define ETH_RX_DESC_CNT         4
//#define ETH_TX_DESC_CNT         4
//#define ETH_MAX_PACKET_SIZE     1528

/* Position buffer in SRAM D2 (0x30000000) */
#if defined ( __GNUC__ )
ETH_DMADescTypeDef DMARxDscrTab[ETH_RX_DESC_CNT]
    __attribute__((section(".RxDecripSection"), aligned(32)));

ETH_DMADescTypeDef DMATxDscrTab[ETH_TX_DESC_CNT]
    __attribute__((section(".TxDecripSection"), aligned(32)));

uint8_t Rx_Buff[ETH_RX_DESC_CNT][ETH_MAX_PACKET_SIZE]
    __attribute__((section(".RxArraySection"), aligned(32)));
#endif

ETH_TxPacketConfig TxConfig;

/* Indice circolare per gestire l'allocazione dei buffer RX */
static uint32_t rx_buff_idx = 0;

/* 2. Callback obbligatorie della nuova HAL (in extern "C" per C++) */
extern "C" {

  /* Chiamata dall'HAL per farsi dare un buffer RX libero */
  void HAL_ETH_RxAllocateCallback(uint8_t **buff)
  {
    /* Se usi buffer statici pre-allocati in SRAM D2: */
    *buff = Rx_Buff[rx_buff_idx];
    rx_buff_idx = (rx_buff_idx + 1) % ETH_RX_DESC_CNT;

    /* Nota: con LwIP zero-copy, qui solitamente si alloca un PBUF_POOL
       tramite pbuf_alloc(PBUF_RAW, ETH_MAX_PACKET_SIZE, PBUF_POOL) */
  }

  /* Chiamata dall'HAL per concatenare i frammenti di un pacchetto ricevuto */
  void HAL_ETH_RxLinkCallback(void **pStart, void **pEnd, uint8_t *buff, uint16_t Length)
  {
    /* Qui impacchetterai 'buff' e 'Length' dentro un struct pbuf di LwIP */
    *pStart = buff;
  }

  /* Chiamata dall'HAL per liberare i buffer TX una volta trasmessi */
  void HAL_ETH_TxFreeCallback(uint32_t *buff)
  {
    /* Se usi pbuf_free() per liberare il pbuf trasmesso */
  }

  void ETH_IRQHandler(void)
  {
	  HAL_ETH_IRQHandler(&ethernet.get_handle());
  }

  void HAL_ETH_RxCpltCallback(ETH_HandleTypeDef *h)
  {
    /* Sblocca qui il semaforo del tuo kernel ARTOS */
  }

} // extern "C"


static err_t low_level_output(
    struct netif *netif,
    struct pbuf *p)
{
}


err_t ethernetif_init(struct netif *netif)
{
    netif->name[0] = 'e';
    netif->name[1] = 'n';

    netif->output = etharp_output;
    netif->linkoutput = low_level_output;

    netif->hwaddr_len = ETH_HWADDR_LEN;

    netif->hwaddr[0] = ethernet.get_macaddr()[0];
    netif->hwaddr[1] = ethernet.get_macaddr()[1];
    netif->hwaddr[2] = ethernet.get_macaddr()[2];
    netif->hwaddr[3] = ethernet.get_macaddr()[3];
    netif->hwaddr[4] = ethernet.get_macaddr()[4];
    netif->hwaddr[5] = ethernet.get_macaddr()[5];

    netif->mtu = 1500;

    netif->flags =	NETIF_FLAG_BROADCAST |
    				NETIF_FLAG_ETHARP |
					NETIF_FLAG_ETHERNET;

    return ERR_OK;
}

static HAL_StatusTypeDef ethernet_configure_mac(
    EthernetLinkState state)
{
    ETH_MACConfigTypeDef config = {};

    if (HAL_ETH_GetMACConfig(&ethernet.get_handle(), &config) != HAL_OK)
        return HAL_ERROR;

    switch (state)
    {
        case EthernetLinkState::UP_100_FULL:
            config.Speed = ETH_SPEED_100M;
            config.DuplexMode = ETH_FULLDUPLEX_MODE;
            break;

        case EthernetLinkState::UP_100_HALF:
            config.Speed = ETH_SPEED_100M;
            config.DuplexMode = ETH_HALFDUPLEX_MODE;
            break;

        case EthernetLinkState::UP_10_FULL:
            config.Speed = ETH_SPEED_10M;
            config.DuplexMode = ETH_FULLDUPLEX_MODE;
            break;

        case EthernetLinkState::UP_10_HALF:
            config.Speed = ETH_SPEED_10M;
            config.DuplexMode = ETH_HALFDUPLEX_MODE;
            break;

        default:
            return HAL_ERROR;
    }

    return HAL_ETH_SetMACConfig(&ethernet.get_handle(), &config);
}

void eth_clock_config(ETH_TypeDef * eth)
{
	if (eth == ETH) {
		__HAL_RCC_ETH1MAC_CLK_ENABLE();
		__HAL_RCC_ETH1TX_CLK_ENABLE();
		__HAL_RCC_ETH1RX_CLK_ENABLE();
		__HAL_RCC_SYSCFG_CLK_ENABLE();

		HAL_SYSCFG_ETHInterfaceSelect(SYSCFG_ETH_RMII);	}
}

HAL_StatusTypeDef ARTOS::Ethernet::open(uint8_t *_mac_addr)
{
	HAL_StatusTypeDef ret;

	memcpy(mac_addr, _mac_addr, 6);

	eth_clock_config(peripheral);

	ARTOS::gpio_config(ARTOS_RMII_REF_CLK);
	ARTOS::gpio_config(ARTOS_RMII_MDIO);
	ARTOS::gpio_config(ARTOS_RMII_MDC);
	ARTOS::gpio_config(ARTOS_RMII_CRS_DV);
	ARTOS::gpio_config(ARTOS_RMII_RXD0);
	ARTOS::gpio_config(ARTOS_RMII_RXD1);
	ARTOS::gpio_config(ARTOS_RMII_TX_EN);
	ARTOS::gpio_config(ARTOS_RMII_TXD0);
	ARTOS::gpio_config(ARTOS_RMII_TXD1);

	ethernet_port.Instance = peripheral;
	ethernet_port.Init.MACAddr = mac_addr;
	ethernet_port.Init.MediaInterface = HAL_ETH_RMII_MODE;
	ethernet_port.Init.TxDesc = DMATxDscrTab;
	ethernet_port.Init.RxDesc = DMARxDscrTab;
	ethernet_port.Init.RxBuffLen = ETH_MAX_PACKET_SIZE;

	if ( (ret=HAL_ETH_Init(&ethernet_port)) != HAL_OK) {
		return ret;
	}

	memset(&TxConfig, 0, sizeof(ETH_TxPacketConfig));
	TxConfig.Attributes = ETH_TX_PACKETS_FEATURES_CSUM | ETH_TX_PACKETS_FEATURES_CRCPAD;
	TxConfig.ChecksumCtrl = ETH_CHECKSUM_IPHDR_PAYLOAD_INSERT_PHDR_CALC;
	TxConfig.CRCPadCtrl = ETH_CRC_PAD_INSERT;

    if (ethernet_phy_init() != 0)
    	return HAL_ERROR;

    if (ethernet_phy_autonego() != 0)
    	return HAL_ERROR;

    //int32_t link_state = ethernet_check_link();

    ETH_MACConfigTypeDef mac_config;

    HAL_ETH_GetMACConfig(&ethernet_port, &mac_config);
    mac_config.Speed = ETH_SPEED_100M;
    mac_config.DuplexMode = ETH_FULLDUPLEX_MODE;
    HAL_ETH_SetMACConfig(&ethernet_port, &mac_config);

    //ethernetif_init(&netif, mac_addr);

	return HAL_OK;
}

void ARTOS::Ethernet::start()
{
	HAL_StatusTypeDef ret = HAL_ETH_Start_IT(&ethernet_port);
	UNUSED(ret);

}

void ARTOS::Ethernet::stop()
{
	HAL_StatusTypeDef ret = HAL_ETH_Stop_IT(&ethernet_port);
	UNUSED(ret);
}



#include "task.h"
#include <stdio.h>

u32_t sys_now(void)
{
  return ARTOS::GetTicks();
}


class EthLinkTask : public ARTOS::Task {
	bool ethernet_started;
	EthernetLinkState current_link;
public:
	EthLinkTask() : ARTOS::Task(), ethernet_started(false), current_link(EthernetLinkState::DOWN) { };
	void run() override {
		while (true) {
			EthernetLinkState new_link = ethernet_check_link();
			if (new_link == current_link) continue;

			if (ethernet_started) {
				printf("Ethernet Link is Down\n");
				ethernet.stop();
				ethernet_started = false;
			}

			if (new_link != EthernetLinkState::DOWN)
			{
				if (ethernet_configure_mac(new_link) != HAL_OK)
					return;

				printf("Ethernet Link is Up\n");
				ethernet.start();

				ethernet_started = true;
			}

			current_link = new_link;
		}
	};
};

void ARTOS::network_init()
{
    ip4_addr_t ipaddr;
    ip4_addr_t netmask;
    ip4_addr_t gateway;
    uint8_t mac[] = { 0x01,0x02,0x03,0x04,0x05,0x06};

    ethernet.open(mac);

    IP4_ADDR(&ipaddr, 192,168,70,232);
    IP4_ADDR(&netmask, 255,255,0,0);
    IP4_ADDR(&gateway, 192,168,1,1);

    /*
     * Initialize TCP/IP stack.
     */
    tcpip_init(nullptr, nullptr);

    /*
     * Add Ethernet interface.
     */
    netif_add(
        &ethernet.get_interface(),
        &ipaddr,
        &netmask,
        &gateway,
        nullptr,
        ethernetif_init,
        tcpip_input
    );

    netif_set_default(&ethernet.get_interface());
    netif_set_up(&ethernet.get_interface());
}


ARTOS::Ethernet ethernet(ETH);

#endif
