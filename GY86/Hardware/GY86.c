#include "GY86.h"
#include "MyI2C.h"
#include "MPU6050_Reg.h"
#include "HMC5883L_Reg.h"
#include "MS5611_Cmd.h"
#include "Delay.h"

#define MPU6050_ADDRESS 0x68 //最后一位待定
#define HMC5883L_ADDRESS 0x1E
#define MS5611_ADDRESS 0x77 //最后一位待定

/*  错误一旦发生就保留，直到主动清除
	当前设计供单一执行流程顺序调用。不要让主循环和中断同时操作这套驱动*/
static uint8_t GY86_IOError;
void GY86_ClearError(void) { GY86_IOError = 0; }
uint8_t GY86_GetError(void) { return GY86_IOError; }


static MS5611_CalibrationData_Typedef MS5611_Calibration;//MS5611校准系数

//MS5611指令式编程用
static void My_I2C_SendCmd(uint8_t SlaveAddress, uint8_t CMD)
{
	My_I2C_Start();
	My_I2C_SendByte((SlaveAddress << 1) | 0); 
	/* CODEX CHECK: stop this transaction on missing ACK. */
	if (My_I2C_ReceiveACK()) { GY86_IOError = 1; My_I2C_Stop(); return; }
	My_I2C_SendByte(CMD);
	/* CODEX CHECK: stop this transaction on missing ACK. */
	if (My_I2C_ReceiveACK()) { GY86_IOError = 1; My_I2C_Stop(); return; }
	My_I2C_Stop();
}

//MS5611指令式编程用
static void My_I2C_ReadData(uint8_t SlaveAddress,uint8_t *Buffer, int n)
{
	int i; /* CODEX CHECK: avoid uint8_t wrap at n=256. */
    /* CODEX CHECK: reject invalid buffers/lengths before bus access. */
    if (Buffer == 0 || n <= 0 || n > 256) { GY86_IOError = 1; return; }
	
	My_I2C_Start();
	My_I2C_SendByte((SlaveAddress << 1) | 1);
	/* CODEX CHECK: stop this transaction on missing ACK. */
	if (My_I2C_ReceiveACK()) { GY86_IOError = 1; My_I2C_Stop(); return; }
	for(i=0; i < n-1; i++)
	{
		Buffer[i] = My_I2C_ReceiveByte();
		My_I2C_SendACK(0);
	}
	Buffer[n-1] = My_I2C_ReceiveByte();
	My_I2C_SendACK(1);
	My_I2C_Stop();
}
static void MS5611_PROM_Read(MS5611_CalibrationData_Typedef* CalibrationData)
{
	uint8_t buffer[2] = {0}; /* CODEX CHECK: defined on failed reads. */
	
	My_I2C_SendCmd(MS5611_ADDRESS, MS5611_CMD_PROM_READ_C1);
	My_I2C_ReadData(MS5611_ADDRESS, buffer, 2);
	CalibrationData->C1 = ((uint16_t)buffer[0] << 8)| buffer[1];
	
	My_I2C_SendCmd(MS5611_ADDRESS, MS5611_CMD_PROM_READ_C2);
	My_I2C_ReadData(MS5611_ADDRESS, buffer, 2);
	CalibrationData->C2 = ((uint16_t)buffer[0] << 8)| buffer[1];
	
	My_I2C_SendCmd(MS5611_ADDRESS, MS5611_CMD_PROM_READ_C3);
	My_I2C_ReadData(MS5611_ADDRESS, buffer, 2);
	CalibrationData->C3 = ((uint16_t)buffer[0] << 8)| buffer[1];
	
	My_I2C_SendCmd(MS5611_ADDRESS, MS5611_CMD_PROM_READ_C4);
	My_I2C_ReadData(MS5611_ADDRESS, buffer, 2);
	CalibrationData->C4 = ((uint16_t)buffer[0] << 8)| buffer[1];
	
	My_I2C_SendCmd(MS5611_ADDRESS, MS5611_CMD_PROM_READ_C5);
	My_I2C_ReadData(MS5611_ADDRESS, buffer, 2);
	CalibrationData->C5 = ((uint16_t)buffer[0] << 8)| buffer[1];
	
	My_I2C_SendCmd(MS5611_ADDRESS, MS5611_CMD_PROM_READ_C6);
	My_I2C_ReadData(MS5611_ADDRESS, buffer, 2);
	CalibrationData->C6 = ((uint16_t)buffer[0] << 8)| buffer[1];
}

/* CODEX BYPASS BEGIN: let the MCU access devices on MPU AUX_DA/AUX_CL.
 * Preserve unrelated bits; disable the MPU I2C master before enabling bypass.
 * The existing I2C API does not report errors; main.c verifies readback.
 */
static void MPU6050_EnableBypass(void)
{
    uint8_t value = 0; /* CODEX CHECK */

    My_I2C_ReadReg(MPU6050_ADDRESS, MPU6050_USER_CTRL, &value, 1);
    value &= (uint8_t)~MPU6050_I2C_MST_EN;
    My_I2C_WriteReg(MPU6050_ADDRESS, MPU6050_USER_CTRL, &value, 1);

    My_I2C_ReadReg(MPU6050_ADDRESS, MPU6050_INT_PIN_CFG, &value, 1);
    value |= MPU6050_I2C_BYPASS_EN;
    My_I2C_WriteReg(MPU6050_ADDRESS, MPU6050_INT_PIN_CFG, &value, 1);
}
/* CODEX BYPASS END */

void My_I2C_WriteReg(uint8_t SlaveAddress, uint8_t RegAddress, uint8_t *Buffer, int n)
{
	int i; /* CODEX CHECK: avoid uint8_t wrap at n=256. */
    /* CODEX CHECK: reject invalid buffers/lengths before bus access. */
    if (Buffer == 0 || n <= 0 || n > 256) { GY86_IOError = 1; return; }
	
	My_I2C_Start();
	My_I2C_SendByte((SlaveAddress << 1) | 0); 
	/* CODEX CHECK: stop this transaction on missing ACK. */
	if (My_I2C_ReceiveACK()) { GY86_IOError = 1; My_I2C_Stop(); return; }
	My_I2C_SendByte(RegAddress);
	/* CODEX CHECK: stop this transaction on missing ACK. */
	if (My_I2C_ReceiveACK()) { GY86_IOError = 1; My_I2C_Stop(); return; }
	
	for(i=0; i < n; i++)
	{
		My_I2C_SendByte(Buffer[i]);
		/* CODEX CHECK: stop this transaction on missing ACK. */
	if (My_I2C_ReceiveACK()) { GY86_IOError = 1; My_I2C_Stop(); return; }
	}
	My_I2C_Stop();
}


void My_I2C_ReadReg(uint8_t SlaveAddress, uint8_t RegAddress, uint8_t *Buffer, int n)
{
	int i; /* CODEX CHECK: avoid uint8_t wrap at n=256. */
    /* CODEX CHECK: reject invalid buffers/lengths before bus access. */
    if (Buffer == 0 || n <= 0 || n > 256) { GY86_IOError = 1; return; }
	
	My_I2C_Start();
	My_I2C_SendByte((SlaveAddress << 1) | 0);
	/* CODEX CHECK: stop this transaction on missing ACK. */
	if (My_I2C_ReceiveACK()) { GY86_IOError = 1; My_I2C_Stop(); return; }
	My_I2C_SendByte(RegAddress);
	/* CODEX CHECK: stop this transaction on missing ACK. */
	if (My_I2C_ReceiveACK()) { GY86_IOError = 1; My_I2C_Stop(); return; }
	My_I2C_Start();
	My_I2C_SendByte((SlaveAddress << 1) | 1); 
	/* CODEX CHECK: stop this transaction on missing ACK. */
	if (My_I2C_ReceiveACK()) { GY86_IOError = 1; My_I2C_Stop(); return; }
	for(i=0; i < n-1; i++)
	{
		Buffer[i] = My_I2C_ReceiveByte();
		My_I2C_SendACK(0);
	}
	Buffer[n-1] = My_I2C_ReceiveByte();
	My_I2C_SendACK(1);
	My_I2C_Stop();
}


void MPU6050_Init(void)
{
	uint8_t buffer_regValue = 0;
	My_I2C_Init();
	
	//配置电源管理寄存器
	buffer_regValue = 0x01;
	My_I2C_WriteReg(MPU6050_ADDRESS, MPU6050_PWR_MGMT_1, &buffer_regValue, 1);
	buffer_regValue = 0x00;
	My_I2C_WriteReg(MPU6050_ADDRESS, MPU6050_PWR_MGMT_2, &buffer_regValue, 1);
	
	//配置采样率分频、配置寄存器、陀螺仪(±2000 dps)、加速度计(±16g)满量程
	buffer_regValue = 0x09;
	My_I2C_WriteReg(MPU6050_ADDRESS, MPU6050_SMPLRT_DIV, &buffer_regValue, 1);
	buffer_regValue = 0x06;
	My_I2C_WriteReg(MPU6050_ADDRESS, MPU6050_CONFIG, &buffer_regValue, 1);
	buffer_regValue = 0x18;
	My_I2C_WriteReg(MPU6050_ADDRESS, MPU6050_GYRO_CONFIG, &buffer_regValue, 1);
	buffer_regValue = 0x18;
	My_I2C_WriteReg(MPU6050_ADDRESS, MPU6050_ACCEL_CONFIG, &buffer_regValue, 1);
    /* CODEX BYPASS BEGIN: must precede HMC5883L_Init in the application. */
    MPU6050_EnableBypass();
    /* CODEX BYPASS END */
	
	/* 等待传感器启动稳定，再允许调用者读取数据 */
    Delay_ms(100);
}

void HMC5883L_Init(void)
{
	uint8_t buffer_regValue = 0;
	My_I2C_Init();
	
	//配置CRA、CRB、MR
	buffer_regValue = 0x70;
	My_I2C_WriteReg(HMC5883L_ADDRESS, HMC5883L_CONFIG_A, &buffer_regValue, 1);
	buffer_regValue = 0x20;
	My_I2C_WriteReg(HMC5883L_ADDRESS, HMC5883L_CONFIG_B, &buffer_regValue, 1);
	buffer_regValue = 0x00;
	My_I2C_WriteReg(HMC5883L_ADDRESS, HMC5883L_MODE, &buffer_regValue, 1);
}

uint8_t MPU6050_GetID(void)
{
	uint8_t ID = 0; /* CODEX CHECK */
	My_I2C_ReadReg(MPU6050_ADDRESS, 0x75, &ID, 1);
	return ID;
}

uint8_t HMC5883L_ID_Verify(void)
{
	uint8_t ID[3] = {0}; /* CODEX CHECK */
	My_I2C_ReadReg(HMC5883L_ADDRESS, HMC5883L_ID_A, ID, 3);
	
	if((ID[0] == 'H') && 
	   (ID[1] == '4') &&
	   (ID[2] == '3')) return 1;
	else return 0;
}

void MPU6050_GetData(GY86_RawData_Typedef* GY86_data_raw)
{
	uint8_t buffer[14] = {0}; /* CODEX CHECK: defined on failed reads. */
	My_I2C_ReadReg(MPU6050_ADDRESS, MPU6050_ACCEL_XOUT_H, buffer, 14);
	
	GY86_data_raw->AccX = (int16_t)(((uint16_t)buffer[0] << 8) | buffer[1]);
	GY86_data_raw->AccY = (int16_t)(((uint16_t)buffer[2] << 8) | buffer[3]);
	GY86_data_raw->AccZ = (int16_t)(((uint16_t)buffer[4] << 8) | buffer[5]);
	GY86_data_raw->Temp_MPU = (int16_t)(((uint16_t)buffer[6] << 8) | buffer[7]);
	GY86_data_raw->GyroX = (int16_t)(((uint16_t)buffer[8] << 8) | buffer[9]);
	GY86_data_raw->GyroY = (int16_t)(((uint16_t)buffer[10] << 8) | buffer[11]);
	GY86_data_raw->GyroZ = (int16_t)(((uint16_t)buffer[12] << 8) | buffer[13]);
}

void HMC5883L_GetData(GY86_RawData_Typedef* GY86_data_raw)
{
	uint8_t buffer[6] = {0}; /* CODEX CHECK: defined on failed reads. */
	My_I2C_ReadReg(HMC5883L_ADDRESS,HMC5883L_XOUT_H, buffer, 6);
	
	GY86_data_raw->MagneticX = (int16_t)(((uint16_t)buffer[0] << 8) | buffer[1]);
	GY86_data_raw->MagneticZ = (int16_t)(((uint16_t)buffer[2] << 8) | buffer[3]);
	GY86_data_raw->MagneticY = (int16_t)(((uint16_t)buffer[4] << 8) | buffer[5]);
}

void MS5611_Init(void)
{
    My_I2C_Init();
	My_I2C_SendCmd(MS5611_ADDRESS, MS5611_CMD_RESET); //Reset
	Delay_ms(3);
	MS5611_PROM_Read(&MS5611_Calibration);
	
	//Codex: 反常数据，应返回错误
    if (MS5611_Calibration.C1 == 0 || MS5611_Calibration.C1 == 0xFFFF ||
        MS5611_Calibration.C2 == 0 || MS5611_Calibration.C2 == 0xFFFF ||
        MS5611_Calibration.C3 == 0 || MS5611_Calibration.C3 == 0xFFFF ||
        MS5611_Calibration.C4 == 0 || MS5611_Calibration.C4 == 0xFFFF ||
        MS5611_Calibration.C5 == 0 || MS5611_Calibration.C5 == 0xFFFF ||
        MS5611_Calibration.C6 == 0 || MS5611_Calibration.C6 == 0xFFFF)
        GY86_IOError = 1;
    /* CODEX CHECK END */
}

	
void MS5611_ADC_Read(GY86_RawData_Typedef* GY86_data_raw)
{
	uint8_t buffer[3] = {0}; /* CODEX CHECK: defined on failed reads. */
	
	//读D1--Digital pressure
	My_I2C_SendCmd(MS5611_ADDRESS, MS5611_CMD_CONVERT_D1_OSR4096);
	Delay_ms(10); /* CODEX CHECK: OSR4096 maximum conversion time is 9.04 ms. */
	My_I2C_SendCmd(MS5611_ADDRESS, MS5611_CMD_ADC_READ);
	My_I2C_ReadData(MS5611_ADDRESS, buffer, 3);
	GY86_data_raw->AirPressure = ((uint32_t)buffer[0] << 16) | ((uint32_t)buffer[1] << 8) | buffer[2];
	
	//读D2--Digital temprature
	My_I2C_SendCmd(MS5611_ADDRESS, MS5611_CMD_CONVERT_D2_OSR4096);
	Delay_ms(10); /* CODEX CHECK: OSR4096 maximum conversion time is 9.04 ms. */
	My_I2C_SendCmd(MS5611_ADDRESS, MS5611_CMD_ADC_READ);
	My_I2C_ReadData(MS5611_ADDRESS, buffer, 3);
	GY86_data_raw->Temp_MS = ((uint32_t)buffer[0] << 16) | ((uint32_t)buffer[1] << 8) | buffer[2];
}

void GY86_Init(void)
{
	MPU6050_Init();
	HMC5883L_Init();
	MS5611_Init();
}

void GY86_ReadRaw(GY86_RawData_Typedef* raw)
{
	MPU6050_GetData(raw);
	HMC5883L_GetData(raw);
	MS5611_ADC_Read(raw);
}	

void GY86_Convert(const GY86_RawData_Typedef* raw, GY86_Data_Typedef* data)
{
	//MS5611压强、温度计算中间参数
	int64_t dT, TEMP, OFF, SENS, P;
	//移位表示2的高次幂
	dT = (int64_t)raw->Temp_MS - (int64_t)MS5611_Calibration.C5 * (1LL << 8);
	TEMP = 2000 + dT * (int64_t)MS5611_Calibration.C6 / (1LL << 23);
	OFF = (int64_t)MS5611_Calibration.C2 * (1LL << 16) + (int64_t)MS5611_Calibration.C4 * dT / (1LL << 7);
	SENS = (int64_t)MS5611_Calibration.C1 * (1LL << 15) + (int64_t)MS5611_Calibration.C3 * dT / (1LL << 8);
	//后续可加入二阶温度补偿
	P = ((int64_t)raw->AirPressure * SENS / (1LL << 21) - OFF) / (1LL << 15);
	
	data->Pressure_Pa = (float)P;	// 0.01mba = 1Pa
	data->Temperature_MS_C = (float)TEMP / 100.0f;  //手册计算单位0.01C
	
	data->AccX_g = raw->AccX / 2048.0f;
	data->AccY_g = raw->AccY / 2048.0f;
	data->AccZ_g = raw->AccZ / 2048.0f;
	data->GyroX_dps = raw->GyroX / 16.4f;
	data->GyroY_dps = raw->GyroY / 16.4f;
	data->GyroZ_dps = raw->GyroZ / 16.4f;
	data->Temperature_MPU_C = ((raw->Temp_MPU + 521) / 340.f) + 35.0f;
	// 1 Gauss = 100 uT
	data->MagneticX_uT = (raw->MagneticX / 1090.0f) * 100;
	data->MagneticY_uT = (raw->MagneticY / 1090.0f) * 100;
	data->MagneticZ_uT = (raw->MagneticZ / 1090.0f) * 100;
}
