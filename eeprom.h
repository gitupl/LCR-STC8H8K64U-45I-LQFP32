#ifndef  EEPROM_H
#define  EEPROM_H

#include "stc8h.h"

#define shizhong 40                                 //时钟，单位:M

unsigned char durom(unsigned int addr);							//从ISP/IAP/EEPROM区域读取一个字节
void xierom(unsigned int addr,unsigned char dat);		//写一个字节数据到ISP/IAP/EEPROM区域
void cachu(unsigned int addr);											//扇区擦除


#define xishudizhi 0
#define xishubiaozhi 0xcb

#define duanludizhi 0x200
#define duanlubiaozhi 0xcd

#define kailudizhi 0x400
#define kailubiaozhi 0xc0

#define jizhundizhi 0x600
#define jizhunbiaozhi 0xcc

#endif










