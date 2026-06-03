#ifndef __AD9834_H 
#define __AD9834_H 
 
	#include "main.h"
	
	#define TRIANGLE_WAVE	0x2002	//三角波
 
	#define SINE_WAVE		0x2008	//正弦波
 
	#define SQUARE_WAVE		0x2028	//方波
	
	#define PIN_SW			0x200	//引脚控制使能位
	
	/* AD9834晶振频率75MHz */ 
	#define AD9834_SYSTEM_COLCK     75000000UL 
 
	/*
		将更改成自己控制板的引脚。列如将AD9834_FSYNC脚改成PC2控制，则定义"#define AD9834_FSYNC GPIO_Pin_2"
		注意！！！
		更改完成后需在“void AD9834_Init(void)”初始化对应的引脚
	*/
 
	/* AD9834 控制引脚 */ 
	#define AD9834_FSYNC_PORT  			GPIOD
	#define AD9834_FSYNC_PIN			GPIO_PIN_11		//D11	输入数据的帧同步信号 低电平有效控制输入
	#define AD9834_SCLK_PORT  			GPIOB
	#define AD9834_SCLK_PIN				GPIO_PIN_10		//B10
	#define AD9834_SDATA_PORT			GPIOC
	#define AD9834_SDATA_PIN			GPIO_PIN_1		//C1
	#define AD9834_RESET_PORT			GPIOC
	#define AD9834_RESET_PIN			GPIO_PIN_4		//C4
	#define AD9834_FS_PORT				GPIOB
	#define AD9834_FS_PIN				GPIO_PIN_2		//B2
	#define AD9834_PS_PORT				GPIOB
	#define AD9834_PS_PIN				GPIO_PIN_11		//B11
	#define AD9834B_FSYNC_PORT  		GPIOI
	#define AD9834B_FSYNC_PIN			GPIO_PIN_11		//I11	输入数据的帧同步信号 低电平有效控制输入

 
 
	#define AD9834_FSYNC_SET   HAL_GPIO_WritePin(AD9834_FSYNC_PORT ,AD9834_FSYNC_PIN ,GPIO_PIN_SET) 
 
	#define AD9834_FSYNC_CLR   HAL_GPIO_WritePin(AD9834_FSYNC_PORT ,AD9834_FSYNC_PIN ,GPIO_PIN_RESET) 
 
	#define AD9834_SCLK_SET   HAL_GPIO_WritePin(AD9834_SCLK_PORT ,AD9834_SCLK_PIN ,GPIO_PIN_SET) 
 
	#define AD9834_SCLK_CLR   HAL_GPIO_WritePin(AD9834_SCLK_PORT ,AD9834_SCLK_PIN ,GPIO_PIN_RESET) 
 
	#define AD9834_SDATA_SET   HAL_GPIO_WritePin(AD9834_SDATA_PORT ,AD9834_SDATA_PIN ,GPIO_PIN_SET) 
 
	#define AD9834_SDATA_CLR   HAL_GPIO_WritePin(AD9834_SDATA_PORT ,AD9834_SDATA_PIN ,GPIO_PIN_RESET) 
 
	#define AD9834_RESET_SET   HAL_GPIO_WritePin(AD9834_RESET_PORT ,AD9834_RESET_PIN ,GPIO_PIN_SET) 
 
	#define AD9834_RESET_CLR   HAL_GPIO_WritePin(AD9834_RESET_PORT ,AD9834_RESET_PIN ,GPIO_PIN_RESET) 
 
	#define AD9834_PS_SET   HAL_GPIO_WritePin(AD9834_PS_PORT ,AD9834_PS_PIN ,GPIO_PIN_SET) 
 
	#define AD9834_PS_CLR   HAL_GPIO_WritePin(AD9834_PS_PORT ,AD9834_PS_PIN ,GPIO_PIN_RESET) 
	
	#define AD9834_FS_SET   HAL_GPIO_WritePin(AD9834_FS_PORT ,AD9834_FS_PIN ,GPIO_PIN_SET) 
 
	#define AD9834_FS_CLR   HAL_GPIO_WritePin(AD9834_FS_PORT ,AD9834_FS_PIN ,GPIO_PIN_RESET) 
	
	#define AD9834B_FSYNC_SET   HAL_GPIO_WritePin(AD9834B_FSYNC_PORT ,AD9834B_FSYNC_PIN ,GPIO_PIN_SET) 
 
	#define AD9834B_FSYNC_CLR   HAL_GPIO_WritePin(AD9834B_FSYNC_PORT ,AD9834B_FSYNC_PIN ,GPIO_PIN_RESET) 

	
	
	#define FREQ_REG_0		0x4000 	//频率寄存器0
 
	#define FREQ_REG_1		0x8000	//频率寄存器1
 
	#define PHASE_REG_0		0xC000	//相位寄存器0
	
	#define PHASE_REG_1		0xE000  //相位寄存器1
	
	
	
/* AD9834函数声明 */ 
void AD9834_Init(void);//AD9834引脚初始化
 
void AD9834_Write_16Bits(uint8_t channel, uint16_t data);//向AD9834写入16为数据
 
void AD9834_SetFrequency(uint8_t channel, uint16_t reg, float fre,uint16_t type);//设置频率值
 
void AD9834_SetPhase(uint8_t channel, uint16_t reg, uint16_t val);//设置相位值
 
#endif /* AD9834_H */ 
 