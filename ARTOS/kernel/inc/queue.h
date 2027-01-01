/*
 * queue.h
 *
 *  Created on: Dec 9, 2026
 *      Author: corrado
 */

#ifndef KERNEL_INC_QUEUE_H_
#define KERNEL_INC_QUEUE_H_

#include "alloc.h"
#include "semaphore.h"

namespace ARTOS {
	typedef struct QueueElement {
		void * data;
		struct QueueElement * next;
	} t_queue_element;

	class MessageQueue {
		int size, element_size;
		t_queue_element * pool;
		t_queue_element * head;
		t_queue_element * tail;
		Semaphore full,empty;
		bool _put(void * msg);
		bool _get(void * msg);
	public:
		MessageQueue(int sz, int _el_size);
		virtual ~MessageQueue();
		// put() can also be called by an ISR: in this case it never waits, and it
		// returns false if the queue is full
		virtual bool put(void * msg, bool blocking = true);
		virtual bool timed_put(void * msg, uint32_t timeout);
		virtual bool get(void * msg, bool blocking = true);
		virtual bool timed_get(void * msg, uint32_t timeout);
	};
};

#endif /* KERNEL_INC_QUEUE_H_ */
