/*
 * alloc.h
 *
 *  Created on: Dec 7, 2026
 *      Author: corrado
 */

#ifndef KERNEL_INC_ALLOC_H_
#define KERNEL_INC_ALLOC_H_

#ifdef __cplusplus
extern "C" {
#endif

void * artos_allocate(int size);
void artos_free(void * p);

#ifdef __cplusplus
};
#endif

#endif /* KERNEL_INC_ALLOC_H_ */
