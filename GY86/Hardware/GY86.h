#ifndef __GY86_H
#define __GY86_H
#include "stm32f4xx.h"

typedef struct{
	int16_t AccX;
	int16_t AccY;
	int16_t AccZ;
	int16_t Temp_MPU;
	int16_t GyroX;
	int16_t GyroY;
	int16_t GyroZ;
	
	int16_t MagneticX;
	int16_t MagneticY;
	int16_t MagneticZ;
	
	int32_t AirPressure;
	int32_t Temp_MS;

} GY86_RawData_Typedef;

typedef struct {
    float AccX_g, AccY_g, AccZ_g;
    float GyroX_dps, GyroY_dps, GyroZ_dps; // 度/秒
    float MagneticX_uT, MagneticY_uT, MagneticZ_uT;
    float Temperature_MPU_C;

    float Pressure_Pa;
    float Temperature_MS_C;
	
} GY86_Data_Typedef;

void My_I2C_WriteReg(uint8_t SlaveAddress, uint8_t RegAddress, uint8_t *Buffer, int n);
void My_I2C_ReadReg(uint8_t SlaveAddress, uint8_t RegAddress, uint8_t *Buffer, int n);
void MPU6050_Init(void);
void HMC5883L_Init(void);
void MS5611_Init(void);
uint8_t MPU6050_GetID(void);
uint8_t HMC5883L_ID_Verify(void);
void MPU6050_GetData(GY86_RawData_Typedef* GY86_data_raw);
void HMC5883L_GetData(GY86_RawData_Typedef* GY86_data_raw);
void MS5611_ADC_Read(GY86_RawData_Typedef* GY86_data_raw);

//供外部调用的GY86函数

void GY86_Init(void);

/* 每组读-转换操作前先清除错误标志位，然后判断这组数据是否有误，0--NoError, 1--Error，数据应丢弃*/
void GY86_ClearError(void);
uint8_t GY86_GetError(void);

void GY86_ReadRaw(GY86_RawData_Typedef* raw);
void GY86_Convert(const GY86_RawData_Typedef* raw, GY86_Data_Typedef* data);

#endif
