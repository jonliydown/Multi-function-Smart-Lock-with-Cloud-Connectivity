#ifndef __LED_H__
#define __LED_H__

extern void led_init(void);

#define LED1(x) (x) ? (PFout(9)=0):  (PFout(9)=1)
#define LED2(x) (x) ? (PFout(10)=0): (PFout(10)=1)
#define LED3(x) (x) ? (PEout(13)=0): (PEout(13)=1)
#define LED4(x) (x) ? (PEout(14)=0): (PEout(14)=1)

#define LED00 PFout(9)	// DS0
#define LED11 PFout(10)	// DS1

#endif
