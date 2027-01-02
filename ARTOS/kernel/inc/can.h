/*
 * can.h
 *
 *  Created on: Dec 26, 2026
 *      Author: corrado
 */

#ifndef KERNEL_INC_CAN_H_
#define KERNEL_INC_CAN_H_

#include "stm32hal.h"
#include "artos_config.h"
#include "gpio.h"
#include "queue.h"

#ifdef ARTOS_USE_CAN

#define CAN_RX_QUEUE_LENGTH		4


namespace ARTOS {

	typedef struct {
		uint32_t id_type;
		uint32_t can_id;
		uint8_t  len;
		uint8_t  data[64];
	} t_can_message;

	class CAN {
		FDCAN_GlobalTypeDef * peripheral;
		uint32_t baudrate;
		bool is_fd;
		int tx_pin, rx_pin;
		bool loopback;
		bool opened;
		ARTOS::MessageQueue rx_queue;
		FDCAN_HandleTypeDef handle;
		ARTOS::Mutex m;

		const char * get_can_ifname();

	public:
		virtual FDCAN_HandleTypeDef & get_handle() { return handle; };
		CAN(FDCAN_GlobalTypeDef * ph, uint32_t _baudrate, bool _is_fd, int tx, int rx);
		virtual ~CAN();
		virtual bool open();
		virtual void set_loopback(bool lb) { loopback = lb; };
		virtual HAL_StatusTypeDef send(uint32_t can_id, uint8_t * data, uint8_t len, bool is_ext = false);
		virtual bool recv(uint32_t & can_id, uint8_t * data, uint8_t & len, bool & is_ext);
		virtual void enqueue_rx_message(t_can_message * msg);
	};
};

#if defined(ARTOS_USE_CAN1)
extern ARTOS::CAN can1;
#endif

#endif

#endif /* KERNEL_INC_CAN_H_ */
