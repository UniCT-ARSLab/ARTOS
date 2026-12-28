
#include "artos.h"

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



Task1_LED t1;

int main(void)
{
    ARTOS::Init();

    t1.add("LED1");

    ARTOS::Run();
}



