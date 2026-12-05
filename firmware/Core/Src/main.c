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
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h> // printf()의 선언 포함 - 이 헤더 없으면 implicit declaration of function printf 경고 출력
#include "console.h" // Console_Init() 선언
#include "sched.h"
#include "tasks.h"
#include "dem.h"
#include "sensor.h"
#include "monitor.h"
#include "warning.h"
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

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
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

  /* USER CODE BEGIN Init */
  HAL_Init(); // HAL 초기화, SysTick 1 ms 타이머 시작 
  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config(); // Clock 설정: HSI16 → PLL → 64 MHz 

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init(); // PA5(LD4) 등 GPIO 초기화
  MX_USART2_UART_Init(); // USART2 115200 8N1 초기화
  /* USER CODE BEGIN 2 */
  // USER CODE BEGIN 2에 넣는 이유 - Console은 USART2 115200 8N1 초기화가 끝난 후 사용 가능
  // 이 전에 printf를 호출하면, HAL_UART_Transmit()이 아직 준비되지 않은 UART라고 판단 후 실패 반환
  // USER CODE BEGIN 2는 모든 주변장치 초기화가 끝난 직후이자, 메인 루프가 시작되기 전
  Console_Init(); // Console 초기화 - stdout 버퍼링 끄기, 반드시 첫 printf보다 먼저 호출 필요
  
  printf("\r\n"); // 빈 줄 먼저 출력 - 부팅 메시지 깔끔하게 시작하기
  // \r\n을 사용하는 이유는 
  // \r : Carriage Return (CR) - 커서를 준의 맨 앞으로 옮기기
  // \n : Line Feed (LF) - 커서를 한 줄 아래로 옮기기
  // 시리얼 터미널은 받은 바이트를 그대로 처리 - \n을 알아서 처리하지 않음
  // \n만 보내면 줄만 내려가고 커서가 줄 앞으로 가지 않음 - 계단식처럼 오른쪽으로 밀림
  printf("[BOOT] STM32 Sensor ECU Diagnostics - Phase 1 DEM\r\n");
  printf("[BOOT] Build: %s %s\r\n", __DATE__, __TIME__);
  // SystemCoreclock : 현재 CPU 클럭 주파수(Hz) 담고 있음
  printf("[BOOT] SystemCoreClock = %lu Hz\r\n", (unsigned long)SystemCoreClock);

  /*
  초기화 순서 (보고 받는 쪽부터 보고하는 쪽 순서로 초기화)
  1. Dem_Init : Monitor가 보고하기 전에 DEM이 0x50으로 준비가 되어있어야 함
  2. Sensor_Init: 센서 값을 유효하지 않음으로 시작 
  3. Monitor_Init: Hysteresis 상태 초기화 
  4. Tasks_Init: 마지막에 작업 등록 
  */
  Dem_Init(); // Dem_Init을 먼저 부르는 이유는 테스트 작업이 처음 실행되기 전에 DEM이 반드시 0x50으로 초기화되어있어야 함
  Sensor_Init();
  Monitor_Init();
  Warning_Init(HAL_GetTick());
  Tasks_Init(HAL_GetTick());
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    Sched_Run(HAL_GetTick());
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
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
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
