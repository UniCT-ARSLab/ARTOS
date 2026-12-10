/*
 * wait_queue.h
 *
 *  Created on: Dec 5, 2026
 *      Author: corrado
 */

#ifndef KERNEL_INC_WAIT_QUEUE_H_
#define KERNEL_INC_WAIT_QUEUE_H_

typedef struct wait_queue {
	int tid;
	struct wait_queue * next;
} t_wait_queue;

void init_wait_queues();
t_wait_queue * new_wait_queue();
void release_wait_q(t_wait_queue * q);

#endif /* KERNEL_INC_WAIT_QUEUE_H_ */
