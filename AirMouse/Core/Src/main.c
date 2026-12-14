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
#include "usb_device.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "usbd_hid.h"
#include <stdlib.h>
#include <math.h>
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
I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim2;

/* USER CODE BEGIN PV */
extern USBD_HandleTypeDef hUsbDeviceFS;

uint8_t bmi160_chip_id = 0;
HAL_StatusTypeDef i2c_status = HAL_ERROR;

uint8_t cmd_acc_norm = 0x11;
uint8_t cmd_gyr_norm = 0x15;
uint8_t gyr_range_500 = 0x02; // Zakres +-500 deg/s (precyzyjniejszy pod myszkę)
uint8_t raw_data[12];

int16_t gx = 0, gy = 0, gz = 0;
int16_t ax = 0, ay = 0, az = 0;
int32_t gx_offset = 0, gy_offset = 0, gz_offset = 0;
float roll_rad = 0.0f;

// Ramka USB HID Mouse: [0]=przyciski, [1]=dx, [2]=dy, [3]=scroll
uint8_t hid_mouse_report[4] = {0, 0, 0, 0};
volatile uint8_t anti_jitter_locked = 0;
volatile uint32_t last_exti_lpm = 0;
volatile uint32_t last_exti_ppm = 0;
uint8_t prev_buttons = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM2_Init(void);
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
  MX_I2C1_Init();
  MX_USB_DEVICE_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
  __HAL_TIM_CLEAR_FLAG(&htim2, TIM_FLAG_UPDATE);
  HAL_Delay(100);
    i2c_status = HAL_I2C_Mem_Read(&hi2c1, (0x68 << 1), 0x00, I2C_MEMADD_SIZE_8BIT, &bmi160_chip_id, 1, 100);

    if (i2c_status == HAL_OK && bmi160_chip_id == 0xD1)
    {
        HAL_I2C_Mem_Write(&hi2c1, (0x68 << 1), 0x7E, I2C_MEMADD_SIZE_8BIT, &cmd_acc_norm, 1, 100);
        HAL_Delay(10);
        HAL_I2C_Mem_Write(&hi2c1, (0x68 << 1), 0x7E, I2C_MEMADD_SIZE_8BIT, &cmd_gyr_norm, 1, 100);
        HAL_Delay(100);
        HAL_I2C_Mem_Write(&hi2c1, (0x68 << 1), 0x43, I2C_MEMADD_SIZE_8BIT, &gyr_range_500, 1, 100);
        HAL_Delay(10);

        // Kalibracja zera (200 próbek w bezruchu = ok. 1 sekunda; dioda świeci ciągle)
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);
        int32_t sum_x = 0, sum_y = 0, sum_z = 0;
        for (int i = 0; i < 200; i++)
        {
            if (HAL_I2C_Mem_Read(&hi2c1, (0x68 << 1), 0x0C, I2C_MEMADD_SIZE_8BIT, raw_data, 6, 100) == HAL_OK)
            {
                sum_x += (int16_t)((raw_data[1] << 8) | raw_data[0]);
                sum_y += (int16_t)((raw_data[3] << 8) | raw_data[2]);
                sum_z += (int16_t)((raw_data[5] << 8) | raw_data[4]);
            }
            HAL_Delay(5);
        }
        gx_offset = sum_x / 200;
        gy_offset = sum_y / 200;
        gz_offset = sum_z / 200;
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
    }
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
		if (i2c_status == HAL_OK && bmi160_chip_id == 0xD1)
		{
			if (HAL_I2C_Mem_Read(&hi2c1, (0x68 << 1), 0x0C, I2C_MEMADD_SIZE_8BIT, raw_data, 12, 100) == HAL_OK)
			{
				gx = (int16_t)((raw_data[1] << 8) | raw_data[0]) - (int16_t)gx_offset;
				gy = (int16_t)((raw_data[3] << 8) | raw_data[2]) - (int16_t)gy_offset;
				gz = (int16_t)((raw_data[5] << 8) | raw_data[4]) - (int16_t)gz_offset;

				ax = (int16_t)((raw_data[7] << 8) | raw_data[6]);
				ay = (int16_t)((raw_data[9] << 8) | raw_data[8]);
				az = (int16_t)((raw_data[11] << 8) | raw_data[10]);

				// 1. Filtr komplementarny przechyłu bocznego (Roll) z bramkowaniem 1g
				float gy_rad_s = ((float)gy / 65.6f) * 0.01745329f;
				roll_rad = roll_rad - gy_rad_s * 0.01f;

				float acc_sq = (float)ax * (float)ax + (float)ay * (float)ay + (float)az * (float)az;
				// Korekta akcelerometrem tylko gdy działa sama grawitacja (~1g), bez szarpnięć liniowych
				if (acc_sq > (14000.0f * 14000.0f) && acc_sq < (19000.0f * 19000.0f))
				{
				  float acc_roll = atan2f((float)ax, (float)az);
				  roll_rad = 0.99f * roll_rad + 0.01f * acc_roll;
				}

				float cos_r = cosf(roll_rad);
				float sin_r = sinf(roll_rad);

				float comp_dx = -((float)gz * cos_r + (float)gx * sin_r);
				float comp_dy =  ((float)gx * cos_r - (float)gz * sin_r);

				// 2. Odczyt stanu przycisków (Active LOW bo włączony Pull-Up)
				uint8_t btn_lpm = (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1) == GPIO_PIN_RESET) ? 0x01 : 0x00;
				uint8_t btn_ppm = (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2) == GPIO_PIN_RESET) ? 0x02 : 0x00;
				uint8_t btn_clutch = (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_3) == GPIO_PIN_RESET) ? 1 : 0;
				uint8_t buttons = btn_lpm | btn_ppm;

				static float acc_x = 0.0f;
				static float acc_y = 0.0f;
				static float scroll_acc = 0.0f;

				int32_t dx = 0;
				int32_t dy = 0;
				int8_t wheel = 0;

				if (anti_jitter_locked)
				{
					// TRYB ANTI-JITTER LOCK (120 ms przy kliknięciu LPM/PPM)
					acc_x = 0.0f;
					acc_y = 0.0f;
					scroll_acc = 0.0f;
				}
				else
				{
					// Normalne liczenie ruchu kursora (działa także podczas trzymania PA3!)
					float mag = sqrtf(comp_dx * comp_dx + comp_dy * comp_dy);
					float deadzone = 55.0f;
					if (mag < deadzone)
					{
						comp_dx = 0.0f;
						comp_dy = 0.0f;
					}
					else
					{
						float scale = (mag - deadzone) / mag;
						comp_dx *= scale;
						comp_dy *= scale;
					}

					acc_x += comp_dx / 280.0f;
					acc_y += comp_dy / 280.0f;

					dx = (int32_t)acc_x;
					dy = (int32_t)acc_y;
					acc_x -= (float)dx;
					acc_y -= (float)dy;

					if (dx > 127) dx = 127;
					if (dx < -127) dx = -127;
					if (dy > 127) dy = 127;
					if (dy < -127) dy = -127;

					// TRYB GRAB-SCROLL (PA3 trzymany): ekran przesuwa się razem z kursorem!
					if (btn_clutch)
					{
						scroll_acc += comp_dy / 1800.0f;
						wheel = (int8_t)scroll_acc;
						scroll_acc -= (float)wheel;
					}
					else
					{
						scroll_acc = 0.0f;
					}
				}

				hid_mouse_report[0] = buttons;
				hid_mouse_report[1] = (int8_t)dx;
				hid_mouse_report[2] = (int8_t)dy;
				hid_mouse_report[3] = (uint8_t)wheel;

				// Wysyłamy ramkę USB przy ruchu, scrollowaniu LUB zmianie stanu przycisków
				if (buttons != prev_buttons || dx != 0 || dy != 0 || wheel != 0)
				{
					USBD_HID_SendReport(&hUsbDeviceFS, hid_mouse_report, 4);
					prev_buttons = buttons;
				}
			}

			static uint8_t led_cnt = 0;
			if (++led_cnt >= 50)
			{
				led_cnt = 0;
				HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
			}
			HAL_Delay(10);
		}
		else
		{
			HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
			HAL_Delay(100);
		}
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
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 25;
  RCC_OscInitStruct.PLL.PLLN = 192;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 9599;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 1199;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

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
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);

  /*Configure GPIO pin : PC13 */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : PA1 PA2 PA3 */
  GPIO_InitStruct.Pin = GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI1_IRQn);

  HAL_NVIC_SetPriority(EXTI2_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI2_IRQn);

  HAL_NVIC_SetPriority(EXTI3_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI3_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    uint32_t now = HAL_GetTick();
    if (GPIO_Pin == GPIO_PIN_1) // LPM (PA1)
    {
        if ((now - last_exti_lpm) > 20)
        {
            last_exti_lpm = now;
            anti_jitter_locked = 1;
            __HAL_TIM_SET_COUNTER(&htim2, 0);
            __HAL_TIM_CLEAR_FLAG(&htim2, TIM_FLAG_UPDATE);
            HAL_TIM_Base_Start_IT(&htim2);
        }
    }
    else if (GPIO_Pin == GPIO_PIN_2) // PPM (PA2)
    {
        if ((now - last_exti_ppm) > 20)
        {
            last_exti_ppm = now;
            anti_jitter_locked = 1;
            __HAL_TIM_SET_COUNTER(&htim2, 0);
            __HAL_TIM_CLEAR_FLAG(&htim2, TIM_FLAG_UPDATE);
            HAL_TIM_Base_Start_IT(&htim2);
        }
    }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
        HAL_TIM_Base_Stop_IT(&htim2);
        anti_jitter_locked = 0;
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
