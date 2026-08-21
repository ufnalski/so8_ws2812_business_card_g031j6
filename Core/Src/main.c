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
#include "dma.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include <string.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define WS2812_LOGIC_0_CCR 640 / 24 // PWM clock at 64 MHz
#define WS2812_LOGIC_1_CCR 640 / 12
#define NUMBER_OF_LEDS 8
#define LED_BUFFER_SIZE (3 * NUMBER_OF_LEDS + 8)
#define WS2812_TIM_HANDLE &htim1
#define WS2812_TIM_INSTANCE TIM1

// GRB vs. RGB
#define GREEN_IDX 0
#define RED_IDX 1
#define BLUE_IDX 2

// There are 8 leds and with letters 5x7 one can start from LED number 0 or 1:
#define LED_OFFSET 1

#define VISIT_MESSAGE_SIZE 15 // UFNALSKI.EDU.PL (15 characters)

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

uint8_t ws2812_data[LED_BUFFER_SIZE];
uint16_t ws2812_ccr[8 * LED_BUFFER_SIZE]; // 64 * 1.25 us reset code

volatile uint16_t ws2812_transfer_complete_flag = 0;

// create all clock glyphs
const uint8_t message_glyphs[12][8] =
{ // U, F, N, A, L, S, K, I, ., E, D, P
				/* [0] = */
				{ 0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001,
						0b00000 } /* U */,
				/* [1] = */
				{ 0b00001, 0b00001, 0b00001, 0b01111, 0b00001, 0b00001, 0b11111,
						0b00000 } /* F */,
				/* [2] = */
				{ 0b10001, 0b10001, 0b11001, 0b10101, 0b10011, 0b10001, 0b10001,
						0b00000 } /* N */,
				/* [3] = */
				{ 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001, 0b01110,
						0b00000 } /* A */,
				/* [4] = */
				{ 0b11111, 0b00001, 0b00001, 0b00001, 0b00001, 0b00001, 0b00001,
						0b00000 } /* L */,
				/* [5] = */
				{ 0b01111, 0b10000, 0b10000, 0b01110, 0b00001, 0b00001, 0b11110,
						0b00000 } /* S */,
				/* [6] = */
				{ 0b10001, 0b01001, 0b00101, 0b00011, 0b00101, 0b01001, 0b10001,
						0b00000 } /* K */,
				/* [7] = */
				{ 0b01110, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110,
						0b00000 } /* I */,
				/* [8] = */
				{ 0b00110, 0b00110, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000,
						0b00000 } /* . */,
				/* [9] = */
				{ 0b1111, 0b00001, 0b00001, 0b01111, 0b00001, 0b00001, 0b11111,
						0b00000 } /* E */,
				/* [10] = */
				{ 0b00111, 0b01001, 0b10001, 0b10001, 0b10001, 0b01001, 0b00111,
						0b00000 } /* D */,
				/* [11] = */
				{ 0b00001, 0b00001, 0b00001, 0b01111, 0b10001, 0b10001, 0b01111,
						0b00000 } /* P */};

const uint8_t char_colors[VISIT_MESSAGE_SIZE] =
{ // UFNALSKI.EDU.PL
		BLUE_IDX, BLUE_IDX, BLUE_IDX, BLUE_IDX, BLUE_IDX, BLUE_IDX,
		BLUE_IDX, BLUE_IDX, BLUE_IDX, BLUE_IDX, BLUE_IDX, BLUE_IDX, BLUE_IDX,
		BLUE_IDX, BLUE_IDX };

uint8_t visit_message[VISIT_MESSAGE_SIZE] =
{ // UFNALSKI.EDU.PL
		0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 0, 8, 11, 4 };

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

void prepare_ws2812_packet(uint8_t *_data, uint16_t *_ccr, uint8_t _num_of_leds);
void clear_all_ws2812(void);
void show_pov_message(void);
void delay_us(uint32_t _delay);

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
	MX_DMA_Init();
	MX_TIM1_Init();
	MX_TIM2_Init();
	/* USER CODE BEGIN 2 */

	HAL_TIM_Base_Start(&htim2);

	/* USER CODE END 2 */

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1)
	{
		while (HAL_GPIO_ReadPin(TILT_SENSOR_GPIO_Port, TILT_SENSOR_Pin)
				!= GPIO_PIN_RESET)
		{
			__NOP();
		}
		HAL_Delay(200);
		show_pov_message();
		HAL_Delay(1200);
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
	RCC_OscInitTypeDef RCC_OscInitStruct =
	{ 0 };
	RCC_ClkInitTypeDef RCC_ClkInitStruct =
	{ 0 };

	/** Configure the main internal regulator output voltage
	 */
	HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

	/** Initializes the RCC Oscillators according to the specified parameters
	 * in the RCC_OscInitTypeDef structure.
	 */
	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
	RCC_OscInitStruct.HSIState = RCC_HSI_ON;
	RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;
	RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
	RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
	RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV1;
	RCC_OscInitStruct.PLL.PLLN = 8;
	RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
	RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV4;
	RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
	{
		Error_Handler();
	}

	/** Initializes the CPU, AHB and APB buses clocks
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
			| RCC_CLOCKTYPE_PCLK1;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
	{
		Error_Handler();
	}
}

/* USER CODE BEGIN 4 */

void prepare_ws2812_packet(uint8_t *_data, uint16_t *_ccr, uint8_t _num_of_leds)
{
	for (uint16_t i = 0; i < (8 * 3 * _num_of_leds); i++)
	{
		_ccr[i] = (
				(((_data[i / 8]) >> (i % 8)) && 0x01) == 0 ?
						WS2812_LOGIC_0_CCR : WS2812_LOGIC_1_CCR);
	}
	// reset code >= 50 us
	for (uint16_t i = 8 * 3 * _num_of_leds; i < (8 * (3 * _num_of_leds + 8));
			i++)
	{
		_ccr[i] = 0;
	}
}

void clear_all_ws2812(void)
{
	memset(ws2812_data, 0x00, LED_BUFFER_SIZE);
}

void show_pov_message(void)
{
	for (uint8_t k = 0; k < VISIT_MESSAGE_SIZE; k++)
	{
		for (uint8_t j = 0; j < 7; j++)
		{ // 7-5 gives additional spacing between characters
			for (uint8_t i = 0; i < 8 - LED_OFFSET; i++)
			{
				ws2812_data[3 * (i + LED_OFFSET) + char_colors[k]] = 0xFF
						* (message_glyphs[visit_message[k]][i] & (1U << j));
			}
			prepare_ws2812_packet(ws2812_data, ws2812_ccr, NUMBER_OF_LEDS);
			HAL_TIM_PWM_Stop_DMA(WS2812_TIM_HANDLE, TIM_CHANNEL_1);
			HAL_TIM_PWM_Start_DMA(WS2812_TIM_HANDLE, TIM_CHANNEL_1,
					(uint32_t*) ws2812_ccr, 8 * LED_BUFFER_SIZE);
			while (ws2812_transfer_complete_flag == 0)
			{
				__NOP();
			}
			ws2812_transfer_complete_flag = 0;
			delay_us(80);
			clear_all_ws2812();
			prepare_ws2812_packet(ws2812_data, ws2812_ccr, NUMBER_OF_LEDS);
			HAL_TIM_PWM_Stop_DMA(WS2812_TIM_HANDLE, TIM_CHANNEL_1);
			HAL_TIM_PWM_Start_DMA(WS2812_TIM_HANDLE, TIM_CHANNEL_1,
					(uint32_t*) ws2812_ccr, 8 * LED_BUFFER_SIZE);
			while (ws2812_transfer_complete_flag == 0)
			{
				__NOP();
			}
			ws2812_transfer_complete_flag = 0;
			delay_us(250);
		}
	}
}

void delay_us(uint32_t _delay)
{
	uint32_t _start = __HAL_TIM_GET_COUNTER(&htim2);
	while (__HAL_TIM_GET_COUNTER(&htim2) - _start < _delay)
	{
		__NOP();
	}
}

void HAL_TIM_PWM_PulseFinishedCallback(TIM_HandleTypeDef *htim)
{
	if (htim->Instance == WS2812_TIM_INSTANCE)
	{
		if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)
		{
			ws2812_transfer_complete_flag = 1;
		}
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
