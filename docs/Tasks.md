# Running Tasks

## 1. Writing and Running Tasks

As reported in the documentation general page, a task is a subclass of ``ARTOS::Task``
with the ``run()`` method overridden and containing the task's code.

A task is executed by instatiating the class and calling the ``add()`` method:

      #include "artos.h"
      #include <stdio.h>

      class PrintTask : public ARTOS::Task {
      public:
          void run() override {
              while (1) {
                  printf("Hello from ARTOS\n");
                  ARTOS::Delay(1000);
              }
          };
      };

      PrintTask print_task;

      int main(void)
      {
          ARTOS::Init(); // initializes the kernel

          print_task.add("my print task");

          ARTOS::Run(); // runs the kernel

          return 0;
      }

A task can be added in any moment, i.e. either before starting the kernel or from another task, thus
when the kernel is already started.

Tasks are "peers", that is, even if a task can start another task, no parent-child relationship exists
between them, they are all "sibling".

## 2. Stack size and priorities

Each task has a **priority** and its own **stack**.

The **priority** is a 8-bit number that specifies the "importance" of the task. The higher the number,
the lower its priority/importance. The scheduler always chooses. among READY tasks, the one that
has the highest priority (the lowest number). By default, the priority is set to 128, which is
the constant ARTOS_PRIORITY_DEFAULT.

The task's *stack* is used for function calling. By default, the stack's size is set
to 1024 32-bit words.

Stack size and priority are two parameters that can be passed to ``ARTOS::Task`` constructor.
The following example creates a task with 2048 double-words of stack:

      class LargeStackTask : public ARTOS::Task {
      public:
          LargeStackTask() : ARTOS::Task(2048) { };
          void run() override {
              while (1) {
                  printf("Hello from ARTOS\n");
                  ARTOS::Delay(1000);
              }
          };
      };

Here is a task with default stack and a priority of 64:

      class HiPriTask : public ARTOS::Task {
      public:
          HiPriTask() : ARTOS::Task(ARTOS_DEFAULT_STACK_SIZE_WORDS, 64) { };
          void run() override {
              while (1) {
                  printf("Hello from ARTOS\n");
                  ARTOS::Delay(1000);
              }
          };
      };


## 3. Tasks, kernel and peripheral

Tasks often are intended to use MCU peripherals, that are wrapped by proper classes of ARTOS.
The code of this classes consider that the kernel is up and running; indeed, they use semaphores and
queues to guarantee atomic operations and perform data reception/sending (for communication peripherals).
For this reason, peripherals must be opened/configured only after kernel starting,
i.e. when ``ARTS::Run()`` is invoked.

When a task is instantiated statically, as e.g. a global variable, the constructor is executed at
startup time but *without ARTOS running*, so it's *not recommended* to initialize or program
a peripheral in task's constructor. Instead do it as the first activity of the ``run()`` method,
before running the ``while(1)`` loop:

    class Task1_LED : public ARTOS::Task {
    public:
        virtual void run() override {
	    ARTOS::gpio_config(LD1);
	    while (1) {
                ARTOS::gpio_toggle(LD1);
               ARTOS::Delay(500);
            }
        };
    };

## 4. Terminating a task

By simply exiting the ``run()`` method of a task implies that the task will be terminated.
It is first set as "zombie" and then the scheduler frees its task control block and stack.

However, please note that all resources created/allocated by the task,
that is allocated memory, semaphores, etc., *are not automatically reclaimed*.
Therefore, if a task holds a lock on a mutex and the task terminates without releasing it,
the mutex remains locked.
So it's up to the programmer to free all resources.


