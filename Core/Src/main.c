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
#include "FreeRTOS.h"
#include "cmsis_os2.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "bsp_led.h"
#include "ws2812_encode.h"
#include "bsp_buzzer.h"
#include "bsp_uart.h"
#include "bsp_imu.h"
#include "bsp_can.h"
#include "pid.h"
#include "gm6020.h"
#include "attitude.h"
#include "FreeRTOS.h"
#include "task.h"
#include "remote.h"
#include "app_control.h"
#include "app_cmd.h"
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

FDCAN_HandleTypeDef hfdcan1;

SPI_HandleTypeDef hspi2;
SPI_HandleTypeDef hspi6;

TIM_HandleTypeDef htim12;

UART_HandleTypeDef huart5;
UART_HandleTypeDef huart1;

/* Definitions for TelemetryTask */
osThreadId_t TelemetryTaskHandle;
const osThreadAttr_t TelemetryTask_attributes = {
  .name = "TelemetryTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for LEDTask */
osThreadId_t LEDTaskHandle;
const osThreadAttr_t LEDTask_attributes = {
  .name = "LEDTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for IMUTask */
osThreadId_t IMUTaskHandle;
const osThreadAttr_t IMUTask_attributes = {
  .name = "IMUTask",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for PIDTask */
osThreadId_t PIDTaskHandle;
const osThreadAttr_t PIDTask_attributes = {
  .name = "PIDTask",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for CANTxTask */
osThreadId_t CANTxTaskHandle;
const osThreadAttr_t CANTxTask_attributes = {
  .name = "CANTxTask",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for CANRxTask */
osThreadId_t CANRxTaskHandle;
const osThreadAttr_t CANRxTask_attributes = {
  .name = "CANRxTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};
/* Definitions for ATTITUDETask */
osThreadId_t ATTITUDETaskHandle;
const osThreadAttr_t ATTITUDETask_attributes = {
  .name = "ATTITUDETask",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for RemoteTask */
osThreadId_t RemoteTaskHandle;
const osThreadAttr_t RemoteTask_attributes = {
  .name = "RemoteTask",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};
/* Definitions for remote_rxQueue */
osMessageQueueId_t remote_rxQueueHandle;
const osMessageQueueAttr_t remote_rxQueue_attributes = {
  .name = "remote_rxQueue"
};
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MPU_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM12_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_SPI6_Init(void);
static void MX_SPI2_Init(void);
static void MX_FDCAN1_Init(void);
static void MX_UART5_Init(void);
void StartTelemetryTask(void *argument);
void StartLEDTask(void *argument);
void StartIMUTask(void *argument);
void StartPIDTask(void *argument);
void CANTxStartTask(void *argument);
void CANRxStartTask(void *argument);
void StartATTITUDETask(void *argument);
void RemoteStartTask(void *argument);

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
volatile uint32_t flag=0;
volatile uint32_t g_last_rx_tick=0;
GM6020_t motor1;
Remote_t g_remote;//全局接口
app_out_t g_app_out;        /* latest app-control output, for telemetry */

/* 给上层的一致性快照; 离线时返回 false */
bool Remote_GetData(Remote_t *out)
{
    if (out==NULL) return false;
    taskENTER_CRITICAL();
    *out = g_remote;
    taskEXIT_CRITICAL();
    return out->online;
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

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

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
  MX_TIM12_Init();
  MX_USART1_UART_Init();
  MX_SPI6_Init();
  MX_SPI2_Init();
  MX_FDCAN1_Init();
  MX_UART5_Init();
  /* USER CODE BEGIN 2 */
  bsp_uart_init();
  bsp_buzzer_init();
  bsp_led_boot();
  bsp_led_set(0,0,255);

  int imu_ret = bsp_imu_init();
  if (imu_ret == 0) imu_ret = bsp_imu_config();
  printf("imu ret=%d\r\n", imu_ret);
  GM6020_Init(&motor1, 1);

  /* CAN 稍后启动(等 can_rxQueueHandle 创建, 见 RTOS_QUEUES) */
  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  bsp_uart_rtos_init();
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of remote_rxQueue */
  remote_rxQueueHandle = osMessageQueueNew (8, 18, &remote_rxQueue_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  //CAN 队列在这里创建 条目大小是 sizeof(CAN_RX_t);

  can_rxQueueHandle = osMessageQueueNew(16, sizeof(CAN_RX_t), NULL);

  /* 队列存在后才启动 CAN, 否则早期帧会丢, 且 RX FIFO 可能被填满后再也不触发中断 */
  {
    int can_ret = bsp_can_init();
    // bsp_uart_printf("can init ret=%d state=%u err=0x%08lX\r\n",
    //                 can_ret, (unsigned)hfdcan1.State, (unsigned long)hfdcan1.ErrorCode);
  }

  /* 遥控队列已创建, 可以启动 UART5 接收 */
  bsp_uart5_start();
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of TelemetryTask */
  TelemetryTaskHandle = osThreadNew(StartTelemetryTask, NULL, &TelemetryTask_attributes);

  /* creation of LEDTask */
  LEDTaskHandle = osThreadNew(StartLEDTask, NULL, &LEDTask_attributes);

  /* creation of IMUTask */
  IMUTaskHandle = osThreadNew(StartIMUTask, NULL, &IMUTask_attributes);

  /* creation of PIDTask */
  PIDTaskHandle = osThreadNew(StartPIDTask, NULL, &PIDTask_attributes);

  /* creation of CANTxTask */
  CANTxTaskHandle = osThreadNew(CANTxStartTask, NULL, &CANTxTask_attributes);

  /* creation of CANRxTask */
  CANRxTaskHandle = osThreadNew(CANRxStartTask, NULL, &CANRxTask_attributes);

  /* creation of ATTITUDETask */
  ATTITUDETaskHandle = osThreadNew(StartATTITUDETask, NULL, &ATTITUDETask_attributes);

  /* creation of RemoteTask */
  RemoteTaskHandle = osThreadNew(RemoteStartTask, NULL, &RemoteTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* 不会执行到这里: osKernelStart() 不返回 */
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

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSIState = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = 64;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 30;
  RCC_OscInitStruct.PLL.PLLP = 1;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_3;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief FDCAN1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_FDCAN1_Init(void)
{

  /* USER CODE BEGIN FDCAN1_Init 0 */

  /* USER CODE END FDCAN1_Init 0 */

  /* USER CODE BEGIN FDCAN1_Init 1 */

  /* USER CODE END FDCAN1_Init 1 */
  hfdcan1.Instance = FDCAN1;
  hfdcan1.Init.FrameFormat = FDCAN_FRAME_CLASSIC;
  hfdcan1.Init.Mode = FDCAN_MODE_NORMAL;
  hfdcan1.Init.AutoRetransmission = DISABLE;
  hfdcan1.Init.TransmitPause = DISABLE;
  hfdcan1.Init.ProtocolException = DISABLE;
  hfdcan1.Init.NominalPrescaler = 1;
  hfdcan1.Init.NominalSyncJumpWidth = 6;
  hfdcan1.Init.NominalTimeSeg1 = 17;
  hfdcan1.Init.NominalTimeSeg2 = 6;
  hfdcan1.Init.DataPrescaler = 6;
  hfdcan1.Init.DataSyncJumpWidth = 1;
  hfdcan1.Init.DataTimeSeg1 = 29;
  hfdcan1.Init.DataTimeSeg2 = 10;
  hfdcan1.Init.MessageRAMOffset = 0;
  hfdcan1.Init.StdFiltersNbr = 0;
  hfdcan1.Init.ExtFiltersNbr = 0;
  hfdcan1.Init.RxFifo0ElmtsNbr = 3;
  hfdcan1.Init.RxFifo0ElmtSize = FDCAN_DATA_BYTES_8;
  hfdcan1.Init.RxFifo1ElmtsNbr = 0;
  hfdcan1.Init.RxFifo1ElmtSize = FDCAN_DATA_BYTES_8;
  hfdcan1.Init.RxBuffersNbr = 0;
  hfdcan1.Init.RxBufferSize = FDCAN_DATA_BYTES_8;
  hfdcan1.Init.TxEventsNbr = 0;
  hfdcan1.Init.TxBuffersNbr = 0;
  hfdcan1.Init.TxFifoQueueElmtsNbr = 3;
  hfdcan1.Init.TxFifoQueueMode = FDCAN_TX_FIFO_OPERATION;
  hfdcan1.Init.TxElmtSize = FDCAN_DATA_BYTES_8;
  if (HAL_FDCAN_Init(&hfdcan1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN FDCAN1_Init 2 */

  /* USER CODE END FDCAN1_Init 2 */

}

/**
  * @brief SPI2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI2_Init(void)
{

  /* USER CODE BEGIN SPI2_Init 0 */

  /* USER CODE END SPI2_Init 0 */

  /* USER CODE BEGIN SPI2_Init 1 */

  /* USER CODE END SPI2_Init 1 */
  /* SPI2 parameter configuration*/
  hspi2.Instance = SPI2;
  hspi2.Init.Mode = SPI_MODE_MASTER;
  hspi2.Init.Direction = SPI_DIRECTION_2LINES;
  hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi2.Init.CLKPolarity = SPI_POLARITY_HIGH;
  hspi2.Init.CLKPhase = SPI_PHASE_2EDGE;
  hspi2.Init.NSS = SPI_NSS_SOFT;
  hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_32;
  hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi2.Init.CRCPolynomial = 0x0;
  hspi2.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  hspi2.Init.NSSPolarity = SPI_NSS_POLARITY_LOW;
  hspi2.Init.FifoThreshold = SPI_FIFO_THRESHOLD_01DATA;
  hspi2.Init.TxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  hspi2.Init.RxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  hspi2.Init.MasterSSIdleness = SPI_MASTER_SS_IDLENESS_00CYCLE;
  hspi2.Init.MasterInterDataIdleness = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;
  hspi2.Init.MasterReceiverAutoSusp = SPI_MASTER_RX_AUTOSUSP_DISABLE;
  hspi2.Init.MasterKeepIOState = SPI_MASTER_KEEP_IO_STATE_DISABLE;
  hspi2.Init.IOSwap = SPI_IO_SWAP_DISABLE;
  if (HAL_SPI_Init(&hspi2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI2_Init 2 */

  /* USER CODE END SPI2_Init 2 */

}

/**
  * @brief SPI6 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI6_Init(void)
{

  /* USER CODE BEGIN SPI6_Init 0 */

  /* USER CODE END SPI6_Init 0 */

  /* USER CODE BEGIN SPI6_Init 1 */

  /* USER CODE END SPI6_Init 1 */
  /* SPI6 parameter configuration*/
  hspi6.Instance = SPI6;
  hspi6.Init.Mode = SPI_MODE_MASTER;
  hspi6.Init.Direction = SPI_DIRECTION_2LINES_TXONLY;
  hspi6.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi6.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi6.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi6.Init.NSS = SPI_NSS_SOFT;
  hspi6.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_4;
  hspi6.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi6.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi6.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi6.Init.CRCPolynomial = 0x0;
  hspi6.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  hspi6.Init.NSSPolarity = SPI_NSS_POLARITY_LOW;
  hspi6.Init.FifoThreshold = SPI_FIFO_THRESHOLD_01DATA;
  hspi6.Init.TxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  hspi6.Init.RxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  hspi6.Init.MasterSSIdleness = SPI_MASTER_SS_IDLENESS_00CYCLE;
  hspi6.Init.MasterInterDataIdleness = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;
  hspi6.Init.MasterReceiverAutoSusp = SPI_MASTER_RX_AUTOSUSP_DISABLE;
  hspi6.Init.MasterKeepIOState = SPI_MASTER_KEEP_IO_STATE_DISABLE;
  hspi6.Init.IOSwap = SPI_IO_SWAP_DISABLE;
  if (HAL_SPI_Init(&hspi6) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI6_Init 2 */

  /* USER CODE END SPI6_Init 2 */

}

/**
  * @brief TIM12 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM12_Init(void)
{

  /* USER CODE BEGIN TIM12_Init 0 */

  /* USER CODE END TIM12_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM12_Init 1 */

  /* USER CODE END TIM12_Init 1 */
  htim12.Instance = TIM12;
  htim12.Init.Prescaler = 59;
  htim12.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim12.Init.Period = 65535;
  htim12.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim12.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_PWM_Init(&htim12) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim12, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim12, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM12_Init 2 */

  /* USER CODE END TIM12_Init 2 */
  HAL_TIM_MspPostInit(&htim12);

}

/**
  * @brief UART5 Initialization Function
  * @param None
  * @retval None
  */
static void MX_UART5_Init(void)
{

  /* USER CODE BEGIN UART5_Init 0 */

  /* USER CODE END UART5_Init 0 */

  /* USER CODE BEGIN UART5_Init 1 */

  /* USER CODE END UART5_Init 1 */
  huart5.Instance = UART5;
  huart5.Init.BaudRate = 100000;
  huart5.Init.WordLength = UART_WORDLENGTH_8B;
  huart5.Init.StopBits = UART_STOPBITS_1;
  huart5.Init.Parity = UART_PARITY_EVEN;
  huart5.Init.Mode = UART_MODE_RX;
  huart5.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart5.Init.OverSampling = UART_OVERSAMPLING_16;
  huart5.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart5.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart5.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart5) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart5, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart5, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart5) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN UART5_Init 2 */

  /* USER CODE END UART5_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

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
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0|GPIO_PIN_3, GPIO_PIN_SET);

  /*Configure GPIO pins : PC0 PC3 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : PE10 PE12 */
  GPIO_InitStruct.Pin = GPIO_PIN_10|GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /*Configure GPIO pin : PA15 */
  GPIO_InitStruct.Pin = GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*AnalogSwitch Config */
  HAL_SYSCFG_AnalogSwitchConfig(SYSCFG_SWITCH_PC3, SYSCFG_SWITCH_PC3_CLOSE);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
  if (GPIO_Pin == GPIO_PIN_15) {
    static uint32_t last_tick = 0;
     uint32_t now = HAL_GetTick();
    if (now-last_tick<100) {
      last_tick = now;
      return ;
    }else {
      last_tick = now;
      flag = 1;
    }
  }

}
/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartTelemetryTask */
/**
  * @brief  Function implementing the TelemetryTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartTelemetryTask */
void StartTelemetryTask(void *argument)
{
  /* USER CODE BEGIN 5 */
  uint32_t tick=osKernelGetTickCount();
  tick=(tick/200U+1U)*200U;
  for(;;)
  {
    Remote_t rc;
    bool rc_ok=Remote_GetData(&rc);
    app_out_t snap;
    taskENTER_CRITICAL();
    snap = g_app_out;
    taskEXIT_CRITICAL();
    bsp_uart_printf("state=%d target_rpm=%.0f target_angle=%.1f actual_angle=%.1f rpm=%d target_current=%d fault=0x%lX remote_control=%d mode=%d\r\n",
                    (int)snap.state, snap.target_rpm,snap.target_angle,GM6020_AngleToDeg(motor1.feedback.angle),
                    (int)motor1.feedback.speed, (int)motor1.target_current,
                    (unsigned long)snap.fault_reason, rc_ok ? 1 : 0,(int)snap.mode);
    tick+=200U;
    osDelayUntil(tick);
  }
  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_StartLEDTask */
/**
* @brief Function implementing the LEDTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartLEDTask */
void StartLEDTask(void *argument)
{
  /* USER CODE BEGIN StartLEDTask */
  /* Infinite loop */

  uint32_t tick=osKernelGetTickCount();
  uint32_t cnt=0;
  tick=(tick/100U+1U)*100U;
  for(;;)
  {
    app_out_t snap;
    taskENTER_CRITICAL();
    snap = g_app_out;
    taskEXIT_CRITICAL();
    uint32_t r=0,g=0,b=0;
    switch (snap.state) {
           case APP_IDLE:if ((cnt%5U)<3U) {
        r=230;g=116;
      }break;
           case APP_RUN:if (snap.mode==APP_MODE_SPEED) {
          g=255;b=255;
        }else {
          b=255;
        }break;
           case APP_FAULT:if((cnt%2U)==0U) {
        r=255;
      }break;
           case APP_INIT:default:break;
    }
    bsp_led_set(r,g,b);
    cnt++;
    tick+=100U;
    osDelayUntil(tick);
  }
  /* USER CODE END StartLEDTask */
}

/* USER CODE BEGIN Header_StartIMUTask */
/**
* @brief Function implementing the IMUTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartIMUTask */
void StartIMUTask(void *argument)
{
  /* USER CODE BEGIN StartIMUTask */
  /* Infinite loop */
  uint32_t tick=osKernelGetTickCount();
  uint32_t print_tick=tick;
  tick=(tick/100U+1U)*100U;
  for(;;)
  {
    int16_t a[3],g[3];
    static float amg[3],gdps[3];
    if (bsp_imu_read_raw(a,g)==0) {
      for (int i=0;i<3;i++) {
        amg[i]=a[i]*1000.0f/5460.0f;
        gdps[i]=g[i]/16.384f;
      }
    }
    if (HAL_GetTick()-print_tick>=1000U) {
      print_tick=HAL_GetTick();
      // bsp_uart_printf("IMU mg= %.1f %.1f %.1f | dsp= %.1f %.1f %.1f %.1f\r\n ",amg[0],amg[1],amg[2],gdps[0],gdps[1],gdps[2]);
    }
    tick+=100U;
    osDelayUntil(tick);
  }
  /* USER CODE END StartIMUTask */
}

/* USER CODE BEGIN Header_StartPIDTask */
/**
* @brief Function implementing the PIDTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartPIDTask */
void StartPIDTask(void *argument)
{
  /* USER CODE BEGIN StartPIDTask */
  static pid_ctrl_t pid_speed;//速度环实例
  static pid_ctrl_t pid_position;//位置环实例
  static app_control_t g_ac;
  APP_Control_Init(&g_ac);
//两种模式下的初始化
  pid_init(&pid_position,3.0f,0.0f,0.0f,-100.0f,100.0f,-20.0f,20.0f);
  pid_init(&pid_speed, 3.0f, 0.4f, 0.0f, -2000.0f, 2000.0f, -2000.0f, 2000.0f);

  uint32_t tick = osKernelGetTickCount();
  uint32_t last_tick = 0;
  tick = (tick / 10U + 1U) * 10U; //100Hz

  for (;;)
  {
    //实测周期
    uint32_t now = osKernelGetTickCount();
    float dt = (last_tick == 0) ? 0.01f : (now - last_tick) / 1000.0f;
    last_tick = now;
    if (dt < PID_DT_MIN_S) dt = PID_DT_MIN_S;
    if (dt > PID_DT_MAX_S) dt = PID_DT_MAX_S;

    Remote_t rc;
    bool rc_ok = Remote_GetData(&rc);
    app_cmd_t cmd;
    App_CmdFromRemote(rc_ok ? &rc : NULL, &cmd);

    //反馈
    app_fb_t fb;
    fb.rpm = (float)motor1.feedback.speed;
    fb.angle_deg=GM6020_AngleToDeg(motor1.feedback.angle);
    fb.motor_online = (HAL_GetTick() - g_last_rx_tick) < 100U;
    fb.over_temp    = motor1.feedback.temperature > 60U;

    //状态机
    app_out_t out;
    APP_Control_Step(&g_ac, &cmd, &fb, dt, &out);
    taskENTER_CRITICAL();
    g_app_out = out;
    taskEXIT_CRITICAL();

    //输出
    if (out.pid_enable) {
        float target_speed = out.target_rpm;
          if (out.mode==APP_MODE_POSITION) {
          float err=GM6020_AngleDiffDeg(out.target_angle,fb.angle_deg);
          target_speed=pid_update(&pid_position,err,0.0f,dt);
              }else if (out.mode==APP_MODE_SPEED) {
            target_speed=out.target_rpm;
             pid_reset(&pid_position);
            }
            float u = pid_update(&pid_speed, target_speed, fb.rpm, dt);
            GM6020_SetCurrent(&motor1, (int16_t)u);
    } else {
      GM6020_SetCurrent(&motor1, 0);
      pid_reset(&pid_position);
      pid_reset(&pid_speed);
    }

    tick += 10U;
    osDelayUntil(tick);
  }
  /* USER CODE END StartPIDTask */
}

/* USER CODE BEGIN Header_CANTxStartTask */
/**
* @brief Function implementing the CANTxTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_CANTxStartTask */
void CANTxStartTask(void *argument)
{
  /* USER CODE BEGIN CANTxStartTask */
  uint32_t ok=0,bad=0;
  uint32_t print_tick=HAL_GetTick();
  uint32_t tick=osKernelGetTickCount();
  const GM6020_t *motors[]={&motor1};//只控制我现在已经有的一个电机
  for (;;)
  {
    uint32_t can_id;
    uint8_t d[8];//控制帧一帧8字节
    if (GM6020_PackFrame(motors,1,0,&can_id,d)) {//装帧成功再进行数据发送
      int r=bsp_can_send(can_id,d,8);
      if (r==0) {
        ok++;
      }else {
        bad++;
      }
    }
    hfdcan1.ErrorCode = HAL_FDCAN_ERROR_NONE;
    if (HAL_GetTick()-print_tick >=1000U) {
      print_tick = HAL_GetTick();
      // bsp_uart_printf("TX ok=%lu bad=%lu psr=0x%08lX ecr=0x%08lX\r\n",
      //                 (unsigned long)ok, (unsigned long)bad,
      //                 (unsigned long)hfdcan1.Instance->PSR,
      //                 (unsigned long)hfdcan1.Instance->ECR);
    }
    tick+=1U;
    osDelayUntil(tick);
  }
  /* USER CODE END CANTxStartTask */
}

/* USER CODE BEGIN Header_CANRxStartTask */
/**
* @brief Function implementing the CANRxTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_CANRxStartTask */
void CANRxStartTask(void *argument)
{
  /* USER CODE BEGIN CANRxStartTask */
  /* Infinite loop */
  CAN_RX_t rx_message;
  uint32_t print_tick = HAL_GetTick();
  for(;;)
  {
    if (osMessageQueueGet(can_rxQueueHandle, &rx_message, NULL, 1000U) == osOK) {
      if (rx_message.id >= 0x204u && rx_message.id <= 0x20Bu && rx_message.data_len == 8) {
        if (GM6020_ParseFrame(&motor1, rx_message.id, rx_message.data, rx_message.data_len)) {
          motor1.last_rx_tick = HAL_GetTick();
          motor1.online = 1;
          g_last_rx_tick = motor1.last_rx_tick;
        }
      }

      /* 打印节流到 500ms: 1kHz 反馈会把串口刷爆 */
      if (HAL_GetTick() - print_tick >= 500U) {
        print_tick = HAL_GetTick();
        bsp_uart_printf("GM6020 id=%u angle=%u rpm=%d cur=%d temp=%u\r\n",
                 motor1.id, motor1.feedback.angle, motor1.feedback.speed,
                 motor1.feedback.current, motor1.feedback.temperature);
      }
    } else {
      /* 1s 没收到帧 -> 打印总线状态和 ISR 计数, 定位断在哪 */
      extern volatile uint32_t g_can_isr_cnt, g_can_rx_ok, g_can_rx_drop, g_can_rx_fail;
    //   bsp_uart_printf("CAN idle: err=0x%08lX psr=0x%08lX ecr=0x%08lX isr=%lu ok=%lu drop=%lu fail=%lu\r\n",
    //                   (unsigned long)hfdcan1.ErrorCode,
    //                   (unsigned long)hfdcan1.Instance->PSR,
    //                   (unsigned long)hfdcan1.Instance->ECR,
    //                   (unsigned long)g_can_isr_cnt,
    //                   (unsigned long)g_can_rx_ok,
    //                   (unsigned long)g_can_rx_drop,
    //                   (unsigned long)g_can_rx_fail);
    }
  }
  /* USER CODE END CANRxStartTask */
}

/* USER CODE BEGIN Header_StartATTITUDETask */
/**
* @brief Function implementing the ATTITUDETask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartATTITUDETask */
void StartATTITUDETask(void *argument)
{
  /* USER CODE BEGIN StartATTITUDETask */
  /* Infinite loop */
  static attitude_t attitude;
  attitude_init(&attitude,2.0f,0.01f);
  uint32_t tick=osKernelGetTickCount();
  uint32_t last=tick,print_tick=tick;

  tick=(tick/5U+1U)+5U;
  for(;;)
  {
    uint32_t now=osKernelGetTickCount();
    float dt=(last==0)?0.005:(now-last)/1000.0f;
    last=now;
    if (dt<0.001f) dt=0.001f;
    if (dt>0.05f) dt=0.05f;
    int16_t a[3],g[3];
    if (bsp_imu_read_raw(a, g) == 0)
    {
      float ax = a[0]/ACC_LSB_PER_G;             /* g */
      float ay = a[1]/ACC_LSB_PER_G;
      float az = a[2]/ACC_LSB_PER_G;

      float gx = g[0]/GYRO_LSB_PER_DPS * BSP_IMU_DEG_TO_RAD;   /* rad/s */
      float gy = g[1]/GYRO_LSB_PER_DPS * BSP_IMU_DEG_TO_RAD;
      float gz = g[2]/GYRO_LSB_PER_DPS * BSP_IMU_DEG_TO_RAD;

      attitude_update(&attitude, gx, gy, gz, ax, ay, az, dt);
    }

    if (HAL_GetTick() - print_tick >= 200U)
    {
      print_tick = HAL_GetTick();
      bsp_uart_printf("roll=%.1f pitch=%.1f yaw=%.1f\r\n",
                      attitude.roll  * 57.2958f,
                      attitude.pitch * 57.2958f,
                      attitude.yaw   * 57.2958f);
    }
    tick += 5U;
    osDelayUntil(tick);
  }
  /* USER CODE END StartATTITUDETask */
}

/* USER CODE BEGIN Header_RemoteStartTask */
/**
* @brief Function implementing the RemoteTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_RemoteStartTask */
void RemoteStartTask(void *argument)
{
  /* USER CODE BEGIN RemoteStartTask */
  Remote_Msg_t msg;
  Remote_t temp_remote_t;//局部接口判断数据合法性 不污染全局接口的值
  for (;;) {
    uint32_t now=osKernelGetTickCount();
    if (osMessageQueueGet(remote_rxQueueHandle,&msg,NULL,20U)==osOK) {
      if (Remote_Decode(msg.data,REMOTE_FRAME_LEN,&temp_remote_t))
      {
        temp_remote_t.last_update_tick = now;
        temp_remote_t.online = true;
        taskENTER_CRITICAL();
        g_remote = temp_remote_t;//快照判断后从局部传递到全局
        taskEXIT_CRITICAL();
      }

    }
      taskENTER_CRITICAL();
      if ((now-g_remote.last_update_tick)>REMOTE_TIMEOUT_MS) {
        g_remote.online=false;
      }
      taskEXIT_CRITICAL();
  }

  /* USER CODE END RemoteStartTask */
}

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x0;
  MPU_InitStruct.Size = MPU_REGION_SIZE_4GB;
  MPU_InitStruct.SubRegionDisable = 0x87;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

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
