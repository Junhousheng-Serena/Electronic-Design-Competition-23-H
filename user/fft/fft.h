#ifndef __FFT_H__
#define __FFT_H__

#include "main.h"
extern uint32_t adc_buf[];
extern float fft_mag[];
extern float hanning_table[];
typedef struct {
    int index;       // 在FFT数组中的下标
    float freq;      // 对应的频率
    float mag;       // 幅值
    int type;        // 0:未知, 1:正弦, 2:三角基波, 3:三角3次, 4:三角5次
} Peak_t;
#define ADC_BUF_LEN 1024
void fft_init(uint32_t fft_buffer[]);
// void Identify_Signal(float* fft_mag);
float fft_value(int index);
float fft_phase(int index);
int fft_max_index(void);
void AMPD(int *peaks, int *peaks_num);
float fft_freq(int index);

#endif