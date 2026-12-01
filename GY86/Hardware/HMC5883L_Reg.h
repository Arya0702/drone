#ifndef __HMC5883L_REG_H
#define __HMC5883L_REG_H

/* 7-bit I2C slave address; My_I2C_ReadReg shifts it left by one bit. */
#define HMC5883L_ADDRESS          0x1E

/* Configuration and mode registers */
#define HMC5883L_CONFIG_A         0x00
#define HMC5883L_CONFIG_B         0x01
#define HMC5883L_MODE             0x02

/* Output order in a six-byte burst: X, Z, Y */
#define HMC5883L_XOUT_H           0x03
#define HMC5883L_XOUT_L           0x04
#define HMC5883L_ZOUT_H           0x05
#define HMC5883L_ZOUT_L           0x06
#define HMC5883L_YOUT_H           0x07
#define HMC5883L_YOUT_L           0x08

#define HMC5883L_STATUS           0x09

/* Identification bytes at these addresses read as 'H', '4', '3'. */
#define HMC5883L_ID_A             0x0A
#define HMC5883L_ID_B             0x0B
#define HMC5883L_ID_C             0x0C

#endif /* __HMC5883L_REG_H */
