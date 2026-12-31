/*
 * semaphore.cpp
 *
 *  Created on: Dec 5, 2026
 *      Author: corrado
 */


#include "semaphore.h"
#include "stm32hal.h"

// called with interrupt disabled
extern "C" void semaphore_pop_task(void * s, int tid)
{
	ARTOS::Semaphore * sem = (ARTOS::Semaphore *)s;
	sem->pop(tid);
}

void ARTOS::Semaphore::pop(int tid)
{
	remove_from_wait_queue(&wait_q, tid);
}

bool ARTOS::Semaphore::down(bool blocking)
{
    uint32_t primask = __get_PRIMASK();
	__disable_irq();
	int tid = current_task;
	if (value == 0) {
		if (!blocking) {
			__set_PRIMASK(primask);
			return false;
		}
		bool add = true;
		if (recursive && check_tid_in_wait_queue(&wait_q, tid))
			add = false;
		if (add) {
			add_to_wait_queue(&wait_q, tid);
			Task_Block_I((void *)this);
		}
		__DSB();
		__set_PRIMASK(primask);
		__ISB();
	}
	else {
		value--;
		__set_PRIMASK(primask);
	}
	return true;
}

bool ARTOS::Semaphore::timed_down(uint32_t timeout)
{
    uint32_t primask = __get_PRIMASK();
	__disable_irq();
	int tid = current_task;
	if (value == 0) {
		add_to_wait_queue(&wait_q, tid);
		Task_Timed_Block_I((void *)this, timeout);
		__DSB();
		__set_PRIMASK(primask);
		__ISB();
		return Task_Wait_State(tid) == WAIT_LOCK_ACQUIRED;
	}
	else {
		value--;
		__set_PRIMASK(primask);
		return true;
	}
}

void ARTOS::Semaphore::up()
{
    uint32_t primask = __get_PRIMASK();
	__disable_irq();
	int tid = pop_from_wait_queue(&wait_q);
	if (tid > 0) {
		Task_WakeUp_I(tid);
	}
	else {
		if (value < max_value)
			value++;
	}
	__set_PRIMASK(primask);
}
