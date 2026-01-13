/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : app_freertos.c
  * Description        : Code for freertos applications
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

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "sht20.h"
#include "wifi.h"
#include "cmsis_os2.h"
#include <string.h>
#define MQ_BASE_MQ2  1800    // ½à¾»¿ÕÆøÀïµÄ»ù×¼Öµ
#define MQ_BASE_MQ7  6500    // ½à¾»¿ÕÆøÀïµÄ»ù×¼Öµ
#define MQ_MAX_VAL   16383   // 14-bit ×î´óÖµ
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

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
/* USER CODE BEGIN Variables */

SystemStatus_t g_system_status;
osMutexId_t status_mutex;
osMessageQueueId_t Temperature_QueueHandle;
osMessageQueueId_t Control_QueueHandle;
osMessageQueueId_t Fan_QueueHandle;      // ĞÂÔö£º·çÉÈ¶ÓÁĞ
osMessageQueueId_t Led_QueueHandle;       // ĞÂÔö£ºLED¶ÓÁĞ
ControlCmd_t last_fan_cmd;
ControlCmd_t last_led_cmd;
extern UART_HandleTypeDef huart5;
extern ADC_HandleTypeDef hadc1;
#ifndef MQ2_THRESHOLD
#define MQ2_THRESHOLD 5000
#endif
#ifndef MQ7_THRESHOLD
#define MQ7_THRESHOLD 11000
#endif

// È«¾Ö±äÁ¿
static WiFi_Status_t wifi_status = WIFI_DISCONNECTED;
static char wifi_response[128];
static uint16_t response_index = 0;
static bool server_connected = false;
/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .priority = (osPriority_t) osPriorityNormal,
  .stack_size = 128 * 4
};
/* Definitions for Temperature_Task */
osThreadId_t Temperature_TaskHandle;
const osThreadAttr_t Temperature_Task_attributes = {
  .name = "Temperature_Task",
  .priority = (osPriority_t) osPriorityHigh,
  .stack_size = 512 * 4
};
/* Definitions for Fan_Task */
osThreadId_t Fan_TaskHandle;
const osThreadAttr_t Fan_Task_attributes = {
  .name = "Fan_Task",
  .priority = (osPriority_t) osPriorityNormal,
  .stack_size = 256 * 4
};
/* Definitions for LED_Task */
osThreadId_t LED_TaskHandle;
const osThreadAttr_t LED_Task_attributes = {
  .name = "LED_Task",
  .priority = (osPriority_t) osPriorityNormal,
  .stack_size = 256 * 4
};
/* Definitions for WiFi_Task */
osThreadId_t WiFi_TaskHandle;
const osThreadAttr_t WiFi_Task_attributes = {
  .name = "WiFi_Task",
  .priority = (osPriority_t) osPriorityHigh,
  .stack_size = 512 * 4
};
/* Definitions for Temperature_Queue */
osMessageQueueId_t Temperature_QueueHandle;
const osMessageQueueAttr_t Temperature_Queue_attributes = {
  .name = "Temperature_Queue"
};
/* Definitions for Control_Queue */
osMessageQueueId_t Control_QueueHandle;
const osMessageQueueAttr_t Control_Queue_attributes = {
  .name = "Control_Queue"
};
/* Definitions for WiFi_Send_Queue */
osMessageQueueId_t WiFi_Send_QueueHandle;
const osMessageQueueAttr_t WiFi_Send_Queue_attributes = {
  .name = "WiFi_Send_Queue"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
// ¸¨Öúº¯Êı£º¶ÁÈ¡ ADC Ö¸¶¨Í¨µÀ
uint32_t ADC_Read_Channel(uint32_t channel) {
    ADC_ChannelConfTypeDef sConfig = {0};
    uint32_t val = 0;

    // 1. ÅäÖÃÍ¨µÀ£¨²»ĞèÒªÏÈ Stop£©
    sConfig.Channel = channel;
    sConfig.Rank = ADC_REGULAR_RANK_1;           
    sConfig.SamplingTime = ADC_SAMPLETIME_814CYCLES; // È·±£ÊÇ 814
    sConfig.SingleDiff = ADC_SINGLE_ENDED;
    sConfig.OffsetNumber = ADC_OFFSET_NONE;
    sConfig.Offset = 0;

    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK) {
        return 9991; 
    }

    // 2. Æô¶¯×ª»»
    if (HAL_ADC_Start(&hadc1) == HAL_OK) {
        // 3. µÈ´ı×ª»»Íê³É (Ôö¼Ó³¬Ê±µ½ 200ms)
        if (HAL_ADC_PollForConversion(&hadc1, 200) == HAL_OK) {
            val = HAL_ADC_GetValue(&hadc1);
        } else {
            val = 9992; // ×ª»»³¬Ê±±êÖ¾
        }
        // ×¢Òâ£ºÕâÀï²»Òªµ÷ÓÃ HAL_ADC_Stop£¬±£³Ö ADC ¿ªÆô×´Ì¬
    } else {
        return 9993; // Æô¶¯Ê§°Ü±êÖ¾
    }

    return val;
}
void Control_Fan(uint8_t state)
{
    if(state)
        HAL_GPIO_WritePin(FAN_GPIO_Port, FAN_Pin, GPIO_PIN_SET);
    else
        HAL_GPIO_WritePin(FAN_GPIO_Port, FAN_Pin, GPIO_PIN_RESET);
}
//     LED    
void Control_LED(uint8_t state)
{
    if(state)
        HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET);
    else
        HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET);
}
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);
void vTemperature_Task(void *argument);
void vFan_Task(void *argument);
void vLED_Task(void *argument);
void vWiFi_Task(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */
	memset(&g_system_status, 0, sizeof(SystemStatus_t));
  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
	status_mutex = osMutexNew(NULL);

   // ½ö×ö×î»ù´¡µÄ»½ĞÑ£¬²»Ê¹ÓÃ while ×èÈûµÈ´ı
  __HAL_RCC_ADC1_CLK_ENABLE();
  CLEAR_BIT(hadc1.Instance->CR, ADC_CR_DEEPPWD); 
  SET_BIT(hadc1.Instance->CR, ADC_CR_ADVREGEN);
  
  // Ğ£×¼¸Äµ½ÈÎÎñÖĞÈ¥Ö´ĞĞ£¬»òÕßÕâÀïÖ»³¢ÊÔĞ£×¼£¬Ê§°ÜÒ²²»Òª½ô
  HAL_ADCEx_Calibration_Start(&hadc1, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED);
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */
  /* creation of Temperature_Queue */
  Temperature_QueueHandle = osMessageQueueNew (16, sizeof(uint16_t), &Temperature_Queue_attributes);
  /* creation of Control_Queue */
  Control_QueueHandle = osMessageQueueNew (16, sizeof(uint16_t), &Control_Queue_attributes);
  /* creation of WiFi_Send_Queue */
  WiFi_Send_QueueHandle = osMessageQueueNew (260, sizeof(uint16_t), &WiFi_Send_Queue_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of Temperature_Task */
  Temperature_TaskHandle = osThreadNew(vTemperature_Task, NULL, &Temperature_Task_attributes);

  /* creation of Fan_Task */
  Fan_TaskHandle = osThreadNew(vFan_Task, NULL, &Fan_Task_attributes);

  /* creation of LED_Task */
  LED_TaskHandle = osThreadNew(vLED_Task, NULL, &LED_Task_attributes);

  /* creation of WiFi_Task */
  WiFi_TaskHandle = osThreadNew(vWiFi_Task, NULL, &WiFi_Task_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}
/* USER CODE BEGIN Header_StartDefaultTask */
/**
* @brief Function implementing the defaultTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartDefaultTask */

void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN defaultTask */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END defaultTask */
}

/* USER CODE BEGIN Header_vTemperature_Task */
/**
* @brief Function implementing the Temperature_Task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_vTemperature_Task */
void vTemperature_Task(void *argument)
{
  /* USER CODE BEGIN Temperature_Task */
		printf("\r\n[ADC System] Final Attempt: Enabling VDDA Switch...\r\n");

    // 1. å¼€å¯ç”µæºå’Œæ—¶é’Ÿ
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_RCC_ADC1_CLK_ENABLE();
    HAL_Delay(10);

    // 2. å¼€å¯ U5 ä¸“ç”¨ VDDA ä¾›ç”µæ£€æŸ¥å¼€å…³
    HAL_PWREx_EnableVddA(); 
    HAL_Delay(20);

    // 3. å½»åº•å¤ä½ ADC
    __HAL_RCC_ADC12_FORCE_RESET();
    HAL_Delay(10);
    __HAL_RCC_ADC12_RELEASE_RESET();

    // 4. å¼€å¯ LDO
    hadc1.Instance->CR &= ~ADC_CR_ADEN; 
    CLEAR_BIT(hadc1.Instance->CR, ADC_CR_DEEPPWD); 
    HAL_Delay(5);
    SET_BIT(hadc1.Instance->CR, ADC_CR_ADVREGEN);

    // 5. ç­‰å¾… LDO ç¨³å®š (LDORDY)
    uint32_t ldo_tick = HAL_GetTick();
    while (__HAL_ADC_GET_FLAG(&hadc1, ADC_FLAG_LDORDY) == RESET) {
        if (HAL_GetTick() - ldo_tick > 500) {
            printf("[ADC System] STILL LDO ERROR! Hardware Jumper Missing?\r\n");
            break;
        }
    }

    // 6. æ‰§è¡Œæ ¡å‡†
    if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED) == HAL_OK) {
        printf("[ADC System] Calibration SUCCESS!\r\n");
    }

    ControlCmd_t cmd = {0};
    uint8_t current_manual_flag = 0; // å±€éƒ¨å˜é‡è®°å½•æ‰‹åŠ¨æ ‡å¿—
    SHT20_Init_Mutex();
    
    for(;;) {
        // --- 1. è¯»å–ä¼ æ„Ÿå™¨æ•°æ® ---
        SHT20_Update_Data();
        float temp = SHT20_Get_Temperature();
        float hum = SHT20_Get_Humidity();
        
        // è¯»å– MQ2 (çƒŸé›¾) å‡å€¼
        uint32_t mq2_sum = 0;
        for(int i=0; i<5; i++) {
            mq2_sum += ADC_Read_Channel(ADC_CHANNEL_10);
            osDelay(5);
        }
        uint16_t mq2_val = mq2_sum / 5;
        uint8_t mq2_do = (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_4) == GPIO_PIN_RESET); 

        // è¯»å– MQ7 (CO)
        uint16_t mq7_val = ADC_Read_Channel(ADC_CHANNEL_12); 
        uint8_t mq7_do = (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_RESET); 

        // --- 2. çŠ¶æ€è¯»å–ï¼šè·å–å½“å‰æ‰‹åŠ¨æŠ¥è­¦æ ‡å¿— ---
        if (status_mutex != NULL && osMutexAcquire(status_mutex, 50) == osOK) {
            current_manual_flag = g_system_status.manual_alarm_flag;
            osMutexRelease(status_mutex);
        }

        // --- 3. æŠ¥è­¦é€»è¾‘åˆ¤å®š (æ ¸å¿ƒä¿®å¤éƒ¨åˆ†) ---
        uint8_t is_smoke = (mq2_do || (mq2_val > MQ2_THRESHOLD));
        uint8_t is_co = (mq7_val > MQ7_THRESHOLD);

        // æœ€ç»ˆå†³ç­–ï¼š(ç¯å¢ƒè¶…æ ‡) OR (æ‰‹åŠ¨å¼€å¯)
        uint8_t alarm_active = (temp > TEMPERATURE_THRESHOLD || is_smoke || is_co || current_manual_flag);

        if(alarm_active) {
            cmd.fan_state = 1; 
            cmd.led_mode = 1; // 1ä»£è¡¨é£æ‰‡è½¬ï¼ŒLEDé—ªçƒ
        } else {
            cmd.fan_state = 0; 
            cmd.led_mode = 0; // 0ä»£è¡¨å…³é—­
        }

        // --- 4. æ›´æ–°å…¨å±€çŠ¶æ€ ---
        if (status_mutex != NULL && osMutexAcquire(status_mutex, 100) == osOK) {
            g_system_status.temperature = temp;
            g_system_status.humidity = hum;
            g_system_status.mq2_adc = mq2_val;
            g_system_status.mq7_adc = mq7_val;
            g_system_status.smoke_alarm = is_smoke;
            g_system_status.co_alarm = is_co;
            
            // æ³¨æ„ï¼šä¸è¦è¦†ç›– manual_alarm_flagï¼Œå®ƒæ˜¯ WiFi ä»»åŠ¡æ§åˆ¶çš„
            g_system_status.fan_state = cmd.fan_state;
            g_system_status.led_state = cmd.led_mode;
            
            osMutexRelease(status_mutex);
        }
        
        // --- 5. è°ƒè¯•æ‰“å° ---
        printf("DEBUG -> T:%.1f MQ2:%d MQ7:%d MAN:%d | FAN:%s\r\n", 
               temp, mq2_val, mq7_val, current_manual_flag, 
               cmd.fan_state ? "ON" : "OFF");
               
        osDelay(1000);
    }
  /* USER CODE END Temperature_Task */
}

/* USER CODE BEGIN Header_vFan_Task */
/**
* @brief Function implementing the Fan_Task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_vFan_Task */
void vFan_Task(void *argument)
{
  /* USER CODE BEGIN Fan_Task */
 uint8_t local_fan_state = 0; 
    
    // °²È«Æô¶¯£ºÉÏµçÏÈÇ¿ÖÆ¹Ø±ÕËùÓĞÍâÉè
    Control_Fan(0);
    Control_Buzzer(0);
    
    printf("·çÉÈÈÎÎñÒÑ¾ÍĞ÷\r\n");
    
    for(;;)
    {
        if (osMutexAcquire(status_mutex, 100) == osOK) 
            {
                local_fan_state = g_system_status.fan_state;
                osMutexRelease(status_mutex);
            }

        // Ö´ĞĞ¿ØÖÆ
        Control_Fan(local_fan_state);

        if(local_fan_state == 1)
        {
            // ±¨¾¯Âß¼­£º1ÃëÏì/1ÃëÍ£
            uint32_t now = osKernelGetTickCount();
            if ((now / 1000) % 2 == 0) 
                Control_Buzzer(1); 
            else 
                Control_Buzzer(0); 
        }
        else
        {
            Control_Buzzer(0); // È·±£¹Ø±Õ
        }
        // 100ms ¼ì²éÒ»´Î×´Ì¬²¢´¦Àí±¨¾¯£¬¼È±£Ö¤ÏìÓ¦¿ì£¬ÓÖ²»Õ¼CPU
        osDelay(100); 
    }

  /* USER CODE END Fan_Task */
}

/* USER CODE BEGIN Header_vLED_Task */
/**
* @brief Function implementing the LED_Task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_vLED_Task */
void vLED_Task(void *argument)
{
  /* USER CODE BEGIN LED_Task */
	  uint8_t local_led_state = 0;
    uint8_t blink_flag = 0;
    
    printf("LEDÈÎÎñ(Í¬²½È«¾Ö×´Ì¬)Æô¶¯\r\n");
    
    for(;;)
    {
        // 1. ´ÓÈ«¾Ö×´Ì¬¶ÁÈ¡ LED Ä£Ê½ (0=³£ÁÁ, 1=ÉÁË¸)
        if (status_mutex != NULL)
        {
            // --- ĞŞ¸ÄÕâÀï ---
            if (osMutexAcquire(status_mutex, 100) == osOK) 
            {
                local_led_state = g_system_status.led_state; 
                osMutexRelease(status_mutex);
            }

        // 2. Ö´ĞĞ¿ØÖÆÂß¼­
        if(local_led_state == 0) 
        {
            // ÎÂ¶ÈÕı³££º³£ÁÁ
            Control_LED(1); 
        } 
        else 
        {
            // ÎÂ¶È¹ı¸ß£ºÉÁË¸
            blink_flag = !blink_flag; // ·­×ª×´Ì¬
            Control_LED(blink_flag);
        }
        
        // 3. µ÷ÕûÉÁË¸ÆµÂÊ
        // Èç¹û local_led_state Îª 1£¬ÕâÀï 200ms Ñ­»·Ò»´Î£¬
        // ÄÇÃ´ LED ¾ÍÊÇ 200ms ÁÁ¡¢200ms Ãğ£¬ÉÁË¸ÇåÎú¿É¼û¡£
        osDelay(200); 
    }
      
  /* USER CODE END LED_Task */
}
}
void vWiFi_Task(void *argument)
{
     printf("WiFiä»»åŠ¡å¯åŠ¨ (TCPæ¡¥æ¥æ¨¡å¼)\r\n");
    osDelay(2000);
    
    // å¤–éƒ¨å¼•ç”¨çš„ç¯å½¢ç¼“å†²åŒºå˜é‡
    extern uint8_t wifi_ring_buf[];
    extern volatile uint16_t wifi_pr;
    extern volatile uint16_t wifi_pw;

    for(;;)
    {
        // 1. ç¡®ä¿ WiFi å’Œ TCP è¿æ¥
        WiFi_Quick_Connect(); 
        osDelay(500);

        if (WiFi_Connect_TCP_Simple())
        {
            printf(">>> å·²å»ºç«‹ä¸ Ubuntu çš„ TCP è¿æ¥ï¼Œè¿›å…¥åŒå‘ä¼ è¾“ <<<\r\n");
            
            while (1)
            {
                // --- 1. æ¥æ”¶æ¥è‡ª Ubuntu (Qt) çš„æŒ‡ä»¤ ---
                // ä¼˜å…ˆå¤„ç†æ§åˆ¶æŒ‡ä»¤ï¼Œæé«˜è”åŠ¨çµæ•åº¦
                while (wifi_pr != wifi_pw) 
                {
                    uint8_t ch = wifi_ring_buf[wifi_pr++];
                    if (wifi_pr >= 256) wifi_pr = 0;

                    static char rx_cmd_buf[64];
                    static int rx_idx = 0;
                    rx_cmd_buf[rx_idx++] = (char)ch;
                    if (rx_idx >= 63) rx_idx = 0;
                    rx_cmd_buf[rx_idx] = '\0';

                    if (strstr(rx_cmd_buf, "ALARM:1")) {
												printf(">>> è¿œç¨‹æŒ‡ä»¤ï¼šå¼€å¯æŠ¥è­¦ <<<\n");
												osMutexAcquire(status_mutex, 100);
												g_system_status.manual_alarm_flag = 1; // å¿…é¡»è®¾ä¸º 1
												osMutexRelease(status_mutex);
												memset(rx_cmd_buf, 0, sizeof(rx_cmd_buf)); rx_idx = 0; // å¿…é¡»æ¸…ç©ºç¼“å­˜
										} 
										else if (strstr(rx_cmd_buf, "ALARM:0")) {
												printf(">>> è¿œç¨‹æŒ‡ä»¤ï¼šè§£é™¤æŠ¥è­¦ <<<\n");
												osMutexAcquire(status_mutex, 100);
												g_system_status.manual_alarm_flag = 0; // å¿…é¡»è®¾ä¸º 0
												osMutexRelease(status_mutex);
												memset(rx_cmd_buf, 0, sizeof(rx_cmd_buf)); rx_idx = 0; // å¿…é¡»æ¸…ç©ºç¼“å­˜
										}
                }

                // --- 2. å‘é€æ•°æ®åˆ° Ubuntu ---
                SystemStatus_t status; // è¿™é‡Œåªå®šä¹‰ä¸€æ¬¡ï¼
                if (osMutexAcquire(status_mutex, 100) == osOK)
                {
                    status = g_system_status; // æ‹·è´å…¨å±€çŠ¶æ€
                    osMutexRelease(status_mutex);
                    
                    // æ‰§è¡Œå‘é€
                    if (WiFi_Send_All_Sensors(&status) != 0) {
                        printf(">>> TCP å‘é€å¤±è´¥ï¼Œå°è¯•é‡è¿... <<<\r\n");
                        break; // è·³å‡ºå†…éƒ¨ whileï¼Œé‡æ–°å»ºç«‹ TCP è¿æ¥
                    }
                }

                // å¾ªç¯å»¶æ—¶ï¼Œæ§åˆ¶ä¸Šä¼ é¢‘ç‡ä¸º 1 ç§’ä¸€æ¬¡
                osDelay(1000); 
            }
        }
        else
        {
            printf(">>> æ— æ³•è¿æ¥ Ubuntu æœåŠ¡å™¨ï¼Œ5ç§’åé‡è¯•... <<<\r\n");
            osDelay(5000);
        }
    }
  /* USER CODE END WiFi_Task */
}
/* USER CODE BEGIN Header_vWiFi_Task */
/**
* @brief Function implementing the WiFi_Task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_vWiFi_Task */


/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

