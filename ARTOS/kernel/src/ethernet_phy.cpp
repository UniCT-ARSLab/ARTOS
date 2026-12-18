/*
 * ethernet_phy.cpp
 *
 *  Created on: Dec 18, 2026
 *      Author: corrado
 */


#include "artos.h"

#ifdef ARTOS_USE_ETHERNET

static int32_t ETH_PHY_ReadReg(
    uint32_t DevAddr,
    uint32_t RegAddr,
    uint32_t *pRegVal)
{
    if (HAL_ETH_ReadPHYRegister(
            &ethernet.get_handle(),
            DevAddr,
            RegAddr,
            pRegVal) != HAL_OK)
    {
        return -1;
    }

    return 0;
}

static int32_t ETH_PHY_WriteReg(
    uint32_t DevAddr,
    uint32_t RegAddr,
    uint32_t RegVal)
{
    if (HAL_ETH_WritePHYRegister(
            &ethernet.get_handle(),
            DevAddr,
            RegAddr,
            RegVal) != HAL_OK)
    {
        return -1;
    }

    return 0;
}

static int32_t ETH_PHY_GetTick(void)
{
    return (int32_t)ARTOS::GetTicks();
}


#if defined(ARTOS_USE_LAN8742)
#include "../lan8742/lan8742.h"

lan8742_Object_t LAN8742;

lan8742_IOCtx_t LAN8742_IOCtx = {
    .Init     = NULL,
    .DeInit   = NULL,
    .WriteReg = ETH_PHY_WriteReg,
    .ReadReg  = ETH_PHY_ReadReg,
    .GetTick  = ETH_PHY_GetTick
};

int ethernet_phy_init()
{
    if (LAN8742_RegisterBusIO(
            &LAN8742,
            &LAN8742_IOCtx) != LAN8742_STATUS_OK)
    {
        return -1;
    }

    if (LAN8742_Init(&LAN8742) != LAN8742_STATUS_OK)
    {
        return -2;
    }

    return 0;
}

int ethernet_phy_autonego()
{
	if (LAN8742_StartAutoNego(&LAN8742)
		   != LAN8742_STATUS_OK)
		   return -3;
	else
		return 0;
}

EthernetLinkState ethernet_check_link(void)
{
    int32_t state = LAN8742_GetLinkState(&LAN8742);

    switch (state)
    {
        case LAN8742_STATUS_LINK_DOWN:
            return EthernetLinkState::DOWN;

        case LAN8742_STATUS_AUTONEGO_NOTDONE:
            return EthernetLinkState::DOWN;

        case LAN8742_STATUS_100MBITS_FULLDUPLEX:
            return EthernetLinkState::UP_100_FULL;

        case LAN8742_STATUS_100MBITS_HALFDUPLEX:
            return EthernetLinkState::UP_100_HALF;

        case LAN8742_STATUS_10MBITS_FULLDUPLEX:
            return EthernetLinkState::UP_10_FULL;

        case LAN8742_STATUS_10MBITS_HALFDUPLEX:
            return EthernetLinkState::UP_100_HALF;

        default:
            return EthernetLinkState::DOWN;
    }
}

#endif

#endif
