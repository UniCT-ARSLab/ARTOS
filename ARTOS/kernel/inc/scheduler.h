#ifndef SCHEDULER_H
#define SCHEDULER_H

#ifdef __cplusplus
 extern "C" {
#endif

#include <stdint.h>
#include <reent.h>
#include "stm32hal.h"

typedef enum {
    TASK_INACTIVE = 0,
    TASK_READY,
	TASK_WAIT_TIME,
    TASK_BLOCKED
} TaskState_t;

typedef struct {
    uint32_t *sp;
    struct _reent reent;
    void (*task_func)(void *);
    void * waiter;
    TaskState_t state;
    uint32_t delay_ticks; // Contatore millisecondi residui
} TCB_t;

void halt();

void Scheduler_Init(void);
void Scheduler_AddTask(void (*func)(void *), int stack_size, void * p);
void Scheduler_Start(void);
void Task_Delay(uint32_t ms);

uint32_t Task_Get_Delay_Ticks(int tid);
void Task_Block_I(void * waiter);
void Task_Timed_Block_I(void * waiter, uint32_t ms);
void Task_WakeUp_I(int tid);
void Task_Yield_I(int tid);
uint32_t Scheduler_GetTick(void);

extern volatile uint8_t current_task;

#ifdef __cplusplus
}
#endif

#endif // SCHEDULER_H
