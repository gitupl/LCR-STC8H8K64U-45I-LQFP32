#include "adc.h"

void chushihuaadc(void)
{
  P_SW2 |= 0x80;

	P1M0&=ob(01111111);										
	P1M1|=ob(10000000);							        						//P17高阻输入	
	P1NCS|=ob(10000000);							    							//关施密特触发器
	P1IE&=ob(01111111);						    									//关P17数字输入	

	ADCTIM = 0xff;                              				//11111111
/*bit7:CSSETUP:ADC通道选择时间控制Tsetup 0一个 1两个
bit6~5：CSHOLD[1:0]: ADC通道选择保持时间控制Thold 0一个 1两个 2三个 3四个
bit4~0：SMPDUTY[4:0]:ADC模拟信号采样时间控制Tuty(注意:SMPDUTY一定不能设置小于01010B)0一个 11111三十二个
采样周期公式：晶振频率/2×(SPEED[3:0]＋1)×[(CSSETUP+1)+(CSHOLD+1)+(SMPDUTY +1)+10（十二位AD+12）]
*/
	ADCCFG = 0x20;                          						//右对齐，设置ADC时钟为系统时钟/2/1
/*bit5：RESFMT:ADC转换结果格式控制位 0左对齐 1右对齐
bit3~0:SPEED[3:01:设置ADC 工作时钟频率*/
/*晶振频率/2×(SPEED[3:0]＋1)×[(CSSETUP+1)+(CSHOLD+1)+(SMPDUTY +1)+10（十二位AD+12）]
代入公式：晶振频率/{2*（0+1）*【（1+1）+（3+1）+（31+1）+12】}
计算得到：晶振频率/（2*50）=400K，2.5微秒*/
	ADC_CONTR = 0x97;                           				//使能ADC模块,PWM触发
	ADCEXCFG=0;	
	IP&=~(1<<5);
	IPH|=1<<5;																					//ADC高优先级
	EADC=1;
	EA=1;
}

//unsigned int adc(unsigned char a)		        					// 进行AD转换
//{	
//	unsigned char b;
//	ADC_CONTR = 0xc0|a;						    									//切换ADC，并转换
//	for(b=1;b;b--);																			//延时3个周期
//	while (!(ADC_CONTR & 0x20));			    							//等待ADC转换完成
//	ADC_CONTR &= ~0x20;         			    							//清除转换完成标志

//	return	(unsigned int)ADC_RES<<8|ADC_RESL;  				//Return ADC result
//}

//void ADC_Isr() interrupt 5
//{
//    ADC_CONTR &= ~0x20;                         				//清中断标志
//                                   				//读取ADC结果
//    ADC_CONTR |= 0x40;                          				//继续AD转换
//}


