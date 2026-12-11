#ifndef __OLED_H
#define __OLED_H

#include "main.h"		  	 
 
sbit clk=P2^7;
sbit sda=P2^6;

void chushihuaoled(void);               //初始化OLED
void xianshizifu8x16(u8 x,u8 y,u8 z);   //显示字符8*16
void xianshizifu8x8(u8 x,u8 y,u8 z);   	//显示字符8*8
void xianshizifu4x8(u8 x,u8 y,u8 z);   	//显示字符8*8
void xianshihanzi(u8 x,u8 y,const u8 z[2]);
void hanzi(u8 x,u8 y,const u8 *z);
//void zifu4x8(u8 x,u8 y,const u8 *z);
void zifu8x8(u8 x,u8 y,const u8 *z);
void zifu8x16(u8 x,u8 y,const u8 *z);
void kaixianshi(void);                  //开启OLED显示    
void guanxianshi(void);                 //关闭OLED显示 
void qingping(void);										//清屏

#endif  
	

