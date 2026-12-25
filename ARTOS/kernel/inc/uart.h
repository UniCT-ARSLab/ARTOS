/*
 * uart.h
 *
 *  Created on: Dec 3, 2026
 *      Author: corrado
 */

#ifndef KERNEL_INC_UART_H_
#define KERNEL_INC_UART_H_

#include "stm32hal.h"
#include "artos_config.h"
#include "semaphore.h"

#ifdef ARTOS_USE_SERIAL

#define ARTOS_SERIAL_RX_BUFFER_SIZE	128
#define ARTOS_SERIAL_IRQ_PRIORITY	7

namespace ARTOS {
	class Serial {
		USART_TypeDef * peripheral;
		int baud_rate;
		int tx_pin, rx_pin;
		UART_HandleTypeDef serial_port;
		ARTOS::Mutex m;
		// interrupt driven reception
		volatile uint8_t rx_buffer[ARTOS_SERIAL_RX_BUFFER_SIZE];
		volatile int rx_head, rx_tail;
		ARTOS::Semaphore rx_sem;	// number of chars in the buffer
	public:
		Serial(USART_TypeDef * sp, int br, int tx, int rx);
		virtual ~Serial();
		virtual void open();
		virtual void put(char ch);
		virtual void put(char * ch);
		virtual void put(char * ch, int len);
		virtual void put_atomic(char ch);
		// timeout in ms: -1 wait forever, 0 do not wait
		virtual int get(char & ch, int timeout = -1);
		virtual int get(char * ch, int len, int timeout = -1);
		void irq_handler();		// called by USARTx_IRQHandler only
	};
};
#ifdef ARTOS_USE_CONSOLE
extern ARTOS::Serial	console;
#endif
#endif

#endif /* KERNEL_INC_UART_H_ */
