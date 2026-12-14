/*
 * uart.cpp
 *
 *  Created on: Dec 4, 2026
 *      Author: corrado
 */


#include <string.h>
#include <assert.h>
#include "uart.h"
#include "gpio.h"

#ifdef ARTOS_USE_SERIAL

static uint32_t usart_clock_enable(USART_TypeDef * p);

ARTOS::Serial::Serial(USART_TypeDef * sp, int br, int tx, int rx)
	: peripheral(sp), baud_rate(br), tx_pin(tx), rx_pin(rx)
{
}

ARTOS::Serial::~Serial()
{
	HAL_UART_DeInit(&serial_port);
}

void ARTOS::Serial::open()
{
	uint32_t p_clock = usart_clock_enable(peripheral);

    serial_port.Instance = peripheral;
	serial_port.Init.BaudRate = baud_rate;
	serial_port.Init.WordLength = UART_WORDLENGTH_8B;
	serial_port.Init.StopBits = UART_STOPBITS_1;
	serial_port.Init.Parity = UART_PARITY_NONE;
	serial_port.Init.Mode = UART_MODE_TX_RX;
	serial_port.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	serial_port.Init.OverSampling = UART_OVERSAMPLING_16;
	serial_port.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
	serial_port.Init.ClockPrescaler = UART_PRESCALER_DIV1;
	serial_port.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
	assert(HAL_UART_Init(&serial_port) == HAL_OK);

	RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

#if defined(STM32H7)
	assert(HAL_UARTEx_SetTxFifoThreshold(&serial_port, UART_TXFIFO_THRESHOLD_1_8) == HAL_OK);
	assert(HAL_UARTEx_SetRxFifoThreshold(&serial_port, UART_RXFIFO_THRESHOLD_1_8) == HAL_OK);
	assert(HAL_UARTEx_DisableFifoMode(&serial_port) == HAL_OK);


    PeriphClkInitStruct.PeriphClockSelection = p_clock;
    PeriphClkInitStruct.Usart234578ClockSelection = RCC_USART234578CLKSOURCE_D2PCLK1;
    assert(HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) == HAL_OK);
#elif defined(STM32H5)

    PeriphClkInitStruct.PeriphClockSelection = p_clock;
    PeriphClkInitStruct.Usart3ClockSelection = RCC_USART3CLKSOURCE_PCLK1;
    assert (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) == HAL_OK);
#endif


    ARTOS::gpio_config(rx_pin);
    ARTOS::gpio_config(tx_pin);
}

void ARTOS::Serial::write(char ch)
{
	HAL_UART_Transmit(&serial_port, (uint8_t *)&ch, 1, 0xFFFF);
}

void ARTOS::Serial::write(char * ch)
{
	HAL_UART_Transmit(&serial_port, (uint8_t *)ch, strlen(ch), 0xFFFF);
}

void ARTOS::Serial::write(char * ch, int len)
{
	HAL_UART_Transmit(&serial_port, (uint8_t *)ch, len, 0xFFFF);
}

void ARTOS::Serial::write_atomic(char ch)
{
	if (artos_running) m.acquire();
	HAL_UART_Transmit(&serial_port, (uint8_t *)&ch, 1, 0xFFFF);
	if (artos_running) m.release();
}

int ARTOS::Serial::read(char & ch, int timeout)
{
	HAL_StatusTypeDef ret = HAL_UART_Receive(&serial_port, (uint8_t *)&ch, 1, timeout);
	return ret == HAL_OK;
}

int ARTOS::Serial::read(char * ch, int len, int timeout)
{
	HAL_StatusTypeDef ret = HAL_UART_Receive(&serial_port, (uint8_t *)ch, len, timeout);
	return ret == HAL_OK;
}


static uint32_t usart_clock_enable(USART_TypeDef * p)
{
	if (p == USART1) {
		__HAL_RCC_USART1_CLK_ENABLE();
		return RCC_PERIPHCLK_USART1;
	}
	else if (p == USART2) {
		__HAL_RCC_USART2_CLK_ENABLE();
		return RCC_PERIPHCLK_USART2;
	}
	else if (p == USART3) {
		__HAL_RCC_USART3_CLK_ENABLE();
		return RCC_PERIPHCLK_USART3;
	}
	else
		return 0;
}

#ifdef ARTOS_USE_CONSOLE

ARTOS::Serial console(ARTOS_CONSOLE_UART, ARTOS_CONSOLE_BAUD_RATE, ARTOS_CONSOLE_TX, ARTOS_CONSOLE_RX);

#ifdef __GNUC__
/* With GCC/RAISONANCE, small printf (option LD Linker->Libraries->Small printf
   set to 'Yes') calls __io_putchar() */
#define PUTCHAR_PROTOTYPE extern "C" int __io_putchar(int ch)
#else
#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
#endif /* __GNUC__ */

PUTCHAR_PROTOTYPE
{
  console.write_atomic(ch);
  if (ch == '\n')
	  console.write_atomic('\r');
  return ch;
}

#endif

#endif
