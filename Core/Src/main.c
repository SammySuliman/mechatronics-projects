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
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
// LCD Pins
// LCD Pins
#define RS_Port GPIOA
#define RS_Pin GPIO_PIN_4
#define EN_Port GPIOB
#define EN_Pin GPIO_PIN_1

// CORRECTED PINS:
#define D4_Port GPIOB      // Was previously GPIOA
#define D4_Pin GPIO_PIN_4  // Was previously GPIO_PIN_3
#define D5_Port GPIOA      // Was previously GPIOB
#define D5_Pin GPIO_PIN_3  // Was previously GPIO_PIN_4

#define D6_Port GPIOB
#define D6_Pin GPIO_PIN_0
#define D7_Port GPIOD
#define D7_Pin GPIO_PIN_14

// Ultrasonic Pins
#define TRIG_PORT GPIOA
#define TRIG_PIN GPIO_PIN_7
#define ECHO_PORT GPIOA
#define ECHO_PIN GPIO_PIN_6
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
TIM_HandleTypeDef htim3;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM3_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// Delay function using TIM3 (1 tick = 1 microsecond)
void delay_us (uint16_t us)
{
    __HAL_TIM_SET_COUNTER(&htim3,0);
    while (__HAL_TIM_GET_COUNTER(&htim3) < us);
}

// Write half byte (4 bits) to the LCD
void lcd_send_half(uint8_t data)
{
    HAL_GPIO_WritePin(D4_Port, D4_Pin, (data & 0x01) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(D5_Port, D5_Pin, (data & 0x02) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(D6_Port, D6_Pin, (data & 0x04) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(D7_Port, D7_Pin, (data & 0x08) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

// Send Command to LCD
void lcd_send_cmd(uint8_t cmd)
{
    HAL_GPIO_WritePin(RS_Port, RS_Pin, GPIO_PIN_RESET);
    lcd_send_half(cmd >> 4);
    HAL_GPIO_WritePin(EN_Port, EN_Pin, GPIO_PIN_SET);
    delay_us(500);
    HAL_GPIO_WritePin(EN_Port, EN_Pin, GPIO_PIN_RESET);
    delay_us(500);
    lcd_send_half(cmd & 0x0F);
    HAL_GPIO_WritePin(EN_Port, EN_Pin, GPIO_PIN_SET);
    delay_us(500);
    HAL_GPIO_WritePin(EN_Port, EN_Pin, GPIO_PIN_RESET);
    delay_us(20000);
}

// Send Data to LCD
void lcd_send_data(uint8_t data)
{
    HAL_GPIO_WritePin(RS_Port, RS_Pin, GPIO_PIN_SET);
    lcd_send_half(data >> 4);
    HAL_GPIO_WritePin(EN_Port, EN_Pin, GPIO_PIN_SET);
    delay_us(50);
    HAL_GPIO_WritePin(EN_Port, EN_Pin, GPIO_PIN_RESET);
    delay_us(50);
    lcd_send_half(data & 0x0F);
    HAL_GPIO_WritePin(EN_Port, EN_Pin, GPIO_PIN_SET);
    delay_us(50);
    HAL_GPIO_WritePin(EN_Port, EN_Pin, GPIO_PIN_RESET);
    delay_us(50);
}

// Initialize the LCD in 4-bit Mode
// Initialize the LCD in 4-bit Mode
void lcd_init(void)
{
    // 1. Wait for power up (>15ms required by datasheet)
    HAL_Delay(50);

    // Set RS low for commands
    HAL_GPIO_WritePin(RS_Port, RS_Pin, GPIO_PIN_RESET);

    // 2. Initialization sequence in 8-bit mode (send only 1 nibble, pulse E once)
    lcd_send_half(0x03);
    HAL_GPIO_WritePin(EN_Port, EN_Pin, GPIO_PIN_SET);
    delay_us(50);
    HAL_GPIO_WritePin(EN_Port, EN_Pin, GPIO_PIN_RESET);
    HAL_Delay(5); // Wait > 4.1ms required by datasheet

    lcd_send_half(0x03);
    HAL_GPIO_WritePin(EN_Port, EN_Pin, GPIO_PIN_SET);
    delay_us(50);
    HAL_GPIO_WritePin(EN_Port, EN_Pin, GPIO_PIN_RESET);
    delay_us(200); // Wait > 100us required by datasheet

    lcd_send_half(0x03);
    HAL_GPIO_WritePin(EN_Port, EN_Pin, GPIO_PIN_SET);
    delay_us(50);
    HAL_GPIO_WritePin(EN_Port, EN_Pin, GPIO_PIN_RESET);
    delay_us(200);

    // 3. Switch to 4-bit mode (send 0x02 as a single nibble)
    lcd_send_half(0x02);
    HAL_GPIO_WritePin(EN_Port, EN_Pin, GPIO_PIN_SET);
    delay_us(50);
    HAL_GPIO_WritePin(EN_Port, EN_Pin, GPIO_PIN_RESET);
    delay_us(200);

    // 4. NOW the LCD is in 4-bit mode. We can use standard 2-nibble commands safely.
    lcd_send_cmd(0x28); // 4-bit mode, 2 lines, 5x8 font
    lcd_send_cmd(0x08); // Display off
    lcd_send_cmd(0x01); // Clear display
    HAL_Delay(3);       // Clear display is VERY slow, needs > 2ms
    lcd_send_cmd(0x06); // Increment cursor automatically
    lcd_send_cmd(0x0C); // Display on, cursor off
}

// Set cursor position (row 0-1, col 0-15)
void lcd_put_cur(int row, int col)
{
    switch (row) {
        case 0: col |= 0x80; break;
        case 1: col |= 0xC0; break;
    }
    lcd_send_cmd(col);
}

// Send a string of characters to the LCD
void lcd_send_string(char *str)
{
    while (*str) lcd_send_data(*str++);
}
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
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */
  // Ensure PA6 (Echo) is set as an Input (in case it wasn't set in CubeMX)
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pin = ECHO_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(ECHO_PORT, &GPIO_InitStruct);

    // Start TIM3 for microsecond delays and measurement
  HAL_TIM_Base_Start(&htim3);

    // Initialize and test LCD
  HAL_Delay(500);
  lcd_init();
  lcd_put_cur(0, 0);
  lcd_send_string("Sensor Boot...");
  HAL_Delay(1000);
  lcd_send_cmd(0x01); // Clear LCDf';
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  // 1. Send 10us Trigger Pulse
	  HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_SET);
	  delay_us(10);
	  HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_RESET);

	  // 16-BIT for the raw timer ticks!
	  uint16_t start_tick = __HAL_TIM_GET_COUNTER(&htim3);

	  // 2. Wait for Echo to go high (Cast the subtraction to uint16_t)
	  while (HAL_GPIO_ReadPin(ECHO_PORT, ECHO_PIN) == GPIO_PIN_RESET) {
	      if ((uint16_t)(__HAL_TIM_GET_COUNTER(&htim3) - start_tick) > 50000) break;
	  }

	  // 3. Record start time
	  uint16_t val1 = __HAL_TIM_GET_COUNTER(&htim3);

	  // 4. Wait for Echo to go low
	  while (HAL_GPIO_ReadPin(ECHO_PORT, ECHO_PIN) == GPIO_PIN_SET) {
	      if ((uint16_t)(__HAL_TIM_GET_COUNTER(&htim3) - val1) > 50000) break;
	  }

	  // 5. Record end time
	  uint16_t val2 = __HAL_TIM_GET_COUNTER(&htim3);

	  // 32-BIT for your calculations so %lu in sprintf works!
	  uint32_t response_time = 0;
	  uint32_t distance = 0;

	  // Calculate response time safely
	  if ((uint16_t)(val2 - val1) < 49000) {
	      response_time = (uint16_t)(val2 - val1);
	      distance = response_time * 343 / 20000;
	  } else {
	      response_time = 0;
	      distance = 0;
	  }

	  // 8. Update LCD display
	  char buf[32];

	  lcd_put_cur(0, 0);
	  sprintf(buf, "Dist: %lu cm   ", distance);
	  lcd_send_string(buf);

	  lcd_put_cur(1, 0);
	  sprintf(buf, "Time: %lu us   ", response_time);
	  lcd_send_string(buf);
    }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.MSICalibrationValue = 0;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_6;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_MSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 40;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_IC_InitTypeDef sConfigIC = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 79;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 65535;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_IC_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigIC.ICPolarity = TIM_INPUTCHANNELPOLARITY_RISING;
  sConfigIC.ICSelection = TIM_ICSELECTION_DIRECTTI;
  sConfigIC.ICPrescaler = TIM_ICPSC_DIV1;
  sConfigIC.ICFilter = 0;
  if (HAL_TIM_IC_ConfigChannel(&htim3, &sConfigIC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */
  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_7, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_14|GPIO_PIN_4, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_RESET);

  /*Configure GPIO pins : PA3 PA4 PA7 */
  GPIO_InitStruct.Pin = GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PB0 PB1 PB14 PB4 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_14|GPIO_PIN_4;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PD14 */
  GPIO_InitStruct.Pin = GPIO_PIN_14;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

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
#ifdef USE_FULL_ASSERT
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
