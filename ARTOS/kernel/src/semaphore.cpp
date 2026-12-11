/*
 * semaphore.cpp
 *
 *  Created on: Dec 5, 2026
 *      Author: corrado
 */


#include "semaphore.h"
#include "stm32hal.h"


bool ARTOS::Semaphore::down(bool blocking)
{
    uint32_t primask = __get_PRIMASK();
	__disable_irq();
	if (value == 0) {
		if (!blocking) {
			__set_PRIMASK(primask);
			return false;
		}
		add_to_wait_queue(&wait_q, current_task);
		Task_Block_I((void *)this);
		__set_PRIMASK(primask);
	}
	else {
		value--;
		__set_PRIMASK(primask);
	}
	return true;
}

bool ARTOS::Semaphore::timed_down(uint32_t timeout)
{
#if 0
	__disable_irq();
	if (value == 0) {
		t_wait_queue * q;
		q = new_wait_queue();
		q->tid = current_task;
		q->next = NULL;
		// FIFO insertion
		if (wait_q_head == NULL) {
			wait_q_head = q;
			wait_q_tail = q;
		}
		else {
			wait_q_tail->next = q;
			wait_q_tail = q;
		}
		Task_Timed_Block_I(timeout);
		if (Task_Get_Delay_Ticks(current_task) == 0) {
			// search tid in the queue and remove it
			t_wait_queue *q = wait_q_head;
			t_wait_queue *prev_q = NULL;
			while (q != NULL) {
				if (q->tid == current_task) {
					if (prev_q == NULL) {
						wait_q_head = q->next;
						release_wait_q(q);
					}
					else {
						prev_q = q->next;
					}
					if (wait_q_head == NULL) {
						wait_q_tail = NULL;
					}
					release_wait_q(q);
					break;
				}
				prev_q = q;
				q = q->next;
			}
			__enable_irq();
			return false;
		}
	}
	else {
		value--;
	}
	__enable_irq();
#endif
	return true;
}

void ARTOS::Semaphore::up()
{
    uint32_t primask = __get_PRIMASK();
	__disable_irq();
	int tid = pop_from_wait_queue(&wait_q);
	if (tid > 0) {
		Task_WakeUp_I(tid);
		//Task_Yield_I(tid);
	}
	else {
		if (value < max_value)
			value++;
	}
	__set_PRIMASK(primask);
}
