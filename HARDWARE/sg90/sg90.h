/**
  ******************************************************************************
  * @file    sg90.h
  * @author  jonliydown
  * @version V0.0.1
  * @date    2025.12.26
  * @brief   1、初始化sg90模块
  *          2、初始化pwm模块
  *			 3、指定sg90模块转动角度
  ******************************************************************************
  * @attention
  *
  * 本文档只供学习使用，不得商用，违者必究
  *
  * 微信公众号：    无
  * 全视频平台：    jonliydown
  * CSDN博客：      https://blog.csdn.net/2503_94434620?type=blog
  * 有疑问或者建议： 451027748@qq.com
  *
  ******************************************************************************
  */

#ifndef __SG90_H	
#define __SG90_H

// 一、其它头文件
#include "stm32f4xx.h" 
#include "my_config.h"
#include "my_lib.h"
#include "my_reg.h"

// 二、宏定义(函数、变量、常量)
#define SG		PBout(7)
// 三、自定义的数据类型(结构体、联合体、枚举等)

// 四、全局变量声明

// 五、函数声明
extern void sg_init(void);
extern void pwm_init(void);
extern void sg_angle(uint32_t angle);
// 六、静态变量、函数定义

#endif /* __BUZZER_H */

