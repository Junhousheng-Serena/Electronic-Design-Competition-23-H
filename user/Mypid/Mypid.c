#include "Mypid.h"
#include "AD9834.h"
#include "fft.h"
#include "wave_get_gen.h"
void PID_Init(PID_Controller *pid, float kp, double ki, float kd, float max_out) {
    pid->Kp = kp;
    pid->Ki = ki;
    pid->Kd = kd;
    pid->output_max = max_out;
    pid->target = 0;
    pid->integral = 0;
    pid->last_error = 0;
}

double PID_Compute(PID_Controller *pid, double current_val) {
    // 1. 计算当前误差
    pid->error = pid->target - current_val;
	
    // 2. 计算积分项 (I)
    pid->integral += pid->error;
    
    // 3. 积分限幅 (防止积分项失控，这里的限幅要结合 Ki 一起看)
    // 修改为：把乘以 Ki 之后的真实影响值限制在最大输出的 80% 以内
    double integral_effect = pid->Ki * pid->integral;
    if (integral_effect > pid->output_max * 0.8f) {
        pid->integral = (pid->output_max * 0.8f) / pid->Ki;
    } else if (integral_effect < -pid->output_max * 0.8f) {
        pid->integral = -(pid->output_max * 0.8f) / pid->Ki;
    }

    // 4. 计算微分项 (D)
    float derivative = pid->error - pid->last_error;

    // 5. 计算最终输出 (P + I + D)
    double output = (pid->Kp * pid->error) + 
                   (pid->Ki * pid->integral) + 
                   (pid->Kd * derivative);

    // 6. 输出限幅
    if (output > pid->output_max) output = pid->output_max;
    if (output < -pid->output_max) output = -pid->output_max;

    // 7. 更新历史误差，为下一次计算做准备
    pid->last_error = pid->error;

    return output;
}

PID_Controller PID_A;
PID_Controller PID_B;
float max_amplifer = 200.0f;
void System_PID_Init(void){
	PID_Init(&PID_A, 0.000005f, -0.00000000001f, 0.000000000f, max_amplifer);
	PID_A.target = 0.0f;
	PID_Init(&PID_B, 0.000005f, 0.00000000020f, 0.0000000001f, max_amplifer);
	PID_B.target = 0.0f;
}

float	current_fre_A = 0.0f;
float  	base_fre_A = 0.0f;
float	current_fre_B = 0.0f;
float  	base_fre_B = 0.0f;
extern float base_freq[2][3];

void Update_PID(void){
	base_fre_A = base_freq[0][0];
	base_fre_B = base_freq[1][0];
	
	if (current_fre_A == 0.0f) current_fre_A = base_fre_A;
    if (current_fre_B == 0.0f) current_fre_B = base_fre_B;
}

extern uint32_t period_ticks;
void Adjust_Frequency_loop(uint8_t channel, float time_diff){
	
	PID_Controller *pid_ptr;
	float *current_fre_ptr;
	float base_fre;
	
	if(channel == 1){
		pid_ptr = &PID_A;
		current_fre_ptr = &current_fre_A;
		base_fre = base_fre_A;
		// 【硬件关键点】如果不只有一片 AD9834，这里要拉低 A 片的 CS 引脚
        // HAL_GPIO_WritePin(CS_A_GPIO_Port, CS_A_Pin, GPIO_PIN_RESET);
	}
	else if (channel == 2){
		pid_ptr = &PID_B;
		current_fre_ptr = &current_fre_B;
		base_fre = base_fre_B;
		// 【硬件关键点】这里拉低 B 片的 CS 引脚
        // HAL_GPIO_WritePin(CS_B_GPIO_Port, CS_B_Pin, GPIO_PIN_RESET);
	}
	
	float adjust_val = PID_Compute(pid_ptr, time_diff);
	*current_fre_ptr = base_fre - adjust_val; 
	
	if (*current_fre_ptr > base_fre + max_amplifer) *current_fre_ptr = base_fre + max_amplifer;
    if(*current_fre_ptr < base_fre - max_amplifer) *current_fre_ptr = base_fre - max_amplifer;
	 
    // 如果你有两个 AD9834，或者用寄存器区分，请在这里适配
    // 假设你的 AD9834_SetFrequency 会直接写当前拉低了 CS 的那片芯片
	if(base_freq[0][1] == SINE_WAVE){
		AD9834_SetFrequency(channel,FREQ_REG_0, *current_fre_ptr, SINE_WAVE);
	}
    if(base_freq[0][1] == TRIANGLE_WAVE){
		AD9834_SetFrequency(channel,FREQ_REG_0, *current_fre_ptr, TRIANGLE_WAVE);
	}
	if(base_freq[1][1] == SINE_WAVE){
		AD9834_SetFrequency(channel,FREQ_REG_0, *current_fre_ptr, SINE_WAVE);
	}
    if(base_freq[1][1] == TRIANGLE_WAVE){
		AD9834_SetFrequency(channel,FREQ_REG_0, *current_fre_ptr, TRIANGLE_WAVE);
	}
    // 【硬件关键点】写完后拉高 CS 引脚
    // if (channel == CH_SIGNAL_A) HAL_GPIO_WritePin(CS_A_GPIO_Port, CS_A_Pin, GPIO_PIN_SET);
    // else HAL_GPIO_WritePin(CS_B_GPIO_Port, CS_B_Pin, GPIO_PIN_SET);
}