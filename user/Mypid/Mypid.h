#ifndef __MYPID_H__
#define __MYPID_H__

#include "main.h"
typedef struct {
    float Kp;  // 比例系数
    float Ki;  // 积分系数
    float Kd;  // 微分系数

    float target;     // 目标值
    float actual;     // 实际值
    float error;      // 当前误差
    float last_error; // 上一次误差
    float integral;   // 误差积分（累计值）
    
    float output_max; // 输出限幅（防止输出太大烧电机/溢出）
} PID_Controller;

#define CH_SIGNAL_A  0
#define CH_SIGNAL_B  1

extern PID_Controller PID_A;
extern PID_Controller PID_B;
extern float	current_fre_A;
extern float  	base_fre_A;
extern float	current_fre_B;
extern float  	base_fre_B;

void PID_Init(PID_Controller *pid, float kp, double ki, float kd, float max_out);
double PID_Compute(PID_Controller *pid, double current_val);
void System_PID_Init();
void Adjust_Frequency_loop(uint8_t channel, float time_diff);
void Update_PID(void);
#endif