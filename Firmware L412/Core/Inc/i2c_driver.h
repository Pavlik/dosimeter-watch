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
	I2C_TXIS_ERROR,
	I2C_TC_ERROR,
	I2C_RXNE_ERROR

}I2C_Callback;

void I2C_Init(I2C_Handle *hiic);
uint8_t I2C_ReadOneReg(I2C_Handle *hi2c, uint8_t addr, uint8_t reg);


#endif /* INC_I2C_DRIVER_H_ */
