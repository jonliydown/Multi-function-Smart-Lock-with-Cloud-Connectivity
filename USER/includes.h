/*зї    еп:jonliydown*/
#ifndef __INCLUDES_H__
#define __INCLUDES_H__

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include "stm32f4xx.h"
#include "stm32f4xx_it.h"
#include "sys.h"
#include "usart.h"
#include "uart.h"
#include "delay.h"
#include "led.h"
#include "beep.h"
#include "buzzer.h"
#include "key.h"
#include "tim.h"
#include "tft.h"
#include "touch.h"  
#include "font.h"
#include "lvgl.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "lv_demo_widgets.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "event_groups.h"

#include "hc_sr04.h"
#include "spi_mfrc522.h"
#include "sg90.h"
#include "Matrix_Keyboard.h"
#include "as608_uart2.h"
#include "as608.h"
#include "as608_timer.h"

#include "esp8266.h"
#include "esp8266_gettime.h"
#include "esp8266_getweather.h"
#include "esp8266_bemfayun_tcp.h"



//#include "lv_demo_benchmark.h"

extern GPIO_InitTypeDef  	GPIO_InitStructure;
extern NVIC_InitTypeDef 	NVIC_InitStructure;		
extern SPI_InitTypeDef  	SPI_InitStructure;

extern lv_disp_drv_t *g_disp_drvp;  


#endif
