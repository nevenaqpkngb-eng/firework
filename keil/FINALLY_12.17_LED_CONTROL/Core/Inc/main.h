/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "stm32u5xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
//ÎÂ¶ÈÊı¾İ¸ñÊ½
typedef struct{
		float temperature;
    float humidity;
}TemperatureData_t;
//¿ØÖÆÃüÁî¸ñÊ½
typedef struct{
uint8_t fan_state;//·çÉÈ×´Ì¬£º0=¹Ø£¬1=¿ª
	uint8_t led_mode;//LEDÄ£Ê½£º0=³£ÁÁ£¬1=ÉÁË¸
	uint8_t buzzer_state;//´ò¿ª·äÃùÆ÷
}ControlCmd_t;
typedef struct {
    float temperature;
    float humidity;
    uint8_t fan_state;
    uint8_t led_state;
    uint32_t timestamp;
    uint16_t mq2_adc;      // MQ2 Ä£ÄâÁ¿Ô­Ê¼Öµ
    uint16_t mq7_adc;      // MQ7 Ä£ÄâÁ¿Ô­Ê¼Öµ
    uint8_t smoke_alarm;   // ÑÌÎí±¨¾¯×´Ì¬ (1:±¨¾¯, 0:Õı³£)
    uint8_t co_alarm;      // CO ±¨¾¯×´Ì¬ (1:±¨¾¯, 0:Õı³£)
		uint8_t manual_alarm_flag; // æ–°å¢ï¼šæ‰‹åŠ¨æ§åˆ¶æ ‡å¿—ä½ (1:æ‰‹åŠ¨å¼ºåˆ¶å¼€å¯, 0:è‡ªåŠ¨æ¨¡å¼)
} SystemStatus_t;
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

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
