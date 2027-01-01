/*
 * ethernet_dma.cpp
 *
 *  Created on: Dec 18, 2026
 *      Author: corrado
 */

#include "artos_config.h"

#if defined(ARTOS_USE_ETHERNET)
#include "ethernet_dma.h"

#if defined(STM32H7)
#include "stm32h7xx_hal.h"

void ethernet_mpu_config()
{
    MPU_Region_InitTypeDef MPU_InitStruct = {0};

    /* the buffers are in SRAM1 (domain D2), whose clock is off after the reset */
    __HAL_RCC_D2SRAM1_CLK_ENABLE();

    /* Disable MPU before configuration */
    HAL_MPU_Disable();
    MPU_InitStruct.Enable = MPU_REGION_ENABLE;
    /* Dedicated Ethernet DMA region */
    MPU_InitStruct.BaseAddress = 0x30000000;
    MPU_InitStruct.Size = MPU_REGION_SIZE_32KB;
    MPU_InitStruct.AccessPermission = MPU_REGION_FULL_ACCESS;
    MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;
    MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
    MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
    MPU_InitStruct.Number = MPU_REGION_NUMBER0;
    MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL1;
    MPU_InitStruct.SubRegionDisable = 0x00;
    MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
    HAL_MPU_ConfigRegion(&MPU_InitStruct);

    /* Enable MPU with default memory map for privileged access */
    HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);
}
#endif
#endif
