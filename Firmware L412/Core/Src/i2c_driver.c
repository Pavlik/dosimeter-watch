/*
 * i2c_driver.c
 *
 *  Created on: Dec 3, 2026
 *      Author: Navumchyk
 */
#include "i2c_driver.h"

static bool I2C_WaitFlag( I2C_Handle *hiic, uint32_t Flag, uint32_t State)
{
	uint32_t timeout = TIMEOUT;
    while (((hiic->Instance->ISR & Flag) != 0U) == State)
    {
        if (timeout-- == 0)
        {
            return false;
        }
    }

    return true;
}

void I2C_Init(I2C_Handle *hiic)
{
	if(hiic->Instance == I2C1)
		RCC->APB1ENR1 |= RCC_APB1ENR1_I2C1EN;
	else if(hiic->Instance == I2C2)
		RCC->APB1ENR1 |= RCC_APB1ENR1_I2C2EN;
	else return;

    /* Отключить I2C перед настройкой */
	hiic->Instance->CR1 &= ~I2C_CR1_PE;

	/* Настройка TIMINGR (примерное значение для 100kHz при 16MHz, скорректируйте в соответствии с фактической частотой) */
	/* Формат: PRESC | SCLDEL | SDADEL | SCLH | SCLL */
	hiic->Instance->TIMINGR = hiic->Timing; // 24 MHz
	/* Включить аналоговый фильтр (по умолчанию включён, явно не отключаем) */
	/* I2C1->CR1 &= ~I2C_CR1_ANFOFF; */

	hiic->Instance->CR1 |= I2C_CR1_PE;
}

I2C_Callback I2C_Read_byte(I2C_Handle *hiic, uint8_t adr, uint16_t reg, uint8_t* data)
{
	if(adr >= 127)
		return I2C_INVALID_ADDRESS;

	while (hiic->Instance->ISR & I2C_ISR_BUSY); 		// busy == 0 - bus is free

	hiic->Instance->CR2 = ((uint32_t)adr << 1) 	 	// address of slave device
						| (1 << I2C_CR2_NBYTES_Pos); 	// amount of bytes to transfer

	hiic->Instance->CR2 |= I2C_CR2_START;

	while (!(hiic->Instance->ISR & I2C_ISR_TXIS));

	hiic->Instance->TXDR = reg;

	while (!(hiic->Instance->ISR & I2C_ISR_TC));

	hiic->Instance->CR2 =  ((uint32_t)adr << 1) | (1 << I2C_CR2_NBYTES_Pos) | I2C_CR2_RD_WRN | I2C_CR2_AUTOEND;

	hiic->Instance->CR2 |= I2C_CR2_START;

	while (!(hiic->Instance->ISR & I2C_ISR_RXNE));

	*data = (uint8_t)hiic->Instance->RXDR;

	while (!(hiic->Instance->ISR & I2C_ISR_STOPF));
	hiic->Instance->ICR = I2C_ICR_STOPCF;

	return I2C_OK;
}

static uint8_t WaitTXIS(I2C_TypeDef *i2c)
{
	uint32_t timeout = 10000;
    while(!(i2c->ISR & I2C_ISR_TXIS))
    {
        if(i2c->ISR & I2C_ISR_NACKF)
        {
           i2c->ICR = I2C_ICR_NACKCF;

           if(i2c->ISR & I2C_ISR_STOPF) // Чтобы не оставлять флаги висеть.
        	   i2c->ICR = I2C_ICR_STOPCF;
           return 0;
        }
       if(--timeout == 0)
    	   return 0;
    }
   return 1;
}

uint8_t I2C_ReadOneReg(I2C_Handle *hi2c, uint8_t addr, uint8_t reg)
{
	uint8_t data;
    while (hi2c->Instance->ISR & I2C_ISR_BUSY);

    hi2c->Instance->CR2 =
    						((uint32_t)addr << 1)
						| (1 << I2C_CR2_NBYTES_Pos);
    hi2c->Instance->CR2 |= I2C_CR2_START;
    if(!WaitTXIS(hi2c->Instance)) // проверка TXIS
    	return 0;
    hi2c->Instance->TXDR = reg;
    while (!(hi2c->Instance->ISR & I2C_ISR_TC));
    hi2c->Instance->CR2 =
						  (addr << 1)
						| (1 << I2C_CR2_NBYTES_Pos)
						| I2C_CR2_RD_WRN
						| I2C_CR2_AUTOEND;
    hi2c->Instance->CR2 |= I2C_CR2_START;
    while (!(hi2c->Instance->ISR & I2C_ISR_RXNE));
    data = hi2c->Instance->RXDR;
    while (!(hi2c->Instance->ISR & I2C_ISR_STOPF));
    hi2c->Instance->ICR = I2C_ICR_STOPCF;
    return data;
}
