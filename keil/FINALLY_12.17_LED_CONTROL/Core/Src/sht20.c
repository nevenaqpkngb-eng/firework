// sht20.c
#include "sht20.h"
#include "cmsis_os2.h"

/* USER CODE BEGIN PV */
static float current_temperature = 0;
static float current_humidity = 0;
static osMutexId_t sht20_mutex = NULL;
/* USER CODE END PV */

uint16_t GET_Sht20_Hum_Tem(uint8_t reg_address)
{
    uint16_t value = 0;
    uint8_t buf[2] = {0x00, 0x00};
    
    // 发送读取命令
    if(HAL_I2C_Master_Transmit(&hi2c1, SHT20_ADDR_WRITE, &reg_address, 1, 100) != HAL_OK)
    {
        return 0xFFFF;
    }
    
    // 等待测量完成（温度85ms，湿度29ms）
    if(reg_address == SHT20_TEM_CMD)
        osDelay(85);
    else if(reg_address == SHT20_HUM_CMD)
        osDelay(29);
    
    // 读取数据
    if(HAL_I2C_Master_Receive(&hi2c1, SHT20_ADDR_READ, buf, sizeof(buf), 100) != HAL_OK)
    {
        return 0xFFFF;
    }
    
    value = ((buf[0] << 8) | buf[1]) & 0xFFFC;  // 清除状态位
    return value;
}

/* USER CODE BEGIN 0 */
// 新增函数：读取并更新温湿度数据
void SHT20_Update_Data(void)
{
    uint16_t tem_digital, hum_digital;
    
    tem_digital = GET_Sht20_Hum_Tem(SHT20_TEM_CMD);
    if(tem_digital == 0xFFFF) return;
    
    osDelay(50);  // 短暂延时
    
    hum_digital = GET_Sht20_Hum_Tem(SHT20_HUM_CMD);
    if(hum_digital == 0xFFFF) return;
    
    // 转换为实际值
    float temp = (float)tem_digital * 175.72f / 65536.0f - 46.85f;
    float hum = (float)hum_digital * 125.0f / 65536.0f - 6.0f;
    
    // 使用互斥锁更新数据
    if(sht20_mutex != NULL)
    {
        osMutexAcquire(sht20_mutex, osWaitForever);
        current_temperature = temp;
        current_humidity = hum;
        osMutexRelease(sht20_mutex);
        
        // 串口打印调试信息
        printf("Temperature: %.2f, Humidity: %.2f%%\n", temp, hum);
    }
}

// 获取当前温度
float SHT20_Get_Temperature(void)
{
    float temp = 0;
    if(sht20_mutex != NULL)
    {
        osMutexAcquire(sht20_mutex, osWaitForever);
        temp = current_temperature;
        osMutexRelease(sht20_mutex);
    }
    return temp;
}

// 获取当前湿度
float SHT20_Get_Humidity(void)
{
    float hum = 0;
    if(sht20_mutex != NULL)
    {
        osMutexAcquire(sht20_mutex, osWaitForever);
        hum = current_humidity;
        osMutexRelease(sht20_mutex);
    }
    return hum;
}

// 初始化互斥锁
void SHT20_Init_Mutex(void)
{
    if(sht20_mutex == NULL)
    {
        sht20_mutex = osMutexNew(NULL);
    }
}
/* USER CODE END 0 */