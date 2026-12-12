/*
 * wait_queue.h
 *
 *  Created on: Dec 5, 2026
 *      Author: corrado
 */

#ifndef KERNEL_INC_WAIT_QUEUE_H_
#define KERNEL_INC_WAIT_QUEUE_H_

typedef struct wait_queue_element {
	int tid;
	struct wait_queue_element * next;
} t_wait_queue_element;

typedef struct {
	t_wait_queue_element * head;
	t_wait_queue_element * tail;
} t_wait_queue;

void init_wait_queue_pool();
void add_to_wait_queue(t_wait_queue * q, int tid);
int pop_from_wait_queue(t_wait_queue * q);
void remove_from_wait_queue(t_wait_queue * q, int tid);
bool check_tid_in_wait_queue(t_wait_queue * q, int tid);
void release_to_pool(t_wait_queue_element * q);

#endif /* KERNEL_INC_WAIT_QUEUE_H_ */
