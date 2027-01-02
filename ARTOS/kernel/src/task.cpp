/*
 * task.cpp
 *
 *  Created on: Nov 30, 2026
 *      Author: corrado
 */

#include <stdio.h>
#include "stm32hal.h"
#include "task.h"
#include "scheduler.h"
#include "clock.h"
#include "uart.h"
#include "wait_queue.h"
#include "ethernet.h"
#include "ethernet_dma.h"
#include "syslog.h"
#include "artos_config.h"

extern "C" void task_trampoline(void * p)
{
	ARTOS::Task * t = (ARTOS::Task *)p;
	t->run();
	Task_Exit();
}

void halt()
{
	for (;;) {}
}

bool ARTOS::Task::add(const char * name)
{
    int tid = Scheduler_AddTask(task_trampoline, stack_size, (void *)this, priority);
    if (tid < 0)
    	return false;
    Scheduler_SetTaskName(tid, name);
    return true;
}

void ARTOS::Delay(uint32_t ms)
{
	Task_Delay(ms);
}

uint32_t ARTOS::GetTicks()
{
	return Scheduler_GetTick();
}

extern "C" uint32_t C_GetTicks()
{
	return Scheduler_GetTick();
}

#ifdef ARTOS_APPS_SHELL
#include "shell.h"
ARTOS::Shell shell;
#endif


void ARTOS::Init()
{
#if defined(STM32H7)
#if defined(ARTOS_USE_ETHERNET)
    ethernet_mpu_config();
#endif
	SCB_EnableICache();
	SCB_EnableDCache();
#endif
	HAL_Init();
    SystemClock_Config();
    init_wait_queue_pool();
	Scheduler_Init();

#ifdef ARTOS_USE_CONSOLE
	console.open();
#endif
	setvbuf(stdout, NULL, _IONBF, 0);
	ARTOS::Banner();
#ifdef ARTOS_USE_SYSLOG
	syslog.add("syslog");
#endif
#ifdef ARTOS_USE_ETHERNET
	eth_link_task.add("eth_link");
#endif
#ifdef ARTOS_APPS_SHELL
	shell.add("shell");
#endif
}


void ARTOS::Run()
{
	Scheduler_Start();
}

void ARTOS::Banner()
{
	printf("\n\n\n");
	printf(
	"    ___    ____  __________  _____\n"
	"   /   |  / __ \\/_  __/ __ \\/ ___/\n"
	"  / /| | / /_/ / / / / / / /\\__ \\\n"
	" / ___ |/ _, _/ / / / /_/ /___/ /\n"
	"/_/  |_/_/ |_| /_/  \\____//____/\n"
	);
	printf("\nARTOS v." ARTOS_VERSION " running on " ARTOS_BOARD_NAME "\n\n");
	printf("MCU Type         : " ARTOS_CPU_NAME "\n");
	printf("Clock Frequency  : %ld MHz\n", SystemCoreClock / 1000000);
	printf("\n\n\n");
}

extern "C" void Error_Handler(void)
{
	for(;;);
}

