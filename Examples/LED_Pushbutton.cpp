/*
 * An example of basic tasks involving GPIOs
 */

#include <stdio.h>
#include "artos.h"

class Task_LED : public ARTOS::Task {
public:
    virtual void run() override {
        ARTOS::gpio_config(LD1);
        while (1) {
            ARTOS::gpio_toggle(LD1);
            ARTOS::Delay(500);
        }
    };
};


class Task_PB: public ARTOS::Task {
public:
	virtual void run() override {
            ARTOS::gpio_config(PB1);
	    while (1) {
	    	ARTOS::exti_wait(PB1_EXTI);
	    	printf("Button Pressed\n");
                ARTOS::Delay(200); // debounce
	    }
	};
};



Task_LED t1;
Task_PB t2;

int main(void)
{
    ARTOS::Init();

    t1.add("Led");
    t2.add("Pushbutton");

    ARTOS::Run();
}



