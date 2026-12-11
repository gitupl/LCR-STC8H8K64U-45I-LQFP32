#ifndef _DINGSHIQI_H_
#define _DINGSHIQI_H_

#include "main.h"

#define hz0 200                     		//200hz 5毫秒
#define t0 (65536-jingzhen/12/hz0)
#define th0 t0>>8
#define tl0 t0&0xff

//#define hz0 1000                     //1毫秒1000hz
//#define t0 (65536-jingzhen/12/hz0)
//#define th0 t0>>8
//#define tl0 t0&0xff

#define hz1 1000                     	//1毫秒1000hz
#define t1 (65536-jingzhen/12/hz1)
#define th1 t1>>8
#define tl1 t1&0xff

#define hz2 100                     	//10毫秒100hz
#define t2 (65536-jingzhen/12/hz2)
#define t2h t2>>8
#define t2l t2&0xff

#define hz3 1000                     	//1毫秒1000hz
#define t3 (65536-jingzhen/12/hz3)
#define t3h t3>>8
#define t3l t3&0xff

#define hz4 1000                     	//1毫秒1000hz
#define t4 (65536-jingzhen/12/hz4)
#define t4h t4>>8
#define t4l t4&0xff

#define dingshiqi0
//#define dingshiqi1
//#define dingshiqi2
//#define dingshiqi3
//#define dingshiqi4

#ifdef dingshiqi0
void chushihuadingshiqi0(void);     //初始化定时器0
#endif

#ifdef dingshiqi1
void chushihuadingshiqi1(void);     //初始化定时器1
#endif

#ifdef dingshiqi2
void chushihuadingshiqi2(void);     //初始化定时器2
#endif

#ifdef dingshiqi3
void chushihuadingshiqi3(void);     //初始化定时器3
#endif

#ifdef dingshiqi4
void chushihuadingshiqi4(void);     //初始化定时器4
#endif

#endif

