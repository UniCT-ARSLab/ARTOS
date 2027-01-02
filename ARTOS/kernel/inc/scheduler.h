#ifndef SCHEDULER_H
#define SCHEDULER_H

#ifdef __cplusplus
 extern "C" {
#endif

#include <stdint.h>
#include <reent.h>
#include "stm32hal.h"

typedef enum {
	WAIT_NOP = 0,
	WAIT_LOCK_PENDING,
	WAIT_LOCK_ACQUIRED,
	WAIT_EVENT_PENDING
} WaitState_t;

typedef enum {
    TASK_INACTIVE = 0,
	TASK_RESERVED,
    TASK_READY,
	TASK_WAIT_TIME,
    TASK_BLOCKED,
	TASK_TERMINATED
} TaskState_t;

typedef struct {
    uint32_t *sp;
    struct _reent reent;
    void (*task_func)(void *);
    void * waiter;
    TaskState_t state;
    WaitState_t wait_state;
    uint32_t event_mask;
    uint32_t delay_ticks; // residual milliseconds counter
    uint8_t priority;       // lower value = higher priority
    uint64_t last_run;      // used by the round-robin
    const char * name;
    uint32_t * stack;       // lowest address of the stack
    uint32_t stack_size;    // in words
} TCB_t;

typedef struct {
    const char * name;
    TaskState_t state;
    WaitState_t wait_state;
    uint8_t priority;
    uint32_t delay_ticks;
    uint32_t stack_size;    // in words
    uint32_t stack_free;    // words never used so far
} TaskInfo_t;

// lower value = higher priority
#define ARTOS_PRIORITY_HIGHEST	0
#define ARTOS_PRIORITY_DEFAULT	128
#define ARTOS_PRIORITY_LOWEST	255

void halt();

void Scheduler_Init(void);
// return the task id, or -1 on error
int Scheduler_AddTask(void (*func)(void *), int stack_size, void * p, uint8_t pri, const char * name);
void Scheduler_SetTaskName(int tid, const char * name);
int Scheduler_GetTaskInfo(int tid, TaskInfo_t * info);
void Scheduler_Start(void);
void Task_Delay(uint32_t ms);
void Task_Exit(void);

uint32_t Task_Get_Delay_Ticks(int tid);
void Task_Block_I(void * waiter);
void Task_Event_Block_I(uint32_t mask);
void Task_Timed_Block_I(void * waiter, uint32_t ms);
void Task_WakeUp_I(int tid);
void Task_Event_WakeUp_I(uint32_t bits);
void Task_Yield_I(void);
uint32_t Scheduler_GetTick(void);
int Task_Wait_State(int tid);

extern volatile uint8_t current_task;
extern volatile uint8_t artos_running;

#ifdef __cplusplus
}
#endif

#endif // SCHEDULER_H
