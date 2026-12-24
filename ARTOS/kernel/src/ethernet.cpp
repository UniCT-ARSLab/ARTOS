/*
 * ethernet.cpp
 *
 *  Created on: Dec 17, 2026
 *      Author: corrado
 */

#include "artos_config.h"

#if defined(ARTOS_USE_ETHERNET)

#include <string.h>
#include <stddef.h>
#include "ethernet.h"
#include "ethernet_phy.h"
#include "ethernet_dma.h"
#include "gpio.h"

#include "lwip/etharp.h"
#include "lwip/pbuf.h"
#include "lwip/tcpip.h"
#include "lwip/netif.h"
#include "lwip/ip4_addr.h"
#include "lwip/netifapi.h"
#include "lwip/stats.h"

//#define ETH_RX_DESC_CNT         4
//#define ETH_TX_DESC_CNT         4
//#define ETH_MAX_PACKET_SIZE     1528
#define ETH_RX_BUFFER_COUNT           8U
#define ETH_RX_BUFFER_SIZE            1536U

#define ETHIF_TX_TIMEOUT                       (2000U)

#if defined(STM32H7)
#define ETH_SECTION(s)	__attribute__((section(s), aligned(32)))
#else
#define ETH_SECTION(s)	__attribute__((aligned(32)))
#endif

#if defined ( __GNUC__ )
ETH_DMADescTypeDef DMARxDscrTab[ETH_RX_DESC_CNT] 	ETH_SECTION(".RxDecripSection");
ETH_DMADescTypeDef DMATxDscrTab[ETH_TX_DESC_CNT] 	ETH_SECTION(".TxDecripSection");

#define ETH_TX_BUFFER_SIZE 1536

static uint8_t Tx_Buff[ETH_TX_BUFFER_SIZE] 			ETH_SECTION(".TxArraySection");

// OK
uint8_t Rx_Buff[ETH_RX_BUFFER_COUNT][ETH_RX_BUFFER_SIZE] 		ETH_SECTION(".RxArraySection");

#endif

// OK
static bool rx_buffer_used[ETH_RX_BUFFER_COUNT] = {false,};

// OK
ARTOS::Semaphore rx_semaphore(0, 1), tx_semaphore(0, 1);

// OK
typedef struct
{
    uint8_t *data;
    uint16_t length;
} EthernetRxFrame;

EthernetRxFrame rx_frames[ETH_RX_BUFFER_COUNT];

ETH_TxPacketConfig TxConfig;

static void ethernet_rx_buffer_free(uint8_t *buff)
{
    for (uint32_t i = 0; i < ETH_RX_BUFFER_COUNT; i++) {
        if (buff == Rx_Buff[i]) {
            rx_buffer_used[i] = false;
            return;
        }
    }
}

static void ethernet_rx_frames_init()
{
    for (uint32_t i = 0; i < ETH_RX_BUFFER_COUNT; i++) {
        rx_frames[i].data = Rx_Buff[i];
        rx_frames[i].length = 0;
    }
}

volatile uint32_t dma_error_count = 0;
volatile uint32_t rx_buffers_found = 0;
volatile uint32_t rx_buffers_unavail = 0;
volatile uint32_t rx_irq_time;
volatile uint32_t rx_task_delay;

extern "C" {


	// get a free buffer for DMA access
	void HAL_ETH_RxAllocateCallback(uint8_t **buff)
	{
		*buff = nullptr;

		for (uint32_t i = 0; i < ETH_RX_BUFFER_COUNT; i++)
		{
		  if (!rx_buffer_used[i])
		  {
			  rx_buffer_used[i] = true;
			  *buff = Rx_Buff[i];
			  ++rx_buffers_found;
			  return;
		  }
		}
		++rx_buffers_unavail;
	}

  void HAL_ETH_RxLinkCallback(void **pStart, void **pEnd, uint8_t *buff, uint16_t Length)
  {
	  for (uint32_t i = 0; i < ETH_RX_BUFFER_COUNT; i++) {
	         if (rx_frames[i].data == buff) {
	             rx_frames[i].length = Length;
	             *pStart = &rx_frames[i];
	             *pEnd = &rx_frames[i];
	             return;
	         }
	     }
  }

  void HAL_ETH_TxFreeCallback(uint32_t *buff)
  {
	//pbuf_free((struct pbuf *)buff);
  }

  void ETH_IRQHandler(void)
  {
	  HAL_ETH_IRQHandler(&ethernet.get_handle());
  }

  void HAL_ETH_RxCpltCallback(ETH_HandleTypeDef *h)
  {
	    rx_irq_time = HAL_GetTick();
	  // called when a new frame arrives
	  // it should unlock the reception semaphore
	  rx_semaphore.up();
  }

  void HAL_ETH_TxCpltCallback(ETH_HandleTypeDef *heth)
  {
	  //tx_semaphore.up();
  }

  volatile uint32_t eth_error = 0;
  volatile uint32_t eth_dma_error = 0;
  volatile uint32_t eth_dma_status = 0;

  void HAL_ETH_ErrorCallback(ETH_HandleTypeDef *h)
  {
      eth_error = h->ErrorCode;
      eth_dma_error = h->DMAErrorCode;
      eth_dma_status = h->Instance->DMACSR;
      if((HAL_ETH_GetDMAError(h) & ETH_DMACSR_RBU) == ETH_DMACSR_RBU)
      {
    	  rx_semaphore.up();
      }
      else
    	  dma_error_count++;

//      if((HAL_ETH_GetDMAError(heth) & ETH_DMACSR_TBU) == ETH_DMACSR_TBU)
//      {
//        osSemaphoreRelease(TxPktSemaphore);
//      }
  }
} // extern "C"


static err_t low_level_output(
    struct netif *netif,
    struct pbuf *p)
{
	ETH_HandleTypeDef * EthHandle = &ethernet.get_handle();

    if (p == nullptr)
        return ERR_ARG;

    if (p->tot_len == 0 ||
        p->tot_len > ETH_TX_BUFFER_SIZE)
        return ERR_BUF;

    // Copy pbuf chain into aligned DMA buffer.
    uint16_t copied = pbuf_copy_partial(p, Tx_Buff, p->tot_len, 0);

    if (copied != p->tot_len)
        return ERR_BUF;

    ETH_BufferTypeDef tx_buffer = {};

    tx_buffer.buffer = Tx_Buff;
    tx_buffer.len = p->tot_len;
    tx_buffer.next = nullptr;

    TxConfig.TxBuffer = &tx_buffer;
    TxConfig.Length = p->tot_len;

    if (HAL_ETH_Transmit(EthHandle, &TxConfig, 100) != HAL_OK)
        return ERR_IF;

    return ERR_OK;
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
#if defined(STM32H7)
		__HAL_RCC_ETH1MAC_CLK_ENABLE();
		__HAL_RCC_ETH1TX_CLK_ENABLE();
		__HAL_RCC_ETH1RX_CLK_ENABLE();
		__HAL_RCC_SYSCFG_CLK_ENABLE();
		HAL_SYSCFG_ETHInterfaceSelect(SYSCFG_ETH_RMII);
#elif defined(STM32H5)
		__HAL_RCC_ETH_CLK_ENABLE();
		__HAL_RCC_ETHTX_CLK_ENABLE();
		__HAL_RCC_ETHRX_CLK_ENABLE();
		__HAL_RCC_SBS_CLK_ENABLE();
		HAL_SBS_ETHInterfaceSelect(SBS_ETH_RMII);
#endif
	}
}

void eth_nvic_config()
{
    HAL_NVIC_SetPriority(ETH_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(ETH_IRQn);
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
	ethernet_port.Init.RxBuffLen = ETH_RX_BUFFER_SIZE;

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

    eth_nvic_config();

	return HAL_OK;
}

void ARTOS::Ethernet::start()
{
	ethernet_rx_frames_init();
	HAL_StatusTypeDef ret = HAL_ETH_Start_IT(&ethernet_port);
	UNUSED(ret);

}

void ARTOS::Ethernet::stop()
{
	HAL_StatusTypeDef ret = HAL_ETH_Stop_IT(&ethernet_port);
	UNUSED(ret);
}

void ARTOS::Ethernet::wait_network()
{
	// the TCP/IP stack is initialized by EthLinkTask: do not open
	// sockets until the interface has a link and an IP address
	struct netif * n = &get_interface();
	while (!netif_is_up(n) || !netif_is_link_up(n) ||
			ip4_addr_isany_val(*netif_ip4_addr(n)))
		ARTOS::Delay(100);
}

#include <stdio.h>

u32_t sys_now(void)
{
  return C_GetTicks();
}



#define ARTOS_NETWORK_NAME	"[Network] "

#ifdef ARTOS_IP_ADDRESS
uint8_t board_ip_address[4] = ARTOS_IP_ADDRESS;
uint8_t board_netmask[4] = ARTOS_IP_NETMASK;
uint8_t board_gateway[4] = ARTOS_IP_GATEWAY;
#else
#define ARTOS_DHCP
uint8_t board_ip_address[4] = {0,0,0,0};
uint8_t board_netmask[4] = {0,0,0,0};
uint8_t board_gateway[4] = {0,0,0,0};
#endif

void ARTOS::network_init()
{
    ip4_addr_t ipaddr;
    ip4_addr_t netmask;
    ip4_addr_t gateway;
    uint8_t mac[6];

    printf(ARTOS_NETWORK_NAME "Initializing Ethernet \n");

    uint32_t uid0 = HAL_GetUIDw0();
    uint32_t uid1 = HAL_GetUIDw1();
    uint32_t uid2 = HAL_GetUIDw2();

    /* Generation of MAC address from device uuid */
    uint32_t hash1 = uid0 ^ uid2;
    uint32_t hash2 = uid1 ^ (uid2 >> 8);

    /* Force Unicast (bit 0 = 0) and Locally Administered (bit 1 = 1) */
    mac[0] = ((uint8_t)(hash1 & 0xFF) | 0x02) & 0xFE;
    mac[1] = (uint8_t)((hash1 >> 8) & 0xFF);
    mac[2] = (uint8_t)((hash1 >> 16) & 0xFF);
    mac[3] = (uint8_t)(hash2 & 0xFF);
    mac[4] = (uint8_t)((hash2 >> 8) & 0xFF);
    mac[5] = (uint8_t)((hash2 >> 16) & 0xFF);

    printf(ARTOS_NETWORK_NAME "Mac Address %02x:%02x:%02x:%02x:%02x:%02x\n",
    						mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    ethernet.open(mac);

    IP4_ADDR(&ipaddr, board_ip_address[0], board_ip_address[1], board_ip_address[2], board_ip_address[3]);
    IP4_ADDR(&netmask, board_netmask[0], board_netmask[1], board_netmask[2], board_netmask[3]);
    IP4_ADDR(&gateway, board_gateway[0], board_gateway[1], board_gateway[2], board_gateway[3]);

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
    printf(ARTOS_NETWORK_NAME "Starting LwIP\n");
}


ARTOS::Ethernet ethernet(ETH);

#define ETHLINKTASK_NAME "[EthernetLinkTask] "

void EthLinkTask::run()
{
#if defined(ARTOS_DHCP)
	bool ip_assigned = false;
#endif
	struct netif * interf = &ethernet.get_interface();
	printf(ETHLINKTASK_NAME "Started\n");
	ARTOS::network_init();
	eth_rx_task.add();
	while (true) {
		ARTOS::Delay(500);
		EthernetLinkState new_link = ethernet_check_link();

#ifdef ETHLINKTASK_DEBUG
		printf(ETHLINKTASK_NAME " DMA Errors %ld, rx_buffers_found %ld, rx_buffers_unavail %ld\n",
				dma_error_count, rx_buffers_found, rx_buffers_unavail);//, lwip_stats.memp[MEMP_PBUF_POOL].used);
		stats_display();
#endif

#if defined(ARTOS_DHCP)
		if (ethernet_started && !ip_assigned) {
			if (dhcp_supplied_address(interf)) {
				printf(ETHLINKTASK_NAME "IP Address %s\n",
						ip4addr_ntoa(netif_ip4_addr(interf)) );
				printf(ETHLINKTASK_NAME "Netmask %s\n",
						ip4addr_ntoa(netif_ip4_netmask(interf)) );
				printf(ETHLINKTASK_NAME "Gateway %s\n",
						ip4addr_ntoa(netif_ip4_gw(interf)) );
				ip_assigned = true;
			}
		}
#endif

		if (new_link == current_link) continue;

		if (ethernet_started) {
			printf(ETHLINKTASK_NAME "Ethernet Link is Down\n");
			netifapi_netif_set_link_down(interf);
			ethernet.stop();
			ethernet_started = false;
#if defined(ARTOS_DHCP)
			ip_assigned = false;
#endif
		}

		if (new_link != EthernetLinkState::DOWN)
		{
			if (ethernet_configure_mac(new_link) != HAL_OK)
				return;

			printf(ETHLINKTASK_NAME "Ethernet Link is Up\n");
			ethernet.start();
			ethernet_started = true;
#if defined(ARTOS_DHCP)
			err_t err = netifapi_dhcp_start(interf);
			if (err != ERR_OK) {
			    printf("DHCP start failed: %d\n", err);
			}
#endif
			netifapi_netif_set_link_up(interf);
		}

		current_link = new_link;
	}
};

EthLinkTask eth_link_task;

#define ETHRXTASK_NAME "[EthernetRxTask] "

void EthRxTask::run()
{
	printf(ETHRXTASK_NAME "Started\n");
	while (true) {
		rx_semaphore.down();
		rx_task_delay = HAL_GetTick() - rx_irq_time;
		//printf("Task delay %ld\n", rx_task_delay);
		while (true) {
			EthernetRxFrame *frame = nullptr;
			HAL_StatusTypeDef status = HAL_ETH_ReadData(&ethernet.get_handle(), (void **)&frame);
			if (status != HAL_OK || frame == nullptr) {
				break;
			}

			struct netif * netif = &ethernet.get_interface();
			// Allocate a lwIP pbuf.
			struct pbuf *p = pbuf_alloc(PBUF_RAW, frame->length, PBUF_POOL);

			if (p != nullptr) {
				// Copy Ethernet frame into pbuf.
				if (pbuf_take(p,frame->data,frame->length) == ERR_OK) {
					// Pass packet to lwIP.
					if (netif->input(p, netif) != ERR_OK) {
						pbuf_free(p);
					}
				}
				else {
					pbuf_free(p);
				}
			}

			// Release original DMA buffer.
			ethernet_rx_buffer_free(frame->data);
		}
	}
}

EthRxTask eth_rx_task;

#endif
