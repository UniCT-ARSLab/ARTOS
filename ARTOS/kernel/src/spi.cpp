/*
 * spi.cpp
 *
 *  Created on: Dec 12, 2026
 *      Author: corrado
 */


#include <string.h>
#include <assert.h>
#include "spi.h"
#include "gpio.h"
#include "atomic.h"

#ifdef ARTOS_USE_SPI

static uint32_t prescaler_table[] = {
		SPI_BAUDRATEPRESCALER_2,
		SPI_BAUDRATEPRESCALER_4,
		SPI_BAUDRATEPRESCALER_8,
		SPI_BAUDRATEPRESCALER_16,
		SPI_BAUDRATEPRESCALER_32,
		SPI_BAUDRATEPRESCALER_64,
		SPI_BAUDRATEPRESCALER_128,
		SPI_BAUDRATEPRESCALER_256
};

void ARTOS::SPI::open()
{
	uint32_t spi_clk = HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_SPI1);
	int divisor = spi_clk / speed;
	uint32_t prescaler = SPI_BAUDRATEPRESCALER_256;

	for (int i = 0; i < 8; i++) {
		if ( (divisor / (1 << (i+1))) == 0 ) {
			prescaler = prescaler_table[i];
			break;
		}
	}

	spi_port.Instance = peripheral;
	spi_port.Init.Mode = SPI_MODE_MASTER;
	spi_port.Init.Direction = SPI_DIRECTION_2LINES;
	spi_port.Init.DataSize = SPI_DATASIZE_8BIT;

	if (cpol_mode == SPI_CPOL_0)
		spi_port.Init.CLKPolarity = SPI_POLARITY_LOW;
	else
		spi_port.Init.CLKPolarity = SPI_POLARITY_HIGH;

	if (cphase_mode == SPI_CPHASE_1)
		spi_port.Init.CLKPhase = SPI_PHASE_1EDGE;
	else
		spi_port.Init.CLKPhase = SPI_PHASE_2EDGE;

	spi_port.Init.NSS = SPI_NSS_SOFT;
	spi_port.Init.BaudRatePrescaler = prescaler;
	spi_port.Init.FirstBit = SPI_FIRSTBIT_MSB;
	spi_port.Init.TIMode = SPI_TIMODE_DISABLE;
	spi_port.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
	spi_port.Init.CRCPolynomial = 0x0;

	assert (HAL_SPI_Init(&spi_port) == HAL_OK);

	ARTOS::gpio_config(sck_pin);
    ARTOS::gpio_config(mosi_pin);
    ARTOS::gpio_config(miso_pin);
}


ARTOS::SPI::~SPI()
{
	HAL_SPI_DeInit(&spi_port);
}


int ARTOS::SPI::transmit(uint8_t * buffer, int len, t_gpio_spec cs_pin)
{
	PERIPH_ATOMIC_ENTER();
	if (cs_pin != GPIO_NO_PIN) ARTOS::gpio_write(cs_pin, 0);
	int ret = HAL_SPI_Transmit(&spi_port, buffer, len, HAL_MAX_DELAY);
	if (cs_pin != GPIO_NO_PIN) ARTOS::gpio_write(cs_pin, 1);
	PERIPH_ATOMIC_LEAVE();
	return ret;
}


int ARTOS::SPI::receive(uint8_t * buffer, int len, t_gpio_spec cs_pin)
{
	PERIPH_ATOMIC_ENTER();
	if (cs_pin != GPIO_NO_PIN) ARTOS::gpio_write(cs_pin, 0);
	int ret = HAL_SPI_Receive(&spi_port, buffer, len, HAL_MAX_DELAY);
	if (cs_pin != GPIO_NO_PIN) ARTOS::gpio_write(cs_pin, 1);
	PERIPH_ATOMIC_LEAVE();
	return ret;
}


int ARTOS::SPI::transreceive(uint8_t * tx_buffer, uint8_t * rx_buffer, int len, t_gpio_spec cs_pin)
{
	PERIPH_ATOMIC_ENTER();
	if (cs_pin != GPIO_NO_PIN) ARTOS::gpio_write(cs_pin, 0);
	int ret = HAL_SPI_TransmitReceive(&spi_port, tx_buffer, rx_buffer, len, HAL_MAX_DELAY);
	if (cs_pin != GPIO_NO_PIN) ARTOS::gpio_write(cs_pin, 1);
	PERIPH_ATOMIC_LEAVE();
	return ret;
}

#endif

