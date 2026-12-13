/*
 * spi.h
 *
 *  Created on: Dec 12, 2026
 *      Author: corrado
 */

#ifndef KERNEL_INC_SPI_H_
#define KERNEL_INC_SPI_H_

#include "stm32hal.h"
#include "artos_config.h"
#include "semaphore.h"
#include "gpio.h"

typedef enum {
	SPI_CPOL_0,
	SPI_CPOL_1,
} t_spi_cpol;

typedef enum {
	SPI_CPHASE_1,
	SPI_CPHASE_2
} t_spi_cphase;

#ifdef ARTOS_USE_SPI
namespace ARTOS {
	class SPI {
		SPI_TypeDef * peripheral;
		int speed;
		int sck_pin, mosi_pin, miso_pin;
		t_spi_cpol cpol_mode;
		t_spi_cphase cphase_mode;
		SPI_HandleTypeDef spi_port;
		ARTOS::Mutex m;
	public:
		SPI(SPI_TypeDef * sp, int _speed, int sck, int mosi, int miso,
				t_spi_cpol cpol = SPI_CPOL_0, t_spi_cphase cphase = SPI_CPHASE_1)
			: peripheral(sp), speed(_speed), sck_pin(sck), mosi_pin(mosi), miso_pin(miso),
			  cpol_mode(cpol), cphase_mode(cphase)
		{ };
		virtual ~SPI();
		virtual void open();
		virtual int transmit(uint8_t * buffer, int len, t_gpio_spec cs_pin = GPIO_NO_PIN);
		virtual int receive(uint8_t * buffer, int len, t_gpio_spec cs_pin = GPIO_NO_PIN);
		virtual int transreceive(uint8_t * tx_buffer, uint8_t * rx_buffer, int len, t_gpio_spec cs_pin = GPIO_NO_PIN);
	};
};
#endif

#endif /* KERNEL_INC_SPI_H_ */
