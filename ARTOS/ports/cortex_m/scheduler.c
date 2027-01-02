
//#if defined(STM32H7) || defined(STM32H5)

#include "artos_config.h"
#include <string.h>
#include "scheduler.h"
#include "alloc.h"

// value used to fill a new stack, in order to measure its usage
#define STACK_FILL_PATTERN		0xDEADBEEF

static TCB_t tcbs[ARTOS_MAX_TASKS];
//static uint8_t task_count = 0;
volatile uint8_t current_task = 0;
volatile uint8_t artos_running = 0;

TCB_t * volatile current_tcb_ptr = 0;

// Ask for a context switch: the next task is selected by PendSV_Handler.
// SysTick and the drivers are active before Scheduler_Start(), when there
// is no task to switch to
static inline void Request_Switch(void)
{
    if (artos_running)
        SCB->ICSR = SCB_ICSR_PENDSVSET_Msk;
}


void semaphore_pop_task(void * s, int tid);

static void Idle_Task(void * p)
{
    while (1) {
        __WFI(); // Wait For Interrupt
    }
}

void Scheduler_Init(void)
{
	for (int i = 0; i < ARTOS_MAX_TASKS;i++)
		tcbs[i].state = TASK_INACTIVE;

    // Abilita FPU (CP10 e CP11)
    SCB->CPACR |= ((3UL << 10*2) | (3UL << 11*2));
    __DSB();
    __ISB();

    // Attiva Automatic State Preservation e Lazy Stacking FPU
    FPU->FPCCR |= (FPU_FPCCR_ASPEN_Msk | FPU_FPCCR_LSPEN_Msk);

    NVIC_SetPriority(PendSV_IRQn, ARTOS_PENDSV_IRQ_PRIORITY);
    NVIC_SetPriority(SysTick_IRQn, ARTOS_SYSTICK_IRQ_PRIORITY);

    // L'indice 0 e' riservato all'Idle Task
    Scheduler_AddTask(Idle_Task, ARTOS_DEFAULT_STACK_SIZE_WORDS, (void *)0, ARTOS_PRIORITY_LOWEST, "idle");
}

// Free what a terminated task has left. It cannot be done by the task itself,
// because it is still using its own stack. Interrupts must be enabled, since
// artos_free() uses a mutex
static void Release_Task_Memory(TCB_t * tcb)
{
	if (tcb->stack == NULL)
		return;		// TCB never used
	// memory allocated by the C library for the task (e.g. printf with %f)
	_reclaim_reent(&tcb->reent);
	tcb->stack_size = 0;	// first: "ps" scans the stack up to this size
	artos_free(tcb->stack);
	tcb->stack = NULL;
}

int Scheduler_AddTask(void (*func)(void *), int stack_size_words, void * p, uint8_t pri, const char * name)
{
	int free_tcb;

	uint32_t primask = __get_PRIMASK();

	__disable_irq();

	for (free_tcb = 0; free_tcb < ARTOS_MAX_TASKS; free_tcb++) {
		if (tcbs[free_tcb].state == TASK_INACTIVE || tcbs[free_tcb].state == TASK_TERMINATED)
			break;
	}
	if (free_tcb < ARTOS_MAX_TASKS)
		tcbs[free_tcb].state = TASK_RESERVED;

	__set_PRIMASK(primask);

    if (free_tcb >= ARTOS_MAX_TASKS) {
    	return -1;
    }

    Release_Task_Memory(&tcbs[free_tcb]);

    // create the stack
    uint32_t *stack = artos_allocate(stack_size_words * sizeof(uint32_t) + 8);
    if (stack == NULL) {
    	tcbs[free_tcb].state = TASK_INACTIVE;
    	return -1;
    }
    for (int i = 0; i < stack_size_words; i++) {
        stack[i] = STACK_FILL_PATTERN;
    }
    uint32_t *sp = stack + stack_size_words;
    // align pointer to 8 bytes
    sp = (uint32_t *)(((uintptr_t)sp) & ~((uintptr_t)0x7));

    // Frame hardware base (8 registri)
    *(--sp) = 0x01000000;          // xPSR (Thumb bit = 1)
    *(--sp) = (uint32_t)func;      // PC (Entry point)
    *(--sp) = 0xFFFFFFFD;          // LR iniziale (Thread mode, PSP, no FPU)
    *(--sp) = 0;                   // R12
    *(--sp) = 0;                   // R3
    *(--sp) = 0;                   // R2
    *(--sp) = 0;                   // R1
    *(--sp) = (uint32_t)p;         // R0

    // Frame software (LR salvato + R4-R11)
    *(--sp) = 0xFFFFFFFD;          // EXC_RETURN salvato per questo task
    for (int i = 0; i < 8; i++) {
        *(--sp) = 0;               // R4 - R11
    }

    _REENT_INIT_PTR(&tcbs[free_tcb].reent);
    tcbs[free_tcb].sp = sp;
    tcbs[free_tcb].task_func = func;
    tcbs[free_tcb].delay_ticks = 0;
    tcbs[free_tcb].waiter = NULL;
    tcbs[free_tcb].wait_state = WAIT_NOP;
    _REENT_INIT_PTR(&tcbs[free_tcb].reent);
    tcbs[free_tcb].reent._stdin  = _GLOBAL_REENT->_stdin;
    tcbs[free_tcb].reent._stdout = _GLOBAL_REENT->_stdout;
    tcbs[free_tcb].reent._stderr = _GLOBAL_REENT->_stderr;
    tcbs[free_tcb].event_mask = 0;
    tcbs[free_tcb].name = name;
    tcbs[free_tcb].priority = pri;
    tcbs[free_tcb].last_run = 0;
    tcbs[free_tcb].stack = stack;
    tcbs[free_tcb].stack_size = stack_size_words;

	__DMB();
    tcbs[free_tcb].state = TASK_READY;
    return free_tcb;
}


void Scheduler_SetTaskName(int tid, const char * name)
{
    if (tid >= 0 && tid < ARTOS_MAX_TASKS)
        tcbs[tid].name = name;
}

int Scheduler_GetTaskInfo(int tid, TaskInfo_t * info)
{
    if (tid < 0 || tid >= ARTOS_MAX_TASKS) return 0;

    info->name = tcbs[tid].name;
    info->state = tcbs[tid].state;
    info->wait_state = tcbs[tid].wait_state;
    info->priority = tcbs[tid].priority;
    info->delay_ticks = tcbs[tid].delay_ticks;
    info->stack_size = tcbs[tid].stack_size;

    // the stack grows downwards: count the words still untouched
    uint32_t n = 0;
    while (n < tcbs[tid].stack_size && tcbs[tid].stack[n] == STACK_FILL_PATTERN)
        n++;
    info->stack_free = n;
    return 1;
}

void Task_Exit(void)
{
    __disable_irq();
    tcbs[current_task].state = TASK_TERMINATED;
    Request_Switch();
    __enable_irq();
    for (;;) {}             // never executed
}

// Called only by PendSV_Handler and Scheduler_Start, with interrupts disabled
__attribute__((used)) void Schedule_Next(void)
{
    static uint64_t run_counter = 0;
    uint8_t next = 0;       // no ready task: execute IDLE

    // Find the ready task with the highest priority (lowest value). Among tasks with the
    // same priority, take the one that has not been selected for the longest
    // time (round-robin)
    for (uint8_t i = 1; i < ARTOS_MAX_TASKS; i++) {
        if (tcbs[i].state != TASK_READY)
            continue;
        if (next == 0 ||
            tcbs[i].priority < tcbs[next].priority ||
            (tcbs[i].priority == tcbs[next].priority && tcbs[i].last_run < tcbs[next].last_run))
            next = i;
    }
    if (next != 0)
        tcbs[next].last_run = ++run_counter;

    current_task = next;
    current_tcb_ptr = &tcbs[current_task];
    _impure_ptr = &current_tcb_ptr->reent;
}

void Task_Delay(uint32_t ms)
{
    if (ms == 0 || current_task == 0) return;

    __disable_irq();
    tcbs[current_task].delay_ticks = ms;
    tcbs[current_task].state = TASK_WAIT_TIME;
    tcbs[current_task].waiter = NULL;
    tcbs[current_task].wait_state = WAIT_NOP;
    Request_Switch();
    __enable_irq();
}

uint32_t Task_Get_Delay_Ticks(int tid)
{
	return tcbs[tid].delay_ticks;
}


void Task_Timed_Block_I(void * waiter, uint32_t ms)
{
    tcbs[current_task].delay_ticks = ms;
    tcbs[current_task].state = TASK_WAIT_TIME;
    tcbs[current_task].waiter = waiter;
    tcbs[current_task].wait_state = WAIT_LOCK_PENDING;
    Request_Switch();
}

void Task_Block_I(void * waiter)
{
    if (current_task == 0) return;

    tcbs[current_task].delay_ticks = 0;
    tcbs[current_task].state = TASK_BLOCKED;
    tcbs[current_task].waiter = waiter;
    tcbs[current_task].wait_state = WAIT_LOCK_PENDING;
    Request_Switch();
}

void Task_Event_Block_I(uint32_t mask)
{
    if (current_task == 0) return;

    tcbs[current_task].delay_ticks = 0;
    tcbs[current_task].state = TASK_BLOCKED;
    tcbs[current_task].event_mask = mask;
    tcbs[current_task].wait_state = WAIT_EVENT_PENDING;
    Request_Switch();
}

// A task has become ready: if it is more important than the current one,
// execute it at once (if we are in an interrupt, as soon as it ends)
static inline void Preempt_If_Needed(int tid)
{
    if (current_task == 0 || tcbs[tid].priority < tcbs[current_task].priority)
        Request_Switch();
}

void Task_WakeUp_I(int tid)
{
    tcbs[tid].state = TASK_READY;
    tcbs[tid].wait_state = WAIT_LOCK_ACQUIRED;
    Preempt_If_Needed(tid);
}

void Task_Event_WakeUp_I(uint32_t bits)
{
    for (uint8_t i = 0; i < ARTOS_MAX_TASKS; i++) {
        if (tcbs[i].state == TASK_BLOCKED && (tcbs[i].event_mask & bits) != 0) {
            tcbs[i].state = TASK_READY;
            tcbs[i].event_mask = 0;
            Preempt_If_Needed(i);
        }
    }
}


// Give the CPU to the other tasks with the same priority
void Task_Yield_I(void)
{
    Request_Switch();
}

int Task_Wait_State(int tid)
{
	return tcbs[tid].wait_state;
}

void SysTick_Handler(void)
{
    HAL_IncTick();
    if (!artos_running) return;

    // the wait queues are also used by interrupts with a higher priority
    __disable_irq();

    // Update TASK_WAIT_TIME tasks timers (Skip Idle Task)
    for (uint8_t i = 1; i < ARTOS_MAX_TASKS; i++) {
        if (tcbs[i].state == TASK_WAIT_TIME) {
            if (tcbs[i].delay_ticks > 0) {
                tcbs[i].delay_ticks--;
            }
            if (tcbs[i].delay_ticks == 0) {
            	if (tcbs[i].wait_state == WAIT_LOCK_PENDING) {
            		semaphore_pop_task(tcbs[i].waiter, i);
            	}
                tcbs[i].state = TASK_READY;
            }
        }
    }

    // Time slice ended: select the next task and switch to it
    Request_Switch();
    __enable_irq();
}

__attribute__((naked)) void PendSV_Handler(void)
{
    __asm volatile (
        "CPSID   I                      \n"
        "MRS     R0, PSP                \n"
        "ISB                            \n"

        "TST     LR, #0x10              \n"
        "IT      EQ                     \n"
        "VSTMDBEQ R0!, {S16-S31}        \n"

        "STMDB   R0!, {R4-R11, LR}      \n"

        "LDR     R1, =current_tcb_ptr   \n"
        "LDR     R2, [R1]               \n"
        "STR     R0, [R2]               \n"

        "BL      Schedule_Next          \n"

        "LDR     R1, =current_tcb_ptr   \n"
        "LDR     R2, [R1]               \n"
        "LDR     R0, [R2]               \n"

        "LDMIA   R0!, {R4-R11, LR}      \n"

        "TST     LR, #0x10              \n"
        "IT      EQ                     \n"
        "VLDMIAEQ R0!, {S16-S31}        \n"

        "MSR     PSP, R0                \n"
        "ISB                            \n"
        "CPSIE   I                      \n"
        "BX      LR                     \n"
    );
}


void Scheduler_Start(void)
{
    __disable_irq();        // enabled again when the first task starts

    Schedule_Next();        // start from the task with the highest priority

    __set_CONTROL(__get_CONTROL() & ~CONTROL_FPCA_Msk);
    __ISB();

    SysTick_Config(SystemCoreClock / 1000);

    artos_running = 1;

    __asm volatile (
        "LDR     R0, =current_tcb_ptr   \n"
        "LDR     R1, [R0]               \n"
        "LDR     R0, [R1]               \n"
        "ADD     R0, R0, #36            \n"
        "MSR     PSP, R0                \n"
        "MOV     R0, #2                 \n"
        "MSR     CONTROL, R0            \n"
        "ISB                            \n"
        "POP     {R0-R3, R12, LR}       \n"
        "POP     {R4}                   \n"
        "ADD     SP, SP, #4             \n"
        "CPSIE   I                      \n"
        "BX      R4                     \n"
    );
}

inline uint32_t Scheduler_GetTick(void)
{
	return HAL_GetTick();
}

//#endif

