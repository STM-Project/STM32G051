/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    gpio.h
  * @brief   This file contains all the function prototypes for
  *          the gpio.c file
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
#ifndef __GPIO_H__
#define __GPIO_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

void MX_GPIO_Init(void);

/* USER CODE BEGIN Prototypes */
/* The hold duration is zero for events other than a repeat. */
#define INPUT_LONG_PRESS 0x10U
uint8_t INPUT_PollPress(uint8_t repeat_mask, uint8_t hold_key, uint32_t *repeat_held_ms);


int  		MX_GPIO_IsPress	 		(GPIO_TypeDef const *GPIOx, uint16_t GPIO_Pin);
int  		MX_GPIO_IsRelease		(GPIO_TypeDef const *GPIOx, uint16_t GPIO_Pin);
void 		MX_GPIO_WaitForRelease 	(GPIO_TypeDef const *GPIOx, uint16_t GPIO_Pin);
int  		INPUT_ChekState			(INPUT_PIN *in, int size);
INPUT_PRESS INPUT_GetPressPin		(INPUT_PIN *in, int size);
int 		INPUT_IsAllRelease		(INPUT_PIN *in, int size);
int 		INPUT_IsAnyPress		(INPUT_PIN *in, int size);

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif
#endif /*__ GPIO_H__ */

