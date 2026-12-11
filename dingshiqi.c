#include "dingshiqi.h"

#ifdef dingshiqi0
void chushihuadingshiqi0(void)
{
		AUXR&=~(1<<7);																	//12分频
		TMOD&= 0xf0;
    TH0=th0;
		TL0=tl0;
    TR0 = 1;                                    		//启动定时器
    ET0 = 1;                                    		//使能定时器中断
		IP|=1<<1;
		IPH&=~(1<<1);																		//低优先级
    EA = 1;
}
//void TM0_Isr() interrupt 1
//{
//}
#endif

#ifdef dingshiqi1
void chushihuadingshiqi1(void)
{
		TMOD&= 0x0f;
		AUXR&=~(1<<6);																	//12分频
    TH1=th1;
		TL1=tl1;
    TR1 = 1;                                    		//启动定时器
    ET1 = 1;                                    		//使能定时器中断
    EA = 1;
}
//void TM1_Isr() interrupt 3
//{
//}
#endif

#ifdef dingshiqi2
void chushihuadingshiqi2(void)
{    
		T2L = t2l;                     									//
		T2H = t2h;
    AUXR |= 0x10;                    								//启动定时器
    IE2 |= 1<<2;                      							//使能定时器2中断
    EA = 1;
}
void TM2_Isr() interrupt 12
{
}
#endif

#ifdef dingshiqi3
void chushihuadingshiqi3(void)
{    
    T3L = t3l;                     									//
    T3H = t3h;
    T4T3M |= 0x08;                               		//启动定时器
    IE2 |= 1<<3;                                  	//使能定时器3中断
    EA = 1;
}
void TM3_Isr() interrupt 19
{
}
#endif

#ifdef dingshiqi4
void chushihuadingshiqi4(void)
{    
    T4L = t4l;                     									//
    T4H = t4h;
    T4T3M |= 0x80;                               		//启动定时器
    IE2| = 1<<4;                                  	//使能定时器4中断
    EA = 1;
}
void TM4_Isr() interrupt 20
{
}
#endif
