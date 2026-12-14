/*
 * atomic.h
 *
 *  Created on: Dec 14, 2026
 *      Author: corrado
 */

#ifndef KERNEL_INC_ATOMIC_H_
#define KERNEL_INC_ATOMIC_H_

#define PERIPH_ATOMIC_ENTER() if (artos_running) m.acquire();
#define PERIPH_ATOMIC_LEAVE() if (artos_running) m.release();

#endif /* KERNEL_INC_ATOMIC_H_ */
