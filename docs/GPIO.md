# Using GPIOs

## 1. Defining a GPIO

A GPIO is defined using one of the following macros, according to the type of
GPIO itself:
- ``GPIO_INPUT``, input pin
- ``GPIO_OUTPUT``, output pin
- ``GPIO_ALTERNATE``, alternate function definition for the pin
- ``GPIO_ANALOG``, analog input
- ``GPIO_RISING``, input pin triggering an EXTI interrupt on the rising edge
- ``GPIO_FALLING``, input pin triggering an EXTI interrupt on the falling edge

These macros take several parameters chosen from the following list:

| Parameter | Meaning          | Value                 |
|-----------|------------------|-----------------------|
| ``port``  | The GPIO Port        | ``GPIO_A``, ``GPIO_B``, ... |
| ``pin``   | The Pin of the GPIO Port  | A number from 0 to 15 |
| ``ostage`` | The output stage         | ``GPIO_PUSH_PULL`` or ``GPIO_OPEN_DRAIN`` |
| ``pupd``  | Pull-up, Pull-down        | ``GPIO_NO_PULL``, ``GPIO_PULL_UP``, ``GPIO_PULL_DOWN`` |
| ``af``    | Alternate function        | Use the AF constants defined in the HAL, e.g. ``GPIO_AF7_USART2`` |
| ``speed`` | The pin speed          | ``GPIO_SPEED_HIGH``, ``GPIO_SPEED_FAST``, ``GPIO_SPEED_MEDIUM``, ``GPIO_SPEED_LOW`` |

Here are the list of macros with relevant parameters:

|      Macro |
|------------|
| ``GPIO_INPUT(port,pin,pupd,speed)``|
| ``GPIO_OUTPUT(port,pin,ostage,speed)`` |
| ``GPIO_ALTERNATE(port,pin,af,ostage,speed)`` |
| ``GPIO_ANALOG(port,pin)`` |
| ``GPIO_RISING(port,pin,pupd,speed)`` |
| ``GPIO_FALLING(port,pin,pupd,speed)`` |

Therefore, if you want, for example, define PA5 as output, in push-pull mode, and with speed high, you must use the following definition

        #define MYPIN   GPIO_OUTPUT(GPIO_A, 5, GPIO_PUSH_PULL, GPIO_SPEED_HIGH)

If you want to map alternate function 4 for pin PB8 as I2C1, you have to write

        #define MYAFPIN   GPIO_ALTERNATE(GPIO_B, 8, GPIO_AF4_I2C1, GPIO_OPEN_DRAIN, GPIO_SPEED_HIGH)

Check includes files in [ARTOS/boards/inc](../ARTOS/boards/inc) for some examples of GPIO pin definition.

## 2. Configuring and driving a GPIO

After having defined you pin as above, you must first configure it by invoking ``ARTOS::gpio_config`` with you pin definition as parameter, e.g.:

        ARTOS::gpio_config(MYPIN);
        ARTOS::gpio_config(MYAFPIN);

The pin definition is also used in the other three functions for pin driving/reading, i.e.:

| Function | Meaning |
|----------|----------|
| ``ARTOS::gpio_write(pin, value)``  | Writes value to a GPIO Pin, e.g.``ARTOS::gpio_write(MYPIN, 1)``|
| ``ARTOS::gpio_read(pin)``  | Reads a GPIO Pin, e.g.``int val = ARTOS::gpio_read(MYPIN)``|
| ``ARTOS::gpio_toggle(pin)``  | Toggles GPIO Pin, e.g.``ARTOS::gpio_toggle(MYPIN)``|

## 3. Handling External Inputs

When you configure a GPIO pin as external interrupt, i.e. by means of ``GPIO_RISING`` or ``GPIO_FALLING``,
probably you would also like to recognize/wait for the event occurrence.

Waiting for the event is performed by calling function ``ARTOS::exti_wait`` passing, as unique parameter,
one of the constants ``EVT_EXTI0``, ``EVT_EXTI1``, ..., ``EVT_EXTI15``,
where the number reflects the pin number you configured.
E.g., if you defined PC13 as a triggering pin with:

        #define MYPIN   GPIO_FALLING(GPIO_C, 13, GPIO_NO_PULL,GPIO_SPEED_HIGH)
        ...
        ARTOS::gpio_config(MYPIN);

you can call

        ARTOS::exti_wait(EVT_EXTI13);

to wait for the falling edge occurence on PC13.







