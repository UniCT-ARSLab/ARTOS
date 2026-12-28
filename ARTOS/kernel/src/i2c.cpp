/*
 * i2c.cpp
 *
 *  Created on: Dec 14, 2026
 *      Author: corrado
 */

#include "artos_config.h"
#ifdef ARTOS_USE_I2C

#include <stdint.h>
#include "i2c.h"
#include "gpio.h"
#include "atomic.h"

#if !defined(STM32F4)
static uint32_t I2C_ComputeTiming(uint32_t i2cclk_hz, uint32_t scl_freq_hz)
{
    uint32_t t_i2cclk_ns = 1000000000U / i2cclk_hz;
    uint32_t t_scl_ns    = 1000000000U / scl_freq_hz;

    // Standard Mode <= 100 kHz, Fast Mode <= 400 kHz)
    uint32_t t_low_min, t_high_min, t_su_dat, t_rise, t_fall;
    if (scl_freq_hz <= 100000U) {
        t_low_min  = 4700;
        t_high_min = 4000;
        t_su_dat   = 250;
        t_rise     = 300; // Stima tipica con pull-up 4.7k
        t_fall     = 100;
    } else {
        t_low_min  = 1300;
        t_high_min = 600;
        t_su_dat   = 100;
        t_rise     = 150;
        t_fall     = 50;
    }

    // Estimated delay (analog filter ~50ns + 3 clock cycles + edges)
    uint32_t t_sync = 50U + (3U * t_i2cclk_ns) + t_rise + t_fall;
    uint32_t t_clk_target = (t_scl_ns > t_sync) ? (t_scl_ns - t_sync) : (t_scl_ns / 2U);

    // Minimuim valid prescaler (0..15) such that SCLL and SCLH are in 8 bit (<= 255)
    uint32_t presc = 0;
    uint32_t t_presc_ns = 0;
    uint32_t total_ticks = 0;

    for (presc = 0; presc < 16U; presc++) {
        t_presc_ns = (presc + 1U) * t_i2cclk_ns;
        total_ticks = t_clk_target / t_presc_ns;
        if (total_ticks <= 512U && total_ticks >= 4U) {
            break;
        }
    }
    if (presc == 16U) presc = 15U;

    // SCLDEL and SDADEL
    uint32_t scldel = ((t_rise + t_su_dat) / t_presc_ns);
    if (scldel > 15U) scldel = 15U;

    uint32_t sdadel = (t_fall / t_presc_ns);
    if (sdadel > 15U) sdadel = 15U;

    // Partition between SCLL and SCLH on the basis of I2C requirementsC
    uint32_t scll = total_ticks / 2U;
    uint32_t sclh = total_ticks - scll;

    if ((scll * t_presc_ns) < t_low_min) {
        scll = (t_low_min / t_presc_ns) + 1U;
        sclh = (total_ticks > scll) ? (total_ticks - scll) : 1U;
    }
    if ((sclh * t_presc_ns) < t_high_min) {
        sclh = (t_high_min / t_presc_ns) + 1U;
    }

    if (scll > 0U) scll -= 1U;
    if (sclh > 0U) sclh -= 1U;
    if (scll > 255U) scll = 255U;
    if (sclh > 255U) sclh = 255U;

    return ((presc  & 0x0FU) << 28) |
           ((scldel & 0x0FU) << 20) |
           ((sdadel & 0x0FU) << 16) |
           ((sclh   & 0xFFU) << 8)  |
           ((scll   & 0xFFU) << 0);
}
#endif

#if defined(STM32H7)
static void i2c_clock_enable(I2C_TypeDef * p, uint32_t & peripheral_clock, uint32_t & clock_source)
{
	if (p == I2C1) {
		__HAL_RCC_I2C1_CLK_ENABLE();
		peripheral_clock = RCC_PERIPHCLK_I2C123;
		clock_source = RCC_I2C123CLKSOURCE_D2PCLK1;
	}
}
#elif defined(STM32H5)
static void i2c_clock_enable(I2C_TypeDef * p, uint32_t & peripheral_clock, uint32_t & clock_source)
{
	if (p == I2C1) {
		__HAL_RCC_I2C1_CLK_ENABLE();
		peripheral_clock = RCC_PERIPHCLK_I2C1;
		clock_source = RCC_I2C1CLKSOURCE_PCLK1;
	}
}
#elif defined(STM32F4)
static void i2c_clock_enable(I2C_TypeDef * p, uint32_t & peripheral_clock, uint32_t & clock_source)
{
	if (p == I2C1) {
		__HAL_RCC_I2C1_CLK_ENABLE();
		peripheral_clock = 0;
		clock_source = 0;
	}
}
#endif

ARTOS::I2C::~I2C()
{
	if (i2c_port.Instance != NULL) {
		HAL_I2C_DeInit(&i2c_port);
		opened = false;
	}
}

void ARTOS::I2C::open()
{
	if (opened)
		return;
	PERIPH_ATOMIC_ENTER();
#if defined(STM32F4)

	ARTOS::gpio_config(scl_pin);
	ARTOS::gpio_config(sda_pin);

	uint32_t periph_clock, clock_source;
	i2c_clock_enable(peripheral, periph_clock, clock_source);

	i2c_port.Instance = peripheral;
	i2c_port.Init.ClockSpeed = speed;		// max 400 kHz
	i2c_port.Init.DutyCycle = I2C_DUTYCYCLE_2;
	i2c_port.Init.OwnAddress1 = 0;
	i2c_port.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
	i2c_port.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
	i2c_port.Init.OwnAddress2 = 0;
	i2c_port.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
	i2c_port.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;

	assert(HAL_I2C_Init(&i2c_port) == HAL_OK);

#else

	ARTOS::gpio_config(scl_pin);
	ARTOS::gpio_config(sda_pin);

	uint32_t periph_clock, clock_source;
	i2c_clock_enable(peripheral, periph_clock, clock_source);

	RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

	PeriphClkInitStruct.PeriphClockSelection = periph_clock;
#if defined(STM32H7)
	PeriphClkInitStruct.I2c123ClockSelection = clock_source;
#elif defined(STM32H5)
	PeriphClkInitStruct.I2c1ClockSelection = clock_source;
#endif
	assert(HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) == HAL_OK);

#if defined(STM32H7)
	// HAL_RCCEx_GetPeriphCLKFreq() does not support I2C on H7:
	// the clock source is D2PCLK1 (see i2c_clock_enable)
	uint32_t i2c_clk = HAL_RCC_GetPCLK1Freq();
#elif defined(STM32H5)
	uint32_t i2c_clk = HAL_RCCEx_GetPeriphCLKFreq(periph_clock);
#endif

	i2c_port.Instance = peripheral;
	i2c_port.Init.Timing = I2C_ComputeTiming(i2c_clk, speed);
	i2c_port.Init.OwnAddress1 = 0;
	i2c_port.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
	i2c_port.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
	i2c_port.Init.OwnAddress2 = 0;
	i2c_port.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
	i2c_port.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
	i2c_port.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;

	assert(HAL_I2C_Init(&i2c_port) == HAL_OK);

	// Analog filter
	assert(HAL_I2CEx_ConfigAnalogFilter(&i2c_port, I2C_ANALOGFILTER_ENABLE) == HAL_OK);
#endif
	opened = true;
	PERIPH_ATOMIC_LEAVE();
}

HAL_StatusTypeDef ARTOS::I2C::write_registers(uint16_t DevAddress, uint16_t MemAddress,
                            			uint8_t *pData, uint16_t Size, uint32_t Timeout)
{
	PERIPH_ATOMIC_ENTER();
	HAL_StatusTypeDef ret = HAL_I2C_Mem_Write(&i2c_port, DevAddress, MemAddress, 1, pData, Size, Timeout);
	PERIPH_ATOMIC_LEAVE();
	return ret;
}

HAL_StatusTypeDef ARTOS::I2C::read_registers(uint16_t DevAddress, uint16_t MemAddress,
                            			uint8_t *pData, uint16_t Size, uint32_t Timeout)
{
	PERIPH_ATOMIC_ENTER();
	HAL_StatusTypeDef ret = HAL_I2C_Mem_Read(&i2c_port, DevAddress, MemAddress, 1, pData, Size, Timeout);
	PERIPH_ATOMIC_LEAVE();
	return ret;
}

#ifdef ARTOS_USE_I2C1
ARTOS::I2C i2c1(I2C1, ARTOS_I2C1_SPEED, ARTOS_I2C1_SCL, ARTOS_I2C1_SDA);
#endif

#endif

