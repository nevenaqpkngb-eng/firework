#include "wifi.h"
#include "string.h"
#include "stdio.h"
#include "main.h"

// WiFiƒ£øÈ π”√UART5
extern UART_HandleTypeDef huart5;



// AT√¸¡Ó
#define AT_CMD_BASIC "AT\r\n"
#define AT_CMD_RESET "AT+RST\r\n"
#define AT_CMD_MODE "AT+CWMODE=1\r\n"
#define AT_CMD_CONNECT "AT+CWJAP=\"%s\",\"%s\"\r\n"
#define AT_CMD_TCP_CONNECT "AT+CIPSTART=\"TCP\",\"%s\",%u\r\n"
#define AT_CMD_SEND "AT+CIPSEND=%d\r\n"
#define AT_CMD_CLOSE "AT+CIPCLOSE\r\n"
#define WIFI_RX_BUF_SIZE 256
uint8_t wifi_rx_data;             // ÷–∂œΩ” ’µ•∏ˆ◊÷Ω⁄
uint8_t wifi_ring_buf[WIFI_RX_BUF_SIZE];
volatile uint16_t wifi_pw = 0;    // –¥÷∏’Î
volatile uint16_t wifi_pr = 0;    // ∂¡÷∏’Î
void WiFi_Start_IT_Receive(void) {
    HAL_UART_Receive_IT(&huart5, &wifi_rx_data, 1);
}
// ¥Æø⁄Ω” ’÷–∂œªÿµ˜∫Ø ˝
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == UART5) {
        // √ø ’µΩ“ª∏ˆ◊÷Ω⁄£¨»√ƒ„µƒ LED1 µ∆…¡“ªœ¬£®ªÚ’ﬂ‘⁄µ˜ ‘÷˙ ÷ø¥”–√ª”– ‰≥ˆ£©
        // HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin); 

        wifi_ring_buf[wifi_pw++] = wifi_rx_data;
        if (wifi_pw >= WIFI_RX_BUF_SIZE) wifi_pw = 0;
        
        HAL_UART_Receive_IT(&huart5, &wifi_rx_data, 1);
    }
}
extern UART_HandleTypeDef huart5;

 bool wifi_connected = false;
 bool tcp_connected = false;
void WiFi_Flush(void)
{
    // ÷ÿ÷√ª∫≥Â«¯÷∏’Î
    wifi_pw = 0;
    wifi_pr = 0;
    memset(wifi_ring_buf, 0, WIFI_RX_BUF_SIZE);
    
    // °æπÿº¸°ø£∫«Â≥˝¥Æø⁄¥ÌŒÛ±Í÷æ£¨∑¿÷π ORE À¯À¿
    __HAL_UART_CLEAR_IT(&huart5, UART_CLEAR_OREF | UART_CLEAR_NEF | UART_CLEAR_FEF | UART_CLEAR_PEF);
    
    // ÷ÿ–¬ø™∆Ù÷–∂œΩ” ’
    HAL_UART_Receive_IT(&huart5, &wifi_rx_data, 1);
}
void WiFi_Clear(void)
{
    uint8_t dummy;
    for (int i = 0; i < 20; i++)
    {
        HAL_UART_Receive(&huart5, &dummy, 1, 1);
    }
}

// ∑¢ÀÕAT√¸¡Ó£®ºÚµ•∞Ê±æ£©
void WiFi_Send_AT(const char* cmd)
{
  // WiFi_Flush(); // ∑¢ÀÕ«∞«Âø’÷Æ«∞µƒ≤–¡Ù ˝æ›£®±»»Á WIFI GOT IP£©
    HAL_UART_Transmit(&huart5, (uint8_t*)cmd, strlen(cmd), 1000);
}

// 1. ¡¨Ω”WiFi
void WiFi_Quick_Connect(void)
{
   printf("\r\n--- ∆Ù∂Ø WiFi ”≤º˛Õ¨≤Ω ---\r\n");
    
    // «ø÷∆Õ¨≤Ω£∫¡¨∑¢»˝∏ˆ AT ÷±µΩ OK
    for(int i=0; i<3; i++) {
        WiFi_Send_AT("AT\r\n");
        if(WiFi_Wait_Response("OK", 500)) break;
        osDelay(500);
    }

    // πÿ±’ªÿœ‘£®∑«≥£÷ÿ“™£¨»Áπ˚±®¥Ì“≤ºÃ–¯£©
    WiFi_Send_AT("ATE0\r\n");
    WiFi_Wait_Response("OK", 1000);

    WiFi_Send_AT("AT+CWMODE=1\r\n");
    WiFi_Wait_Response("OK", 1000);
    
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "AT+CWJAP=\"%s\",\"%s\"\r\n", WIFI_SSID, WIFI_PASSWORD);
    printf("’˝‘⁄¡¨Ω”¬∑”…∆˜...\r\n");
    WiFi_Send_AT(cmd);
    
    if (WiFi_Wait_Response("OK", 10000)) {
        printf(">>> WiFi ¡¨Ω”≥…π¶ <<<\r\n");
    }
}

// ≈‰Ã◊π§æﬂ∫Ø ˝£∫‘⁄÷∏∂® ±º‰ƒ⁄µ»¥˝¥Æø⁄∑µªÿ‘§∆⁄µƒ◊÷∑˚¥Æ
bool WiFi_Wait_Response(const char* expected, uint32_t timeout_ms)
{
  static char temp_buf[512];
    uint16_t temp_len = 0;
    uint32_t start = HAL_GetTick();
    
    memset(temp_buf, 0, sizeof(temp_buf));

    while (HAL_GetTick() - start < timeout_ms)
    {
        // ºÏ≤È «∑Ò”– ˝æ›∂¡»Î
        while (wifi_pr != wifi_pw)
        {
            uint8_t ch = wifi_ring_buf[wifi_pr++];
            if (wifi_pr >= WIFI_RX_BUF_SIZE) wifi_pr = 0;

            if (temp_len < sizeof(temp_buf) - 1) {
                temp_buf[temp_len++] = (char)ch;
                temp_buf[temp_len] = '\0';

                //  µ ±∆•≈‰
                if (strstr(temp_buf, expected) != NULL) {
                    printf("\r\n[Module OK]: %s\r\n", temp_buf);
                    return true;
                }
            }
        }
        
        // »Áπ˚∑¢œ÷÷–∂œ“‚Õ‚Õ£÷π£®HALƒ⁄≤ø◊¥Ã¨≤ª « BUSY_RX£©£¨«ø÷∆÷ÿ∆Ù
        if (huart5.RxState == HAL_UART_STATE_READY) {
            HAL_UART_Receive_IT(&huart5, &wifi_rx_data, 1);
        }
        
        osDelay(1); 
    }
    return false;
}

// –ﬁ∏ƒ∫Ûµƒ TCP ¡¨Ω”∫Ø ˝
bool WiFi_Connect_TCP_Simple(void)
{
      printf("\r\n◊º±∏¡¨Ω”TCP∑˛ŒÒ∆˜...\r\n");
    osDelay(500); // ‘ˆº”–°—” ±£¨»√ƒ£øÈ¥≠ø⁄∆¯

    // 1. …Ë÷√µ•¡¨Ω”
    printf("÷¥–– AT+CIPMUX=0: ");
    WiFi_Send_AT("AT+CIPMUX=0\r\n");
    if (WiFi_Wait_Response("OK", 2000)) {
        printf(" -> ≥…π¶\r\n");
    } else {
        printf(" ->  ß∞‹\r\n");
        // »Áπ˚ ß∞‹¡À£¨≥¢ ‘∑¢“ª¥Œπÿ±’÷∏¡Ó£¨«ø÷∆∏¥Œª◊¥Ã¨
        WiFi_Send_AT("AT+CIPCLOSE\r\n");
        osDelay(100);
        // ’‚¿Ô≤ª∑µªÿ false£¨≥¢ ‘ºÃ–¯Õ˘œ¬◊ﬂ£¨”– ±∫Ú∆‰ µ“—æ≠…Ë÷√∫√¡À
    }

    // 2. ¡¨Ω” TCP
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "AT+CIPSTART=\"TCP\",\"%s\",%u\r\n", 
             SERVER_IP, SERVER_PORT);
    printf("¡¨Ω”∑˛ŒÒ∆˜: %s", cmd);
    WiFi_Send_AT(cmd);
    
    if (WiFi_Wait_Response("CONNECT", 5000) || WiFi_Wait_Response("OK", 1000))
    {
        tcp_connected = true;
        printf(">>> TCP¡¨Ω”≥…π¶£° <<<\r\n");
        return true;
    }
    
    printf(">>> TCP¡¨Ω” ß∞‹ <<<\r\n");
    return false;
}
int WiFi_Send_CIPSENDEX(const char* data) {
    char cmd[64];
    
    // 1. Õ¨≤Ω∂¡÷∏’Î£¨∂™∆˙÷Æ«∞µƒæ… ˝æ›
    wifi_pr = wifi_pw; 
    
    // 2. ∑¢ÀÕ≥§∂»÷∏¡Ó
    int len = strlen(data);
    snprintf(cmd, sizeof(cmd), "AT+CIPSEND=%d\r\n", len);
    HAL_UART_Transmit(&huart5, (uint8_t*)cmd, strlen(cmd), 1000);
    
    // 3. µ»¥˝ > Ã· æ∑˚
    uint32_t start = HAL_GetTick();
    bool found_prompt = false;
    while (HAL_GetTick() - start < 2000) {
        if (wifi_pr != wifi_pw) {
            uint8_t ch = wifi_ring_buf[wifi_pr++];
            if (wifi_pr >= WIFI_RX_BUF_SIZE) wifi_pr = 0;
            if (ch == '>') {
                found_prompt = true;
                break;
            }
        }
        osDelay(5); // ±ÿ–Î”– osDelay ‘ –Ì∆‰À˚»ŒŒÒ‘À––
    }

    if (found_prompt) {
        // 4. ∑¢ÀÕ’Ê µ ˝æ›
        HAL_UART_Transmit(&huart5, (uint8_t*)data, len, 1000);
        
        // 5. µ»¥˝ SEND OK
        if (WiFi_Wait_Response("SEND OK", 3000)) {
            return 0; 
        }
        printf("DEBUG: ∑¢ÀÕ ˝æ›∫Û√ªµ»µΩ SEND OK\r\n");
    } else {
        printf("DEBUG: √ªµ»µΩ > ∑˚∫≈\r\n");
    }
    return -1;
}
int WiFi_Send_All_Sensors(SystemStatus_t *status)
{
       char data[256]; // Â¢ûÂä†ÁºìÂÜ≤Âå∫ÈïøÂ∫¶ÔºåÂõ†‰∏∫Êï∞ÊçÆÂèòÂ§ö‰∫Ü
    
    // ‰ΩøÁî® UTF-8 ÁºñÁ†ÅÊâãÂä®ÈáçÊñ∞ËæìÂÖ•‰∏≠ÊñáÔºåËß£ÂÜ≥‰Ω†‰πãÂâçÁöÑ‰π±Á†ÅÈóÆÈ¢ò
    snprintf(data, sizeof(data), 
             "Ê∏©Â∫¶=%.1f,ÊπøÂ∫¶=%.1f,ÁÉüÈõæ=%s,ÁÉüÈõæÂÄº=%d,CO=%s,COÂÄº=%d,È£éÊâá=%s,ÁÅØÂÖâ=%s\r\n",
             status->temperature, 
             status->humidity, 
             status->smoke_alarm ? "Êä•Ë≠¶" : "Ê≠£Â∏∏", 
             status->mq2_adc,
             status->co_alarm ? "Êä•Ë≠¶" : "Ê≠£Â∏∏",
             status->mq7_adc,
             status->fan_state ? "ÂºÄÂêØ" : "ÂÖ≥Èó≠", 
             status->led_state ? "Èó™ÁÉÅ" : "Â∏∏‰∫Æ");
    
    return WiFi_Send_CIPSENDEX(data);
}
