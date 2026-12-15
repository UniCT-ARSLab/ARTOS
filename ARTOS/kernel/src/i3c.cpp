/*
 * i3c.cpp
 *
 *  Created on: Dec 15, 2026
 *      Author: corrado
 */
#include <stdint.h>
#include "i3c.h"
#include "gpio.h"
#include "atomic.h"

void ARTOS::I3C::open()
{
	I3C_FifoConfTypeDef sFifoConfig = {0};
	I3C_CtrlConfTypeDef sCtrlConfig = {0};

	i3c_port.Instance = peripheral;
	i3c_port.Mode = HAL_I3C_MODE_CONTROLLER;
	i3c_port.Init.CtrlBusCharacteristic.SDAHoldTime = HAL_I3C_SDA_HOLD_TIME_1_5;
	i3c_port.Init.CtrlBusCharacteristic.WaitTime = HAL_I3C_OWN_ACTIVITY_STATE_0;
	i3c_port.Init.CtrlBusCharacteristic.SCLPPLowDuration = 0xbd;
	i3c_port.Init.CtrlBusCharacteristic.SCLI3CHighDuration = 0x09;
	i3c_port.Init.CtrlBusCharacteristic.SCLODLowDuration = 0x7c;
	i3c_port.Init.CtrlBusCharacteristic.SCLI2CHighDuration = 0x7c;
	i3c_port.Init.CtrlBusCharacteristic.BusFreeDuration = 0x6a;
	i3c_port.Init.CtrlBusCharacteristic.BusIdleDuration = 0xf8;
	assert (HAL_I3C_Init(&i3c_port) == HAL_OK);

	/** Configure FIFO
	*/
	sFifoConfig.RxFifoThreshold = HAL_I3C_RXFIFO_THRESHOLD_1_4;
	sFifoConfig.TxFifoThreshold = HAL_I3C_TXFIFO_THRESHOLD_1_4;
	sFifoConfig.ControlFifo = HAL_I3C_CONTROLFIFO_DISABLE;
	sFifoConfig.StatusFifo = HAL_I3C_STATUSFIFO_DISABLE;
	assert (HAL_I3C_SetConfigFifo(&i3c_port, &sFifoConfig) == HAL_OK);

	/** Configure controller
	*/
	sCtrlConfig.DynamicAddr = 0;
	sCtrlConfig.StallTime = 0x00;
	sCtrlConfig.HotJoinAllowed = DISABLE;
	sCtrlConfig.ACKStallState = DISABLE;
	sCtrlConfig.CCCStallState = DISABLE;
	sCtrlConfig.TxStallState = DISABLE;
	sCtrlConfig.RxStallState = DISABLE;
	sCtrlConfig.HighKeeperSDA = DISABLE;
	assert (HAL_I3C_Ctrl_Config(&i3c_port, &sCtrlConfig) == HAL_OK);

	ARTOS::gpio_config(scl_pin);
	ARTOS::gpio_config(sda_pin);

}

ARTOS::I3C::~I3C()
{
	if (i3c_port.Instance != NULL)
		HAL_I3C_DeInit(&i3c_port);
}


HAL_StatusTypeDef ARTOS::I3C::read(I3C_PrivateTypeDef *aPrivateDescriptor, I3C_XferTypeDef *aContextBuffers)
{
	HAL_StatusTypeDef ret;

    ret = HAL_I3C_AddDescToFrame(&i3c_port, NULL, &aPrivateDescriptor[0], &aContextBuffers[0],
                               aContextBuffers[0].CtrlBuf.Size, I3C_PRIVATE_WITHOUT_ARB_RESTART);
    if (ret != HAL_OK) return ret;

	ret = HAL_I3C_Ctrl_Transmit(&i3c_port, &aContextBuffers[0], 100);
	if (ret != HAL_OK) return ret;

	while ((HAL_I3C_GetState(&i3c_port) != HAL_I3C_STATE_READY) &&
		   (HAL_I3C_GetState(&i3c_port) != HAL_I3C_STATE_LISTEN)) {}

    ret = HAL_I3C_AddDescToFrame(&i3c_port, NULL, &aPrivateDescriptor[1], &aContextBuffers[1],
                                aContextBuffers[1].CtrlBuf.Size, I3C_PRIVATE_WITHOUT_ARB_STOP);
    if (ret != HAL_OK) return ret;

    ret = HAL_I3C_Ctrl_Receive(&i3c_port, &aContextBuffers[1], 100);

    return ret;
}

HAL_StatusTypeDef ARTOS::I3C::write(I3C_PrivateTypeDef *aPrivateDescriptor, I3C_XferTypeDef *aContextBuffers)
{
    HAL_StatusTypeDef ret;
    ret = HAL_I3C_AddDescToFrame(&i3c_port, NULL, &aPrivateDescriptor[0], &aContextBuffers[0],
                                   aContextBuffers[0].CtrlBuf.Size, I3C_PRIVATE_WITHOUT_ARB_STOP);
    if (ret != HAL_OK) return ret;

    ret = HAL_I3C_Ctrl_Transmit(&i3c_port, &aContextBuffers[0], 100);
    return ret;
}


#ifdef ARTOS_USE_I3C1
ARTOS::I3C i3c1(I3C1, ARTOS_I3C1_SPEED, ARTOS_I3C1_SCL, ARTOS_I3C1_SDA);
#endif

