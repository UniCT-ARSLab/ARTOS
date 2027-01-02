/*
 * can.cpp
 *
 *  Created on: Dec 26, 2026
 *      Author: corrado
 */


#include "can.h"
#include "atomic.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "syslog.h"

#ifdef ARTOS_USE_CAN

#if defined(STM32H5) || defined(STM32H7)
struct t_can_limits {
	uint32_t brp_max, tseg1_max, tseg2_max, sjw_max;
};

struct t_can_settings {
	uint32_t brp, tseg1, tseg2, sjw;
};

struct t_can_limits can_limits_normal = { 512, 256, 128, 128 };

// sample point is given in per-mills, i'e' 85% ==> 850
static bool compute_can_timing(uint32_t clk, uint32_t baudrate, struct t_can_limits * limits,
								uint32_t sample_point, struct t_can_settings & settings,
								float &baud_error,
								float tolerance = 0.01)
{
	bool found = false;
	float best_baud = 0;
	uint32_t best_sp = 0;

	// iterate through all possible baud rate divisor
	for (uint32_t brp = 1; brp <= limits->brp_max;brp++) {
		//if (clk % (brp * baudrate) != 0) continue;     	// only exact baudrate
		uint32_t ntq = clk / (brp * baudrate);         	// number of time quanta per bit
		if (ntq < 8) break;							// can't go lower than 8 TQ
		if (ntq > 1 + limits->tseg1_max + limits->tseg2_max) continue; // too many TQ, try next divisor

		// compute TSEG2, it begins after TSEG1, so it's length is (1000 - sample_point)
		uint32_t tseg2 = (ntq * (1000 - sample_point) + 500) / 1000;
		// saturate TSEG2
		if (tseg2 < 2) tseg2 = 2;
		if (tseg2 > limits->tseg2_max) tseg2 = limits->tseg2_max;

		// compute TSEG1 and check limits
		uint32_t tseg1 = ntq - 1 - tseg2;
		if (tseg1 > limits->tseg1_max) continue;

		float real = (float)clk / (float)(brp * ntq);
		float be = fabsf(real - baudrate) / baudrate;  // relative error
		if (be > tolerance) continue;

		// determine real sample point
		uint32_t sp = (1 + tseg1) * 1000 / ntq;
		uint32_t se = abs((int32_t)sp - (int32_t)sample_point);

		if (!found || be < best_baud || (be == best_baud && se < best_sp)) {
			found = true;
			best_baud = be;
			best_sp = se;
			settings.brp = brp;
			settings.tseg1 = tseg1;
			settings.tseg2 = tseg2;
			settings.sjw = (tseg2 < limits->sjw_max) ? tseg2 : limits->sjw_max;
		}
	}
	baud_error = best_baud;
	return found;
}

static void show_can_settings(const char * ifname, uint32_t clk, t_can_settings & settings)
{
	LOG("[%s] Baud Rate Settings", ifname);
	LOG("[%s] CLOCK = %f MHz", ifname, clk / 1e6);
	LOG("[%s] BRP = %ld, TSEG1 = %ld, TSEG2 = %ld",
			ifname, settings.brp, settings.tseg1, settings.tseg2);
	LOG("[%s] Real Baudrate = %ld", ifname, clk / (settings.brp * (1 + settings.tseg1 + settings.tseg2)));
}

static uint32_t get_can_clock()
{
	uint32_t clk = HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_FDCAN);
	return clk;
}

const char * ARTOS::CAN::get_can_ifname()
{
	if (peripheral == FDCAN1)
		return "FDCAN1";
	else if (peripheral == FDCAN2)
		return "FDCAN2";
#ifdef FDCAN3
	else if (peripheral == FDCAN3)
		return "FDCAN3";
#endif
	else
		return "---";
}

ARTOS::CAN::CAN(FDCAN_GlobalTypeDef * ph, uint32_t _baudrate, bool _is_fd, int tx, int rx)
	: peripheral(ph), baudrate(_baudrate), is_fd(_is_fd), tx_pin(tx), rx_pin(rx),
	  loopback(false), opened(false), rx_queue(CAN_RX_QUEUE_LENGTH, sizeof(ARTOS::t_can_message))
{

}

ARTOS::CAN::~CAN()
{
	if (opened) {
		HAL_FDCAN_Stop(&handle);
	}
}

bool ARTOS::CAN::open()
{
	if (opened)
		return true;
	PERIPH_ATOMIC_ENTER();
	struct t_can_settings normal_settings;

	RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};
    PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_FDCAN;
    PeriphClkInitStruct.FdcanClockSelection = RCC_FDCANCLKSOURCE_PLL;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK) {
		PERIPH_ATOMIC_LEAVE();
    	return false;
    }

    /* Peripheral clock enable */
    __HAL_RCC_FDCAN_CLK_ENABLE();

	uint32_t clk = get_can_clock();

	// 80% sample point
	float baud_error;
	bool ok = compute_can_timing(clk, baudrate, &can_limits_normal, 800, normal_settings, baud_error);

	if (!ok) {
		LOG("[%s] Cannot find bit timing", get_can_ifname());
		PERIPH_ATOMIC_LEAVE();
		return false;
	}

	if (!loopback) {
		ARTOS::gpio_config(tx_pin);
		ARTOS::gpio_config(rx_pin);
	}

	show_can_settings(get_can_ifname(), clk, normal_settings);

    handle.Instance = peripheral;
	handle.Init.FrameFormat = FDCAN_FRAME_CLASSIC;
	if (loopback)
		handle.Init.Mode = FDCAN_MODE_INTERNAL_LOOPBACK;
	else
		handle.Init.Mode = FDCAN_MODE_NORMAL;
	handle.Init.AutoRetransmission = ENABLE;
	handle.Init.TransmitPause = DISABLE;
	handle.Init.ProtocolException = DISABLE;

	handle.Init.NominalPrescaler = normal_settings.brp;
	handle.Init.NominalSyncJumpWidth = normal_settings.sjw;
	handle.Init.NominalTimeSeg1 = normal_settings.tseg1;
	handle.Init.NominalTimeSeg2 = normal_settings.tseg2;

	handle.Init.MessageRAMOffset = 0;
	handle.Init.StdFiltersNbr = 0;
	handle.Init.ExtFiltersNbr = 0;
	handle.Init.RxFifo0ElmtsNbr = 16;
	handle.Init.RxFifo0ElmtSize = FDCAN_DATA_BYTES_8;
	handle.Init.RxFifo1ElmtsNbr = 0;
	handle.Init.RxFifo1ElmtSize = FDCAN_DATA_BYTES_8;
	handle.Init.RxBuffersNbr = 1;
	handle.Init.RxBufferSize = FDCAN_DATA_BYTES_8;
	handle.Init.TxEventsNbr = 0;
	handle.Init.TxBuffersNbr = 0;
	handle.Init.TxFifoQueueElmtsNbr = 16;
	handle.Init.TxFifoQueueMode = FDCAN_TX_FIFO_OPERATION;
	handle.Init.TxElmtSize = FDCAN_DATA_BYTES_8;

	if (HAL_FDCAN_Init(&handle) != HAL_OK) {
		PERIPH_ATOMIC_LEAVE();
		return false;
	}

	HAL_FDCAN_ConfigGlobalFilter(&handle, FDCAN_ACCEPT_IN_RX_FIFO0, FDCAN_ACCEPT_IN_RX_FIFO0, FDCAN_REJECT_REMOTE, FDCAN_REJECT_REMOTE);

	if (HAL_FDCAN_Start(&handle) != HAL_OK) {
		PERIPH_ATOMIC_LEAVE();
		return false;
	}

	if (HAL_FDCAN_ActivateNotification(&handle, FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0) != HAL_OK) {
		PERIPH_ATOMIC_LEAVE();
		return false;
	}

#if defined(ARTOS_USE_CAN1)
    HAL_NVIC_SetPriority(FDCAN1_IT0_IRQn, ARTOS_CAN_IRQ_PRIORITY, 1);
    HAL_NVIC_EnableIRQ(FDCAN1_IT0_IRQn);
#endif

    opened = true;
	PERIPH_ATOMIC_LEAVE();

	return true;
}

HAL_StatusTypeDef ARTOS::CAN::send(uint32_t can_id, uint8_t * data, uint8_t len, bool is_ext)
{
	FDCAN_TxHeaderTypeDef TxHeader;
	PERIPH_ATOMIC_ENTER();

	/* Prepare Tx Header */
	TxHeader.Identifier = can_id;
	if (is_ext)
		TxHeader.IdType = FDCAN_EXTENDED_ID;
	else
		TxHeader.IdType = FDCAN_STANDARD_ID;
	TxHeader.TxFrameType = FDCAN_DATA_FRAME;
	TxHeader.DataLength = len;
	TxHeader.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
	TxHeader.BitRateSwitch = FDCAN_BRS_OFF;
	if (is_fd)
		TxHeader.FDFormat = FDCAN_FD_CAN;
	else
		TxHeader.FDFormat = FDCAN_CLASSIC_CAN;

	TxHeader.TxEventFifoControl = FDCAN_NO_TX_EVENTS;
	TxHeader.MessageMarker = 0;
	/* Start the Transmission process */
	HAL_StatusTypeDef ret = HAL_FDCAN_AddMessageToTxFifoQ(&handle, &TxHeader, data);
	PERIPH_ATOMIC_LEAVE();
	return ret;
}

void ARTOS::CAN::enqueue_rx_message(ARTOS::t_can_message * msg)
{
	rx_queue.put(msg, false);
}

bool ARTOS::CAN::recv(uint32_t & can_id, uint8_t * data, uint8_t & len, bool & is_ext)
{
	ARTOS::t_can_message msg;
	rx_queue.get(&msg);
	can_id = msg.can_id;
	len = msg.len;
	memcpy(data, msg.data, len);
	is_ext = (msg.id_type == FDCAN_EXTENDED_ID);
	return true;
}

extern "C" void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs)
{
	FDCAN_RxHeaderTypeDef RxHeader;
	ARTOS::t_can_message msg;

	if((RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE) != RESET) {
    /* Retreive Rx messaIdTypeges from RX FIFO0 */
		while (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO0) > 0 &&
			   HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &RxHeader, msg.data) == HAL_OK) {
			msg.can_id = RxHeader.Identifier;
			msg.id_type = RxHeader.IdType;
			msg.len = RxHeader.DataLength;
#if defined(ARTOS_USE_CAN1)
			if (hfdcan == &can1.get_handle())
				can1.enqueue_rx_message(&msg);
#endif
		}
    }
    if (HAL_FDCAN_ActivateNotification(hfdcan, FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0) != HAL_OK)
    {
//      /* Notification Error */
//      Error_Handler();
    }
}

#if defined(ARTOS_USE_CAN1)
ARTOS::CAN can1(FDCAN1, ARTOS_CAN1_BAUDRATE, false, ARTOS_CAN1_TX, ARTOS_CAN1_RX);

extern "C" void FDCAN1_IT0_IRQHandler(void)
{
  HAL_FDCAN_IRQHandler(&can1.get_handle());
}

#endif

#else /* defined(STM32H7)...*/
#error "CAN not supported by this MCU"
#endif

#endif /* ARTOS_USE_CAN */

