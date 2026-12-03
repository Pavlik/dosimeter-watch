/*
 * i2c_driver.c
 *
 *  Created on: Dec 3, 2026
 *      Author: Navumchyk
 */
#include "i2c_driver.h"

void I2c_Init(I2C_Handle *hiic)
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
	I2C1->TIMINGR = 0x10420F13;
	/* Включить аналоговый фильтр (по умолчанию включён, явно не отключаем) */
	/* I2C1->CR1 &= ~I2C_CR1_ANFOFF; */

	I2C1->CR1 |= I2C_CR1_PE;

}
