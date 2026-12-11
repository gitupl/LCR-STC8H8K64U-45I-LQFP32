#ifndef _MAIN_H_
#define _MAIN_H_

#include <stc8h.h>

typedef  signed char	s8;
typedef  unsigned char	u8;
typedef  unsigned int	u16;
typedef  unsigned long	u32;
typedef  float	f32;
//typedef  double f64;

#define jingzhen		40000000UL	                			//定义主时钟

#define bin(n) \
(                    \
((n >> 21) & 0x80) | \
((n >> 18) & 0x40) | \
((n >> 15) & 0x20) | \
((n >> 12) & 0x10) | \
((n >>  9) & 0x08) | \
((n >>  6) & 0x04) | \
((n >>  3) & 0x02) | \
((n      ) & 0x01)   \
)
#define ob(n) bin(0x##n##l)	
#define oB(n) bin(0x##n##l)	
#define Ob(n) bin(0x##n##l)	
#define OB(n) bin(0x##n##l)	

extern void yanshi(u8 hm);														//延时毫秒函数

#define shujuliang 800																//数组采样个数				
#define caiyanglv 40000																//采样率 
#define ddsdianshu (caiyanglv/100)										//dds点数

#define pingjuncishu 10

#define vcc 3300l

#endif

/*******************************************
*******************************************/










