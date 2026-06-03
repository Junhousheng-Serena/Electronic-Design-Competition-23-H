#include "wave_get_gen.h"
#include "fft.h"
#include "AD9834.h"

#define FFT_SIZE 1024
float base_freq[2][3]; // 频率，波形类型，保留
double set_freq;

void fft_data_process(void)//单输入单输出测试
{
	int peaks[FFT_SIZE / 2];
	int peaks_num = 0;
	AMPD(peaks, &peaks_num);
	
	base_freq[0][1] = SINE_WAVE; // 设置为正弦波
	float freq = fft_freq(peaks[0]);
	base_freq[0][0] = ((int)(freq / 5e3 + 0.5)) * 5e3;
    
}

void fft_data_process_test(void){//双通道输出，但是单信号输入，把一个信号数据给两个通道
	int peaks[FFT_SIZE / 2];
	int peaks_num = 0;
	AMPD(peaks, &peaks_num);
	
	base_freq[0][1] = SINE_WAVE; // 设置为正弦波
	base_freq[1][1] = SINE_WAVE;
	float freq = fft_freq(peaks[0]);
	base_freq[0][0] = ((int)(freq / 5e3 + 0.5)) * 5e3;
	base_freq[1][0] = ((int)(freq / 5e3 + 0.5)) * 5e3;
}

void fft_datas_process1(void)
{
    int peaks[FFT_SIZE / 2]; // fft峰值数组
    int peaks_num = 0;         // fft峰值数量
    AMPD(peaks, &peaks_num);

    // char display_str[30];
    // BACK_COLOR = 0x9f31; // 背景色
    // BRUSH_COLOR = BLACK; // 画笔颜色
    // int show_index = 0;

    if (peaks[0] > peaks[1])//前两个峰值按频率排序，频率从小到大
    {
        int t = peaks[0];
        peaks[0] = peaks[1];
        peaks[1] = t;
    }
    if (fabs(fft_value(peaks[0]) - fft_value(peaks[1])) > 0.15 * fft_value(fft_max_index()))//输入的不是相同的信号
    {
        if (fft_value(peaks[0]) - fft_value(peaks[1]) > 0)//频率小的幅值大
        {
            base_freq[0][1] = SINE_WAVE; // 设置为正弦波
            float freq = fft_freq(peaks[0]);
            base_freq[0][0] = ((int)(freq / 5e3 + 0.5)) * 5e3;

            // sprintf((char *)display_str, "value:%.4f  sin", fft_value(peaks[0])); // 1024/2
            // LCD_DisplayString(120, show_index * 12 + 30, 12, display_str);        // 实际电压数值
            // show_index++;
            base_freq[1][1] = TRIANGLE_WAVE; // 设置为三角。
            freq = fft_freq(peaks[1]);
            base_freq[1][0] = ((int)(freq / 5e3 + 0.5)) * 5e3;

            // sprintf((char *)display_str, "value:%.4f  TRI", fft_value(peaks[1])); // 1024/2
            // LCD_DisplayString(120, show_index * 12 + 30, 12, display_str);        // 实际电压数值
            // show_index++;
        }
        else//频率大的幅值大
        {
            base_freq[0][1] = TRIANGLE_WAVE; // 设置为三角波。
            float freq = fft_freq(peaks[0]);
            base_freq[0][0] = ((int)(freq / 5e3 + 0.5)) * 5e3;

            // sprintf((char *)display_str, "value:%.4f  TRI", fft_value(peaks[0])); // 1024/2
            // LCD_DisplayString(120, show_index * 12 + 30, 12, display_str);        // 实际电压数值
            // show_index++;
            base_freq[1][1] = SINE_WAVE; // 设置为正弦波。
            freq = fft_freq(peaks[1]);
            base_freq[1][0] = ((int)(freq / 5e3 + 0.5)) * 5e3;

            // sprintf((char *)display_str, "value:%.4f  sin", fft_value(peaks[1])); // 1024/2
            // LCD_DisplayString(120, show_index * 12 + 30, 12, display_str);        // 实际电压数值
            // show_index++;
        }
    }
    else//输入的是相同信号
    {
        // for (int i = 0; i < 2; i++)
        // {
        float out1 = fft_value(peaks[0]);
        float out2 = fft_value(peaks[1]);

        // float xiebo = fft_value(fft_index2freq(fft_freq(peaks[i], 1)) * 3);
        // sprintf((char *)display_str, "xiebo:%.4f;", xiebo); // 1024/2
        // LCD_DisplayString(120, 100, 12, display_str);       // 实际电压数值
        if ((out2 + out1) / 2 > 2200)//两个幅值的平均值大于2200 认为是正弦波
        {
            base_freq[0][1] = SINE_WAVE; // 设置为正弦波。
            base_freq[1][1] = SINE_WAVE; // 设置为正弦波。

            // sprintf((char *)display_str, "value:%.4f  sin", out1);         // 1024/2
            // LCD_DisplayString(120, show_index * 12 + 30, 12, display_str); // 实际电压数值
            // show_index++;
            // sprintf((char *)display_str, "value:%.4f  sin", out2);         // 1024/2
            // LCD_DisplayString(120, show_index * 12 + 30, 12, display_str); // 实际电压数值
            // show_index++;
        }
        else//两个三角波
        {
            base_freq[0][1] = TRIANGLE_WAVE; // 设置为三角波。
            base_freq[1][1] = TRIANGLE_WAVE; // 设置为三角波。

            // sprintf((char *)display_str, "value:%.4f  thi", out1);         // 1024/2
            // LCD_DisplayString(120, show_index * 12 + 30, 12, display_str); // 实际电压数值
            // show_index++;
            // sprintf((char *)display_str, "value:%.4f  thi", out2);         // 1024/2
            // LCD_DisplayString(120, show_index * 12 + 30, 12, display_str); // 实际电压数值
            // show_index++;
        }

        float freq = fft_freq(peaks[0]);
        base_freq[0][0] = ((int)(freq / 5e3 + 0.5)) * 5e3;
        freq = fft_freq(peaks[1]);
        base_freq[1][0] = ((int)(freq / 5e3 + 0.5)) * 5e3;
        // }
    }
    // show_index = 0;
    // sprintf((char *)display_str, "freq:%d  ;", base_freq[0][0]);  // 1024/2
    // LCD_DisplayString(10, show_index * 12 + 30, 12, display_str); // 实际电压数值
    // show_index++;
    // sprintf((char *)display_str, "freq:%d  ;", base_freq[1][0]);  // 1024/2
    // LCD_DisplayString(10, show_index * 12 + 30, 12, display_str); // 实际电压数值
    // show_index++;
    // LCD_Fill_onecolor(0, show_index * 12 + 30, lcd_width, lcd_height / 4, 0x9f31);
    // BACK_COLOR = WHITE; // 背景色

    //测试用途
//    base_freq[0][0]=20e3;
//    base_freq[1][0]=60e3;
//    base_freq[0][1]=1;
//    base_freq[1][1]=1;
    if (fft_value(peaks[0]) < 50) // 没有输入
       base_freq[0][0]=0;
    if (fft_value(peaks[1]) < 50) // 没有输入
       base_freq[1][0]=0;


//    set_freq = base_freq[0][0] - 0; // 设置频率
//    // feed_back_freq[0] = fft_index2freq(base_freq[0][0]);
//    // f_value_sum_min = 1000000; // 保存谐波变化差值之和 最小值


////    AD9833_WaveSeting(set_freq, 0, base_freq[0][1], 0, 1); // 2KHz,	频率寄存器0，正弦波输出 ,初相位0
//	AD9834_SetFrequency(FREQ_REG_0, set_freq, base_freq[0][1]);
//	AD9834_SetPhase(PHASE_REG_0, 0);
//    set_freq = base_freq[1][0] - 0;                        // 设置频率
////    AD9833_WaveSeting(set_freq, 0, base_freq[1][1], 0, 2); // 2KHz,	频率寄存器0，正弦波输出 ,初相位0
//	AD9834_SetFrequency(FREQ_REG_0, set_freq, base_freq[1][1]);
//	AD9834_SetPhase(PHASE_REG_0, 0);
	
//***********************************停止fft运算，切换到pid控制************************************//
//    freq_change_count = 3;

}
void fft_datas_process2(void)
{
    int peaks[FFT_SIZE / 2]; // fft峰值的索引的数组
    int peaks_num = 0;         // fft峰值数量
    AMPD(peaks, &peaks_num);    //按频率从小到大排序

    char display_str[30];
//    BACK_COLOR = 0x9f31; // 背景色
//    BRUSH_COLOR = BLACK; // 画笔颜色

    int show_index = 0;
//前两个峰值按频率大小排序，从小到大 将物理输出信号和输入频率顺序对应
    if (peaks[0] > peaks[1])
    {
        int t = peaks[0];
        peaks[0] = peaks[1];
        peaks[1] = t;
    }
  if (fft_freq(peaks[0])>40e3 && fft_value(peaks[0])>1700 && fft_value(peaks[0]*3)>170)             //40KHZ的频率的五次太小了，不判断，
  {
      base_freq[0][1] = TRIANGLE_WAVE; // 设置为三角。
    //   sprintf((char *)display_str, "value:%.4f  TRI", fft_value(peaks[1])); // 1024/2
    //       LCD_DisplayString(120, show_index * 12 + 30, 12, display_str);        // 实际电压数值
    //       show_index++;
  }
  else if (fft_value(peaks[0])>1700 && fft_value(peaks[0]*3)>170&& fft_value(peaks[0]*5)>60){
      base_freq[0][1] = TRIANGLE_WAVE; // 设置为三角。
    //   sprintf((char *)display_str, "value:%.4f  TRI", fft_value(peaks[1])); // 1024/2
    //       LCD_DisplayString(120, show_index * 12 + 30, 12, display_str);        // 实际电压数值
    //       show_index++;
  }else{
      base_freq[0][1] = SINE_WAVE; // 设置为正弦波。
    //   sprintf((char *)display_str, "value:%.4f  sin", fft_value(peaks[0])); // 1024/2
    //       LCD_DisplayString(120, show_index * 12 + 30, 12, display_str);        // 实际电压数值
    //       show_index++;
  }
  float freq = fft_freq(peaks[0]);
  base_freq[0][0] = ((int)(freq / 5e3 + 0.5)) * 5e3;

  if (fft_freq(peaks[1])>55e3 && fft_value(peaks[1])>1700 &&fft_value(peaks[1]*3)>170)
  {
      base_freq[1][1] = TRIANGLE_WAVE; // 设置为三角。
    //   sprintf((char *)display_str, "value:%.4f  TRI", fft_value(peaks[1])); // 1024/2
    //       LCD_DisplayString(120, show_index * 12 + 30, 12, display_str);        // 实际电压数值
    //       show_index++;
  }
  else if (fft_value(peaks[1])>1700 && fft_value(peaks[1]*3)>170 && fft_value(peaks[1]*5)>60){
      base_freq[1][1] = TRIANGLE_WAVE; // 设置为三角。
    //   sprintf((char *)display_str, "value:%.4f  TRI", fft_value(peaks[1])); // 1024/2
    //       LCD_DisplayString(120, show_index * 12 + 30, 12, display_str);        // 实际电压数值
    //       show_index++;
  }else{
      base_freq[1][1] = SINE_WAVE; // 设置为正弦波。
    //   sprintf((char *)display_str, "value:%.4f  sin", fft_value(peaks[1])); // 1024/2
    //       LCD_DisplayString(120, show_index * 12 + 30, 12, display_str);        // 实际电压数值
    //       show_index++;
  }
  freq = fft_freq(peaks[1]);
  base_freq[1][0] = ((int)(freq / 5e3 + 0.5)) * 5e3; //控制为5k的倍数

//   show_index = 0;
//   sprintf((char *)display_str, "freq:%d  ;", base_freq[0][0]);  // 1024/2
//   LCD_DisplayString(10, show_index * 12 + 30, 12, display_str); // 实际电压数值
//   show_index++;
//   sprintf((char *)display_str, "freq:%d  ;", base_freq[1][0]);  // 1024/2
//   LCD_DisplayString(10, show_index * 12 + 30, 12, display_str); // 实际电压数值

  if (fft_value(peaks[0]) < 50) // 没有输入
     base_freq[0][0]=0;
  if (fft_value(peaks[1]) < 50) // 没有输入
     base_freq[1][0]=0;

//  set_freq = base_freq[0][0] - 0; // 设置频率
////   feed_back_freq[0] = fft_index2freq(base_freq[0][0]);
////   f_value_sum_min = 1000000; // 保存谐波变化差值之和 最小值

////	AD9833_WaveSeting(set_freq, 0, base_freq[0][1], 0, 1); // 2KHz,	频率寄存器0，正弦波输出 ,初相位0
//	AD9834_SetFrequency(FREQ_REG_0, set_freq, base_freq[0][1]);
//	AD9834_SetPhase(PHASE_REG_0, 0);
//	set_freq = base_freq[1][0] - 0;                        // 设置频率
////	AD9833_WaveSeting(set_freq, 0, base_freq[1][1], 0, 2); // 2KHz,	频率寄存器0，正弦波输出 ,初相位0
//	AD9834_SetFrequency(FREQ_REG_0, set_freq, base_freq[1][1]);
//	AD9834_SetPhase(PHASE_REG_0, 0);
  
//***********************************停止fft运算，切换到pid控制************************************//
//	freq_change_count = 3;

}