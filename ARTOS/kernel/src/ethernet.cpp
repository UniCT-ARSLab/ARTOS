/*
 * ethernet.cpp
 *
 *  Created on: Dec 17, 2026
 *      Author: corrado
 */

#include <string.h>
#include "ethernet.h"

//#define ETH_RX_DESC_CNT         4
//#define ETH_TX_DESC_CNT         4
//#define ETH_MAX_PACKET_SIZE     1528

/* Position buffer in SRAM D2 (0x30000000) */
#if defined ( __GNUC__ )
  ETH_DMADescTypeDef DMARxDscrTab[ETH_RX_DESC_CNT] __attribute__((section(".RxDecripSection")));
  ETH_DMADescTypeDef DMATxDscrTab[ETH_TX_DESC_CNT] __attribute__((section(".TxDecripSection")));
  uint8_t Rx_Buff[ETH_RX_DESC_CNT][ETH_MAX_PACKET_SIZE] __attribute__((section(".RxArraySection")));
#endif

ETH_HandleTypeDef heth;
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
    HAL_ETH_IRQHandler(&heth);
  }

  void HAL_ETH_RxCpltCallback(ETH_HandleTypeDef *h)
  {
    /* Sblocca qui il semaforo del tuo kernel ARTOS */
  }

} // extern "C"


HAL_StatusTypeDef ARTOS::Ethernet::open(uint8_t *mac_addr)
{
	HAL_StatusTypeDef ret;
	heth.Instance = peripheral;
	heth.Init.MACAddr = mac_addr;
	heth.Init.MediaInterface = HAL_ETH_RMII_MODE;
	heth.Init.TxDesc = DMATxDscrTab;
	heth.Init.RxDesc = DMARxDscrTab;
	heth.Init.RxBuffLen = ETH_MAX_PACKET_SIZE;

	if ( (ret=HAL_ETH_Init(&heth)) != HAL_OK) {
		return ret;
	}

	memset(&TxConfig, 0, sizeof(ETH_TxPacketConfig));
	TxConfig.Attributes = ETH_TX_PACKETS_FEATURES_CSUM | ETH_TX_PACKETS_FEATURES_CRCPAD;
	TxConfig.ChecksumCtrl = ETH_CHECKSUM_IPHDR_PAYLOAD_INSERT_PHDR_CALC;
	TxConfig.CRCPadCtrl = ETH_CRC_PAD_INSERT;

	/* Nota: NON serve più assegnare manualmente i descrittori qui.
	 HAL_ETH_Start_IT() invocherà automaticamente HAL_ETH_RxAllocateCallback()
	 per riempire tutti i descrittori RX prima di avviare il DMA. */
	if ((ret=HAL_ETH_Start_IT(&heth)) != HAL_OK) {
		return ret;
	}
	return HAL_OK;
}
