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
#include "scheduler.h"

#ifdef ARTOS_USE_SERIAL

static uint32_t usart_clock_enable(USART_TypeDef * p);

static struct {
	USART_TypeDef * usart;
	IRQn_Type irq;
	ARTOS::Serial * object;
} serial_objects[] = {
		{USART1, USART1_IRQn, NULL},
		{USART2, USART2_IRQn, NULL},
#if defined(USART3)
		{USART3, USART3_IRQn, NULL},
#endif
};

#define NUM_SERIALS		((int)(sizeof(serial_objects) / sizeof(serial_objects[0])))

ARTOS::Serial::Serial(USART_TypeDef * sp, int br, int tx, int rx)
	: peripheral(sp), baud_rate(br), tx_pin(tx), rx_pin(rx),
	  rx_head(0), rx_tail(0), rx_sem(0, ARTOS_SERIAL_RX_BUFFER_SIZE)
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
#if !defined(STM32F4)
	serial_port.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
	serial_port.Init.ClockPrescaler = UART_PRESCALER_DIV1;
	serial_port.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
#endif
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

	for (int i = 0; i < NUM_SERIALS; i++) {
		if (serial_objects[i].usart == peripheral) {
			serial_objects[i].object = this;
			HAL_NVIC_SetPriority(serial_objects[i].irq, ARTOS_SERIAL_IRQ_PRIORITY, 0);
			HAL_NVIC_EnableIRQ(serial_objects[i].irq);
			__HAL_UART_ENABLE_IT(&serial_port, UART_IT_RXNE);
			break;
		}
	}
}

void ARTOS::Serial::irq_handler()
 {
#if defined(STM32F4)
	// reading SR and then DR clears both RXNE and the error flags
	uint32_t sr = peripheral->SR;
	if ((sr & (USART_SR_RXNE | USART_SR_ORE | USART_SR_NE | USART_SR_FE | USART_SR_PE)) == 0)
		return;
	uint8_t ch = (uint8_t)peripheral->DR;
	if (sr & USART_SR_RXNE) {
#else
 	if (__HAL_UART_GET_FLAG(&serial_port, UART_FLAG_RXNE)) {
 		uint8_t ch = (uint8_t)peripheral->RDR;	// it also clears RXNE
#endif
 		int next = (rx_head + 1) % ARTOS_SERIAL_RX_BUFFER_SIZE;
 		if (next != rx_tail) {		// if the buffer is full, the char is lost
 			rx_buffer[rx_head] = ch;
 			rx_head = next;
 			rx_sem.up();
 		}
 	}
#if !defined(STM32F4)
 	// an error left pending would fire the interrupt forever
 	__HAL_UART_CLEAR_FLAG(&serial_port,
 			UART_CLEAR_OREF | UART_CLEAR_NEF | UART_CLEAR_FEF | UART_CLEAR_PEF);
#endif
}



void ARTOS::Serial::put(char ch)
{
	HAL_UART_Transmit(&serial_port, (uint8_t *)&ch, 1, 0xFFFF);
}

void ARTOS::Serial::put(char * ch)
{
	HAL_UART_Transmit(&serial_port, (uint8_t *)ch, strlen(ch), 0xFFFF);
}

void ARTOS::Serial::put(char * ch, int len)
{
	HAL_UART_Transmit(&serial_port, (uint8_t *)ch, len, 0xFFFF);
}

void ARTOS::Serial::put_atomic(char ch)
{
	if (artos_running) m.acquire();
	HAL_UART_Transmit(&serial_port, (uint8_t *)&ch, 1, 0xFFFF);
	if (artos_running) m.release();
}

int ARTOS::Serial::get(char & ch, int timeout)
{
	if (artos_running) {
		bool ok;
		if (timeout < 0)
			ok = rx_sem.down();
		else if (timeout == 0)
			ok = rx_sem.down(false);
		else
			ok = rx_sem.timed_down(timeout);
		if (!ok)
			return 0;
	}
	else {
		// the scheduler is not running yet: a semaphore cannot block
		uint32_t start = HAL_GetTick();
		while (!rx_sem.down(false)) {
			if (timeout >= 0 && HAL_GetTick() - start >= (uint32_t)timeout)
				return 0;
		}
	}

	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	ch = (char)rx_buffer[rx_tail];
	rx_tail = (rx_tail + 1) % ARTOS_SERIAL_RX_BUFFER_SIZE;
	__set_PRIMASK(primask);
	return 1;
}

int ARTOS::Serial::get(char * ch, int len, int timeout)
{
	uint32_t start = HAL_GetTick();
	for (int i = 0; i < len; i++) {
		int t = timeout;
		if (timeout > 0) {
			uint32_t elapsed = HAL_GetTick() - start;
			t = (elapsed < (uint32_t)timeout) ? (int)(timeout - elapsed) : 0;
		}
		if (!get(ch[i], t))
			return 0;
	}
	return 1;
}


static void serial_irq(int index)
{
	if (serial_objects[index].object != NULL)
		serial_objects[index].object->irq_handler();
}

extern "C" {

// the index is the position in serial_objects
void USART1_IRQHandler(void)	{ serial_irq(0); }
void USART2_IRQHandler(void)	{ serial_irq(1); }
#if defined(USART3)
void USART3_IRQHandler(void)	{ serial_irq(2); }
#endif

}

#if defined(STM32F4)
#define USART_PERIPHCLK(n)	0
#else
#define USART_PERIPHCLK(n)	RCC_PERIPHCLK_USART##n
#endif

static uint32_t usart_clock_enable(USART_TypeDef * p)
{
	if (p == USART1) {
		__HAL_RCC_USART1_CLK_ENABLE();
		return USART_PERIPHCLK(1);
	}
	else if (p == USART2) {
		__HAL_RCC_USART2_CLK_ENABLE();
		return USART_PERIPHCLK(2);
	}
#if defined(USART3)
	else if (p == USART3) {
		__HAL_RCC_USART3_CLK_ENABLE();
		return USART_PERIPHCLK(3);
	}
#endif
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
  console.put_atomic(ch);
  if (ch == '\n')
	  console.put_atomic('\r');
  return ch;
}

#endif

#endif
