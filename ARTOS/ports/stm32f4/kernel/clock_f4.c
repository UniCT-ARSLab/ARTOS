/*
 * clock_f4.c
 *
 *  Created on: Dec 28, 2026
 */

#include "clock.h"
#include "artos_config.h"

void Error_Handler(void);

#if defined(STM32F4)

/*
 * 180 MHz with over-drive: F427, F429, F437, F439, F446, F469, F479
 * 168 MHz:                 F405, F407, F415, F417
 *  84 MHz:                 F401
 */
#if defined(STM32F427xx) || defined(STM32F429xx) || defined(STM32F437xx) || defined(STM32F439xx) || \
	defined(STM32F446xx) || defined(STM32F469xx) || defined(STM32F479xx)
#define F4_SYSCLK_MHZ	180
#elif defined(STM32F405xx) || defined(STM32F407xx) || defined(STM32F415xx) || defined(STM32F417xx)
#define F4_SYSCLK_MHZ	168
#elif defined(STM32F401xC) || defined(STM32F401xE)
#define F4_SYSCLK_MHZ	84
#else
#error "SystemClock_Config: MCU not supported"
#endif

#if F4_SYSCLK_MHZ == 84
// the PLL cannot go below 192 MHz: 2 MHz * 168 / 4
#define F4_PLLN				168
#define F4_PLLP				RCC_PLLP_DIV4
#define F4_VOLTAGE_SCALE	PWR_REGULATOR_VOLTAGE_SCALE2	// the highest of F401
#define F4_APB1_DIV			RCC_HCLK_DIV2					// max 42 MHz
#define F4_APB2_DIV			RCC_HCLK_DIV1					// max 84 MHz
#define F4_FLASH_LATENCY	FLASH_LATENCY_2
#else
// 2 MHz * N / 2
#define F4_PLLN				F4_SYSCLK_MHZ
#define F4_PLLP				RCC_PLLP_DIV2
#define F4_VOLTAGE_SCALE	PWR_REGULATOR_VOLTAGE_SCALE1
#define F4_APB1_DIV			RCC_HCLK_DIV4					// max 45 MHz (42 on F40x)
#define F4_APB2_DIV			RCC_HCLK_DIV2					// max 90 MHz (84 on F40x)
#define F4_FLASH_LATENCY	FLASH_LATENCY_5
#endif

static HAL_StatusTypeDef pll_config(uint32_t source)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};

  if (source == RCC_PLLSOURCE_HSE) {
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
#if defined(ARTOS_HSE_BYPASS)
    RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
#else
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
#endif
    RCC_OscInitStruct.PLL.PLLM = HSE_VALUE / 2000000;
  }
  else {
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL.PLLM = HSI_VALUE / 2000000;
  }
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = source;
  RCC_OscInitStruct.PLL.PLLN = F4_PLLN;
  RCC_OscInitStruct.PLL.PLLP = F4_PLLP;
  RCC_OscInitStruct.PLL.PLLQ = 8;
#if defined(RCC_PLLCFGR_PLLR)
  RCC_OscInitStruct.PLL.PLLR = 2;
#endif
  return HAL_RCC_OscConfig(&RCC_OscInitStruct);
}

void SystemClock_Config(void)
{
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(F4_VOLTAGE_SCALE);

  // use the external clock, or the internal one if it is missing
  if (//pll_config(RCC_PLLSOURCE_HSE) != HAL_OK &&
      pll_config(RCC_PLLSOURCE_HSI) != HAL_OK)
  {
    Error_Handler();
  }

#if F4_SYSCLK_MHZ > 168
  if (HAL_PWREx_EnableOverDrive() != HAL_OK)
  {
    Error_Handler();
  }
#endif

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = F4_APB1_DIV;
  RCC_ClkInitStruct.APB2CLKDivider = F4_APB2_DIV;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, F4_FLASH_LATENCY) != HAL_OK)
  {
    Error_Handler();
  }
}

#endif
