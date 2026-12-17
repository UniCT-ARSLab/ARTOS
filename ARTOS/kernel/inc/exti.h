/*
 * exti.h
 *
 *  Created on: Dec 16, 2026
 *      Author: corrado
 */

#ifndef KERNEL_INC_EXTI_H_
#define KERNEL_INC_EXTI_H_

#include "stm32hal.h"

#define EVT_EXTI(n)		(1 << n)

#define EVT_EXTI0		EVT_EXTI(0)
#define EVT_EXTI1		EVT_EXTI(1)
#define EVT_EXTI2		EVT_EXTI(2)
#define EVT_EXTI3		EVT_EXTI(3)
#define EVT_EXTI4		EVT_EXTI(4)
#define EVT_EXTI5		EVT_EXTI(5)
#define EVT_EXTI6		EVT_EXTI(6)
#define EVT_EXTI7		EVT_EXTI(7)
#define EVT_EXTI8		EVT_EXTI(8)
#define EVT_EXTI9		EVT_EXTI(9)
#define EVT_EXTI10		EVT_EXTI(10)
#define EVT_EXTI11		EVT_EXTI(11)
#define EVT_EXTI12		EVT_EXTI(12)
#define EVT_EXTI13		EVT_EXTI(13)
#define EVT_EXTI14		EVT_EXTI(14)
#define EVT_EXTI15		EVT_EXTI(15)

typedef uint32_t	t_exti_mask;

namespace ARTOS {
	t_exti_mask exti_wait(t_exti_mask mask);
};

#endif /* KERNEL_INC_EXTI_H_ */
