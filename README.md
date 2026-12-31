# ARTOS

![ARTOS](img/artos_logo.png)

**ARSLab Real-Time Operating System: a light C++ RTOS for STM32 MCUs**

## 1. Installation and Requirements


ARTOS can be installed by simply cloning this git repository.
It contains the ARTOS source code, some examples and a tool to automatically create projects.
Currently the tool runs only with Linux, but I guess that it can be also used in Windows with WSL.
A Windows version will be provided soon.

Requirements:
- STM32CubeIDE
- Python (for the tool that automatically creates a project)
- Complete "STM32Cube" firmware for the MCUs you want to use

## 2. Supported boards

ARTOS is its early stage development phase, so it supports only very few boards/MCU, but the others will be added incrementally soon.

To see the list of boards/mcu supported, after cloning the repo, enter the ``tools`` folder and type:

    $ ./artos list

You will see:

    Boards/MCUs currently supported in ARTOS

      nucleo_h723
      nucleo_h563
      nucleo_f401

## 3. Project creation

To create a project, use the ``artos`` tool followed by ``create`` and using the syntax:

    $ ./artos create --help
    usage: artos create [-h] [-c] [-m] -n NAME -b BOARD -d DIR --libs LIBS [--wipe]

    options:
      -h, --help         show this help message and exit
      -c, --cubeide      generate project for STM32CubeIDE (default)
      -m, --make         generate project with Makefile
      -n, --name NAME    project name
      -b, --board BOARD  board specification
      -d, --dir DIR      path where the project will be created
      --libs LIBS        path where the STM32Cube package is located
      --wipe             clear project directory if exists

Parameters:
- ``--name``, name of the project to be created
- ``--board``, name of the board, one of those returned by the ``artos list`` command
- ``--dir``, path where the project will be created (a folder with the name of the project will be created here)
- ``--libs``, path of the STM32Cube firmware for the MCU selected

### 3.1. Sample project creation for the NUCLEO-F401 board

First ensure that you have the STM32CubeF4 firmware installed, it not, type the following commands:

    $ git clone https://github.com/STMicroelectronics/STM32CubeF4.git

Then update submodules:

    $ cd STM32CubeF4
    $ git submodule init
    $ git submodule update

Reach the ``ARTOS/tool`` folder and type:

    $ ./artos create --name f401_sample --board nucleo_f401 --dir <mydir> --libs <path-of-stm32cubef4>

The project will be created in the folder ``f401_sample`` of your ``<mydir>`` directory.

Now open the STM32CubeIDE and import the project you created, you will see your project in the Project Explorer:

![CUBEIDE](img/cubeide.png)

Compile thed project and download it into the board. If everything is ok:

- In your terminal program (use 115200 bps) you will see the ARTOS startup banner

          ___    ____  __________  _____
         /   |  / __ \/_  __/ __ \/ ___/
        / /| | / /_/ / / / / / / /\__ \
       / ___ |/ _, _/ / / / /_/ /___/ /
      /_/  |_/_/ |_| /_/  \____//____/

      ARTOS v.1.0.0.alpha running on NUCLEO-F401

      MCU Type         : STM32F401RETx
      Clock Frequency  : 84 MHz




      Type "help" for the list of commands
      artos>

- The green led of the board will flash with a 500ms period
- If you press the blue button, the message ``Button pressed`` will appear in your terminal window.

### 3.2. Using a Makefile

STM32CubeIDE is not mandatory: with the ``--make`` option the tool generates a project with a ``Makefile``
(use ``--make --cubeide`` to have both in the same project):

    $ ./artos create --make --name f401_sample --board nucleo_f401 --dir <mydir> --libs <path-of-stm32cubef4>
    $ cd <mydir>/f401_sample
    $ make -j                   # build (Debug)
    $ make -j CONFIG=Release    # build with optimizations
    $ make flash                # build and write the program to the board
    $ make clean

You need the ``arm-none-eabi-gcc`` compiler and, for ``make flash``, STM32CubeProgrammer
(the ``STM32_Programmer_CLI`` command). If they are not in your ``PATH``, specify where they are:

    $ make TOOLCHAIN=<path>/arm-none-eabi- PROGRAMMER=<path>/STM32_Programmer_CLI flash

All the files in ``Src`` are compiled: the ``Makefile`` does not need any change when you add a new one.

## Documentation

You can find the docs here:

[ARTOS Documentation](docs/Documentation.md)
