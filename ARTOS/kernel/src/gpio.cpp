/*
 * gpio.cpp
 *
 *  Created on: Dec 4, 2026
 *      Author: corrado
 */


#include "gpio.h"
#include "semaphore.h"

GPIO_TypeDef * gpio_table [8]= {
#ifdef GPIOA
		GPIOA,
#else
		0,
#endif
#ifdef GPIOB
		GPIOB,
#else
		0,
#endif
#ifdef GPIOC
		GPIOC,
#else
		0,
#endif
#ifdef GPIOD
		GPIOD,
#else
		0,
#endif
#ifdef GPIOE
		GPIOE,
#else
		0,
#endif
#ifdef GPIOF
		GPIOF,
#else
		0,
#endif
#ifdef GPIOG
		GPIOG,
#else
		0,
#endif
#ifdef GPIOH
		GPIOH,
#else
		0,
#endif
};

static void exti_enable(uint32_t pin);

ARTOS::Mutex gpio_mutex;

void ARTOS::gpio_config(t_gpio_spec gp)
{
	gpio_mutex.acquire();
	GPIO_InitTypeDef GPIO_InitStruct = {0};

	GPIO_TypeDef * gpio = GPIO_GET_PORT(gp);

	if (gpio == GPIOA)
		__HAL_RCC_GPIOA_CLK_ENABLE();
	else if (gpio == GPIOB)
		__HAL_RCC_GPIOB_CLK_ENABLE();
	else if (gpio == GPIOC)
		__HAL_RCC_GPIOC_CLK_ENABLE();
	else if (gpio == GPIOD)
		__HAL_RCC_GPIOD_CLK_ENABLE();
#if defined(STM32H7) || defined(STM32H563xx)
	else if (gpio == GPIOE)
		__HAL_RCC_GPIOE_CLK_ENABLE();
	else if (gpio == GPIOF)
		__HAL_RCC_GPIOF_CLK_ENABLE();
	else if (gpio == GPIOG)
		__HAL_RCC_GPIOG_CLK_ENABLE();
#endif
	else if (gpio == GPIOH)
		__HAL_RCC_GPIOH_CLK_ENABLE();

	uint16_t ty = GPIO_GET_TYPE(gp);
	switch (ty) {
	case GPIO_TYPE_INPUT:
		GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
		break;

	case GPIO_TYPE_IT_FALLING:
		GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
		break;

	case GPIO_TYPE_IT_RISING:
		GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
		break;

	case GPIO_TYPE_OUTPUT:
		if (GPIO_GET_OD(gp))
			GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
		else
			GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
		break;

	case GPIO_TYPE_ALTERNATE:
		if (GPIO_GET_OD(gp))
			GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
		else
			GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
		GPIO_InitStruct.Alternate = GPIO_GET_AF(gp);
		break;

	case GPIO_TYPE_ANALOG:
		GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
		break;

	}

	GPIO_InitStruct.Pin = 1 << GPIO_GET_PIN(gp);
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	HAL_GPIO_Init(gpio, &GPIO_InitStruct);

	if (ty == GPIO_TYPE_IT_FALLING || ty == GPIO_TYPE_IT_RISING)
		exti_enable(GPIO_GET_PIN(gp));

	gpio_mutex.release();
}

void ARTOS::gpio_write(t_gpio_spec gp, int val)
{
    HAL_GPIO_WritePin(GPIO_GET_PORT(gp), 1 << GPIO_GET_PIN(gp),
    				val ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

int ARTOS::gpio_read(t_gpio_spec gp)
{
    return HAL_GPIO_ReadPin(GPIO_GET_PORT(gp), 1 << GPIO_GET_PIN(gp));
}

void ARTOS::gpio_toggle(t_gpio_spec gp)
{
    return HAL_GPIO_TogglePin(GPIO_GET_PORT(gp), 1 << GPIO_GET_PIN(gp));
}


static void exti_enable(uint32_t pin)
{
	switch(pin) {
	case 0: NVIC_EnableIRQ(EXTI0_IRQn);break;
	case 1: NVIC_EnableIRQ(EXTI1_IRQn);break;
	case 2: NVIC_EnableIRQ(EXTI2_IRQn);break;
	case 3: NVIC_EnableIRQ(EXTI3_IRQn);break;
	case 4: NVIC_EnableIRQ(EXTI4_IRQn);break;
#if defined(STM32H5)
	case 5: NVIC_EnableIRQ(EXTI5_IRQn);break;
	case 6: NVIC_EnableIRQ(EXTI6_IRQn);break;
	case 7: NVIC_EnableIRQ(EXTI7_IRQn);break;
	case 8: NVIC_EnableIRQ(EXTI8_IRQn);break;
	case 9: NVIC_EnableIRQ(EXTI9_IRQn);break;
	case 10: NVIC_EnableIRQ(EXTI10_IRQn);break;
	case 11: NVIC_EnableIRQ(EXTI11_IRQn);break;
	case 12: NVIC_EnableIRQ(EXTI12_IRQn);break;
	case 13: NVIC_EnableIRQ(EXTI13_IRQn);break;
	case 14: NVIC_EnableIRQ(EXTI14_IRQn);break;
	case 15: NVIC_EnableIRQ(EXTI15_IRQn);break;
#elif defined(STM32H7) || defined(STM32F4)
	case 5:
	case 6:
	case 7:
	case 8:
	case 9: NVIC_EnableIRQ(EXTI9_5_IRQn);break;
	case 10:
	case 11:
	case 12:
	case 13:
	case 14:
	case 15: NVIC_EnableIRQ(EXTI15_10_IRQn);break;
#endif
	}
}
