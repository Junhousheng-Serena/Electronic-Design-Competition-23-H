/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "comp.h"
#include "dma.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "fmc.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "arm_math.h"
#include "math.h"
#include "fft.h"
#include "wave_get_gen.h"
#include "lcd.h"
#include "AD9834.h"
#include "Mypid.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
#define ADC_BUF_LEN  1024
#define CH_SIGNAL_A  0
#define CH_SIGNAL_B  1
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
uint32_t adc_buf[ADC_BUF_LEN];
float fft_mag[ADC_BUF_LEN/2];
float fft_out[ADC_BUF_LEN];
uint8_t adc_flag;
float fs = 640000.0f;

int peaks[ADC_BUF_LEN / 2]; // fft��ֵ����
int peaks_num = 0;         // fft��ֵ����

float fre_test = 50000.0;
float step = 75e6/268435456.0;
uint8_t key_flag = 0;
uint8_t PID_Flag1 = 0;
uint8_t PID_Flag2 = 0;
uint8_t PID_Flag3 = 0;
uint8_t PID_Compute_Flag = 0;

volatile uint16_t Cap_Val_Ref = 0;    // 参考信号捕获值
volatile uint16_t Cap_Val_AD9834 = 0; // AD9834捕获值
volatile uint16_t Cap_Val_AD9833 = 0;
volatile float Measured_Phase_Err_A = 0.0f; 
volatile float Measured_Phase_Err_B = 0.0f;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MPU_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
//�����ض���
int fputc(int ch,FILE *f)
{
HAL_UART_Transmit(&huart6,(uint8_t *)&ch,1,HAL_MAX_DELAY);
return ch;
}
int fgetc(FILE *f)
{
uint8_t ch;
HAL_UART_Receive( &huart6,(uint8_t*)&ch,1, HAL_MAX_DELAY );
return ch;
}

float hanning_table[ADC_BUF_LEN];
void gen_hanning_table(){
	for(int i=0; i < ADC_BUF_LEN; i++) {
		hanning_table[i] = 0.5f * (1.0f - cosf(2.0f * PI * i / (ADC_BUF_LEN - 1)));
	}
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc){
	HAL_TIM_Base_Stop(&htim2);
	HAL_ADC_Stop_DMA(&hadc2);
	adc_flag = 1;
	fft_init(adc_buf);
//	for(int i = 0;i< ADC_BUF_LEN; i++){
//			printf("%d\r\n", adc_buf[i]);
//		 }
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
    if (GPIO_Pin == key1_Pin) {
      HAL_TIM_Base_Start_IT(&htim7);
    }
	else if (GPIO_Pin == key2_Pin) {
      HAL_TIM_Base_Start_IT(&htim7);
	}
}

volatile uint32_t period_ticks = 0;     // 动态记录当前频率的一个周期对应多少计数值
//输入捕获中断，更新相位差
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim) {
	static uint16_t Last_Cap_Val_Ref = 0; // 静态变量，记录上一次的参考值

	if(htim->Instance == TIM5){
		if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1) {//捕获参考C信号
			Cap_Val_Ref = (uint16_t)HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
			// 实时计算当前波形的周期计数值 (防溢出相减)
            period_ticks = (uint32_t)(uint16_t)(Cap_Val_Ref - Last_Cap_Val_Ref); 
            Last_Cap_Val_Ref = Cap_Val_Ref;
		}
		if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2) {//捕获AD输出A信号
			// 算出 A 的相位差
			Cap_Val_AD9834 = (uint16_t)HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);
			// 算出原始的计数值偏差
            int32_t current_diff = (uint32_t)(uint16_t)(Cap_Val_Ref - Cap_Val_AD9834);
            // 如果差值大于半个周期，说明相位超过了 180度，抄近道
            if (current_diff > (int32_t)(period_ticks / 2)) {
                current_diff -= (int32_t)period_ticks;
            } 
            // 如果差值小于负的半个周期，说明相位小于 -180度，抄近道
            else if (current_diff < -(int32_t)(period_ticks / 2)) {
                current_diff += (int32_t)period_ticks;
            }
            // 将处理好的“最短路”计数值误差传给 PID
            Measured_Phase_Err_A = (float)current_diff;
			PID_Flag2 = 1;
		}
		if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_3) {//捕获AD输出B信号
			// 算出B的相位差
			Cap_Val_AD9833 = (uint16_t)HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_3);
            int32_t current_diff = (uint32_t)(uint16_t)(Cap_Val_Ref - Cap_Val_AD9833);
            if (current_diff > (int32_t)(period_ticks / 2)) {
                current_diff -= (int32_t)period_ticks;
            } 
            else if (current_diff < -(int32_t)(period_ticks / 2)) { 
                current_diff += (int32_t)period_ticks;
            }
            Measured_Phase_Err_B = (float)current_diff;
			PID_Flag3 = 1;
		}
	}
}
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
	if(htim==(&htim7))//按键消抖 步进5khz
	{
		HAL_TIM_Base_Stop_IT(&htim7);
		if(HAL_GPIO_ReadPin(key1_GPIO_Port,key1_Pin)==0){
			key_flag = 1;
			fre_test += 5000;
		}
		if(HAL_GPIO_ReadPin(key2_GPIO_Port,key2_Pin)==0){
			key_flag = 1;
			fre_test -= 5000;
		}
	}
	if(htim == (&htim12)){//1ms计算PID
		if(PID_Flag1 && PID_Flag2){
			PID_Compute_Flag = 1;
		}
	}
}

//extern void fft_data_process_test(void);
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

  /* Enable the CPU Cache */

  /* Enable I-Cache---------------------------------------------------------*/
  SCB_EnableICache();

  /* Enable D-Cache---------------------------------------------------------*/
  SCB_EnableDCache();

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_FMC_Init();
  MX_TIM2_Init();
  MX_SPI2_Init();
  MX_ADC2_Init();
  MX_TIM7_Init();
  MX_COMP1_Init();
  MX_USART6_UART_Init();
  MX_TIM12_Init();
  MX_TIM5_Init();
  /* USER CODE BEGIN 2 */
//	lcd_init();
//	lcd_show_string(10, 40, 240, 32, 32, "STM32", RED);

	gen_hanning_table();
	
	System_PID_Init();
	
	HAL_ADC_Start_DMA(&hadc2, (uint32_t*)adc_buf, ADC_BUF_LEN);
	HAL_TIM_Base_Start(&htim2);
	HAL_TIM_Base_Start_IT(&htim12);
	
	AD9834_Init();
	AD9834_SetFrequency(1,FREQ_REG_0, fre_test, SQUARE_WAVE);
	AD9834_SetFrequency(2,FREQ_REG_0, fre_test, TRIANGLE_WAVE);
	
	HAL_TIM_IC_Start_IT(&htim5, TIM_CHANNEL_1);
	HAL_TIM_IC_Start_IT(&htim5, TIM_CHANNEL_2);
	HAL_TIM_IC_Start_IT(&htim5, TIM_CHANNEL_3);
	HAL_COMP_Start(&hcomp1);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	 if(adc_flag){
		adc_flag = 0;
		
		fft_data_process_test();
//		 for(int i = 0;i< ADC_BUF_LEN; i++){
//			printf("%d\r\n", adc_buf[i]);
//		 }
//		 for(int i = 0;i< ADC_BUF_LEN/2; i++){
//			printf("%f\r\n", fft_mag[i]);
//		 }
		Update_PID();
		HAL_ADC_Start_DMA(&hadc2, (uint32_t*)adc_buf, ADC_BUF_LEN);
		HAL_TIM_Base_Start(&htim2);
		if(base_fre_A >= 10000.0f){
			PID_Flag1 = 1;
		}
	 }
	 
	 if(PID_Compute_Flag){
		PID_Compute_Flag = 0;
		Adjust_Frequency_loop(1, Measured_Phase_Err_A);
		Adjust_Frequency_loop(2, Measured_Phase_Err_B);
	 }
	 if(key_flag){
		key_flag = 0;
		 if(base_freq [0][1] == SINE_WAVE){
			AD9834_SetFrequency(1,FREQ_REG_0, fre_test, SINE_WAVE);
		 }
		else if(base_freq [0][1] == TRIANGLE_WAVE){
			AD9834_SetFrequency(1,FREQ_REG_0, fre_test, TRIANGLE_WAVE);
		}
		if(base_freq [1][1] == SINE_WAVE){
			AD9834_SetFrequency(2,FREQ_REG_0, fre_test, SINE_WAVE);
		 }
		else if(base_freq [1][1] == TRIANGLE_WAVE){
			AD9834_SetFrequency(2,FREQ_REG_0, fre_test, TRIANGLE_WAVE);
		}
	 }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 5;
  RCC_OscInitStruct.PLL.PLLN = 192;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 5;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER1;
  MPU_InitStruct.BaseAddress = 0x20000000;
  MPU_InitStruct.Size = MPU_REGION_SIZE_128KB;
  MPU_InitStruct.SubRegionDisable = 0x00;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_FULL_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_ENABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_NOT_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Number = MPU_REGION_NUMBER2;
  MPU_InitStruct.BaseAddress = 0x24000000;
  MPU_InitStruct.Size = MPU_REGION_SIZE_512KB;
  MPU_InitStruct.SubRegionDisable = 0x0;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Number = MPU_REGION_NUMBER3;
  MPU_InitStruct.BaseAddress = 0x30000000;
  MPU_InitStruct.IsShareable = MPU_ACCESS_NOT_SHAREABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Number = MPU_REGION_NUMBER4;
  MPU_InitStruct.BaseAddress = 0x38000000;
  MPU_InitStruct.Size = MPU_REGION_SIZE_64KB;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Number = MPU_REGION_NUMBER5;
  MPU_InitStruct.BaseAddress = 0x60000000;
  MPU_InitStruct.Size = MPU_REGION_SIZE_256MB;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Number = MPU_REGION_NUMBER6;
  MPU_InitStruct.BaseAddress = 0xC0000000;
  MPU_InitStruct.Size = MPU_REGION_SIZE_32MB;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_CACHEABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Number = MPU_REGION_NUMBER7;
  MPU_InitStruct.BaseAddress = 0x80000000;
  MPU_InitStruct.Size = MPU_REGION_SIZE_256MB;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_HFNMI_PRIVDEF);

}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
