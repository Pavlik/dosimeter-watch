/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "uart_transmit.h"
#include "i2c_driver.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
volatile uint8_t tim16_it_flag = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */



/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  /* USER CODE BEGIN 2 */

 	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN
 				 | RCC_AHB2ENR_GPIOBEN;


 	/*GPIO SYSTEM LED CONFIG START*/

 	GPIOA->MODER &= ~GPIO_MODER_MODE3;
 	GPIOA->MODER |= GPIO_MODER_MODE3_0; //|= (1Ul << GPIO_MODER_MODE3_Pos);

 	/*GPIO SYSTEM LED CONFIG END*/

 	/*TIM16 CONFIG START*/

 	RCC->APB2ENR |= RCC_APB2ENR_TIM16EN;

 	TIM16->PSC = 24000-1;
 	TIM16->ARR = 1000-1;
 	TIM16->CNT = 0;

 	TIM16->DIER |= TIM_DIER_UIE;
 	NVIC_SetPriority(TIM1_UP_TIM16_IRQn, 0);
 	NVIC_EnableIRQ(TIM1_UP_TIM16_IRQn);

 	TIM16->CR1 |= TIM_CR1_CEN;

 	/*TIM16 CONFIG END*/

 	/*GPIO UART RX/TX PA9-PA10 CONFIG START*/

 	 GPIOA->MODER &= ~GPIO_MODER_MODE10;
 	 GPIOA->MODER |= GPIO_MODER_MODE10_1; // 10 - af
 	 GPIOA->MODER &= ~GPIO_MODER_MODE9;
 	 GPIOA->MODER |= GPIO_MODER_MODE9_1; // 10 - af

 	 GPIOA->AFR[1] |= (7UL << GPIO_AFRH_AFSEL10_Pos) | (7UL << GPIO_AFRH_AFSEL9_Pos); // set PA9 and PA10 as AF7

 	/*GPIO UART RX/TX PA9-PA10 CONFIG END*/

 	/*UART1 CONFIG START*/

 	 RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
 	 RCC->CCIPR &= ~RCC_CCIPR_USART1SEL;
 	 USART1->CR1 &= ~USART_CR1_UE;

 	 /*Baudrate = 115200* BRR = 24000000 / 115200 = 208.33*/

 	 USART1->BRR = 208;

 	 USART1->CR1 = USART_CR1_TE | USART_CR1_RE; // ENABLE UART1 RX/TX
 	 USART1->CR1 |= USART_CR1_UE; // ENABLE UART1

 	uart_send_init();
 	char buf[64] = {0,};
 	/*UART1 CONFIG END*/

 	/*GPIO I2C1 SCL - PB6/SDA - PB7 CONFIG START*/

 	 GPIOB->MODER &= ~GPIO_MODER_MODE6;
 	 GPIOB->MODER |= GPIO_MODER_MODE6_1; // 10 - af
 	 GPIOB->OTYPER |= GPIO_OTYPER_OT6;


 	 GPIOB->MODER &= ~GPIO_MODER_MODE7;
 	 GPIOB->MODER |= GPIO_MODER_MODE7_1; // 10 - af
 	 GPIOB->OTYPER |= GPIO_OTYPER_OT7;



 	 GPIOB->AFR[0] |= (4UL << GPIO_AFRL_AFSEL6_Pos) | (4UL << GPIO_AFRL_AFSEL7_Pos); // set PB6 and PB7 as AF4

 	/*GPIO I2C1 SCL - PB6/SDA - PB7 CONFIG END*/


 	I2C_Handle i2c1 =
 	{
 		.Instance = I2C1,
 		.Timing = 0x00200C28,

		.TxDMA = DMA1_Channel6,
		.RxDMA = DMA1_Channel7,

		.TxChannel = 6,
		.RxChannel = 7,
 	};

 	uint8_t error;
 	uint8_t data;

 	I2C_Init(&i2c1);
 	DMA_I2C_Init(&i2c1);

 	//I2C_Read_byte(&i2c1, 0x78, 0xd0, &id_data);
 	uint8_t adr;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

	  if(tim16_it_flag)
	  {
		 tim16_it_flag = 0;
		 snprintf(buf, sizeof(buf),  "-----------------\n");
		 uart_send_string_it(buf);

		 for(int i = 0x08; i < 0x78; i++)
		 {
			 adr = I2C_Scan(&i2c1, i);
			 if(adr != 0xFF)
			 {
				 snprintf(buf, sizeof(buf),  "Found address is 0x%X\n", adr);
				 uart_send_string_it(buf);
			 }
		 }

		 error = I2C_Write(&i2c1, 0x76, 0xE0, 0x0, 1);
		 if(error == I2C_OK)
			 snprintf(buf, sizeof(buf),  "Reset was written\n");
		 else
			 snprintf(buf, sizeof(buf),  "Error %d\n", error);
		 uart_send_string_it(buf);

		 error = I2C_Read(&i2c1, 0x76, 0xd0, &data, 1);
		 if(error == I2C_OK)
			 snprintf(buf, sizeof(buf),  "ID is 0x%X\n", data);
		 else
			 snprintf(buf, sizeof(buf),  "Error %d\n", error);
		 uart_send_string_it(buf);
	  }

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 9;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV4;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV6;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
/* USER CODE BEGIN MX_GPIO_Init_1 */
/* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();

/* USER CODE BEGIN MX_GPIO_Init_2 */
/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void TIM1_UP_TIM16_IRQHandler(void)

{
    if (TIM16->SR & TIM_SR_UIF) {
        TIM16->SR &= ~TIM_SR_UIF; // Сброс флага

        tim16_it_flag = 1;

        GPIOA->ODR ^= GPIO_ODR_OD3;// Ваш код

    }
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
