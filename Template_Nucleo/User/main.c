#include "stm32f4xx.h"

volatile uint32_t TestSystemClock;

int main(void)
{
    SystemCoreClockUpdate();
    TestSystemClock = SystemCoreClock;

    while (1)
    {
    }
}
