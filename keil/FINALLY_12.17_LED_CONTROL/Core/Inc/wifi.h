#ifndef __WIFI_H
#define __WIFI_H

#include "main.h"
#include "usart.h"
#include <stdbool.h>
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os2.h"
#include "SHT20.h"
#include "wifi.h"
// WiFi模块引脚定义
#define WIFI_RX_Pin GPIO_PIN_2
#define WIFI_RX_GPIO_Port GPIOD
#define WIFI_TX_Pin GPIO_PIN_12
#define WIFI_TX_GPIO_Port GPIOC
#define WIFI_SSID "TYMYD"           // 改为你的WiFi名称
#define WIFI_PASSWORD "78237823"   // 改为你的WiFi密码
#define SERVER_IP "192.168.0.102"           // 你的Ubuntu IP
#define SERVER_PORT 8888                 // TCP服务器端口
#define FAN_Pin GPIO_PIN_6      // PC6
#define FAN_GPIO_Port GPIOC
#define LED1_Pin GPIO_PIN_4     // PC4
#define LED1_GPIO_Port GPIOC
#define TEMPERATURE_THRESHOLD 35.0f


int WiFi_Send_Simple(float temp, float humi, uint32_t count);

void WiFi_Start_IT_Receive(void);
// 全局变量
static bool tcp_active = false;
// 连接状态枚举
typedef enum {
    CONN_IDLE = 0,
    CONN_WIFI_CONNECTED,
    CONN_TCP_CONNECTED,
    CONN_ERROR
} ConnectionState_t;

static ConnectionState_t conn_state = CONN_IDLE;
// WiFi连接状态
typedef enum {
    WIFI_DISCONNECTED = 0,
    WIFI_CONNECTING,
    WIFI_CONNECTED,
    WIFI_ERROR
} WiFi_Status_t;

// 函数声明
int WiFi_Send_All_Sensors(SystemStatus_t *status);
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);
void WiFi_Flush(void);
bool WiFi_Wait_Response(const char* expected, uint32_t timeout_ms);
bool WiFi_Connect_TCP_Simple(void);
void WiFi_Quick_Connect(void);
int WiFi_Send_CIPSENDEX(const char* data);
int WiFi_Send_Temp_Humi(float temp, float humi, uint8_t fan, uint8_t led);
void WiFi_Command(const char* cmd, int delay_ms);
int WiFi_Send_Sensor_Data(float temp, float humi, uint32_t count);
void WiFi_Setup(void);
void WiFi_Init(void);
bool WiFi_Connect(const char* ssid, const char* password);
bool WiFi_Connect_Server(const char* ip, uint16_t port);
int WiFi_Send_Data(const char* data);
void WiFi_Disconnect_Server(void);
WiFi_Status_t WiFi_Get_Status(void);
void WiFi_Process(void);
void WiFi_Restart(void);
void WiFi_Clear_Response(void);
void WiFi_Clear_Rx_Buffer(void);
void WiFi_Send_AT(const char* cmd);
bool WiFi_Read_Response(uint32_t timeout_ms, const char* expected);
int WiFi_Check_Response(const char* expected, int timeout_ms);
void WiFi_Clear_Rx_Buffer(void);
bool WiFi_Check_TCP_Connection(void);
void WiFi_Smart_Reconnect(void);
bool WiFi_Quick_Check(void);
bool WiFi_Manage_Connection(void);
int WiFi_Send_Data_Smart(const char* data);
bool WiFi_Set_Transfer_Mode(void);
void WiFi_Wait_Ready(void);
bool WiFi_Verify_TCP_Connection(void);
#endif /* __WIFI_H */