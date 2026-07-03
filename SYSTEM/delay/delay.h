#ifndef __DELAY_H__
#define __DELAY_H__

#include "stm32f4xx.h"

extern void delay_us(uint32_t n);
extern void delay_ms(uint32_t n);
extern void DELAY_MyNms(uint16_t nms);

#endif
