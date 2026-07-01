/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define DE_RE_Pin        GPIO_PIN_8
#define DE_RE_GPIO_Port  GPIOA

#define SR1_Pin          GPIO_PIN_0
#define SR1_GPIO_Port    GPIOB
#define SR2_Pin          GPIO_PIN_1
#define SR2_GPIO_Port    GPIOB
#define SR3_Pin          GPIO_PIN_2
#define SR3_GPIO_Port    GPIOB
#define SR4_Pin          GPIO_PIN_5
#define SR4_GPIO_Port    GPIOB
#define SR5_Pin          GPIO_PIN_6
#define SR5_GPIO_Port    GPIOB
#define SR6_Pin          GPIO_PIN_7
#define SR6_GPIO_Port    GPIOB
#define SR7_Pin          GPIO_PIN_8
#define SR7_GPIO_Port    GPIOB
#define SR8_Pin          GPIO_PIN_9
#define SR8_GPIO_Port    GPIOB
#define SR9_Pin          GPIO_PIN_10
#define SR9_GPIO_Port    GPIOB
#define SR10_Pin         GPIO_PIN_11
#define SR10_GPIO_Port   GPIOB
#define SR11_Pin         GPIO_PIN_12
#define SR11_GPIO_Port   GPIOB
#define SR12_Pin         GPIO_PIN_13
#define SR12_GPIO_Port   GPIOB

#define LED_Pin          GPIO_PIN_13
#define LED_GPIO_Port    GPIOC

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
