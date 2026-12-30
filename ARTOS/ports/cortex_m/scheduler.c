
//#if defined(STM32H7) || defined(STM32H5)

#include "artos_config.h"
#include <string.h>
#include "scheduler.h"
#include "alloc.h"

// value used to fill a new stack, in order to measure its usage
#define STACK_FILL_PATTERN		0xDEADBEEF

static TCB_t tcbs[ARTOS_MAX_TASKS];
static uint8_t task_count = 0;
volatile uint8_t current_task = 0, last_ready_task = -1;
volatile uint8_t artos_running = 0;

TCB_t * volatile current_tcb_ptr = 0;
TCB_t * volatile next_tcb_ptr = 0;


void semaphore_pop_task(void * s, int tid);

static void Idle_Task(void * p)
{
    while (1) {
        __WFI(); // Wait For Interrupt
    }
}

void Scheduler_Init(void)
{
    // Abilita FPU (CP10 e CP11)
    SCB->CPACR |= ((3UL << 10*2) | (3UL << 11*2));
    __DSB();
    __ISB();

    // Attiva Automatic State Preservation e Lazy Stacking FPU
    FPU->FPCCR |= (FPU_FPCCR_ASPEN_Msk | FPU_FPCCR_LSPEN_Msk);

    NVIC_SetPriority(PendSV_IRQn, ARTOS_PENDSV_IRQ_PRIORITY);
    NVIC_SetPriority(SysTick_IRQn, ARTOS_SYSTICK_IRQ_PRIORITY);

    // L'indice 0 e' riservato all'Idle Task
    int idle = Scheduler_AddTask(Idle_Task, ARTOS_DEFAULT_STACK_SIZE_WORDS, (void *)0, ARTOS_PRIORITY_DEFAULT);
    Scheduler_SetTaskName(idle, "idle");
}

int Scheduler_AddTask(void (*func)(void *), int stack_size_words, void * p, uint8_t pri)
{
    if (task_count >= ARTOS_MAX_TASKS) return -1;

    // create the stack
    uint32_t *stack = artos_allocate(stack_size_words * sizeof(uint32_t) + 8);
    if (stack == NULL) return -1;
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

    _REENT_INIT_PTR(&tcbs[task_count].reent);
    tcbs[task_count].sp = sp;
    tcbs[task_count].task_func = func;
    tcbs[task_count].state = TASK_READY;
    tcbs[task_count].delay_ticks = 0;
    tcbs[task_count].waiter = NULL;
    tcbs[task_count].wait_state = WAIT_NOP;
    _REENT_INIT_PTR(&tcbs[task_count].reent);
    tcbs[task_count].reent._stdin  = _GLOBAL_REENT->_stdin;
    tcbs[task_count].reent._stdout = _GLOBAL_REENT->_stdout;
    tcbs[task_count].reent._stderr = _GLOBAL_REENT->_stderr;
    tcbs[task_count].name = NULL;
    tcbs[task_count].priority = pri;
    tcbs[task_count].stack = stack;
    tcbs[task_count].stack_size = stack_size_words;
    return task_count++;
}

void Scheduler_SetTaskName(int tid, const char * name)
{
    if (tid >= 0 && tid < task_count)
        tcbs[tid].name = name;
}

int Scheduler_GetTaskInfo(int tid, TaskInfo_t * info)
{
    if (tid < 0 || tid >= task_count) return 0;

    info->name = tcbs[tid].name;
    info->state = tcbs[tid].state;
    info->wait_state = tcbs[tid].wait_state;
    info->delay_ticks = tcbs[tid].delay_ticks;
    info->stack_size = tcbs[tid].stack_size;

    // the stack grows downwards: count the words still untouched
    uint32_t n = 0;
    while (n < tcbs[tid].stack_size && tcbs[tid].stack[n] == STACK_FILL_PATTERN)
        n++;
    info->stack_free = n;
    return 1;
}

void Schedule_Next(void)
{
    current_tcb_ptr = &tcbs[current_task];

    uint8_t next = last_ready_task;//current_task;
    uint8_t found = 0;
    uint8_t lowest_pri = tcbs[last_ready_task].priority;
    uint8_t task_found = last_ready_task;

    // Find first ready task in Round-Robin
    if (task_count > 1) {
        for (uint8_t i = 0; i < (task_count - 1); i++) {
            next++;
            if (next >= task_count) {
                next = 1;
            }
            if (tcbs[next].state == TASK_READY) {
            	if (tcbs[next].priority < lowest_pri) {
            		task_found = next;
            		lowest_pri = tcbs[task_found].priority;
            		found = 1;
            	}
                //break;
            }
        }
    }

    // No ready task, execute IDLE
    if (!found) {
        next = 0;
    }
    else {
    	next = task_found;
    }

    current_task = next;
    next_tcb_ptr = &tcbs[current_task];
    _impure_ptr = &next_tcb_ptr->reent;
}

void Schedule_This(int tid)
{
	current_task = tid;
	next_tcb_ptr = &tcbs[current_task];
    _impure_ptr = &next_tcb_ptr->reent;
}

void Task_Delay(uint32_t ms)
{
    if (ms == 0 || current_task == 0) return;

    __disable_irq();
    tcbs[current_task].delay_ticks = ms;
    tcbs[current_task].state = TASK_WAIT_TIME;
    tcbs[current_task].waiter = NULL;
    tcbs[current_task].wait_state = WAIT_NOP;
    Schedule_Next();
    SCB->ICSR |= SCB_ICSR_PENDSVSET_Msk; // Start context switch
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
    Schedule_Next();
    SCB->ICSR |= SCB_ICSR_PENDSVSET_Msk; // Start context switch
}

void Task_Block_I(void * waiter)
{
    if (current_task == 0) return;

    tcbs[current_task].delay_ticks = 0;
    tcbs[current_task].state = TASK_BLOCKED;
    tcbs[current_task].waiter = waiter;
    tcbs[current_task].wait_state = WAIT_LOCK_PENDING;
    Schedule_Next();
    SCB->ICSR |= SCB_ICSR_PENDSVSET_Msk; // Start context switch
}

void Task_Event_Block_I(uint32_t mask)
{
    if (current_task == 0) return;

    tcbs[current_task].delay_ticks = 0;
    tcbs[current_task].state = TASK_BLOCKED;
    tcbs[current_task].event_mask = mask;
    tcbs[current_task].wait_state = WAIT_EVENT_PENDING;
    Schedule_Next();
    SCB->ICSR |= SCB_ICSR_PENDSVSET_Msk; // Start context switch
}

void Task_WakeUp_I(int tid)
{
    tcbs[tid].state = TASK_READY;
    tcbs[tid].wait_state = WAIT_LOCK_ACQUIRED;
}

void Task_Event_WakeUp_I(uint32_t bits)
{
    for (uint8_t i = 0; i < task_count; i++) {
        if (tcbs[i].state == TASK_BLOCKED && (tcbs[i].event_mask & bits) != 0) {
            tcbs[i].state = TASK_READY;
            tcbs[i].event_mask = 0;
        }
    }
}


void Task_Yield_I(int tid)
{
    Schedule_This(tid);
    SCB->ICSR |= SCB_ICSR_PENDSVSET_Msk; // Start context switch
}

int Task_Wait_State(int tid)
{
	return tcbs[tid].wait_state;
}

void SysTick_Handler(void)
{
    HAL_IncTick();
    if (!artos_running) return;

    // Update TASK_WAIT_TIME tasks timers (Skip Idle Task)
    for (uint8_t i = 1; i < task_count; i++) {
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

    // Select the next task and switch to it
    Schedule_Next();
    if (current_tcb_ptr != next_tcb_ptr) {
        SCB->ICSR |= SCB_ICSR_PENDSVSET_Msk;
    }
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

        "LDR     R1, =next_tcb_ptr      \n"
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
    current_task = (task_count > 1) ? 1 : 0;
    last_ready_task = current_task;
    current_tcb_ptr = &tcbs[current_task];
    _impure_ptr = &current_tcb_ptr->reent;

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

