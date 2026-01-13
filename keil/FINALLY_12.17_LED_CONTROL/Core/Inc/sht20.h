/*
 * SHT20空气温湿度传感器头文件
*/

#include "stdint.h"
#include "main.h"
#include "gpio.h"
#include "i2c.h"
#include "usart.h"
#include "stdio.h"
#include "cmsis_os2.h"
// SHT20的设备地址
#define SHT20_ADDR	0x40

// SHT20的写方向寻址信号(0x80 = 0x40 << 1 | W)
#define SHT20_ADDR_WRITE	((SHT20_ADDR << 1)|0)

// SHT20的读方向寻址信号(0x81 = 0x40 << 1 | R)
#define SHT20_ADDR_READ ((SHT20_ADDR << 1)|1)

// SHT20的温度数字量寄存器地址
#define SHT20_TEM_CMD 0xE3

// SHT20的湿度数字量寄存器地址
#define SHT20_HUM_CMD	0xE5
void SHT20_Update_Data(void);
float SHT20_Get_Temperature(void);
float SHT20_Get_Humidity(void);
void SHT20_Init_Mutex(void);

/*
 * 用于获取SHT20空气温湿度数字量的函数
 * 参数：温度数字量寄存器地址/湿度数字量寄存器地址
 * 返回值：获取的空气温度/湿度数字量的值
*/
uint16_t GET_Sht20_Hum_Tem(uint8_t reg_address);

/*
 * 将空气温湿度数字量转换为模拟量，并串口打印输出
 * 参数：温度的数字量、湿度的数字量
 * 返回值：无
*/
void TEM_HUM_Digital_To_Analog(uint16_t tem_digital, uint16_t hum_digital);

