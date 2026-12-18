/*
 * ethernet_phy.h
 *
 *  Created on: Dec 18, 2026
 *      Author: corrado
 */

#ifndef KERNEL_INC_ETHERNET_PHY_H_
#define KERNEL_INC_ETHERNET_PHY_H_

#include "artos_config.h"

#if defined(ARTOS_USE_ETHERNET)

enum class EthernetLinkState
{
    DOWN,
    UP_10_HALF,
    UP_10_FULL,
    UP_100_HALF,
    UP_100_FULL
};

int ethernet_phy_init();
int ethernet_phy_autonego();
EthernetLinkState ethernet_check_link();

#endif

#endif /* KERNEL_INC_ETHERNET_PHY_H_ */
