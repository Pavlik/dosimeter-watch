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

typedef struct
{
	I2C_TypeDef *Instance;


}I2C_Handle;

void I2C_Init();


#endif /* INC_I2C_DRIVER_H_ */
