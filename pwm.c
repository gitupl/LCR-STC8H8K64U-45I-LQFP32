#include "pwm.h"

void chushihuapwm(void)                                     //初始化PWM
{																								
    P_SW2 |= 0x80;                                          //使能访问XFR，不使能，开不了0x80以后的寄存器访问  

    P2M0|=1<<3;
		P2M1&=~(1<<3);						                							//P23推挽输出	
	  PWMB_PS=0;                                         			//PWM8默认P23
    PWMB_CCMR4 = ob(01101000);                              //设置PWMB输出模式PWM模式1,开启预装载
    PWMB_PSCR = 0;                                   	   		//设置分频PWMB_PSCR=0+1=1分频，直接的脉冲需要除以2，PWM不需要
    PWMB_ARR = 8192;                                       	//设置周期时间 40e6/（（分频+1）*(ARR))=4882.8125HZ 
		PWMB_CCR8=4096;																					//先输出一半占空比
    PWMB_BKR = ob(11000000);                                //使能主输出,自动输出，不开刹车
    PWMB_ENO = 1<<6;                                				//使能PWM8端口输出
    PWMB_CCER2 = 0X10;                                      //使能CC8通道
    PWMB_CR1 = OB(10000001);                                //允许预装载边沿对齐模式，向上计数，开始计时

    P1M0|=1;
		P1M1&=~1;						                										//P10推挽输出			
		PWMA_PS=0;                                         			//PWM默认引脚
    PWMA_CCMR1 = ob(01100000);                              //向上计数时，计数小于设定值时输出高，否则为低,不开启预装载，输出
    PWMA_PSCR = 3;                                   	    	//设置分频PWMA_PSCR=1+1=3分频，
    PWMA_ARR = 249;                                       	//设置周期时间 40e6/（（分频+1）*(ARR+1))=40000HZ 
		PWMA_CCR1=125;																					//先输出一半占空比
		PWMA_CR2=2<<4;																					//更新事件产生trgo触发ADC
    PWMA_BKR = 0x80;                                        //使能主输出,只能软件触发
    PWMA_CCER1 = 1;                                     	 	//使能CC1P通道
    PWMA_ENO = 1;                                						//使能PWM1P端口输出
    PWMA_CR1 = OB(10000001);                                //允许预装载边沿对齐模式，向上计数，开始计时
		IP2|=1<<2;
		IP2H|=1<<2;																							//PWM中断最高优先级
		PWMA_IER = 0x01;																				//允许更新中断，每个周期都中断
		EA=1;
}

//void PWMA_Isr() interrupt 26
//{
//	PWMA_SR1 = 0;																							//清除中断标志
//}

//void PWMB_Isr() interrupt 27
//{
//    if (PWMB_SR1 & 0x01)
//    {
//        PWMB_SR1 &= ~0x01;
//    }
//}



