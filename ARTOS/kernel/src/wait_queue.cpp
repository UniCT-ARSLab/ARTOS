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

t_wait_queue_element wait_queue_pool[ARTOS_WAIT_QUEUE_POOL_SIZE];
t_wait_queue_element *free_wait_pool;

void init_wait_queue_pool()
{
	for (int i = 0; i < ARTOS_WAIT_QUEUE_POOL_SIZE; i++) {
		wait_queue_pool[i].tid = -1;
		if (i == (ARTOS_WAIT_QUEUE_POOL_SIZE - 1))
			wait_queue_pool[i].next = NULL;
		else
			wait_queue_pool[i].next = &wait_queue_pool[i+1];
	}
	free_wait_pool = &wait_queue_pool[0];
}


// CALL WITH INTERRUPT DISABLED!!
void add_to_wait_queue(t_wait_queue * q, int tid)
{
	t_wait_queue_element * q_el = free_wait_pool;
	if (q_el == NULL) {
		printf("Wait queue pool exhausted\n");
		halt();
	}
	free_wait_pool = free_wait_pool->next;
	q_el->tid = current_task;
	q_el->next = NULL;
	// FIFO insertion
	if (q->head == NULL) {
		q->head = q_el;
		q->tail = q_el;
	}
	else {
		q->tail->next = q_el;
		q->tail = q_el;
	}
}


// CALL WITH INTERRUPT DISABLED!!
void remove_from_wait_queue(t_wait_queue * q, int tid)
{
	t_wait_queue_element *q_el = q->head;
	t_wait_queue_element *prev_q_el = NULL;
	while (q_el != NULL) {
		if (q_el->tid == tid) {
			if (prev_q_el == NULL) {
				q->head = q_el->next;
			}
			else {
				prev_q_el->next = q_el->next;
			}
			if (q->head == NULL) {
				q->tail = NULL;
			}
			else {
				if (q->tail == q_el) {
					q->tail = prev_q_el;
				}
			}
			release_to_pool(q_el);
			break;
		}
		prev_q_el = q_el;
		q_el = q_el->next;
	}
}


// CALL WITH INTERRUPT DISABLED!!
bool check_tid_in_wait_queue(t_wait_queue * q, int tid)
{
	t_wait_queue_element *q_el = q->head;
	while (q_el != NULL) {
		if (q_el->tid == tid)
			return true;
		q_el = q_el->next;
	}
	return false;
}


// CALL WITH INTERRUPT DISABLED!!
int pop_from_wait_queue(t_wait_queue * q)
{
	int tid = -1;
	t_wait_queue_element *q_el = q->head;
	if (q_el != NULL) {
		t_wait_queue_element *p = q_el;
		tid = q_el->tid;
		q_el = q_el->next;
		q->head = q_el;
		if (q->head == NULL) {
			q->tail = NULL;
		}
		release_to_pool(p);
	}
	return tid;
}


// CALL WITH INTERRUPT DISABLED!!
void release_to_pool(t_wait_queue_element * q)
{
	q->tid = -1;
	q->next = free_wait_pool;
	free_wait_pool = q;
}

