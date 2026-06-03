#include "main.h"
#include "math.h"
#include "arm_math.h"
#include "fft.h"
#include "stdio.h"
#include <stdint.h>
#include <stdlib.h>

#define FFT_SIZE 1024
#define PI 3.14159265358979f
#define NOISE_MAG 20.0f
#define Mag_Tlorance 0.05f
#define Tri_3ratio 0.111f
#define Tri_5ratio 0.040f
#define SAMPLE_RATE 1000000
#define	FREQ_TOLERANCE 200
arm_rfft_fast_instance_f32 fft_handler;
float input[FFT_SIZE];
extern float fft_out[FFT_SIZE];
extern float fs;

void fft_init(uint32_t adc_buffer[]){
	//去直流偏置
	float sum  = 0;
	for(int p = 0;p< FFT_SIZE; p++){
		sum += adc_buffer[p];
	}
	for(int i=0; i<FFT_SIZE; i++) {
		//加hanning窗,去直流偏置
			input[i] = ((float)adc_buf[i] - sum / FFT_SIZE) * hanning_table[i];
		}
	// 初始化
	arm_rfft_fast_init_f32(&fft_handler, FFT_SIZE);
	// 1. 执行实数 FFT
	arm_rfft_fast_f32(&fft_handler, input, fft_out, 0);
	// 2. 计算幅值 (Magnitude)
	arm_cmplx_mag_f32(fft_out, fft_mag, FFT_SIZE / 2);
		
	//幅值修正
	for(int i =0; i<FFT_SIZE/2 ;i++){
		fft_mag[i] *= 4.0f / FFT_SIZE;
	}
	//忽略直流
	fft_mag[0] = 0;
}

//获取频率
float fft_freq(int index){
	return (float)index * fs / (float)FFT_SIZE;
}
//能量补偿
float fft_value(int index)
{
	double uo_sum = 0;
	for (int i = -3; i < 3; i++)
	{
		if (index + i < 0)
			continue;
		uo_sum += fft_mag[index + i] * fft_mag[index + i];
	}
	return sqrtf(uo_sum);
}

//获取相位
float fft_phase(int index){
	float phase;
	phase = atan2f(fft_out[2*index+1],fft_out[2*index]) * 180.0f / PI +0;
	return phase;
}

//寻找最大值的索引
int fft_max_index(void){
	uint32_t fft_index = 0;
	float max_value = 0;
	arm_max_f32(&fft_mag[1], FFT_SIZE / 2 - 1, &max_value, &fft_index); // 使用 arm_max_f32 函数快速找到 FFT 输出中的最大值及其索引
	return fft_index;
}
//比较函数，用于qsort
int comp(const void *p1, const void *p2)
{
	return fft_mag[*((int *)p2)] > fft_mag[*((int *)p1)] ? 1 : -1;
}

// 定义一个函数，实现AMPD算法，找到不同的峰值点。
// 参数：data是一个一维数组，count是数组的长度
// 返回值：一个指向波峰所在索引值的数组，以-1结束
//  // int16_t peaks[FFT_SIZE / 2]; // fft峰值数组
// uint16_t peaks_num = 0;        // fft峰值数量
void AMPD(int *peaks, int *peaks_num)
{
	int count = FFT_SIZE / 2;
	// 创建一个和data同样大小的整型数组，用于存储波峰的个数
	/*static */int p_data[FFT_SIZE / 2] = {0};

	// 最大窗口长度等于最小值的索引
	int max_window_length = 5; // 设置为min_index 这个就是自动调节 ，现在手动调节

	int min_level = (fft_mag[2] + fft_mag[FFT_SIZE / 2 - 2]) / 2;
	min_level = 30; // 判定为峰值的最小值阈值。

	//=======================
	// 遍历每一行，统计波峰的个数

    for (int i = max_window_length; i < count - max_window_length; i++)
	{
		for (int k = 1; k < max_window_length + 1; k++)
		{
			if (fft_mag[i] > fft_mag[i - k] && fft_mag[i] > fft_mag[i + k])
			{
				p_data[i] += 1;
			}
		}
	}
	// 初始化peaks为-1    // 创建一个数组，用于存储波峰所在的索引值
	for (int i = 0; i < count; i++)
	{
		peaks[i] = -1;
	}
	// 遍历p_data，找到波峰所在的索引值，存入peaks中
	int j = 0;
	for (int i = 0; i < count; i++)
	{
		if (p_data[i] >= max_window_length) // 原本是==
		{
			if (fft_mag[i] < min_level)
				continue;
			if(j < count){
				peaks[j] = i;
				j++;
			}
			else{
				break;
			}
		}
	}
	*peaks_num = j;
  qsort(peaks, *peaks_num, sizeof(int), comp); // 调用函数qsort， 按峰值的幅值从大到小排序：顺序取决于comp函数
}

// //最大值排序
// Peak_t peak[4] = {0};
// uint16_t found_index[4];
// void Identify_Signal(float* fft_mag){
// 	float delta_f = SAMPLE_RATE / (float)FFT_SIZE;
// 	int found_index[4] = {0};
// 	int found_cnt = 0;
	
// 	static float temp_mag[FFT_SIZE/2]; 
// 	for(int i=0; i<FFT_SIZE/2; i++) temp_mag[i] = fft_mag[i];

// 	for (int k = 0; k < 4; k++) {
// 		float max_val = NOISE_MAG; // 必须大于底噪
// 	int max_idx = -1;

// 	// 遍历找当前最大的点 (避开直流 i=0,1)
// 	for (int i = 2; i < FFT_SIZE / 2 - 1; i++) {
// 		if (temp_mag[i] > max_val) {
// 			// 简单的局部极大值检查
// 			if(temp_mag[i] > temp_mag[i-1] && temp_mag[i] > temp_mag[i+1]){
// 				max_val = temp_mag[i];
// 				max_idx = i;
// 			}
// 		}
// 	}
// 	if (max_idx != -1) {
// 		peak[k].freq = (float)max_idx * delta_f;
// 		peak[k].mag = max_val; // 这里的幅值是FFT模值，并未换算成电压
// 		peak[k].type = 0; // 先重置类型
		
// 		// 【关键】把这个峰及其左右邻域清零，防止下次循环又找到它
// 		found_index[found_cnt] = max_idx;
// 		found_cnt++;
// 	} 
// 	else {
// 		// 没找到4个峰（比如信号太弱），需要处理
// 		peak[k].freq = 0;
// 		peak[k].mag = 0;
// 	}
// }
// 	Sort_Peaks_By_Freq(peak, 4);
	
// 	// 初始化所有类型为 "独立正弦/未知"
// 	for(int i=0; i<4; i++) peak[i].type = 0;//正弦为1 三角基2 三角三3 三角五4
// 	int base_idx = -1;

// 	// 双重循环寻找满足 f2 = 3 * f1 的一对点
// 	for (int i = 0; i < 3; i++) {      // 假设 i 是基波
// 		for (int j = i + 1; j < 4; j++) { // 假设 j 是3次谐波
			
// 			float f_fund = peak[i].freq;
// 			float f_3rd  = peak[j].freq;
			
// 			// 检查是否满足 3倍频关系
// 			if (fabs(f_3rd - 3.0f * f_fund) < FREQ_TOLERANCE) {
// 				// 找到了！锁定三角波的主骨架
// 				base_idx = i;
// 				peak[i].type = 2; // 标记基波
// 				peak[j].type = 3;  // 标记3次谐波
// 				break; 
// 			}
// 		}
// 		if (base_idx != -1) break; // 找到就跳出
// 	}
// 	if (base_idx != -1) {
// 		// 我们已经找到了三角波基波，计算理论上的5次谐波频率
// 		float tri_fund_freq = peak[base_idx].freq;
// 		float target_5th = tri_fund_freq * 5.0f;
		
// 		// 在剩下两个未标记的点中，找5次谐波
// 		int found_5th = 0;
// 		for (int k = 0; k < 4; k++) {
// 			if (peak[k].type != 1) continue; // 跳过已标记为基波或3次谐波的点
			
// 			// 检查是否接近5倍频
// 			if (fabs(peak[k].freq - target_5th) < FREQ_TOLERANCE) {
// 				peak[k].type = 4; // 标记为5次谐波
// 				found_5th = 1;
// 				// 注意：这里不做 break，因为如果正弦波和5次谐波重合，
// 				// 它们其实是同一个峰，标记为5次即可（题目要求测三角波5次）
// 			}
// 		}
// 	}
// }