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
	if (!hiic || !hiic->Instance) return;

	if(hiic->Instance == I2C1)
		RCC->APB1ENR1 |= RCC_APB1ENR1_I2C1EN;
	else if(hiic->Instance == I2C3)
		RCC->APB1ENR1 |= RCC_APB1ENR1_I2C3EN;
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

static void DMA_SetRequest(uint8_t channel, uint32_t request)
{
	uint32_t shift = (channel - 1U) * 4;
	uint32_t mask = 0xFU << shift;

	DMA1_CSELR->CSELR &= ~mask;
	DMA1_CSELR->CSELR |= (request << shift);
}

static void DMA_ConfigChannel(DMA_Channel_TypeDef *channel, uint32_t peripheral, bool tx)
{
	channel->CCR &= ~DMA_CCR_EN;
	channel->CCR = 0;
	channel->CPAR = peripheral;
    channel->CMAR = 0; // set before transmitting
    channel->CNDTR = 0; // set before transmitting
    channel->CCR = DMA_CCR_MINC |
                   DMA_CCR_TCIE |  	// Transfer complete interrupt enable
                   DMA_CCR_TEIE;	// Transfer error interrupt enable
    if(tx)
        channel->CCR |= DMA_CCR_DIR;
}

I2C_Status DMA_I2C_Init(I2C_Handle *hiic)
{
	if (!hiic || !hiic->Instance) return I2C_INVALID_PARAMETER;

    if(hiic->Instance == I2C1)
    {
        if(hiic->TxChannel != 6 || hiic->RxChannel != 7)
            return I2C_INVALID_PARAMETER;
    }
    else if(hiic->Instance == I2C3)
    {
        if(hiic->TxChannel != 2 || hiic->RxChannel != 3)
            return I2C_INVALID_PARAMETER;
    }
    else
    {
    	return I2C_INVALID_PARAMETER;
    }

	RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;
	(void)RCC->AHB1ENR;
	//tx channel
    DMA_SetRequest(hiic->TxChannel, 3);
    DMA_ConfigChannel(hiic->TxDMA, (uint32_t)&hiic->Instance->TXDR, true);

    //rx channel
    DMA_SetRequest(hiic->RxChannel, 3);
    DMA_ConfigChannel(hiic->RxDMA, (uint32_t)&hiic->Instance->RXDR, true);

    // clear all flags for both channels
    DMA1->IFCR = (0xFU << ((hiic->TxChannel - 1U) * 4U));
    DMA1->IFCR = (0xFU << ((hiic->RxChannel - 1U) * 4U));

    // disable dma-requests from i2c
    hiic->Instance->CR1 &= ~(I2C_CR1_TXDMAEN | I2C_CR1_RXDMAEN);

    hiic->State = I2C_STATE_READY;
    hiic->Error = I2C_OK;
    hiic->pData = NULL;
    hiic->Size = 0;

    return I2C_OK;
}

I2C_Status I2C_Write_DMA(I2C_Handle *hiic, uint8_t adr, uint8_t reg, uint8_t *data, uint8_t size)
{
	if(hiic == NULL || hiic->Instance == NULL ||hiic->TxDMA == NULL || data == NULL)
		return I2C_INVALID_PARAMETER;
	if(adr < 0x08 || adr > 0x77)
		return I2C_INVALID_ADDRESS;
	if(size == 0 || size > 254)
		return I2C_INVALID_PARAMETER;
	if(hiic->State != I2C_STATE_READY)
		return I2C_ERROR;

	I2C_Status status = I2C_OK;

	status = WaitFlag(hiic, I2C_ISR_BUSY, 0);
	if(status != I2C_OK)
		return status;

	// disable dma requests from i2c
    hiic->Instance->CR1 &= ~I2C_CR1_TXDMAEN;
    // disable dma channel before settings configuration
    hiic->TxDMA->CCR &= ~DMA_CCR_EN;
    //clear dma flags
    DMA1->IFCR = (0xFU << ((hiic->TxChannel - 1U) * 4U));

    //set buffer address and buffer size
	hiic->TxDMA->CMAR = (uint32_t)data;
	hiic->TxDMA->CNDTR = size;

	// save states
    hiic->pData = data;
    hiic->Size = size;
    hiic->State = I2C_STATE_TX_DMA;
    hiic->Error = I2C_OK;

    __DMB();

    //enable dma channel
	hiic->TxDMA->CCR = DMA_CCR_EN;

	// config i2c transaction
	hiic->Instance->CR2 = ((uint32_t)adr << 1) 	 		// address of slave device
						| (1U << I2C_CR2_NBYTES_Pos) 	// amount of bytes to transfer
						| I2C_CR2_AUTOEND
						| I2C_CR2_START;

	status = WaitFlag(hiic, I2C_ISR_TXIS, 1);

    if(status != I2C_OK)
    {
        hiic->Instance->CR1 &= ~I2C_CR1_TXDMAEN;
        hiic->TxDMA->CCR &= ~DMA_CCR_EN;

        DMA1->IFCR = (0xFU << ((hiic->TxChannel - 1U) * 4U));

        hiic->State = I2C_STATE_READY;
        hiic->Error = status;
        hiic->pData = NULL;
        hiic->Size = 0;

        return status;
    }
    //send register address
    hiic->Instance->TXDR = reg;
    //enable dma requests from i2c
    hiic->Instance->CR1 |= I2C_CR1_TXDMAEN;

	return I2C_OK;
}
I2C_Status I2C_Read_DMA(I2C_Handle *hiic, uint8_t adr, uint8_t reg, uint8_t *data, uint8_t size)
{
	return I2C_OK;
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

void I2C_DMA_Tx_IRQHandler(I2C_Handle *hiic)
{
    if(hiic == NULL || hiic->TxDMA == NULL)
        return;

    uint32_t tc_flag =
        1U << (4U * (hiic->TxChannel - 1U) + 1U);

    uint32_t te_flag =
        1U << (4U * (hiic->TxChannel - 1U) + 3U);

    uint32_t isr = DMA1->ISR;

    // Ошибка передачи DMA
    if(isr & te_flag)
    {
        DMA1->IFCR = 0xFU << (4U * (hiic->TxChannel - 1U));

        hiic->TxDMA->CCR &= ~DMA_CCR_EN;
        hiic->Instance->CR1 &= ~I2C_CR1_TXDMAEN;

        hiic->Error = I2C_ERROR;
        hiic->State = I2C_STATE_READY;
        hiic->pData = NULL;
        hiic->Size = 0;

        return;
    }

    // Передача DMA завершена
    if(isr & tc_flag)
    {
        DMA1->IFCR = tc_flag;

        hiic->TxDMA->CCR &= ~DMA_CCR_EN;
        hiic->Instance->CR1 &= ~I2C_CR1_TXDMAEN;

        hiic->DmaTxDone = true;
    }
}

//void DMA1_Channel6_IRQHandler(void)
//{
//    I2C_DMA_Tx_IRQHandler(&hi2c1);
//}
//
//void DMA1_Channel2_IRQHandler(void)
//{
//    I2C_DMA_Tx_IRQHandler(&hi2c3);
//}
