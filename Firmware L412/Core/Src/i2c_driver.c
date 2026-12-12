/*
 * i2c_driver.c
 *
 *  Created on: Dec 3, 2026
 *      Author: Navumchyk
 */
#include "i2c_driver.h"

static I2C_Status WaitFlag(I2C_Handle *hiic, uint32_t Flag, bool State)
{
	uint32_t timeout = TIMEOUT;
    while (!!(hiic->Instance->ISR & Flag) != State)
    {
        if(hiic->Instance->ISR & I2C_ISR_NACKF) // if catch NACKF
        {
        	hiic->Instance->ICR = I2C_ICR_NACKCF | I2C_ICR_STOPCF;
        	return I2C_NACK; // return nackf error
        }
        if (timeout-- == 0)
        {
            hiic->Instance->ICR = I2C_ICR_STOPCF;  /* чтобы не оставлять «висящий» STOPF */
            return I2C_TIMEOUT;
        }
    }
    if(hiic->Instance->ISR & I2C_ISR_NACKF)
    {
        hiic->Instance->ICR =
                I2C_ICR_NACKCF |
                I2C_ICR_STOPCF;

        return I2C_NACK;
    }
    return I2C_OK;
}

void I2C_Init(I2C_Handle *hiic)
{
	if (hiic == NULL || hiic->Instance == NULL) return;

	if(hiic->Instance == I2C1)
		RCC->APB1ENR1 |= RCC_APB1ENR1_I2C1EN;
	else if(hiic->Instance == I2C2)
		RCC->APB1ENR1 |= RCC_APB1ENR1_I2C2EN;
	else return;

	(void)RCC->APB1ENR1;   /* барьер: гарантирует, что тактирование включено */

    /* Отключить I2C перед настройкой */
	hiic->Instance->CR1 &= ~I2C_CR1_PE;

	/* Настройка TIMINGR (примерное значение для 100kHz при 16MHz, скорректируйте в соответствии с фактической частотой) */
	/* Формат: PRESC | SCLDEL | SDADEL | SCLH | SCLL */
	hiic->Instance->TIMINGR = hiic->Timing;
	/* Включить аналоговый фильтр (по умолчанию включён, явно не отключаем) */
	/* I2C1->CR1 &= ~I2C_CR1_ANFOFF; */

	hiic->Instance->CR1 |= I2C_CR1_PE;

	hiic->Instance->CR2 = 0;
	hiic->Instance->ICR = 0xFFFFFFFF;
	__DSB();
}

void I2C_DMA_EN(I2C_Handle *hiic)
{
	hiic->Instance->CR1 |= I2C_CR1_TXDMAEN;
	hiic->Instance->CR1 |= I2C_CR1_RXDMAEN;
}

void DMA_I2C_Init(I2C_Handle *hiic)
{
	RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;

	//CH6 - I2C1_TX
	DMA1_CSELR->CSELR &= ~DMA_CSELR_C6S;
	DMA1_CSELR->CSELR |= (0x3U << DMA_CSELR_C6S_Pos);
	DMA1_Channel6->CCR = 0;
	//MSIZE and PSIXE = 00 - 8 bits;
	//DMA_CCR_PINC = 0 - pheripheral increment disable
	//DMA_MODE = 0 - normal
	DMA1_Channel6->CPAR = (uint32_t)&hiic->Instance->TXDR; // where to transmit
	DMA1_Channel6->CCR |= DMA_CCR_MINC | DMA_CCR_DIR; // minc = 1 - memory incriment enable, dir = 1 - read from memory

	//CH7 - I2C1_RX
	DMA1_CSELR->CSELR &= ~DMA_CSELR_C7S;
	DMA1_CSELR->CSELR |= (0x3U << DMA_CSELR_C7S_Pos);
	DMA1_Channel7->CCR = 0;
	//MSIZE and PSIXE = 00 - 8 bits;
	//DMA_CCR_PINC = 0 - pheripheral increment disable
	//DIR = 0 - transmit to memory
	//DMA_CCR_PINC = 0 - pheripheral increment disable
	//DMA_Mode = 0 - normal
	DMA1_Channel7->CPAR = (uint32_t)&hiic->Instance->RXDR; // receive from
	DMA1_Channel7->CCR |= DMA_CCR_MINC; // minc = 1 - memory incriment enable
}

I2C_Status I2C_Read(I2C_Handle *hiic, uint8_t adr, uint8_t reg, uint8_t* data, uint8_t size)
{
	if (adr < 0x08 || adr > 0x77)			return I2C_INVALID_ADDRESS;
	if (!hiic || !hiic->Instance || !data) 	return I2C_INVALID_PARAMETER;
	if (size == 0 || size > 254) 			return I2C_INVALID_PARAMETER;

	I2C_Status flag_stat = I2C_OK;
	hiic->Instance->ICR = I2C_ICR_STOPCF | I2C_ICR_NACKCF;

	flag_stat = WaitFlag(hiic, I2C_ISR_BUSY, 0);
	if(flag_stat != I2C_OK)
		return flag_stat;

	// WRITE REGISTER ADDRESS

	hiic->Instance->CR2 = ((uint32_t)adr << 1) 	 		// address of slave device
						| (1U << I2C_CR2_NBYTES_Pos) 	// amount of bytes to transfer
						| I2C_CR2_START;

	flag_stat = WaitFlag(hiic, I2C_ISR_TXIS, 1);
	if(flag_stat != I2C_OK)
		return flag_stat;

	hiic->Instance->TXDR = reg;

	flag_stat = WaitFlag(hiic, I2C_ISR_TC, 1); // only if autoend == 0
	if(flag_stat != I2C_OK)
		return flag_stat;

	//REPEATED START + READ

	hiic->Instance->CR2 = ((uint32_t)adr << 1)
						| ((uint32_t)size << I2C_CR2_NBYTES_Pos)
						| I2C_CR2_RD_WRN
						| I2C_CR2_AUTOEND
						| I2C_CR2_START;

    for(uint8_t i = 0; i < size; i++)
    {
    	flag_stat = WaitFlag(hiic, I2C_ISR_RXNE, 1);
    	if(flag_stat != I2C_OK)
    		return flag_stat;
        data[i] = (uint8_t)hiic->Instance->RXDR;
    }

	flag_stat = WaitFlag(hiic, I2C_ISR_STOPF, 1);
	if(flag_stat != I2C_OK)
		return flag_stat;

	hiic->Instance->ICR = I2C_ICR_STOPCF;

	return I2C_OK;
}

uint8_t I2C_ReadReg(I2C_Handle *hiic, uint8_t adr, uint8_t reg)
{
	uint8_t data;
	if(I2C_Read(hiic, adr, reg, &data, 1) != I2C_OK)
		return 0;
	return data;
}

I2C_Status I2C_Write(I2C_Handle *hiic, uint8_t adr, uint8_t reg, uint8_t* data, uint8_t size)
{
	if (adr < 0x08 || adr > 0x77)			return I2C_INVALID_ADDRESS;
	if (!hiic || !hiic->Instance || !data) 	return I2C_INVALID_PARAMETER;
	if (size == 0 || size > 254) 			return I2C_INVALID_PARAMETER;

	I2C_Status flag_stat = I2C_OK;
	hiic->Instance->ICR = I2C_ICR_STOPCF | I2C_ICR_NACKCF;

	flag_stat = WaitFlag(hiic, I2C_ISR_BUSY, 0);
	if(flag_stat != I2C_OK)
		return flag_stat;

	hiic->Instance->CR2 = ((uint32_t)adr << 1)
						| ((size + 1) << I2C_CR2_NBYTES_Pos)
						| I2C_CR2_AUTOEND
						| I2C_CR2_START;

	flag_stat = WaitFlag(hiic, I2C_ISR_TXIS, 1);
	if(flag_stat != I2C_OK)
		return flag_stat;

	hiic->Instance->TXDR = reg;

    for(uint8_t i = 0; i < size; i++)
    {
    	flag_stat = WaitFlag(hiic, I2C_ISR_TXIS, 1);
    	if(flag_stat != I2C_OK)
    		return flag_stat;
    	hiic->Instance->TXDR = (uint32_t)data[i];
    }
	flag_stat = WaitFlag(hiic, I2C_ISR_STOPF, 1);
	if(flag_stat != I2C_OK)
		return flag_stat;
	hiic->Instance->ICR = I2C_ICR_STOPCF;
	return I2C_OK;
}

I2C_Status I2C_WriteReg(I2C_Handle *hiic, uint8_t adr, uint8_t reg, uint8_t value)
{
    return I2C_Write(hiic, adr, reg, &value, 1);
}

uint8_t I2C_Scan(I2C_Handle *hiic, uint8_t adr)
{
	if (adr < 0x08 || adr > 0x77)
		return 0xFF;

	if (hiic == NULL || hiic->Instance == NULL)
		return 0xFF;

	I2C_Status flag_stat = I2C_OK;
	hiic->Instance->ICR = I2C_ICR_STOPCF | I2C_ICR_NACKCF;

	flag_stat = WaitFlag(hiic, I2C_ISR_BUSY, 0);
	if(flag_stat != I2C_OK)
		return 0xFF;

	hiic->Instance->CR2 = ((uint32_t)adr << 1)
						| I2C_CR2_AUTOEND
						| I2C_CR2_START;

	flag_stat = WaitFlag(hiic, I2C_ISR_STOPF, 1);
	if(flag_stat != I2C_OK)
		return 0xFF;
	hiic->Instance->ICR = I2C_ICR_STOPCF;

	return adr;
}
