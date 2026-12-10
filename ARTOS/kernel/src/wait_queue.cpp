/*
 * wait_queue.cpp
 *
 *  Created on: Dec 5, 2026
 *      Author: corrado
 */

#include <stdio.h>
#include "artos_config.h"
#include "wait_queue.h"
#include "scheduler.h"
#include "stm32hal.h"

t_wait_queue wait_queue_pool[ARTOS_WAIT_QUEUE_POOL_SIZE];
t_wait_queue *free_wait_queues;
t_wait_queue *wait_queues;

void init_wait_queues()
{
	for (int i = 0; i < ARTOS_WAIT_QUEUE_POOL_SIZE; i++) {
		wait_queue_pool[i].tid = -1;
		if (i == (ARTOS_WAIT_QUEUE_POOL_SIZE - 1))
			wait_queue_pool[i].next = NULL;
		else
			wait_queue_pool[i].next = &wait_queue_pool[i+1];
	}
	free_wait_queues = &wait_queue_pool[0];
	wait_queues = NULL;
}

// CALL WITH INTERRUPT DISABLED!!
t_wait_queue * new_wait_queue()
{
	t_wait_queue * p = free_wait_queues;
	if (p == NULL) {
		printf("Wait queue pool exhausted\n");
		halt();
	}
	free_wait_queues = free_wait_queues->next;
	//p->next = wait_queues;
	//wait_queues = p;
	return p;
}

// CALL WITH INTERRUPT DISABLED!!
void release_wait_q(t_wait_queue * q)
{
	q->tid = -1;
	q->next = free_wait_queues;
	free_wait_queues = q;
}

