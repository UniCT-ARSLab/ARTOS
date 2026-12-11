/*
 * semaphore.cpp
 *
 *  Created on: Dec 5, 2026
 *      Author: corrado
 */


#include "semaphore.h"


bool ARTOS::Semaphore::down(bool blocking)
{
	__disable_irq();
	if (value == 0) {
		if (!blocking) {
			__enable_irq();
			return false;
		}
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
		Task_Block_I((void *)this);
	    __enable_irq();
	}
	else {
		value--;
		__enable_irq();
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
	__disable_irq();
	if (wait_q_head != NULL)	{
		// FIFO removal
		int tid = wait_q_head->tid;
		t_wait_queue *q = wait_q_head;
		wait_q_head = q->next;
		if (wait_q_head == NULL)
			wait_q_tail = NULL;
		release_wait_q(q);
		Task_WakeUp_I(tid);
		//Task_Yield_I(tid);
	}
	else {
		if (value < max_value)
			value++;
	}
	__enable_irq();
}
