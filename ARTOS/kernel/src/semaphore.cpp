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
		Task_Block_I();
	    __enable_irq();
	}
	else {
		value--;
		__enable_irq();
	}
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
