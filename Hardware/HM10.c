#include "HM10.h"

#define RX_BUFFER_SIZE 64U
static volatile uint8_t rx_buffer[RX_BUFFER_SIZE];
static volatile uint8_t rx_head = 0U;
static volatile uint8_t rx_tail = 0U;
static const char *tx_text = 0;

/* 函数说明：复用 GY86 工程的 USART6 引脚配置，连接 HM10 的透明传输串口。 */
void HM10_Init(void)
{
    RCC->AHB1ENR |= (1U << 2);          // GPIOC 时钟
    RCC->APB2ENR |= (1U << 5);          // USART6 时钟
    (void)RCC->APB2ENR;

    GPIOC->MODER &= ~((3U << 12) | (3U << 14));
    GPIOC->MODER |=  ((2U << 12) | (2U << 14));
    GPIOC->AFR[0] &= ~((0xFU << 24) | (0xFU << 28));
    GPIOC->AFR[0] |=  ((8U << 24) | (8U << 28));  // AF8：PC6 TX、PC7 RX
    GPIOC->OTYPER &= ~((1U << 6) | (1U << 7));
    GPIOC->OSPEEDR &= ~((3U << 12) | (3U << 14));
    GPIOC->OSPEEDR |=  ((1U << 12) | (1U << 14));
    GPIOC->PUPDR &= ~((3U << 12) | (3U << 14));
    GPIOC->PUPDR |= (1U << 14);         // RX 上拉，空闲时保持高电平

    USART6->CR1 = 0U;
    USART6->CR2 = 0U;                  // 1 位停止位
    USART6->CR3 = 0U;                  // 无硬件流控
    /* PCLK2 = HCLK with APB2 prescaler 1. */
    USART6->BRR = (SystemCoreClock + HM10_BAUD_RATE / 2U) / HM10_BAUD_RATE;
    rx_head = 0U;
    rx_tail = 0U;
    tx_text = 0;
    NVIC_SetPriority(USART6_IRQn, 1U);
    NVIC_EnableIRQ(USART6_IRQn);
    // 打开 RXNE 中断，传感器等待转换期间也能接收命令。
    USART6->CR1 = (1U << 13) | (1U << 5) | (1U << 3) | (1U << 2);
}

/* 函数说明：接收中断保存有效命令；错误字节和其他字符直接丢弃。 */
void USART6_IRQHandler(void)
{
    uint32_t status = USART6->SR;
    uint8_t data;
    uint8_t next;

    if ((status & ((1U << 5) | 0x0FU)) == 0U)
    {
        return;
    }

    data = (uint8_t)USART6->DR;
    if ((status & 0x0FU) != 0U)        // 奇偶、帧、噪声或溢出错误：丢弃本字节
    {
        return;
    }
    if (data < '0' || data > '3')
    {
        return;
    }
    next = (uint8_t)((rx_head + 1U) % RX_BUFFER_SIZE);
    if (next != rx_tail)               // 缓冲满时丢弃新字节，不能覆盖未处理命令
    {
        rx_buffer[rx_head] = data;
        rx_head = next;
    }
}

/* 函数说明：取出一个命令，主循环是唯一读取者，中断是唯一写入者。 */
uint8_t HM10_GetChar(void)
{
    uint8_t data;
    if (rx_tail == rx_head)
    {
        return 0U;
    }
    data = rx_buffer[rx_tail];
    rx_tail = (uint8_t)((rx_tail + 1U) % RX_BUFFER_SIZE);
    return data;
}

/* 函数说明：登记待发送文本，后续由主循环逐字节发送，不阻塞接收命令。 */
uint8_t HM10_SendText(const char *text)
{
    if (tx_text != 0 || text == 0)
    {
        return 0U;
    }
    tx_text = text;
    return 1U;
}

/* 函数说明：返回软件发送缓冲是否正在使用。 */
uint8_t HM10_IsSending(void)
{
    return (uint8_t)(tx_text != 0);
}

/* 函数说明：TXE 置位时发送一个字符，发送结束后释放文本指针。 */
void HM10_SendTask(void)
{
    if (tx_text == 0 || !(USART6->SR & (1U << 7)))
    {
        return;
    }
    if (*tx_text != '\0')
    {
        USART6->DR = (uint8_t)*tx_text++;
    }
    if (*tx_text == '\0')
    {
        tx_text = 0;
    }
}

/* 函数说明：取消尚未发送的文本，不等待整组数据发送完毕。 */
void HM10_StopSend(void)
{
    tx_text = 0;
}
