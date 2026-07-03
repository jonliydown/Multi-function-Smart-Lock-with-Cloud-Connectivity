/**
  ******************************************************************************
  * @file    Matrix_Keyboard.h
  * @author  jonliydown
  * @version V0.0.1
  * @date    2025.12.26
  * @brief   1、初始化Matrix_Keyboard按键模块
  *          2、获取按键引脚的电平值
  ******************************************************************************
  * @attention
  *
  * 本文档只供学习使用，不得商用，违者必究
  *
  * 微信公众号：    无
  * 全视频平台：    无
  * CSDN博客：      https://blog.csdn.net/2503_94434620?type=blog
  * 有疑问或者建议： 451027748@qq.com
  *
  ******************************************************************************
  */

#ifndef __MATRIX_KEYBOARD_H	
#define __MATRIX_KEYBOARD_H

// 一、其它头文件
#include "stm32f4xx.h" 
#include "my_config.h"
#include "my_lib.h"
#include "my_reg.h"
#include <string.h>
#include <stdio.h>
#include "lvgl.h"

// 二、宏定义(函数、变量、常量)

// 三、自定义的数据类型(结构体、联合体、枚举等)

// 四、全局变量声明
extern lv_obj_t *password_boxes[6];
extern int8_t ss_flag;
extern int8_t task_stop_flag;
// 五、函数声明
extern void key_board_init(void);	
extern char get_key_board(void);
extern int8_t PassWord_InPut(void);
extern int8_t PassWord_Modify(void);
// 六、静态变量、函数定义

#endif /* __MATRIX_KEYBOARD_H */

