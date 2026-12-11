#include "anjian.h"

unsigned char chufa;			           		 				//按键触发 
unsigned char zijia;														//按键消抖自加 
bit zisuo;																			//按键短按自锁；
bit suo;																				//长按自锁
bit s1,s2,s3,s4;																//短按，松手有效

void anjian(void)																//按键函数
{
	unsigned char p;
	p=P3&ob(111100);																	
	if(p==ob(111100))															
	{
		zijia=0;
		zisuo=0;	
		suo=0;
		if(s1)
		{
			s1=0;
			chufa=1;
		}
		else if(s2)
		{
			s2=0;
			chufa=2;
		}
		else if(s3)
		{
			s3=0;
			chufa=3;
		}
		else if(s4)
		{
			s4=0;
			chufa=4;
		}
	}
	else if(!zisuo)
	{
		zijia++;
		if(zijia>xiaodoujishi)
		{
			zijia=0;
			zisuo=1;
			switch(p)
			{
				case ob(00111000):s1=1;break;
				case ob(00110100):s2=1;break;
				case ob(00101100):s3=1;break;
				case ob(00011100):s4=1;break;
				default:break;													//不允许组合键
			}
		}
	}
	else if(!suo)
	{
		zijia++;
		if(zijia>changanjishi)
		{
			zijia=0;
			s1=0;
			s2=0;
			s3=0;
			s4=0;																		//取消短按，触发长按	
			suo=1;									
			switch(p)																
			{
				case ob(00111000):chufa=5;break;
				case ob(00110100):chufa=6;break;
				case ob(00101100):chufa=7;break;
				case ob(00011100):chufa=8;break;
				default:break;												//不允许组合键
			}
		}
	}
}

#ifdef kaiguan

bit shangdian;																	//上电标志		
bit kaiguansuo;																	//开关锁

unsigned char xiaodou;													//按键消抖自加 

void kaiguanji(void)
{
	if(s5)
	{
		kaiguansuo=0;
		xiaodou=0;
		shangdian=0;
	}
	else if(!kaiguansuo)
	{
		xiaodou++;
		kaiguansuo=1;																//按键自锁，防止反复触发
		if(xiaodou>changanjishi)
		{
			xiaodou=0;
			if(!shangdian)														//开机放手之后才能触发关机，否则按多久开机都不关机
				onoff=0;																//防止开机按的时间长了自动关机
		}
	}
}
#endif

void chushihuaanjian(void)
{
	P_SW2|= 0x80;                    							//使能访问XFR，不使能，开不了0x80以后的寄存器访问  

	P3M1|=0xf<<2;
	P3M0&=~(0xf<<2);						          				//P32~5高阻输入
	P3PU|=0xf<<2;																	//开上拉	
	
#ifdef kaiguan
	P2M0|=1<<4;
	P2M1&=~(1<<4);						          					//P24推挽输出	
	P2|=1<<4;																			//上电开机
	shangdian=1;
	kaiguansuo=0;
	xiaodou=0;
	shangdian=0;
	
	P2M1|=1<<5;
	P2M0&=~(1<<5);						         						//P25高阻输入
	P2PU|=1<<5;																		//开上拉
#endif
} 



