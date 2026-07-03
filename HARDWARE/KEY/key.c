#include "key.h"
#include "buzzer.h"
#include "led.h"
#include "delay.h"
#include <stdio.h>

extern int8_t ss_flag;
/**
  * @brief  初始化key按键
  * @note   GEC-M4板子：
  *				S1(丝印层)->KEY0(网络标号)->PA0(引脚标号)
  *				S2(丝印层)->KEY1(网络标号)->PE2(引脚标号)
  *				S3(丝印层)->KEY2(网络标号)->PE3(引脚标号)
  *				S4(丝印层)->KEY3(网络标号)->PE4(引脚标号)
  * @param  None 
  * @retval None
  */
void KEY_Init(void)
{
	// 0、GPIO片内外设信息初始化结构体
	GPIO_InitTypeDef GPIO_InitStructure;
	
	// 1、使能GPIO片内外设的硬件时钟					
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
	
	// 2、配置GPIO片内外设的引脚						
	GPIO_InitStructure.GPIO_Pin			= GPIO_Pin_0;					// 引脚：第0根引脚
	GPIO_InitStructure.GPIO_Mode		= GPIO_Mode_IN;					// 模式：输入模式
	// GPIO_InitStructure.GPIO_Speed  	= GPIO_High_Speed;				// 速度：高速(100MHz)
	GPIO_InitStructure.GPIO_PuPd		= GPIO_PuPd_NOPULL;				// 上下拉：不拉
	// GPIO_InitStructure.GPIO_OType   	= GPIO_OType_PP;				// 输出类型：推挽输出
	GPIO_Init(GPIOA, &GPIO_InitStructure);								// 使用该函数，将配置的信息写入到相应的寄存器中
	
	GPIO_InitStructure.GPIO_Pin		= GPIO_Pin_2|GPIO_Pin_3|GPIO_Pin_4;	// 引脚：第2、3、4根引脚
	GPIO_Init(GPIOE, &GPIO_InitStructure);								// 使用该函数，将配置的信息写入到相应的寄存器中
}



/**
  * @brief  按键密码
  * @note   GEC-M4开发板上的四个按键实现
  *         (key1：按键密码数字加，   key2：按键密码数字减)
  *         (key2：按键密码数字确认， key4：按键密码确认)
  * @param  None 
  * @retval None
  */
int8_t KEY_PassWord_InPut(void)
{
	uint8_t ps_buf[4]   = {9, 1, 2, 7};	// 原始密码(内存：SRAM)(后面学习到硬盘：ROM(FLASH)，可以将密码放置在此处)(后面学到WIFI模块，可以通过它放到云服务器上)
	uint8_t ps_input[4] = {0, 0, 0, 0};	// 输入密码的数组
	
	int8_t ps_num  = 0;					// 密码数字、
	int8_t ps_i    = 0;					// 输入密码数组的下标
	int8_t ps_flag = 0;					// 密码是否输入完成标志位
	int8_t ps_ret  = 0;					// 判断密码是否正确的返回值
	
	char buf[256]  = {0};

	while(1)
	{

		// 显示数字
		//sprintf(buf, "%d   %d   %d   %d", ps_input[0], ps_input[1], ps_input[2], ps_input[3]);
		//OLED_ShowString(10,4, buf,16);  

		
		// 2、按键1：密码数字加
		if(KEY1 == 0)			// 判断按键是否按下去
		{
			// 蜂鸣器提示声
			BUZZER_TipVoice(100);			
			
			// 密码数字加
			ps_num++;
			if(ps_num > 9)
				ps_num = 0;
			
			// 赋值
			ps_input[ps_i] = ps_num;
			
			sprintf(buf,"%d",ps_input[ps_i]);
			
			//lv_label_set_text(password_labels[ps_i], buf);
			
			// 消抖以及按按键时，让其只按一次(不论其时点按还是长按)
			DELAY_MyNms(20);	
			while(KEY1 == 0);	
			DELAY_MyNms(20);		
		}
		
		// 3、按键2：密码数字减
		if(KEY2 == 0)			
		{
			// 蜂鸣器提示声
			BUZZER_TipVoice(100);
			

			// 密码数字减
			ps_num--;
			if(ps_num < 0)
				ps_num = 9;
			
			// 赋值
			ps_input[ps_i] = ps_num;
			
			sprintf(buf,"%d",ps_input[ps_i]);
			
			//lv_label_set_text(password_labels[ps_i], buf);
			
			// 消抖以及按按键时，让其只按一次(不论其时点按还是长按)
			DELAY_MyNms(20);	
			while(KEY2 == 0);	
			DELAY_MyNms(20);		
		}
		
		// 4、按键3：密码数字确认
		if(KEY3 == 0)			
		{
			// 蜂鸣器提示声
			BUZZER_TipVoice(100);
			
			
			// 按键密码数字赋值给输入的密码数组
			ps_input[ps_i] = ps_num;		
			ps_num 		   = 0;			// 方便下次输入
			ps_i++;						// 输入密码数组的下标+1
			if(ps_i == 4)				// ps_i等于4，就证明密码输入完成了
			{
				ps_flag = 1;			// 密码输入完成标志位
			}
			
			// 消抖以及按按键时，让其只按一次(不论其时点按还是长按)
			DELAY_MyNms(20);	
			while(KEY3== 0);	
			DELAY_MyNms(20);		
		}
		
		// 5、按键4：密码确认
		if(KEY4 == 0)			
		{
			// 蜂鸣器提示声
			BUZZER_TipVoice(100);
			
			
			// 密码确认判断
			if(ps_flag == 1)	// 密码数量输入正确
			{
				ps_ret = MY_LIB_CmpArray(ps_buf, ps_input, 4);
				if(ps_ret == 0)	// 成功：让流水灯和跑马灯运行起来
				{
					ss_flag = 1;
				}
				else			// 失败：让蜂鸣器的警报声响起来
				{
					BUZZER_WarnVoice(1000, 5);
				}
			}	
			else				// 密码数量输入错误	
			{
				BUZZER_WarnVoice(200, 10);
			}
			
			// 清空相关的变量，方便下次输入
			ps_num  = 0;
			ps_i    = 0;
			ps_flag = 0;
			MY_LIB_ClearArray((int8_t *)ps_input, 4);
			
				
			// 消抖以及按按键时，让其只按一次(不论其时点按还是长按)
			DELAY_MyNms(20);	
			while(KEY4== 0);	
			DELAY_MyNms(20);		
		}
	}
}









