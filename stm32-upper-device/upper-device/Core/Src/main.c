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
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define RELAY_COUNT     12
#define RX_BUFFER_SIZE  32
#define PIN_ON          GPIO_PIN_RESET   /* Active LOW */
#define PIN_OFF         GPIO_PIN_SET
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
IWDG_HandleTypeDef hiwdg;
UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */
typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
} RelayPin_t;

static const RelayPin_t relays[RELAY_COUNT] = {
    {GPIOB, SR1_Pin},   /* SR1  */
    {GPIOB, SR2_Pin},   /* SR2  */
    {GPIOB, SR3_Pin},   /* SR3  */
    {GPIOB, SR4_Pin},   /* SR4  */
    {GPIOB, SR5_Pin},   /* SR5  */
    {GPIOB, SR6_Pin},   /* SR6  */
    {GPIOB, SR7_Pin},   /* SR7  */
    {GPIOB, SR8_Pin},   /* SR8  */
    {GPIOB, SR9_Pin},   /* SR9  */
    {GPIOB, SR10_Pin},  /* SR10 */
    {GPIOB, SR11_Pin},  /* SR11 */
    {GPIOB, SR12_Pin},  /* SR12 */
};

static uint8_t relay_state[RELAY_COUNT] = {0};

static uint8_t rx_byte;
static char    rx_buffer[RX_BUFFER_SIZE];
static uint8_t rx_index = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_IWDG_Init(void);

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

static void setRelay(uint8_t idx, uint8_t state)
{
    if (idx >= RELAY_COUNT) return;
    relay_state[idx] = state;
    HAL_GPIO_WritePin(relays[idx].port, relays[idx].pin,
                      state ? PIN_ON : PIN_OFF);
}

static void sendStatus(void)
{
    char    tx_buf[200];
    uint8_t pos = 0;

    for (int i = 0; i < RELAY_COUNT; i++) {
        pos += sprintf(tx_buf + pos, "SR%d=%s", i + 1,
                       relay_state[i] ? "ON" : "OFF");
        if (i < RELAY_COUNT - 1) tx_buf[pos++] = ' ';
    }
    tx_buf[pos++] = '\r';
    tx_buf[pos++] = '\n';

    HAL_GPIO_WritePin(DE_RE_GPIO_Port, DE_RE_Pin, GPIO_PIN_SET);   /* TX mode */
    HAL_UART_Transmit(&huart1, (uint8_t *)tx_buf, pos, 200);
    HAL_GPIO_WritePin(DE_RE_GPIO_Port, DE_RE_Pin, GPIO_PIN_RESET); /* RX mode */
}

static void parseCommand(char *cmd)
{
    while (*cmd == ' ') cmd++;

    if (strncmp(cmd, "SR", 2) != 0) return;

    char *p = cmd + 2;
    int   n = atoi(p);
    if (n < 1 || n > RELAY_COUNT) return;

    while (*p && *p != ' ') p++;
    if (*p == '\0') return;
    p++;

    if (strcmp(p, "ON") == 0) {
        setRelay(n - 1, 1);
    } else if (strcmp(p, "OFF") == 0) {
        setRelay(n - 1, 0);
    } else {
        return;
    }

    sendStatus();
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART1) return;

    if (rx_byte == '\n') {
        if (rx_index > 0 && rx_buffer[rx_index - 1] == '\r') rx_index--;
        rx_buffer[rx_index] = '\0';
        if (rx_index > 0) parseCommand(rx_buffer);
        rx_index = 0;
    } else if (rx_byte != '\r') {
        if (rx_index < RX_BUFFER_SIZE - 1) {
            rx_buffer[rx_index++] = rx_byte;
        } else {
            rx_index = 0;
        }
    }

    HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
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

  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  MX_GPIO_Init();
  MX_USART1_UART_Init();
  MX_IWDG_Init();

  /* USER CODE BEGIN 2 */
  HAL_GPIO_WritePin(DE_RE_GPIO_Port, DE_RE_Pin, GPIO_PIN_RESET); /* RX mode */
  HAL_UART_Receive_IT(&huart1, &rx_byte, 1);

  /* Startup message — verify TX wiring */
  HAL_GPIO_WritePin(DE_RE_GPIO_Port, DE_RE_Pin, GPIO_PIN_SET);
  HAL_UART_Transmit(&huart1, (uint8_t *)"READY\r\n", 7, 100);
  HAL_GPIO_WritePin(DE_RE_GPIO_Port, DE_RE_Pin, GPIO_PIN_RESET);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    HAL_IWDG_Refresh(&hiwdg);
    HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
    HAL_Delay(500);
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

  /* HSI internal 8MHz — no external crystal required.
     PLL source = HSI/2 = 4MHz, × 9 = 36MHz SYSCLK. */
  RCC_OscInitStruct.OscillatorType      = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState            = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState        = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource       = RCC_PLLSOURCE_HSI_DIV2;
  RCC_OscInitStruct.PLL.PLLMUL          = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                   | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider  = RCC_SYSCLK_DIV1;   /* HCLK  = 36 MHz */
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;     /* APB1  = 18 MHz */
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;     /* APB2  = 36 MHz (USART1) */

  /* 36 MHz needs 1 wait state (24–48 MHz range) */
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief USART1 Initialization Function
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{
  huart1.Instance          = USART1;
  huart1.Init.BaudRate     = 9600;
  huart1.Init.WordLength   = UART_WORDLENGTH_8B;
  huart1.Init.StopBits     = UART_STOPBITS_1;
  huart1.Init.Parity       = UART_PARITY_NONE;
  huart1.Init.Mode         = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief IWDG Initialization Function
  * @retval None
  */
static void MX_IWDG_Init(void)
{
  hiwdg.Instance       = IWDG;
  hiwdg.Init.Prescaler = IWDG_PRESCALER_32;
  hiwdg.Init.Reload    = 1250;
  if (HAL_IWDG_Init(&hiwdg) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();

  /* DE_RE default LOW = receive mode */
  HAL_GPIO_WritePin(DE_RE_GPIO_Port, DE_RE_Pin, GPIO_PIN_RESET);

  /* All relay pins default HIGH = relay OFF (active LOW) */
  HAL_GPIO_WritePin(GPIOB,
                    SR1_Pin | SR2_Pin | SR3_Pin | SR4_Pin |
                    SR5_Pin | SR6_Pin | SR7_Pin | SR8_Pin |
                    SR9_Pin | SR10_Pin | SR11_Pin | SR12_Pin,
                    GPIO_PIN_SET);

  /* Configure DE_RE pin : PA8 */
  GPIO_InitStruct.Pin   = DE_RE_Pin;
  GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull  = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(DE_RE_GPIO_Port, &GPIO_InitStruct);

  /* Configure relay pins : PB0 PB1 PB2 PB5 PB6 PB7 PB8 PB9 PB10 PB11 PB12 PB13 */
  GPIO_InitStruct.Pin   = SR1_Pin | SR2_Pin | SR3_Pin | SR4_Pin |
                          SR5_Pin | SR6_Pin | SR7_Pin | SR8_Pin |
                          SR9_Pin | SR10_Pin | SR11_Pin | SR12_Pin;
  GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull  = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* Onboard LED PC13 — active LOW, start HIGH (LED off) */
  HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_SET);
  GPIO_InitStruct.Pin   = LED_Pin;
  GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull  = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_GPIO_Port, &GPIO_InitStruct);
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
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
