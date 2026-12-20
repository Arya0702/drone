#include "GY86.h"
#include "HM10.h"
#include "Receiver.h"
#include "Motor.h"
#include "Delay.h"
#include <stdio.h>

/* Bench test only. TIM2 runs independently of Delay_us, which owns SysTick. */
static char line[192];
static GY86_RawData_Typedef raw;
volatile GY86_Data_Typedef gyro_data;
volatile uint32_t clock_hz;
volatile uint8_t imu_ok, rc_ok, ready;
static uint32_t rc[4], pwm[4];
static uint8_t mode = '3';

static void update_outputs(void)
{
    uint32_t i, pulse = 1000U;
    rc_ok = Receiver_read_succeed(rc);
    if (!rc_ok)
        for (i = 0; i < 4; ++i) rc[i] = 0;

    if (!rc_ok || rc[2] < 1000U || rc[2] > 2000U)
        ready = 0;
    else if (rc[2] <= 1050U)
        ready = 1;
    else if (ready)
        pulse = rc[2];

    for (i = 0; i < 4; ++i) pwm[i] = pulse;
    Motor_SetThrottle(pwm);
}

/* HM10_SendText retains the pointer until the last byte is queued. */
static void report(void)
{
    int n = 0;
    if (mode == '0' || HM10_IsSending()) return;
    if (mode == '1' || mode == '3')
    {
        if (imu_ok)
            n = snprintf(line, sizeof line, "A=%d,%d,%d G=%d,%d,%d M=%d,%d,%d T=%d ",
                         raw.AccX, raw.AccY, raw.AccZ, raw.GyroX, raw.GyroY,
                         raw.GyroZ, raw.MagneticX, raw.MagneticY, raw.MagneticZ, raw.Temp_MPU);
        else
            n = snprintf(line, sizeof line, "GY86=ERR ");
    }
    if (n < 0 || n >= (int)sizeof line - 2) return;
    if (mode == '2' || mode == '3')
        snprintf(line+n, sizeof line-n, "RC=%u,%u,%u,%u OK=%d READY=%d PWM=%u,%u,%u,%u\r\n",
                 rc[0],rc[1],rc[2],rc[3],rc_ok,ready,pwm[0],pwm[1],pwm[2],pwm[3]);
    else
        snprintf(line+n, sizeof line-n, "\r\n");
    HM10_SendText(line);
}

int main(void)
{
    uint32_t sample, sent, now;
    uint8_t cmd, detected;
    GY86_Data_Typedef data;
    SystemCoreClockUpdate();
    clock_hz = SystemCoreClock;
    if (clock_hz != 84000000U || (RCC->CFGR & RCC_CFGR_PPRE2) != 0U)
        for (;;) {}  /* Invalid timing: leave PWM disabled. */

    Motor_Init();
    Receiver_Init();
    HM10_Init();
    Delay_ms(100);
    GY86_ClearError();
    GY86_Init();
    detected = MPU6050_GetID() == 0x68 && HMC5883L_ID_Verify() && !GY86_GetError();

    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    (void)RCC->APB1ENR;
    TIM2->PSC = 83U;
    TIM2->ARR = 0xFFFFFFFFU;
    TIM2->EGR = TIM_EGR_UG;
    TIM2->CR1 = TIM_CR1_CEN;
    sample = TIM2->CNT - 100000U;
    sent = TIM2->CNT;
    for (;;)
    {
        update_outputs();
        HM10_SendTask();
        cmd = HM10_GetChar();
        if (cmd)
        {
            mode = cmd;
            sent = TIM2->CNT - 500000U;
        }
        now = TIM2->CNT;
        if (detected && now - sample >= 100000U)
        {
            sample = now;
            GY86_ClearError();
            GY86_ReadRaw(&raw);
            imu_ok = !GY86_GetError();
            if (imu_ok)
            {
                GY86_Convert(&raw, &data);
                gyro_data = data;
            }
        }
        if (now - sent >= 500000U && !HM10_IsSending())
        {
            sent = now;
            report();
        }
    }
}
