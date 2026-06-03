#include "AD9834.h" 
#include "spi.h"

extern SPI_HandleTypeDef hspi2;
/**************************************************************** 
** 函数名称 ：AD9834_Write_16Bits
** 函数功能 ：向AD9834写入16为数据
** 入口参数 ：data --  要写入的16位数据
** 出口参数 ：无
** 函数说明 ：无
*****************************************************************/ 
void AD9834_Write_16Bits(uint8_t channel, uint16_t data) 
{ 
	
    // 1. 根据通道手动拉低对应的片选
    if (channel == 1) {
        AD9834_FSYNC_CLR; 
    } else if (channel == 2) {
        AD9834B_FSYNC_CLR;
    }
 
    // 2. 硬件发送 (CubeMX 配置了 16Bits 模式，这里 Size=1 代表一个16位字)
    HAL_SPI_Transmit(&hspi2, (uint8_t*)&data, 1, 10);
 
   if (channel == 1) {
        AD9834_FSYNC_SET;
    } else if (channel == 2) {
        AD9834B_FSYNC_SET;
    }
}  
 
/**************************************************************** 
** 函数名称 ：AD9834_Init
** 函数功能 ：初始化AD9834引脚
** 入口参数 ：无
** 出口参数 ：无
** 函数说明 ：无
*****************************************************************/ 
void AD9834_Init(void) 
{
	// 初始化控制引脚
    AD9834_RESET_SET;  // 复位
    HAL_Delay(1);
    AD9834_RESET_CLR;  // 释放复位
    
    AD9834_PS_CLR;     // 选 PHASE0
    AD9834_FS_CLR;     // 选 FREQ0
    AD9834_FSYNC_SET;  // 芯片A 片选拉高，默认不通信
    AD9834B_FSYNC_SET; // 芯片B 片选拉高，默认不通信

    // 初始化寄存器 (B28模式)
    AD9834_Write_16Bits(1,0x2100); 
    AD9834_Write_16Bits(1,0x2038); 
    AD9834_Write_16Bits(1,0xC000); 
    AD9834_Write_16Bits(1,0x2000); 
	
	// 初始化芯片B的寄存器 (B28模式)
    AD9834_Write_16Bits(2, 0x2100); 
    AD9834_Write_16Bits(2, 0x2038); 
    AD9834_Write_16Bits(2, 0xC000); 
    AD9834_Write_16Bits(2, 0x2000);
}
 
/**************************************************************** 
** 函数名称 ：AD9834_SetPhase
** 函数功能 ：设置频率值
** 入口参数 ：reg -- 要写入的平率寄存器(FREQ_REG_0FREQ_REG_1) 
						 fre -- 频率值  				范围：（0Hz~268435455Hz）
						 type -- 波形类型及控制方式  类型（三角波，方波，正弦波），控制方式（引脚控制或位控制）
** 出口参数 ：无
** 函数说明 ：寄存器的“PIN/SW”位为1时将使用相应的控制引脚来控制频率寄存器
						 寄存器的“PIN/SW”位为0时将使用相应的控制位来控制频率寄存器
*****************************************************************/ 
void AD9834_SetFrequency(uint8_t channel, uint16_t reg, float fre,uint16_t type)
{
 
	uint16_t freqHi = reg;
	uint16_t freqLo = reg;
 
	unsigned long val=(268435456.0/AD9834_SYSTEM_COLCK)*fre;
	freqHi |= ((val & 0xFFFC000) >> 14);
	freqLo |= ((val&0x3FFF));
 
	AD9834_Write_16Bits(channel,type);
	AD9834_Write_16Bits(channel,freqLo);
	AD9834_Write_16Bits(channel,freqHi);
 
}
 
/*********************************************************************************************************
** 函数名称 ：AD9834_SetPhase
** 函数功能 ：设置相位
** 入口参数 ：reg--要写入的寄存器(PHASE_REG_0或PHASE_REG_1)
						 val--相位值						范围：(0~4095对应0°~360°)
** 出口参数 ：无
** 函数说明 ：寄存器的“PIN/SW”位为1时将使用相应的控制引脚来控制相位寄存器
						 寄存器的“PIN/SW”位为0时将使用相应的控制位来控制相位寄存器
*********************************************************************************************************/
void AD9834_SetPhase(uint8_t channel, uint16_t reg, uint16_t val)
{
	uint16_t phase = reg|val;
	AD9834_Write_16Bits(channel,phase);
}
 