#include "GY86.h"
#include "HMC5883L_Reg.h"
#include "Delay.h"

#define SERIAL_BAUD 115200U
#define SAMPLE_DELAY_MS  80U

static void Telemetry_Init(void)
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

static void Telemetry_PutChar(char ch)
{
    /* USART2_SR (+0x00) TXE[7] set: write USART2_DR (+0x04). */
    while ((USART2->SR & USART_SR_TXE) == 0U)
    {
    }
    USART2->DR = (uint8_t)ch;
}

static void Telemetry_Send(const char *line)
{
    while (*line != '\0')
    {
        Telemetry_PutChar(*line++);
    }
}

/* Three decimal places without the printf runtime. */
static void Telemetry_Value(float value)
{
    char digits[10];
    unsigned count = 0U;
    uint32_t whole, fraction, scaled;

    Telemetry_PutChar(',');
    if (!(value >= -2000000.0f && value <= 2000000.0f))
    {
        Telemetry_Send("nan");
        return;
    }
    if (value < 0.0f)
    {
        Telemetry_PutChar('-');
        value = -value;
    }
    scaled = (uint32_t)(value * 1000.0f + 0.5f);
    whole = scaled / 1000U;
    fraction = scaled % 1000U;
    do
    {
        digits[count++] = (char)('0' + whole % 10U);
        whole /= 10U;
    } while (whole != 0U);
    while (count != 0U)
    {
        Telemetry_PutChar(digits[--count]);
    }
    Telemetry_PutChar('.');
    Telemetry_PutChar((char)('0' + fraction / 100U));
    Telemetry_PutChar((char)('0' + fraction / 10U % 10U));
    Telemetry_PutChar((char)('0' + fraction % 10U));
}

int main(void)
{
    GY86_RawData_Typedef raw = {0};
    GY86_Data_Typedef data;
    uint8_t mag_status;
    volatile uint32_t wait;

    SystemCoreClockUpdate();
    Telemetry_Init();
    if (SystemCoreClock != 84000000U)
    {
        /* Delay.c uses a fixed 84 MHz core clock. */
        while (1)
        {
            Telemetry_Send("GY86,ERR,CLOCK\r\n");
            for (wait = SystemCoreClock / 4U; wait != 0U; --wait)
            {
            }
        }
    }
    Delay_ms(100);

    GY86_ClearError();
    GY86_Init();
    if (GY86_GetError())
    {
        while (1)
        {
            Telemetry_Send("GY86,ERR,INIT\r\n");
            Delay_ms(500U);
        }
    }

    while (1)
    {
        Delay_ms(SAMPLE_DELAY_MS);
        GY86_ClearError();

        /* HMC5883L status (+0x09): RDY bit 0, LOCK bit 1. */
        My_I2C_ReadReg(HMC5883L_ADDRESS, HMC5883L_STATUS, &mag_status, 1);
        if (GY86_GetError())
        {
            Telemetry_Send("GY86,ERR,I2C\r\n");
            continue;
        }
        if ((mag_status & 2U) != 0U)
        {
            HMC5883L_GetData(&raw); /* Read all six bytes to unlock. */
            continue;
        }
        if ((mag_status & 1U) == 0U)
        {
            continue;
        }

        GY86_ReadRaw(&raw);
        if (GY86_GetError())
        {
            Telemetry_Send("GY86,ERR,I2C\r\n");
            continue;
        }
        if (raw.AirPressure <= 0 || raw.AirPressure >= 0xFFFFFF ||
            raw.Temp_MS <= 0 || raw.Temp_MS >= 0xFFFFFF ||
            raw.MagneticX == -4096 || raw.MagneticY == -4096 || raw.MagneticZ == -4096)
        {
            Telemetry_Send("GY86,ERR,SAMPLE\r\n");
            continue;
        }
        GY86_Convert(&raw, &data);

        /* ACC[g], GYRO[deg/s], MAG[uT], pressure[Pa], MPU temp[C], MS temp[C]. */
        Telemetry_Send("GY86");
        Telemetry_Value(data.AccX_g);
        Telemetry_Value(data.AccY_g);
        Telemetry_Value(data.AccZ_g);
        Telemetry_Value(data.GyroX_dps);
        Telemetry_Value(data.GyroY_dps);
        Telemetry_Value(data.GyroZ_dps);
        Telemetry_Value(data.MagneticX_uT);
        Telemetry_Value(data.MagneticY_uT);
        Telemetry_Value(data.MagneticZ_uT);
        Telemetry_Value(data.Pressure_Pa);
        Telemetry_Value(data.Temperature_MPU_C);
        Telemetry_Value(data.Temperature_MS_C);
        Telemetry_Send("\r\n");
    }
}
