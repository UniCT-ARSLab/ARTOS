/*
 * alloc.cpp
 *
 *  Created on: Dec 5, 2026
 *      Author: corrado
 */

#include <stdlib.h>
#include <new>
#include <malloc.h>
#include "alloc.h"
#include "stm32hal.h"
#include "semaphore.h"

ARTOS::Mutex malloc_mutex;

extern "C" void __malloc_lock(struct _reent *r)
{
    (void)r;
    if (artos_running)
    	malloc_mutex.acquire();
}

extern "C" void __malloc_unlock(struct _reent *r) {
    (void)r;
    if (artos_running)
    	malloc_mutex.release();
}

__attribute__((weak)) void * artos_allocate(int size)
{
	return malloc(size);
}


__attribute__((weak)) void artos_free(void * p)
{
	free(p);
}


void* operator new(std::size_t size)
{
//	__disable_irq();
    void * p = artos_allocate(size);
//   __enable_irq();
    return p;
}


void operator delete(void* ptr) noexcept
{
//	__disable_irq();
	artos_free(ptr);
//    __enable_irq();
}
