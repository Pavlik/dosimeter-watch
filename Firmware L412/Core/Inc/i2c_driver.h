/*
 * i2c_driver.h
 *
 *  Created on: Dec 3, 2026
 *      Author: Navumchyk
 */

#ifndef INC_I2C_DRIVER_H_
#define INC_I2C_DRIVER_H_

#include "stm32l4xx_hal.h"
#include "stm32l4xx.h"
#include <stdbool.h>

#define TIMEOUT 1000000UL

typedef struct
{
	I2C_TypeDef *Instance;
	uint32_t Timing; // 0x00200C28 24MHz


}I2C_Handle;

typedef enum
{
	I2С_ERROR = 0,
	I2C_OK,
	I2C_TIMEOUT,
	I2C_INVALID_ADDRESS,
	I2C_NACK,
	I2C_INVALID_PARAMETER

}I2C_Status;

void I2C_Init(I2C_Handle *hiic);
void I2C_DMA_EN(I2C_Handle *hiic);

void DMA_I2C_Init(I2C_Handle *hiic);

I2C_Status I2C_Read(I2C_Handle *hiic, uint8_t adr, uint8_t reg, uint8_t* data, uint8_t size);
uint8_t I2C_ReadReg(I2C_Handle *hiic, uint8_t adr, uint8_t reg);
I2C_Status I2C_Write(I2C_Handle *hiic, uint8_t adr, uint8_t reg, uint8_t* data, uint8_t size);
I2C_Status I2C_WriteReg(I2C_Handle *hiic, uint8_t adr, uint8_t reg, uint8_t value);

uint8_t I2C_Scan(I2C_Handle *hiic, uint8_t adr);


#endif /* INC_I2C_DRIVER_H_ */
