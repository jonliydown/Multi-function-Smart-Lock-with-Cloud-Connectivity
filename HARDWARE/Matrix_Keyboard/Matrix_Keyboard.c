#include "Matrix_Keyboard.h"
#include "buzzer.h"
#include "led.h"
#include "delay.h"
#include <stdio.h>

char ps_buf[7]   = {'6', '6', '6', '6', '6', '6', '\0'};	// 原始密码

//GPIO初始化的结构体
static GPIO_InitTypeDef  GPIO_InitStructure;

void key_board_init(void)
{
    //使能端口A的硬件时钟，就是对端口A供电
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    
    //使能端口C的硬件时钟，就是对端口C供电
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
    
    //使能端口D的硬件时钟，就是对端口D供电
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE);
    
    //使能端口E的硬件时钟，就是对端口E供电
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
    
    //使能端口F的硬件时钟，就是对端口F供电
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOF, ENABLE);
	
	//使能端口G的硬件时钟，就是对端口G供电
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOG, ENABLE);
    
    //PD6 PD7 PC6 PC8      //PC11 PE5 PA6 PG9
	//使用GPIO_Init来配置引脚
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_OUT;        //输出模式
	GPIO_InitStructure.GPIO_OType=GPIO_OType_PP;       //推挽输出模式,默认的
	GPIO_InitStructure.GPIO_Pin=GPIO_Pin_6|GPIO_Pin_7; //指定第6 7根引脚
	GPIO_InitStructure.GPIO_Speed=GPIO_High_Speed;     //高速，但是功耗是最高
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;  //无需上下拉（亦可使能下拉电阻）
	GPIO_Init(GPIOD,&GPIO_InitStructure);              //D口
    
    GPIO_InitStructure.GPIO_Pin=GPIO_Pin_6|GPIO_Pin_8; //指定第6 8根引脚
    GPIO_Init(GPIOC,&GPIO_InitStructure);              //C口
    
    GPIO_InitStructure.GPIO_Pin=GPIO_Pin_8;            //指定第8根引脚
    GPIO_Init(GPIOF,&GPIO_InitStructure);              //F口
    
	/* 矩阵键盘输入模式必须使能内部上拉电阻，引脚悬空的时候为固定的高电平 */
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;	   //上拉
    GPIO_InitStructure.GPIO_Mode=GPIO_Mode_IN;         //输入模式
    GPIO_InitStructure.GPIO_Pin=GPIO_Pin_6;            //指定第6根引脚
    GPIO_Init(GPIOA,&GPIO_InitStructure);              //A口
    
    GPIO_InitStructure.GPIO_Pin=GPIO_Pin_5;            //指定第5根引脚
    GPIO_Init(GPIOE,&GPIO_InitStructure);              //E口
    
    GPIO_InitStructure.GPIO_Pin=GPIO_Pin_9;            //指定第6根引脚
    GPIO_Init(GPIOG,&GPIO_InitStructure);              //G口
    
    GPIO_InitStructure.GPIO_Pin=GPIO_Pin_11;           //指定第11根引脚
    GPIO_Init(GPIOC,&GPIO_InitStructure);              //C口
    
    PFout(8)=0;
}

char get_key_board(void)
{
    //PD6 PD7 PC6 PC8      
    PDout(6) = 0;
    PDout(7) = 1;
    PCout(6) = 1;
    PCout(8) = 1;
    delay_ms(2);
	
    //PC11 PE5 PA6 PG9
    if( PCin(11) == 0 ) 
	{
		BUZZER_TipVoice(50);
		
		DELAY_MyNms(20);	
		while(PCin(11) == 0);	
		DELAY_MyNms(20);
		
		return '1';	
	}
    else if( PEin(5) == 0 ) 
	{
		BUZZER_TipVoice(50);
		
		DELAY_MyNms(20);	
		while(PEin(5) == 0);	
		DELAY_MyNms(20);
		
		return '2';
	}
    else if( PAin(6) == 0 )
	{
		BUZZER_TipVoice(50);
		
		DELAY_MyNms(20);	
		while(PAin(6) == 0);	
		DELAY_MyNms(20);
		
		return '3';
	}
    else if( PGin(9) == 0 ) 
	{
		BUZZER_TipVoice(50);
		
		DELAY_MyNms(20);	
		while(PGin(9) == 0);	
		DELAY_MyNms(20);
		
		return 'A';
	}
    
    PDout(6) = 1;
    PDout(7) = 0; 
    PCout(6) = 1; 
    PCout(8) = 1;
    delay_ms(2);

    //PC11 PE5 PA6 PG9
    if( PCin(11) == 0 ) 
	{
		BUZZER_TipVoice(50);
		
		DELAY_MyNms(20);	
		while(PCin(11) == 0);	
		DELAY_MyNms(20);
		
		return '4';
	} 
    else if( PEin(5) == 0 ) 
	{
		BUZZER_TipVoice(50);
		
		DELAY_MyNms(20);	
		while(PEin(5) == 0);	
		DELAY_MyNms(20);
		
		return '5';
	}
    else if( PAin(6) == 0 ) 
	{
		BUZZER_TipVoice(50);
		
		DELAY_MyNms(20);	
		while(PAin(6) == 0);	
		DELAY_MyNms(20);
		
		return '6';
	} 
    else if( PGin(9) == 0 )
	{
		BUZZER_TipVoice(50);
		
		DELAY_MyNms(20);	
		while(PGin(9) == 0);	
		DELAY_MyNms(20);
		
		return 'B';
	}		
    
    PDout(6) = 1;
    PDout(7) = 1; 
    PCout(6) = 0; 
    PCout(8) = 1;
    delay_ms(2);
    //PC11 PE5 PA6 PG9
    if( PCin(11) == 0 ) 
	{	
		BUZZER_TipVoice(50);
		
		DELAY_MyNms(20);	
		while(PCin(11) == 0);	
		DELAY_MyNms(20);
		
		return '7'; 
	}
    else if( PEin(5) == 0 ) 
	{
		BUZZER_TipVoice(50);
		
		DELAY_MyNms(20);	
		while(PEin(5) == 0);	
		DELAY_MyNms(20);
		
		return '8';
	} 
    else if( PAin(6) == 0 ) 
	{
		BUZZER_TipVoice(50);
		
		DELAY_MyNms(20);	
		while(PAin(6) == 0);	
		DELAY_MyNms(20);
		
		return '9';
	} 
    else if( PGin(9) == 0 ) 
	{
		BUZZER_TipVoice(50);
		
		DELAY_MyNms(20);	
		while(PGin(9) == 0);	
		DELAY_MyNms(20);
		
		return 'C';
	}
    
    PDout(6) = 1;
    PDout(7) = 1; 
    PCout(6) = 1; 
    PCout(8) = 0;
    delay_ms(2);
    //PC11 PE5 PA6 PG9
    if( PCin(11) == 0 ) 
	{	
		BUZZER_TipVoice(50);
		
		DELAY_MyNms(20);	
		while(PCin(11) == 0);	
		DELAY_MyNms(20);
		
		return '*';
	} 
    else if( PEin(5) == 0 ) 
	{
		BUZZER_TipVoice(50);
		
		DELAY_MyNms(20);	
		while(PEin(5) == 0);	
		DELAY_MyNms(20);
		
		return '0';
	} 
    else if( PAin(6) == 0 ) 
	{
		BUZZER_TipVoice(50);
		
		DELAY_MyNms(20);	
		while(PAin(6) == 0);	
		DELAY_MyNms(20);
		
		return '#';
	} 
    else if( PGin(9) == 0 ) 
	{
		BUZZER_TipVoice(50);
		
		DELAY_MyNms(20);	
		while(PGin(9) == 0);	
		DELAY_MyNms(20);
		
		return 'D';
	}
    
    return 'N';
}

int8_t PassWord_InPut(void)
{
	char ps_input[7] = {' ', ' ', ' ', ' ', ' ', ' ', '\0'};	// 输入密码的数组
	
	char ps_num  = ' ';					// 密码数字
	int8_t ps_i    = 0;					// 输入密码数组的下标
	//int8_t ps_flag = 0;					// 密码是否输入完成标志位
	int8_t ps_ret  = 0;					// 判断密码是否正确的返回值
	char buf[2] = {0};
	
	while(1)
	{
		ps_num = get_key_board();
		if(ps_num == '#')
		{
			if(ps_i == 6)
			{
				//printf("password:%s\r\n",ps_input);
				ps_ret = strcmp(ps_input,ps_buf);
				//printf("ps_ret:%d\r\n",ps_ret);
				if(ps_ret == 0)
				{
					ss_flag = 1;
					return 0;
				}
				else
				return -1;
			}
						
		}
		
		else
		{
			if(ps_num == 'N'||ps_num == '*')
			{
				if(ps_num == '*')
				{
					uint8_t i;
					for(i = 0; i<6; i++)
					{
						lv_label_set_text(password_boxes[i]," ");
					}
					ps_i = 0;
				}
				continue;
			}
			else
			{
				if(ps_i == 6)
				{
					continue;
				}
				ps_input[ps_i] = ps_num;
				sprintf(buf,"%c",ps_num);
				lv_label_set_text(password_boxes[ps_i],buf);
				ps_num = ' ';
				ps_i++;
			}	
			
		}
		
	}
	
}

int8_t PassWord_Modify(void)
{		
	char ps_num  = ' ';					
	int8_t ps_i    = 0;					
	//int8_t ps_flag = 0;										
	char buf[2] = {0};
	
	while(1)
	{
		ps_num = get_key_board();
		if(ps_num == '#')
		{
			if(ps_i == 6)
			{
				return 0;
			}
							
		}
		
		else
		{
			if(ps_num == 'N'||ps_num == '*'||ps_num == '#')
			{
				if(ps_num == '*')
				{
					uint8_t i;
					for(i = 0; i<6; i++)
					{
						lv_label_set_text(password_boxes[i]," ");
					}
					ps_i = 0;
				}
				continue;
			}
			else
			{
				if(ps_i == 6)
				{
					continue;
				}
				ps_buf[ps_i] = ps_num;
				sprintf(buf,"%c",ps_num);
				lv_label_set_text(password_boxes[ps_i],buf);
				ps_num = ' ';
				ps_i++;
			}
			
		}
		
	}
	return -1;
}








