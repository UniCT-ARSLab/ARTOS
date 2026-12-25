/*
 * task.h
 *
 *  Created on: Nov 30, 2026
 *      Author: corrado
 */

#ifndef TASK_H_
#define TASK_H_

#include <stddef.h>
#include <stdint.h>
#include "artos_config.h"

namespace ARTOS {

	class Task {
		int stack_size;
	public:
		Task(int _s_size = ARTOS_DEFAULT_STACK_SIZE_WORDS) : stack_size(_s_size) { };
		void add(const char * name = NULL);
		virtual void run() = 0;
	};

	void Banner();
	void Delay(uint32_t ms);
	uint32_t GetTicks();
	void Init();
	void Run();
};

extern "C" uint32_t C_GetTicks();

#endif /* TASK_H_ */
