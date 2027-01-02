# ARTOS Documentation

## 1. Basic source code template

Using ARTOS is really simple. Just write a ``main.cpp`` with the following code template:

      #include "artos.h"

      int main(void)
      {
          ARTOS::Init(); // initializes the kernel

          /* add your tasks here */

          ARTOS::Run(); // runs the kernel

          return 0;
      }

## 2. Your first task

An ARTOS Task is defined by subclassing ``ARTOS::Task`` and overriding the ``run()`` method.
Then, after instantiating your class (statically or dynamically), use the ``add()`` method
to add it to the scheduler.
You can optionally specify a task name in the ``add()`` method, e.g. ``add("my task")``.

Here it is an example of a task that prints a message periodically:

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



You can add other tasks in the same way.

## 3. The shell

Created projects feature a minimal shell that can be used, from a serial terminal, to inspect your system.

The shell provides the following commands:
- ``help``, shows command list
- ``ps``, lists tasks, with ID, name and used memory
- ``free``, shows the free memory heap
- ``uptime``, shows the uptime
- ``reboot``, reboots the board

## 4. Modules List

[GPIOs](GPIO.md)

[Tasks](Tasks.md)

