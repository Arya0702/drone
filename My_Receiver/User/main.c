#include "Receiver.h"

#define SERIAL_BAUD    115200U
#define REPORT_RATE_HZ 20U

static void DebugSerial_Init(void)
{
    uint32_t ppre1 = (RCC->CFGR & RCC_CFGR_PPRE1) >> 10;
    uint32_t pclk1 = SystemCoreClock;

    if (ppre1 >= 4U)
    {
        pclk1 >>= ppre1 - 3U;
    }

    /* RCC_AHB1ENR (+0x30) bit 0、RCC_APB1ENR (+0x40) bit 17。 */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
    (void)RCC->AHB1ENR;
    (void)RCC->APB1ENR;

    /* GPIOA_AFRL (+0x20) [11:8]=0111，PA2 选 AF7 / USART2_TX。
       GPIOA_MODER (+0x00) [5:4]=10，只配置发送脚。 */
    GPIOA->AFR[0] = (GPIOA->AFR[0] & ~(0xFU << 8)) | (7U << 8);
    GPIOA->MODER = (GPIOA->MODER & ~(3U << 4)) | (2U << 4);

    /* USART2_CR1 (+0x0C)、CR2 (+0x10)、CR3 (+0x14)：16 倍过采样，8N1。
       USART2_BRR (+0x08)：按实际 PCLK1 计算分频并四舍五入。 */
    USART2->CR1 = 0U;
    USART2->CR2 = 0U;
    USART2->CR3 = 0U;
    USART2->BRR = (pclk1 + SERIAL_BAUD / 2U) / SERIAL_BAUD;
    USART2->CR1 = USART_CR1_UE | USART_CR1_TE;
}

static void DebugSerial_PutChar(char ch)
{
    /* USART2_SR (+0x00) TXE[7] 置位后，写 USART2_DR (+0x04)。 */
    while ((USART2->SR & USART_SR_TXE) == 0U)
    {
    }
    USART2->DR = (uint8_t)ch;
}

static void DebugSerial_Send(const char *line)
{
    while (*line != '\0')
    {
        DebugSerial_PutChar(*line++);
    }
}

static void DebugSerial_SendValue(uint32_t value)
{
    char digits[10];
    uint8_t length = 0U;

    do
    {
        digits[length++] = (char)('0' + value % 10U);
        value /= 10U;
    } while (value != 0U);

    while (length != 0U)
    {
        DebugSerial_PutChar(digits[--length]);
    }
}

int main(void)
{
    uint32_t remote_signal[4];
    uint8_t i;
    bool receiver_started;

    SystemCoreClockUpdate();
    DebugSerial_Init();

    /* 本接收驱动的 PSC 按工程的 84 MHz 时钟计算。 */
    receiver_started = SystemCoreClock == 84000000U;
    if (receiver_started)
    {
        Receiver_Init();
    }

    /* 每 50 ms 发一行。SysTick_CTRL (+0x00) 使能计数，不开启中断。 */
    SysTick->LOAD = SystemCoreClock / REPORT_RATE_HZ - 1U;
    SysTick->VAL = 0U;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;

    while (1)
    {
        if ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0U)
        {
            continue;
        }
        if (receiver_started && Receiver_read_succeed(remote_signal))
        {
            DebugSerial_Send("PPM");
            for (i = 0U; i < 4U; ++i)
            {
                DebugSerial_PutChar(',');
                DebugSerial_SendValue(remote_signal[i]);
            }
            DebugSerial_Send("\r\n");
        }
        else
        {
            DebugSerial_Send("PPM,INVALID\r\n");
        }
    }
}
