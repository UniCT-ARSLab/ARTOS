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
namespace ARTOS {
	class Serial {
		USART_TypeDef * peripheral;
		int baud_rate;
		int tx_pin, rx_pin;
		UART_HandleTypeDef serial_port;
		ARTOS::Mutex m;
	public:
		Serial(USART_TypeDef * sp, int br, int tx, int rx);
		virtual ~Serial();
		virtual void open();
		virtual void write(char ch);
		virtual void write(char * ch);
		virtual void write(char * ch, int len);
		virtual void write_atomic(char ch);
		virtual int read(char & ch, int timeout = -1);
		virtual int read(char * ch, int len, int timeout = -1);
	};
};
#ifdef ARTOS_USE_CONSOLE
extern ARTOS::Serial	console;
#endif
#endif

#endif /* KERNEL_INC_UART_H_ */
