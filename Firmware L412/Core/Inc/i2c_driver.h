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

typedef enum
{
	I2C_OK = 0,
	I2C_ERROR,
	I2C_TIMEOUT,
	I2C_INVALID_ADDRESS,
	I2C_NACK,
	I2C_INVALID_PARAMETER,
	I2C_BUSY

}I2C_Status;

typedef enum
{
    I2C_STATE_READY = 0,
    I2C_STATE_TX_DMA,
    I2C_STATE_RX_DMA
} I2C_State;

typedef struct
{
    // Hardware configuration
    I2C_TypeDef *Instance;
    uint32_t Timing;

    DMA_Channel_TypeDef *TxDMA;
    DMA_Channel_TypeDef *RxDMA;

    uint8_t TxChannel;
    uint8_t RxChannel;

    // Driver state
    volatile I2C_State State;
    volatile I2C_Status Error;

    // DMA transfer data
    uint8_t *pData;
    uint8_t Size; //without reg address

    volatile bool DmaTxDone;

} I2C_Handle;

void I2C_Init(I2C_Handle *hiic);

I2C_Status  DMA_I2C_Init(I2C_Handle *hiic);

I2C_Status I2C_Read(I2C_Handle *hiic, uint8_t adr, uint8_t reg, uint8_t* data, uint8_t size);
uint8_t I2C_ReadReg(I2C_Handle *hiic, uint8_t adr, uint8_t reg);
I2C_Status I2C_Write(I2C_Handle *hiic, uint8_t adr, uint8_t reg, uint8_t* data, uint8_t size);
I2C_Status I2C_WriteReg(I2C_Handle *hiic, uint8_t adr, uint8_t reg, uint8_t value);

I2C_Status I2C_Write_DMA(I2C_Handle *hiic, uint8_t adr, uint8_t reg, uint8_t *data, uint8_t size);
I2C_Status I2C_Read_DMA(I2C_Handle *hiic, uint8_t adr, uint8_t reg, uint8_t *data, uint8_t size);

uint8_t I2C_Scan(I2C_Handle *hiic, uint8_t adr);

void I2C_DMA_Tx_IRQHandler(I2C_Handle *hiic);
//void I2C_DMA_IRQHandler(I2C_Handle *hiic);
//void I2C_EV_IRQHandler(I2C_Handle *hiic);
//void I2C_ER_IRQHandler(I2C_Handle *hiic);


#endif /* INC_I2C_DRIVER_H_ */
