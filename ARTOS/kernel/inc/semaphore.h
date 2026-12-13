/*
 * semaphore.h
 *
 *  Created on: Dec 5, 2026
 *      Author: corrado
 */

#ifndef KERNEL_INC_SEMAPHORE_H_
#define KERNEL_INC_SEMAPHORE_H_

#include <stdint.h>
#include <stdbool.h>
#include <limits.h>
#include "scheduler.h"
#include "wait_queue.h"

namespace ARTOS {

	class Semaphore {
		int value;
		int max_value;
		bool recursive;
		t_wait_queue wait_q;
	public:
		Semaphore(int val = 0, int max_val = INT_MAX)
			: value(val), max_value(max_val), recursive(false)
		{ wait_q.head = NULL; wait_q.tail = NULL; };
		virtual ~Semaphore() {};
		void set_recursive(bool rec) { recursive = rec; };
		virtual bool down(bool blocking = true);
		virtual bool timed_down(uint32_t timeout);
		virtual void up();
		virtual void set_value(int val) { value = val; };
		virtual void pop(int tid);
	};

	class Mutex : public Semaphore {
	public:
		Mutex() : Semaphore(1, 1) {};
		virtual ~Mutex() {};
		virtual bool acquire(bool blocking = true) { return down(blocking); };
		virtual bool timed_acquire(uint32_t timeout) { return timed_down(timeout); };
		virtual void release() { up(); };
	};

};

#endif /* KERNEL_INC_SEMAPHORE_H_ */
