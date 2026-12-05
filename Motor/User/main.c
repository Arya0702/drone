#include "Motor.h"
#include "Delay.h"

int main(void)
{
    static const uint32_t idle_us[4] = {1000U, 1000U, 1000U, 1000U};
    static const uint32_t test_us[4] = {1100U, 1200U, 1300U, 1400U};

    /* TIM1 prescaler and Delay_s() assume an 84 MHz clock. */
    SystemCoreClockUpdate();
    if (SystemCoreClock != 84000000U)
    {
        while (1)
        {
        }
    }

    /* Motor_Init() starts all four outputs at 1000 us. */
    Motor_Init();
    Delay_s(3U);

    /* PA8 to PA11: use distinct widths to check channel mapping. */
    Motor_SetThrottle(test_us);
    Delay_s(5U);

    Motor_SetThrottle(idle_us);
    while (1)
    {
    }
}
