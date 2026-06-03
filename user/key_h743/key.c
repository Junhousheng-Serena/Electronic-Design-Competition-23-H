#include "key.h"
#include "main.h"

//**********************定时器消抖方法*******************//
//void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
//    if (GPIO_Pin == key1_Pin) {
//      HAL_TIM_Base_Start_IT(&htim7);
//    }
//	else if (GPIO_Pin == key2_Pin) {
//      HAL_TIM_Base_Start_IT(&htim7);
//	}
//}

//void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
//	if(htim==(&htim7))
//	{
//		HAL_TIM_Base_Stop_IT(&htim7);
//		if(HAL_GPIO_ReadPin(key1_GPIO_Port,key1_Pin)==0){        
//			
//		}
//		if(HAL_GPIO_ReadPin(key2_GPIO_Port,key2_Pin)==0){
//			
//		}
//	}
//}


//***********************时间戳消抖方法********************//
//volatile uint32_t last_press_time = 0; // 记录上次按下的时间

//void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
//{
//    if (GPIO_Pin == KEY_START_Pin)
//    {
//        uint32_t current_time = HAL_GetTick(); // 获取当前系统时间(ms)
//        
//        // 判断距离上次按下是否超过 200ms
//        if ((current_time - last_press_time) > 200) 
//        {
//            // 如果超过200ms，说明是一次新的有效按键，不是抖动
//            is_running = 1; // 执行功能
//            
//            last_press_time = current_time; // 更新时间戳
//        }
//    }
//}
