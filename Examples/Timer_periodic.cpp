/*
 * An example of using a timer for period waiting
 */

#include "artos.h"

/*
 * NOTICE:
 * Add #define ARTOS_USE_TIMER in your artos_user.h file
 */

class Task_LED : public ARTOS::Task {
public:
	virtual void run() override {
            ARTOS::gpio_config(LD1);
            ARTOS::Timer timer(TIM2);
            // Initialize the timer using 1 MHz as CNT (counter) increment frequency
            // and 100000 ticks for ARR (autoreload)
            timer.init(1000000, 100000);
            timer.start_periodic();
	    while (1) {
	    	timer.wait_period();
	    	ARTOS::gpio_toggle(LD1);
	    }
	};
};


Task_LED t1;

int main(void)
{
    ARTOS::Init();

    t1.add("Led");

    ARTOS::Run();
}



