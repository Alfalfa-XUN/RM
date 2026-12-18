/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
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
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os2.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "usart.h"
#include "gpio.h"
#include "crc8_crc16.h"
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
#define RX_BUF_SIZE 64
#define FRAME_LEN   20
typedef struct { uint16_t len; uint8_t data[RX_BUF_SIZE]; } UartMsg_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

osMessageQueueId_t uartQueueHandle;
static uint8_t     rxDmaBuf[RX_BUF_SIZE];
volatile float     motor_speed = 0, motor_position = 0, motor_current = 0;

/* USER CODE END Variables */
/* Definitions for ledTask */
osThreadId_t ledTaskHandle;
const osThreadAttr_t ledTask_attributes = {
  .name = "ledTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for uartTask */
osThreadId_t uartTaskHandle;
const osThreadAttr_t uartTask_attributes = {
  .name = "uartTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

static void UartTask_Run(void *argument);
static void LedTask_Run(void *argument);
static void Uart_Start_Receive(void);
static uint8_t Parse_Frame(const uint8_t *buf, uint16_t len);

/* USER CODE END FunctionPrototypes */

void LEDTask(void *argument);
void UartEventTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  uartQueueHandle = osMessageQueueNew(8, sizeof(UartMsg_t), NULL);
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of ledTask */
  ledTaskHandle = osThreadNew(LEDTask, NULL, &ledTask_attributes);

  /* creation of uartTask */
  uartTaskHandle = osThreadNew(UartEventTask, NULL, &uartTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_LEDTask */
/**
  * @brief  Function implementing the ledTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_LEDTask */
void LEDTask(void *argument)
{
  /* USER CODE BEGIN LEDTask */
  LedTask_Run(argument);
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END LEDTask */
}

/* USER CODE BEGIN Header_UartEventTask */
/**
* @brief Function implementing the uartTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_UartEventTask */
void UartEventTask(void *argument)
{
  /* USER CODE BEGIN UartEventTask */
  UartTask_Run(argument);
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END UartEventTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */
static void Uart_Start_Receive(void)
{
  HAL_UARTEx_ReceiveToIdle_DMA(&huart1, rxDmaBuf, RX_BUF_SIZE);
  __HAL_DMA_DISABLE_IT(huart1.hdmarx, DMA_IT_HT);
}

/* 中断里只做：拷贝 → 入队 → 重新武装 */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
  if (huart->Instance != USART1 || Size == 0U) return;

  UartMsg_t msg;
  msg.len = (Size > RX_BUF_SIZE) ? RX_BUF_SIZE : Size;
  memcpy(msg.data, rxDmaBuf, msg.len);
  (void)osMessageQueuePut(uartQueueHandle, &msg, 0U, 0U);

  Uart_Start_Receive();
}

static uint8_t Parse_Frame(const uint8_t *buf, uint16_t len)
{
  for (uint16_t i = 0; i + FRAME_LEN <= len; i++)
  {
    if (buf[i] != 0xAA || buf[i+1] != 0x55) continue;
    if (buf[i+3] != 0x0C) continue;
    if (buf[i+18] != 0x0D || buf[i+19] != 0x0A) continue;
    if (!verify_CRC16_check_sum((uint8_t *)&buf[i], 18)) continue;

    float s, p, c;
    memcpy(&s, &buf[i+4], 4);
    memcpy(&p, &buf[i+8], 4);
    memcpy(&c, &buf[i+12], 4);
    motor_speed = s; motor_position = p; motor_current = c;
    return 1;
  }
  return 0;
}

static void UartTask_Run(void *argument)
{
  (void)argument;
  UartMsg_t msg;
  Uart_Start_Receive();
  for (;;)
  {
    if (osMessageQueueGet(uartQueueHandle, &msg, NULL, osWaitForever) == osOK)
      Parse_Frame(msg.data, msg.len);
  }
}

static void LedTask_Run(void *argument)
{
  (void)argument;
  uint32_t next = osKernelGetTickCount();
  for (;;)
  {
    HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_15);
    next += 500U;
    osDelayUntil(next);
  }
}

/* USER CODE END Application */

