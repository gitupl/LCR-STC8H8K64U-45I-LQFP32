#ifndef _ANJIAN_H_
#define _ANJIAN_H_

#include "main.h"

#define xiaodoujishi 3							//消抖计数,用于按键消抖大约20毫秒
#define changanjishi 96							//消抖计数,用于按键消抖大约500毫秒

void chushihuaanjian(void);					//初始化按键
void anjian(void);									//按键函数

extern unsigned char chufa;					//按键触发

//#define kaiguan										//一键开关机，接触注释此行
#ifdef kaiguan
void kaiguanji(void);								//一键开关机函数
#endif

sbit onoff=P2^4;																//开关维持
sbit s5=P2^5;																		//开关键

#endif

