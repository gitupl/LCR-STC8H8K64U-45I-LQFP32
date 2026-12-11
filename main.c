#include "anjian.h"
#include "pwm.h"
#include "adc.h"
#include "eeprom.h"
#include "math.h"
#include "bijiaoqi.h"
#include "dingshiqi.h"
#include "oled.h"

sbit x22=P1^4;																						//放大22.276倍
sbit x11=P1^1;																						//放大10倍
sbit selr1=P1^5;																					//1R档0 1sel2生效
sbit selr2=P1^6;																					//100R和10K档
sbit tongdao=P0^2;																				//测试通道选择
sbit tanzhen=P0^3;																				//探针

bit caijiwancheng;																				//SARADC采集完成标志
bit jisuanwancheng;																				//计算完成
bit bizhibiaozhi;																					//比值标志
bit pinlv;																								//0,1k  1,100hz

u8 daojishi=20;																						//SARADC十毫秒执行一次的任务倒计时
u8 caiji;																									//0准备采集 1采集中 2采集完成
u8 fangda;																								//放大，0不放大 1放大10倍 2放大45倍 3放大450倍
u8 reffangda,lcrfangda;																		//被测和基准的放大记录
u8 refx,lcrx;																							//切换时赋予另一个通道的放大

s8 dianzudang;																						//电阻档	
s8 moshi;																									//模式
s8 leixing;																								//0电阻 1电容 2电感

s8 xdata zhenfu;																					//振幅
s8 xdata jiaozhunbuzhou;																	//校准步骤	
s8 xdata shezhi;																					//设置							

u8 xdata spwm[ddsdianshu]; 																//SPWM数组	
u8 xdata shuzu[17];																				//显示用数组

volatile int xdata adcshuzu[shujuliang]; 									//ADC数组
				
u16 jishu;																								//ADC计数
u16 dds;																									//DDS累加计数

long lingdian;																						//零点

float dianzu,diankang;																		//电阻，电抗
float shi,xu;																							//计算用实部和虚部

float xdata xishux;																				//中转变量

typedef struct
{
	float x11x1;																						//
	float x22x1;																						//
	float x245x1;																						//

	float x1x11;																						//
	float x22x11;	
	float x245x11;																					//基本不会出现基准放大234倍了，被测还要放大的情况				

	float x1x22;																						//
	float x11x22;																						//
	float x245x22;	

	float x1x245;																						//
	float x11x245;																					//
	float x22x245;	
}XISHU;
XISHU xdata xishu,xiangcos,xiangsin;											//系数和相位

typedef struct
{	
	float r1;																								//1R,
	float r100;																							//100r
	float r10k;																							//10k
}JIZHUN;
JIZHUN xdata jizhun;

typedef struct
{
//	float tongxiang;																			//同相分量
//	float zhengjiao;																			//正交分量
	float shi;																							//实部，不要上面两个了，否则RAM不够就得用XDATA，计算会变慢，就用这个两个中转
	float xu;																								//虚部
}jianxiang;																								//鉴相
jianxiang ref,lcr;																				//
jianxiang xdata duanlu100,duanlu1k,kailu100,kailu1k;

void yanshi(u8 hm)
{
    u16 i;
    do{
        i = jingzhen / 10000;
        while(--i);   																		//10T per loop
    }while(--hm);
}

void shuzizhuanzifu(char *b,char c,float a) 										//数字转字符（数组，保留位数含符号和小数点，实际数）
{
	long xdata zhengshu;																					//整数
	long xdata xiaoshu;																						//小数
	long xdata zhongzhuan;																				//中转变量
	char *changdu;																								//长度
	signed char xdata j,k,l,m;
	if(!a)																												//a=0的情况
	{
		*b++='0';
		if(c==2)																										//补空格
			*b++=' ';
		else if(c>2)
		{
			*b++='.';
			c-=2;																											//0和小数点都用了一个字符
			while(c--)
				*b++='0';			
		}	
		*b=0;
		return;
	}
	m=0;																													//记录位数
	if(a<0)
	{
		*b++='-';																										//先写负号
		m++;																												//负号也占一位
		a=-a;																												//负数变为正数	
	}
	zhengshu=(long)a;																							//得到整数部分
	
	zhongzhuan=1;
	for(j=c;j;j--)																								//
		zhongzhuan*=10;

	xiaoshu=(long)((a-zhengshu)*zhongzhuan+0.5);	
	if(xiaoshu>zhongzhuan)																				//如果小数大于中转数
	{
		zhengshu++;																									//整数+1
		xiaoshu-=zhongzhuan;																				//小数-
	}

	if(zhengshu==0)																								//整数为0的情况下
	{
		*b++='0';
		m++;
	}
	else
	{
		k=0;
		changdu=b;
		while(zhengshu)
		{
			*b++=zhengshu%10+0x30;																		//整数直接转换为字符串
			zhengshu/=10;																							//除以10；
			k++;																											//记录整数长度
		}
		m+=k;
		for(j=0;j<k/2;j++)								
		{
			l=changdu[j];
			changdu[j]=changdu[k-1-j];
			changdu[k-1-j]=l;																					//两两交换，避免定义数组浪费RAM
		}
	}

	if(c)																													//需要显示小数的情况下,
	{	
		l=(signed char)c-m;
		if(l==1)																										//比如实际整数都有6位，显示的只要求7位，那么显示完整整数，不显示小数
			*b++=0x20;	
		else if(l>1)
		{
			*b++='.';																									//小数点	
			l--;																											//小数点用了一个字符串
			zhongzhuan/=10;
			
			for(j=l;j;j--)																						//
			{
				if(zhongzhuan==0)
						*b++='0';
				else
					*b++=xiaoshu/zhongzhuan%10+'0';
				zhongzhuan/=10;
			}
		}
//		else																											//假设只要求显示4位，实际数有5位，不处理，但是整数还是得完整显示
	}																					
	*b=0;																													//结束符，不需要写'\0';编译器明白的，没必要打那么多字符，
}  

void tiaozhenfu(void)
{
	u16 c;
	u8 d;

	PWMA_CR1 =0;                               						//先关PWM，这样没PWM中断和ADC中断，避免无用测量打断主函数
	jishu=0;
	dds=0;
	caiji=0;																							//重新采集
	switch(zhenfu)
	{
		case 1: d=20;break;																	//0.1
		case 2: d=40;break;
		case 3: d=60;break;
		case 4: d=80;break;
		case 5:	d=100;break;																//0.5V	
		default:d=123;break;																//最大0.6V，默认0.6V														
	}
	
	for(c=0;c<ddsdianshu;c++)															//正弦波数组，结果最大247，最小1
			spwm[c]=(u8)(124+d*sin(6.283185*c/ddsdianshu));		//124和123为了避免占空比100%和0%。这里要有差值
	PWMA_CR1 = OB(10000001);                              //允许预装载边沿对齐模式，向上计数，开始计时
	xianshizifu4x8(0,0,zhenfu/10%10);
	xianshizifu4x8(4,0,13);																	//.
	xianshizifu4x8(8,0,zhenfu%10);
	xianshizifu4x8(12,0,11);																//V,显示振幅
	xianshizifu4x8(16,0,12);																//空格
}

void tiaofangda(void)
{
	switch(fangda)
	{
		default:x11=0;x22=0;break;														//都不开不放大	
		case 1:x11=1;x22=0;break;															//放大11倍	
		case 2:x11=0;x22=1;break;															//放大22.276倍
		case 3:x11=1;x22=1;break;															//放大234倍	
	}
}

void tiaodianzu(void)
{
	switch(dianzudang)
	{
		default:selr1=0;selr2=0;break;												//1欧姆档
		case 1:selr1=1;selr2=0;break;													//100欧姆档
		case 2:selr1=1;selr2=1;break;													//10K档
	}
}

void tiaoleixing(void)																		//显示RCL。
{
	switch(leixing)
	{
		case 0:xianshizifu8x8(56,1,'R');break;
		case 1:xianshizifu8x8(56,1,'C');break;
		case 2:xianshizifu8x8(56,1,'L');break;
	}
}

void tiaopinlv(void)																			//调节激励频率
{
	PWMA_CR1 =0;                               							//先关PWM，这样没PWM中断和ADC中断，避免无用测量打断主函数
	jishu=0;
	dds=0;
	caiji=0;																								//重新采集
	xianshizifu4x8(20,0,1);																	//1
	if(!pinlv)
	{
		xianshizifu4x8(24,0,15);															//K
		xianshizifu4x8(28,0,10);															//H
		xianshizifu4x8(32,0,14);															//Z
	}
	else
	{
		xianshizifu4x8(24,0,0);																//0
		xianshizifu4x8(28,0,0);																//0
		xianshizifu4x8(32,0,10);															//H
	}
	PWMA_CR1 = OB(10000001);                              	//允许预装载边沿对齐模式，向上计数，开始计时
}

void morenxishu(void)																			//默认系数值，
{	
	xishu.x11x1=11.218;																			//
	xishu.x22x1=22.391;																			//
	xishu.x245x1=248.82;																		//

	xishu.x1x11=0.0901;																			//
	xishu.x22x11=2.028;	
	xishu.x245x11=22.323;	

	xishu.x1x22=0.0445;																			//
	xishu.x11x22=0.508;																			//
	xishu.x245x22=11.195;	

	xishu.x1x245=0.00408;																		//
	xishu.x11x245=0.0459;																		//
	xishu.x22x245=0.0918;	
	
	xiangcos.x11x1=1;																				//相位补偿
	xiangcos.x22x1=1;																				//
	xiangcos.x245x1=1;																			//

	xiangcos.x1x11=1;																				//
	xiangcos.x22x11=1;	
	xiangcos.x245x11=1;	

	xiangcos.x1x22=1;																				//
	xiangcos.x11x22=1;																			//
	xiangcos.x245x22=1;	

	xiangcos.x1x245=1;																			//
	xiangcos.x11x245=1;																			//
	xiangcos.x22x245=1;	
	
	xiangsin.x11x1=0;																				//
	xiangsin.x22x1=0;																				//
	xiangsin.x245x1=0;																			//

	xiangsin.x1x11=0;																				//
	xiangsin.x22x11=0;	
	xiangsin.x245x11=0;	

	xiangsin.x1x22=0;																				//
	xiangsin.x11x22=0;																			//
	xiangsin.x245x22=0;

	xiangsin.x1x245=0;																			//
	xiangsin.x11x245=0;																			//
	xiangsin.x22x245=0;	
}

void morenduanlu(void)																		//默认短路值
{
	duanlu100.shi=0;
	duanlu100.xu=0;
	duanlu1k.shi=0;
	duanlu1k.xu=0;
}
		
void morenkailu(void)																			//默认开路值
{
	kailu100.shi=0;
	kailu100.xu=0;
	kailu1k.shi=0;
	kailu1k.xu=0;
}

void morenjizhun(void)																		//默认基准值
{
	jizhun.r1=1.0;
	jizhun.r100=100.0;
	jizhun.r10k=10000.0;
}

void baocunjizhun(void)																		//保存基准				
{
	u8 a;
	cachu(jizhundizhi);
	for(a=0;a<12;a++)
		xierom(jizhundizhi+a+1,((u8*)&jizhun)[a]);
	xierom(jizhundizhi,jizhunbiaozhi);
}

void baocunxishu(void)
{
	u8 a;
	cachu(xishudizhi);
	for(a=0;a<48;a++)																				//保存系数
	{
		xierom(xishudizhi+a+1,((u8*)&xishu)[a]);							//直接按字节保存浮点数
		xierom(xishudizhi+a+49,((u8*)&xiangcos)[a]);
		xierom(xishudizhi+a+97,((u8*)&xiangsin)[a]);
	}
	xierom(xishudizhi,xishubiaozhi);												//最后把系数标志保存
}

void baocunkailu(void)
{
	u8 a;
	cachu(kailudizhi);
	for(a=0;a<8;a++)
	{
		xierom(kailudizhi+1+a,((u8*)&kailu100)[a]);						//保存开路导纳，并联阻抗
		xierom(kailudizhi+9+a,((u8*)&kailu1k)[a]);
	}
	xierom(kailudizhi,kailubiaozhi);
}

void baocunduanlu(void)
{
	u8 a;
	cachu(duanludizhi);
	for(a=0;a<8;a++)
	{
		xierom(duanludizhi+1+a,((u8*)&duanlu100)[a]);					//保存串联阻抗
		xierom(duanludizhi+9+a,((u8*)&duanlu1k)[a]);
	}
	xierom(duanludizhi,duanlubiaozhi);
}

void chushihuashuju(void)
{
	u16 a;
	P_SW2 |= 0x80;																					//使能访问XFR，不使能，开不了0x80以后的寄存器访问 

	P0M0|=3<<2;
	P0M1&=~(3<<2);						          										//测试点和通道切换推挽输出推挽输出	
	tongdao=0;																							//上电默认先测基准

	P1M0|=OB(01110010);
	P1M1&=ob(10001101);																			//放大倍数和测量切换引脚

	for(a=0;a<17;a++)
		shuzu[a]=0;
	
	zhenfu=6;																					
	for(a=0;a<ddsdianshu;a++)																//正弦波数组，结果最大247，最小1
			spwm[a]=(u8)(124+123*sin(6.283185*a/ddsdianshu));		//124和123为了避免占空比100%和0%。这里要有差值

	xianshizifu4x8(0,0,zhenfu/10%10);
	xianshizifu4x8(4,0,13);																	//.
	xianshizifu4x8(8,0,zhenfu%10);
	xianshizifu4x8(12,0,11);																//V,显示振幅
	xianshizifu4x8(16,0,12);																//空格

	if(durom(jizhundizhi)!=jizhunbiaozhi)
		morenjizhun();
	else
	{
		for(a=0;a<12;a++)		
			((u8*)&jizhun)[a]=durom(jizhundizhi+1+a);						//读基准
	}

	if(durom(xishudizhi)!=xishubiaozhi)
		morenxishu();
	else																										//读系数
	{
		for(a=0;a<48;a++)
		{	
			((u8*)&xishu)[a]=durom(xishudizhi+1+a);
			((u8*)&xiangcos)[a]=durom(xishudizhi+49+a);
			((u8*)&xiangsin)[a]=durom(xishudizhi+97+a);
		}
	}
	
	if(durom(duanludizhi)!=duanlubiaozhi)
		morenduanlu();
	else																										//读短路
	{
		for(a=0;a<8;a++)
		{
			((u8*)&duanlu100)[a]=durom(duanludizhi+1+a);
			((u8*)&duanlu1k)[a]=durom(duanludizhi+9+a);	
		}
	}

	if(durom(kailudizhi)!=kailubiaozhi)											//读开路			
		morenkailu();
	else
	{
		for(a=0;a<8;a++)
		{
			((u8*)&kailu100)[a]=durom(kailudizhi+1+a);
			((u8*)&kailu1k)[a]=durom(kailudizhi+9+a);
		}	
	}

	leixing=0;																										//上电默认测电阻
	tiaoleixing();

	dianzudang=0;	
	tiaodianzu();																									//默认1R档

	pinlv=0;																											//默认1K
	xianshizifu4x8(20,0,1);																				//1
	xianshizifu4x8(24,0,15);																			//K
	xianshizifu4x8(28,0,10);																			//H
	xianshizifu4x8(32,0,14);																			//Z
}

void xiangminjianbo(void)																				//相敏检波
{
	static u8 xdata cishu=pingjuncishu;														//平均次数
	u8 j;
	u16 k;
	int l,m;	
	long real,imag;
	m=lingdian/shujuliang;																				//得到零点
	real=0;
	imag=0;
	if(!pinlv)
	{
		for(j=0;j<20;j++) 
		{
			for(k=0;k<40;k++)	
			{
				l=adcshuzu[(u16)40*j+k]-m;															//减去直流偏置	
				if(k<20)
					real+=l;
				else
					real-=l;	
				if((k>=10)&&(k<30))
					imag+=l;
				else
					imag-=l;
			}
		}
	}
	else
	{	
		for(j=0; j<2;j++) 
		{
			for(k=0;k<400;k++)	
			{
				l=adcshuzu[(u16)400*j+k]-m;															//减去直流偏置	
				if(k<200)
					real+=l;
				else
					real-=l;	
				if((k>=100)&&(k<300))
					imag+=l;
				else
					imag-=l;
			}
		}		
	}
	shi+=(float)real/shujuliang;																//取平均值
	xu+=(float)imag/shujuliang;
	if(--cishu==0)
	{
		cishu=pingjuncishu;																				//重新计数
		shi/=pingjuncishu;
		xu/=pingjuncishu;
		if(tongdao)
		{
			tongdao=0;																							//换成采集lcr
			reffangda=fangda;																				//记录采集基准电阻时的放大状态
			fangda=lcrx;																						//切换放大状态到采集被测状态
			tiaofangda();																						//调节放大状态
			ref.shi=shi;																						//得到基准实部	
			ref.xu=xu;																							//得到基准虚部		
		}
		else
		{
			tongdao=1;																							//切换采集基准	
			lcrfangda=fangda;
			fangda=refx;																						//已经计算被测，切换去测基准，改变为基准的放大倍数
			tiaofangda();																						//调放大状态
			lcr.shi=shi;																						//得到被测实部
			lcr.xu=xu;																							//被测虚部
			jisuanwancheng=1;																				//计算完成		
		}
		shi=0;
		xu= 0;	
	}
}

void shujufenxi(void)																			//分析数据
{		
	int ji;																									//循环用
	int zuida,zuixiao;																			//ADC最大值和最小值
	int chazhi;																							//差值，ADC峰峰值
	u8 da; 																									//临时记录放大倍数
	static float lcrxx,refxx;																//记录差值计算比值，用于切换档位
	u16 bizhi;																							//比值	
	zuida=0;																								//最大值改为最小
	zuixiao=4095;																						//最小值改为最大
	lingdian=0;																							//零点清零，用于计算中点																
	for(ji=0;ji<shujuliang;ji++)
	{
		if(adcshuzu[ji]>zuida)
			zuida=adcshuzu[ji];	
		if(adcshuzu[ji]<zuixiao)
			zuixiao=adcshuzu[ji];
		lingdian+=adcshuzu[ji];
	}							
	chazhi=zuida-zuixiao;																		//获取峰峰值
	da=4;
	switch(fangda)																					//此处用于检测需不需要切换放大倍数
	{
		case 0: if(chazhi<327)																//没放大的情况下，差值小于2.9V/11/3.3*4095
							da=1;																				//放大11倍
						break;
		case 1: if(chazhi<1777)																//放大11的情况下，差值小于1777，改变放大为22.276倍
							da=2;
						else if(chazhi>3970)													//峰峰值超过大约3.2V，减小放大倍数
							da=0;
						break;
		case 2: if(chazhi<327)																//放大22.276的情况下，差值小于327，改变放大为280倍
							da=3;
						else if(chazhi>3970)													//
							da=1;
						break;
		case 3: if(chazhi>3970)																//电源电压为3.3V,峰峰值超过大约3.05V，减小放大倍数
							da=2;
						break;
	}

	if(da!=4)																								
	{	
		fangda=da;
		tiaofangda();																					//调放大状态	
		return;																								//退出，等待下一个波形的0度重新开始采集		
	}

	if(tongdao)
	{
		switch(fangda)																				//记录基准通道真实振幅
		{
			case 0: refxx=chazhi;break;
			case 1: refxx=(float)chazhi/11;break;
			case 2: refxx=(float)chazhi/22.276;break;
			case 3: refxx=(float)chazhi/245;break;
		}
		bizhibiaozhi=1;
	}
	else
	{
		switch(fangda)																				//记录被测通道真实振幅
		{
			case 0: lcrxx=chazhi;break;
			case 1: lcrxx=(float)chazhi/11;break;
			case 2: lcrxx=(float)chazhi/22.276;break;
			case 3: lcrxx=(float)chazhi/245;break;
		}
	
		if(bizhibiaozhi)																			//采集完成1轮才计算比值
		{
			bizhibiaozhi=0;												

			bizhi=(u16)(lcrxx*10000/(lcrxx+refxx));							//计算比值
																													//峰峰值比值99.999%升档
			if(bizhi>9990)																			//电阻大于200r，切换到100r档
			{
				if(dianzudang<2)
				{
					dianzudang++;
					tiaodianzu();																		//调大电阻档
					return;
				}
			}
			else if(bizhi<4900)													
			{
				if(dianzudang)
				{
					dianzudang--;
					tiaodianzu();																		//减小电阻档
					return;
				}
			}
		}
	}

	if(tongdao) 																						//以上判断都不成立，记录放大状态
		refx = fangda;
	else 
		lcrx = fangda;
	xiangminjianbo();																				//相敏检波
}

void shujucaiji(void)
{		
	int ji;																									//循环用
	lingdian=0;																							//零点清零，用于计算中点																
	for(ji=0;ji<shujuliang;ji++)
		lingdian+=adcshuzu[ji];
	xiangminjianbo();																				//相敏检波
}

void xianshixiangwei(float x)
{
	int xiang;
	xiang = x * 57.29578;																		//相位差*(180/3.1415926)	
	while(xiang>=180)
		xiang-=360;
	while(xiang<=-180)
		xiang+=360;

	if(xiang>90)
		xiang-=180;
	else if(xiang<-90)
		xiang+=180;		

	shuzu[0]='*';																						//实际建字模的时候是θ
	shuzu[1]=':';																						//
	if(xiang<0)
	{
		shuzu[2]='-';
		xiang=-xiang;
	}
	else
		shuzu[2]=0x20;	
	shuzu[3]=xiang/10%10+0x30;
	shuzu[4]=xiang%10+'0';
	shuzu[5]=0x27;																					//实际建字模的时候是°
	shuzu[6]=' ';
	shuzu[7]=0;
	zifu8x8(0,1,shuzu);
}

void xianshirongzhi(void)
{
	float cd;
	dianzu=dianzu<0?-dianzu:dianzu;
	diankang=diankang<0?-diankang:diankang;
	cd=dianzu/diankang;
	shuzu[0]='D';
	shuzu[1]=':';
	shuzizhuanzifu(shuzu+2,6,cd);
	zifu8x8(0,4,shuzu);

	if(pinlv)
		cd=1.0/(diankang*628.3185);														//1/(2πfr)
	else 
		cd=1.0/(diankang*6283.185);														//1K

	shuzu[0]='C';
	shuzu[1]=':';
	if(cd<1e-9)
	{
		cd*=1e12;
		shuzizhuanzifu(shuzu+2,4,cd);
		shuzu[6]='p';
	}
	else if(cd<1e-6)																				//0.000000100
	{
		cd*=1e9;																							//小于1uF显示nF
		shuzizhuanzifu(shuzu+2,4,cd);
		shuzu[6]='n';
	}
	else if(cd<1e-3)																				//0.000100
	{
		cd*=1e6;																							//小于1毫法显示uF
		shuzizhuanzifu(shuzu+2,4,cd);
		shuzu[6]='u';
	}
	else if(cd<1)																						//0.00047
	{
		cd*=1e3;																							//乘以1000，用来显示mF
		shuzizhuanzifu(shuzu+2,4,cd);
		shuzu[6]='m';
	}
	else 
		shuzizhuanzifu(shuzu+2,5,cd);
	shuzu[7]='F';
	zifu8x8(0,5,shuzu);
}

void xianshiganliang(void)
{
	float lq;
	dianzu=dianzu<0?-dianzu:dianzu;
	diankang=diankang<0?-diankang:diankang;
	lq=diankang/dianzu;
	shuzu[0]='Q';
	shuzu[1]=':';
	shuzizhuanzifu(shuzu+2,6,lq);
	zifu8x8(0,4,shuzu);	

	if(pinlv)
		lq=diankang/628.3185;
	else
		lq=diankang/6283.185;															//r/2πf

	shuzu[0]='L';
	shuzu[1]=':';
	if(lq<1e-6)
	{
		lq*=1e9;																					//小于1uH显示nH
		shuzizhuanzifu(shuzu+2,4,lq);
		shuzu[6]='n';			
	}	
	else if(lq<1e-3)
	{
		lq*=1e6;																					//小于1mH显示uH
		shuzizhuanzifu(shuzu+2,4,lq);
		shuzu[6]='u';			
	}
	else if(lq<1)
	{
		lq*=1e3;																					//小于1H显示mH
		shuzizhuanzifu(shuzu+2,4,lq);
		shuzu[6]='m';	
	}		
	else
		shuzizhuanzifu(shuzu+2,5,lq);
	shuzu[7]='H';	
	zifu8x8(0,5,shuzu);
}

void jisuanzukang(void)
{	
	float fenmu;																		
	fenmu=ref.shi*ref.shi+ref.xu*ref.xu;														//公共分母
	dianzu=(ref.shi*lcr.shi+ref.xu*lcr.xu)/fenmu;										//得到实部
	diankang=(lcr.xu*ref.shi-lcr.shi*ref.xu)/fenmu;									//得到虚部
	
	fenmu=dianzu;																										//保存一下，否则相位实部计算过程中变了
	switch(lcrfangda)																								//相位补偿
	{
		case 0: switch(reffangda)						
						{			
							case 1:	dianzu=dianzu*xiangcos.x11x1+diankang*xiangsin.x11x1;
											diankang=-fenmu*xiangsin.x11x1+diankang*xiangcos.x11x1;
											dianzu*=xishu.x11x1;
											diankang*=xishu.x11x1;
											break;
							case 2:	dianzu=dianzu*xiangcos.x22x1+diankang*xiangsin.x22x1;
											diankang=-fenmu*xiangsin.x22x1+diankang*xiangcos.x22x1;
											dianzu*=xishu.x22x1;
											diankang*=xishu.x22x1;
											break;
							case 3:	dianzu=dianzu*xiangcos.x245x1+diankang*xiangsin.x245x1;
											diankang=-fenmu*xiangsin.x245x1+diankang*xiangcos.x245x1;
											dianzu*=xishu.x245x1;
											diankang*=xishu.x245x1;
											break;
							default:break;																			//都放大同样的倍数等于没放大，相位也一致。不用算			
						}
						break;
		case 1: switch(reffangda)
						{
							case 0:	dianzu=dianzu*xiangcos.x1x11+diankang*xiangsin.x1x11;
											diankang=-fenmu*xiangsin.x1x11+diankang*xiangcos.x1x11;
											dianzu*=xishu.x1x11;
											diankang*=xishu.x1x11;
											break;		
							case 2:	dianzu=dianzu*xiangcos.x22x11+diankang*xiangsin.x22x11;
											diankang=-fenmu*xiangsin.x22x11+diankang*xiangcos.x22x11;
											dianzu*=xishu.x22x11;
											diankang*=xishu.x22x11;
											break;	
							case 3:	dianzu=dianzu*xiangcos.x245x11+diankang*xiangsin.x245x11;
											diankang=-fenmu*xiangsin.x245x11+diankang*xiangcos.x245x11;
											dianzu*=xishu.x245x11;
											diankang*=xishu.x245x11;
											break;	
							default:break;
						}
						break;
		case 2: switch(reffangda)
						{
							case 0:	dianzu=dianzu*xiangcos.x1x22+diankang*xiangsin.x1x22;
											diankang=-fenmu*xiangsin.x1x22+diankang*xiangcos.x1x22;
											dianzu*=xishu.x1x22;
											diankang*=xishu.x1x22;
											break;	
							case 1:	dianzu=dianzu*xiangcos.x11x22+diankang*xiangsin.x11x22;
											diankang=-fenmu*xiangsin.x11x22+diankang*xiangcos.x11x22;
											dianzu*=xishu.x11x22;
											diankang*=xishu.x11x22;
											break;	
							case 3:	dianzu=dianzu*xiangcos.x245x22+diankang*xiangsin.x245x22;
											diankang=-fenmu*xiangsin.x245x22+diankang*xiangcos.x245x22;
											dianzu*=xishu.x245x22;
											diankang*=xishu.x245x22;
							default:break;
						}
						break;
		case 3: switch(reffangda)
						{
							case 0:	dianzu=dianzu*xiangcos.x1x245+diankang*xiangsin.x1x245;
											diankang=-fenmu*xiangsin.x1x245+diankang*xiangcos.x1x245;
											dianzu*=xishu.x1x245;
											diankang*=xishu.x1x245;
											break;
							case 1:	dianzu=dianzu*xiangcos.x11x245+diankang*xiangsin.x11x245;
											diankang=-fenmu*xiangsin.x11x245+diankang*xiangcos.x11x245;
											dianzu*=xishu.x11x245;
											diankang*=xishu.x11x245;
											break;
							case 2:	dianzu=dianzu*xiangcos.x22x245+diankang*xiangsin.x22x245;
											diankang=-fenmu*xiangsin.x22x245+diankang*xiangcos.x22x245;
											dianzu*=xishu.x22x245;
											diankang*=xishu.x22x245;
											break;
							default:break;
						}
						break;
	}	
	
	if(!pinlv)																											//短路参数
	{	
		dianzu-=duanlu1k.shi;																					//减1K串联阻抗
		diankang-=duanlu1k.xu;
	}
	else
	{
		dianzu-=duanlu100.shi;																				//减100HZ串联阻抗
		diankang-=duanlu100.xu;
	}	
	
	fenmu=dianzu*dianzu+diankang*diankang;													//先转为导纳再减开路参数
	dianzu/=fenmu;																									//实部导纳
	diankang=-diankang/fenmu;																				//导纳虚部
	if(!pinlv)
	{
		dianzu-=kailu1k.shi;																					//减1KHZ并联阻抗
		diankang-=kailu1k.xu;
	}
	else
	{
		dianzu-=kailu100.shi;																					//减100HZ并联阻抗
		diankang-=kailu100.xu;
	}	
	fenmu=dianzu*dianzu+diankang*diankang;													//重新计算分母	
	dianzu/=fenmu;																									//转回实部
	diankang=-diankang/fenmu;																				//转回实际虚部

	if(!dianzudang)																									//乘以基准电阻
	{
		dianzu*=jizhun.r1;																						//基准电阻1欧
		diankang*=jizhun.r1;																					//
	}
	if(dianzudang==1)																									
	{
		dianzu*=jizhun.r100;																					//基准电阻100欧
		diankang*=jizhun.r100;																				//
	}
	else if(dianzudang==2)	
	{
		dianzu*=jizhun.r10k;																					//乘基准电阻10k
		diankang*=jizhun.r10k;																				//
	}	
		
	fenmu=atan2(diankang,dianzu);																		//这个变量暂代相位。得到相位
	xianshixiangwei(fenmu);																					//显示相位
	
	fenmu=sqrt(dianzu*dianzu+diankang*diankang);										//得到阻抗,这个变量暂时用不着了，暂代阻抗
															
	switch(leixing)
	{
		case 0: shuzu[0]='Z';
						shuzu[1]=':';
						if(fenmu<1)
						{
							fenmu*=1000;																				//变量定义多了会占用永久RAM，反复利用
							shuzizhuanzifu(shuzu+2,4,fenmu);
							shuzu[6]='m';																				//显示毫欧
						}
						else if(fenmu<100000)																	//小于100K显示Ω
							shuzizhuanzifu(shuzu+2,5,fenmu);
						else 
						{	
							fenmu/=1000;
							shuzizhuanzifu(shuzu+2,4,fenmu);
							shuzu[6]='k';																				//显示千欧
						}
						shuzu[7]='@';																					//实际建字模是Ω
						shuzu[8]=0;
						zifu8x16(0,2,shuzu);
						
						shuzu[0]='R';
						shuzu[1]=':';
						if(dianzu<1)
						{
							fenmu=dianzu*1000;
							shuzizhuanzifu(shuzu+2,4,fenmu);										//还可以接着用
							shuzu[6]='m';																				//显示毫欧
						}
						else if(dianzu<100000)
							shuzizhuanzifu(shuzu+2,5,dianzu);
						else 
						{	
							fenmu=dianzu/1000;
							shuzizhuanzifu(shuzu+2,4,fenmu);
							shuzu[6]='k';																				//显示千欧
						}
						shuzu[7]='@';																					//实际建字模是Ω
						shuzu[8]=0;
						zifu8x16(0,4,shuzu);
						break;
		case 1: shuzu[0]='Z';
						shuzu[1]=':';
						if(fenmu<1)
						{
							fenmu*=1000;
							shuzizhuanzifu(shuzu+2,4,fenmu);
							shuzu[6]='m';																			//显示毫欧
						}
						else if(fenmu<100000)
							shuzizhuanzifu(shuzu+2,5,fenmu);
						else 
						{	
							fenmu/=1000;
							shuzizhuanzifu(shuzu+2,4,fenmu);
							shuzu[6]='k';																			//显示千欧
						}
						shuzu[7]='@';																				//实际建字模是Ω
						shuzu[8]=0;
						zifu8x8(0,2,shuzu);

						shuzu[0]='R';
						shuzu[1]=':';
						if(dianzu<1)
						{
							fenmu=dianzu*1000;
							shuzizhuanzifu(shuzu+2,4,fenmu);
							shuzu[6]='m';																			//显示毫欧
						}
						else if(dianzu<100000)
							shuzizhuanzifu(shuzu+2,5,dianzu);
						else 
						{	
							fenmu=dianzu/1000;
							shuzizhuanzifu(shuzu+2,4,fenmu);
							shuzu[6]='k';																			//显示千欧
						}
						shuzu[7]='@';																				//实际建字模是Ω
						shuzu[8]=0;
						zifu8x8(0,3,shuzu);
						xianshirongzhi();																		//显示容值
						break;
		case 2: shuzu[0]='Z';
						shuzu[1]=':';
						if(fenmu<1)
						{
							fenmu*=1000;
							shuzizhuanzifu(shuzu+2,4,fenmu);
							shuzu[6]='m';																			//显示毫欧
						}
						else if(fenmu<100000)
							shuzizhuanzifu(shuzu+2,5,fenmu);
						else 
						{	
							fenmu/=1000;
							shuzizhuanzifu(shuzu+2,4,fenmu);
							shuzu[6]='k';																			//显示千欧
						}
						shuzu[7]='@';																				//实际建字模是Ω
						shuzu[8]=0;
						zifu8x8(0,2,shuzu);
	
						shuzu[0]='R';
						shuzu[1]=':';
						if(dianzu<1)
						{
							fenmu=dianzu*1000;
							shuzizhuanzifu(shuzu+2,4,fenmu);
							shuzu[6]='m';																			//显示毫欧
						}
						else if(dianzu<100000)
							shuzizhuanzifu(shuzu+2,5,dianzu);
						else 
						{	
							fenmu=dianzu/1000;
							shuzizhuanzifu(shuzu+2,4,fenmu);
							shuzu[6]='k';																			//显示千欧
						}
						shuzu[7]='@';																				//实际建字模是Ω
						shuzu[8]=0;
						zifu8x8(0,3,shuzu);
						xianshiganliang();																	//显示感量
						break;
	}
}

void jizhunjiaozhun(void)																				//校准基准电阻
{
	float fenmu;																		
	fenmu=ref.shi*ref.shi+ref.xu*ref.xu;													//公共分母
	dianzu=(ref.shi*lcr.shi+ref.xu*lcr.xu)/fenmu;									//得到实部
	zifu8x16(0,3,"R:");																						//电路本身基本没相位差，校准基准电阻更没有相位差，只要实部即可
	switch(jiaozhunbuzhou)
	{
		case 0:xishux=1.0/dianzu;break;															//1R基准电阻阻值		
		case 1:xishux=100.0/dianzu;break;														//100R基准电阻阻值
		case 2:xishux=10000.0/dianzu;break;													//10k基准电阻阻值						
	}
	shuzizhuanzifu(shuzu,5,xishux);					
	zifu8x16(16,3,shuzu);
	xianshizifu8x16(56,3,'@');																		//显示实际基准电阻阻值
}

void xishujiaozhun(void)																				//系数校准减相位校准
{	
	float fenmu,zukang;																		
	fenmu=ref.shi*ref.shi+ref.xu*ref.xu;													//公共分母
	dianzu=(ref.shi*lcr.shi+ref.xu*lcr.xu)/fenmu;									//得到实部
	diankang=(lcr.xu*ref.shi-lcr.shi*ref.xu)/fenmu;								//得到虚部
	zukang=sqrt(dianzu*dianzu+diankang*diankang);									//计算阻抗

	shuzu[0]='R';
	shuzu[1]=':';
	shuzizhuanzifu(shuzu+2,5,zukang);															//数字转字符	
	shuzu[7]='@';																									//实际建字模是Ω
	zifu8x8(0,4,shuzu);																						//显示到第四行	

	dianzu/=zukang;																								//cos(phi) = R / |Z|
	diankang/=zukang;																							//sin(phi)=X/Z;

	if(!pinlv)																										//短路参数
	{	
		dianzu-=duanlu1k.shi;																				//减1K串联阻抗
		diankang-=duanlu1k.xu;
	}
	else
	{
		dianzu-=duanlu100.shi;																			//减100HZ串联阻抗
		diankang-=duanlu100.xu;
	}	

	dianzu*=jizhun.r1;																						//乘以基准电阻得到实际阻值
	diankang*=jizhun.r1;																					//校准就用1R，因为放大倍数是一样的，1欧档电流最大，干扰最小

	fenmu=atan2(diankang,dianzu);																	//这个变量暂代相位。得到相位
	xianshixiangwei(fenmu);																				//显示相位
			
	switch(jiaozhunbuzhou)
	{																							
		case 0:	xishux=10.0/zukang;break;														//x11x1 10Ω
		case 1:	xishux=100.0/zukang;break;													//x22x1 100Ω 
		case 2:	xishux=100.0/zukang;break;													//x245x1 100Ω 																										
		case 3:	xishux=1.0/zukang;break;														//x1x11 1Ω																									
		case 4:	xishux=1.0/zukang;break;														//x22x11 1Ω					
		case 5:	xishux=10.0/zukang;break;														//x245x11 10Ω																							
		case 6:	xishux=1.0/zukang;break;														//x1x22 1Ω																												
		case 7:	xishux=1.0/zukang;break;														//x11x22 1Ω	
		case 8:	xishux=10.0/zukang;break;														//x245x22 10Ω			
		case 9:	xishux=0.1/zukang;break;														//x1x245 0.1Ω																												
		case 10:xishux=0.1/zukang;break;														//x11x245 0.1Ω																											
		case 11:xishux=0.1/zukang;break;														//x22x245 0.1Ω																											
		default:break;
	}
	shuzizhuanzifu(shuzu,8,xishux);																//数字转字符
	zifu8x8(0,5,shuzu);																						//显示系数
}

void duanlujiaozhun(void)																				//短路校准
{				
	long fenmu;																		
	fenmu=ref.shi*ref.shi+ref.xu*ref.xu;													//公共分母
	dianzu=(ref.shi*lcr.shi+ref.xu*lcr.xu)/fenmu;									//得到电阻
	diankang=(lcr.xu*ref.shi-lcr.shi*ref.xu)/fenmu;								//得到电抗
	dianzu*=xishu.x22x245;
	diankang*=xishu.x22x245;
	zifu8x8(0,4,"R:");
	zifu8x8(0,5,"X:");
	if(pinlv)
	{
		duanlu100.shi=dianzu;
		duanlu100.xu=diankang;
	}
	else 
	{
		duanlu1k.shi=dianzu;
		duanlu1k.xu=diankang;
	}
	shuzizhuanzifu(shuzu,6,dianzu);																//显示串联电阻
	zifu8x8(16,4,shuzu);
	shuzizhuanzifu(shuzu,6,diankang);														
	zifu8x8(16,5,shuzu);																					//显示串联电抗
}

void kailujiaozhun(void)																				//开路校准
{	
	float zukang,zu,kang;
	zukang=ref.shi*ref.shi+ref.xu*ref.xu;													//公共分母
	zifu8x8(0,1,"Z:");
	zifu8x8(0,4,"R:");
	zifu8x8(0,5,"X:");
	if(zukang < 1e-9) 																						//那么开路阻抗大于1GΩ
	{ 
		if(!pinlv)
		{
			kailu1k.shi = 0;
			kailu1k.xu = 0;
		}
		else
		{
			kailu100.shi = 0;
			kailu100.xu = 0;
		}
		zifu8x8(0,4,"      0 ");
		zifu8x8(0,5,"      0 ");
		return;
	}
	
	dianzu=(ref.shi*lcr.shi+ref.xu*lcr.xu)/zukang;											//得到实部
	diankang=(lcr.xu*ref.shi-lcr.shi*ref.xu)/zukang;										//得到虚部,先不乘，不然10K开方超出浮点精度
	zukang=dianzu*dianzu+diankang*diankang;		
	if(zukang<1e-10)																										//大于10G
	{
		if(!pinlv)
		{
			kailu1k.shi = 0;
			kailu1k.xu = 0;
		}
		else
		{
			kailu100.shi = 0;
			kailu100.xu = 0;
		}
		zifu8x8(0,4,"      0 ");
		zifu8x8(0,5,"      0 ");
	}
	else
	{
		if(pinlv)
		{
			zu=kailu100.shi=dianzu/zukang/(xishu.x245x1*jizhun.r10k);							//转导纳
			kang=kailu100.xu=-diankang/zukang/(xishu.x245x1*jizhun.r10k);
			zukang=1.0/(kailu100.shi*kailu100.shi+kailu100.xu*kailu100.xu);	
		}
		else
		{
			zu=kailu1k.shi=dianzu/zukang/(xishu.x245x1*jizhun.r10k);							//转导纳
			kang=kailu1k.xu=-diankang/zukang/(xishu.x245x1*jizhun.r10k);
			zukang=1.0/(kailu1k.shi*kailu1k.shi+kailu1k.xu*kailu1k.xu);	
		}	
		shuzizhuanzifu(shuzu,6,zu);
		zifu8x8(16,4,shuzu);
		shuzizhuanzifu(shuzu,6,kang);
		zifu8x8(16,5,shuzu);
		if(zukang>1e9)
		{
			zukang/=1e9;
			shuzizhuanzifu(shuzu,4,zukang);
			shuzu[4]='G';
			shuzu[5]='@';																										//字模建的是Ω
			shuzu[6]=0;
			zifu8x8(16,1,shuzu);
		}
		else
		{
			zukang/=1e6;
			shuzizhuanzifu(shuzu,4,zukang);
			shuzu[4]='M';
			shuzu[5]='@';																										//字模建的是Ω
			shuzu[6]=0;
			zifu8x8(16,1,shuzu);
		}
	}		
}

void saradc(void)																											//模拟逐次逼近ADC
{
	static int xdata zhankongbi=4096;
	static int xdata  bianbi=4096;
#ifdef kaiguan	
	static u8 xdata ji=0;
#endif
	u16 dianya;
	
	if(!caijiwancheng)
	{
		if(CMPCR1&1)																				//如果比较器输出高，代表电池电压高于PWM输出
			zhankongbi+=bianbi;																//占空比+变比	
		else
			zhankongbi-=bianbi;																//否则占空比-变比

		if(zhankongbi>8192)
			zhankongbi=8192;																	//限制最大占空比			
		else if(zhankongbi<0)
			zhankongbi=0;																			//限制最小占空比

		PWMB_CCR8=zhankongbi;																//调整占空比

		bianbi>>=1;																					//变比除2
		if(bianbi==0)																				//采集完成
			caijiwancheng=1;
	}
	else
	{
		dianya=vcc*PWMB_CCR8>>12;														//下一行显示电压，计算出电压，按键切换显示
#ifdef kaiguan	
		if(dianya<3500)
		{
			ji++;
			if(ji>25)																					//大约30秒										
			{	
				ji=0;
				onoff=0;																				//若是用一键开关机，电量低自动关机
			}
		}
		else
			ji=0;
#endif
		if(!moshi)																					//进测量界面显示
		{		
			xianshizifu4x8(44,0,dianya/1000%10);
			xianshizifu4x8(48,0,13);													//.
			xianshizifu4x8(52,0,dianya/100%10);
			xianshizifu4x8(56,0,dianya/10%10);
			xianshizifu4x8(60,0,11);													//V
		}
		zhankongbi=4096;																		//实际占空比
		bianbi=4096;		
		PWMB_CCR8=4096;
		caijiwancheng=0;																		//重复采样，大概2.24秒刷新一次显示
	}
}

void shezhixianshi(void)
{
	switch(shezhi)
	{
		case 0: hanzi(0,4,"基准校准");break;
		case 1:	hanzi(0,4,"系數校准");break;
		case 2:	hanzi(0,4,"短路校准");break;
		case 3:	hanzi(0,4,"开路校准");break;
		case 4: hanzi(0,4,"恢复出厂");break;
	}			
}

void moshi0anjian(void)
{
	switch(chufa)
	{
		case 1:	chufa=0;
						leixing=0;
						tiaoleixing();																	//测电阻
						break;
		case 2:	chufa=0;																				
						leixing=1;
						tiaoleixing();																	//测电容						
						break;
		case 3:	chufa=0;										
						leixing=2;																			//测电感
						tiaoleixing();
						break;	
		case 4: chufa=0;																				//调频率
						pinlv=~pinlv;
						tiaopinlv();
						break;	
		case 5: chufa=0;																				//切换振幅
						zhenfu--;
						if(zhenfu<1)
							zhenfu=6;
						tiaozhenfu();
						break;																					
		case 6: chufa=0;
						zhenfu++;
						if(zhenfu>6)
							zhenfu=1;
						tiaozhenfu();
						break;																					//模式0，返回键长按无效
		case 7: chufa=0;																				//进入设置模式
						moshi=1;
						shezhi=0;
						qingping();
						zifu8x16(0,2,"<<");
						hanzi(16,2,"设置");
						zifu8x16(48,2,">>");
						shezhixianshi();	
						break;
		case 8: chufa=0;break;																	//模式0，长按这个此键无效
		default:break;
	}
}

void fanhuimoshi0(void)
{
	qingping();
	pinlv=0;																									//1K激励源
	tiaopinlv();
	zhenfu=6;																									//最大振幅
	tiaozhenfu();
	moshi=0;																									//返回模式0
}

void moshi2(void)
{
	switch(jiaozhunbuzhou)
	{
		case 0:	hanzi(0,1,"请夹");
						zifu8x16(32,1,"1@  ");													//@建模的时候是Ω
						dianzudang=0;
						tiaodianzu();																		//默认第一步校准1R电阻
						break;	
		case 1:	hanzi(0,1,"请夹");
						zifu8x16(32,1,"100@");													//@建模的时候是Ω
						dianzudang=1;
						tiaodianzu();																		//校准100R电阻
						break;	
		case 2:	hanzi(0,1,"请夹");
						zifu8x16(32,1,"10K@");													//@建模的时候是Ω
						dianzudang=2;
						tiaodianzu();																		//校准10k自身基准电阻
						break;	
		case 3:	hanzi(0,1,"校准完成");break;
	}
	zifu8x16(0,3,"        ");
	zifu8x8(0,5,"<< ok >>");
}

void moshi2anjian(void)
{
	switch(chufa)
	{
		case 1:	chufa=0;
						jiaozhunbuzhou--;																//调节校准位置
						if(jiaozhunbuzhou<0)
							jiaozhunbuzhou=3;
						moshi2();
						break;	
		case 2:	chufa=0;
						jiaozhunbuzhou++;
						jiaozhunbuzhou&=3;
						moshi2();						
						break;
		case 3:	chufa=0;
						switch(jiaozhunbuzhou)
						{
							case 0:	jizhun.r1=xishux;break;
							case 1:	jizhun.r100=xishux;break;
							case 2:	jizhun.r10k=xishux;break;
							case 3:	baocunjizhun();
											fanhuimoshi0();
											break;
						}		
						break;	
		case 4:	
		case 5: 
		case 6: 
		case 7:	chufa=0;
						break;																					//无效
		case 8:	chufa=0;																				
						fanhuimoshi0();
						break;	
		default:break;
	}
}

void moshi3(void)
{
	switch(jiaozhunbuzhou)
	{																					
		case 0: zifu8x8(0,2,"  10@   ");
						zifu8x8(0,3,"  x11x1 ");	
						refx=1;																					//放大11倍				
						lcrx=0;																					//不放大
						zhenfu=6;							
						break;
		case 1:	zifu8x8(0,2,"100@    ");
						zifu8x8(0,3,"  x22x1 ");	
						refx=2;																					//放大22.276倍				
						lcrx=0;																					//放大1倍			
						zhenfu=5;							
						break;
		case 2:	zifu8x8(0,2,"100@    ");												//100R
						zifu8x8(0,3," x245x1 ");	
						refx=3;																					//放大245倍				
						lcrx=0;																					//不放大
						zhenfu=3;							
						break;
		case 3:	zifu8x8(0,2,"  1@    ");											
						zifu8x8(0,3,"  x1x11 ");	
						refx=0;																					//不放大
						lcrx=1;																					//放大11倍	
						zhenfu=6;							
						break;
		case 4:	zifu8x8(0,2,"  1@    ");											
						zifu8x8(0,3," x22x11 ");	
						refx=2;																					//放大22.276倍				
						lcrx=1;																					//放大11倍			
						zhenfu=3;							
						break;
		case 5:	zifu8x8(0,2," 10@    ");											
						zifu8x8(0,3,"x245x11 ");	
						refx=3;																					//放大245倍				
						lcrx=1;																					//放大11倍			
						zhenfu=1;							
						break;
		case 6:	zifu8x8(0,2,"  1@    ");												//1R
						zifu8x8(0,3," x1x22  ");
						refx=0;																					//不放大		
						lcrx=2;																					//放大22.276倍	
						zhenfu=3;							
						break;
		case 7:	zifu8x8(0,2,"  1@    ");											
						zifu8x8(0,3," x11x22 ");	
						refx=1;																					//放大11倍				
						lcrx=2;																					//放大22.276倍				
						zhenfu=2;							
						break;
		case 8:	zifu8x8(0,2," 10@    ");											
						zifu8x8(0,3,"x245x22 ");	
						refx=3;																					//放大245倍				
						lcrx=2;																					//放大22倍			
						zhenfu=1;							
						break;
		case 9:	zifu8x8(0,2," 0.1@  ");											
						zifu8x8(0,3," x1x245 ");	
						refx=0;																					//不放大		
						lcrx=3;																					//放大245倍			
						zhenfu=5;
						break;
		case 10:zifu8x8(0,2," 0.1@   ");												//0.1R
						zifu8x8(0,3," x11x245");	
						refx=1;																					//放大11倍				
						lcrx=3;																					//放大245倍	
						zhenfu=5;							
						break;
		case 11:zifu8x8(0,2," 0.1@  ");											
						zifu8x8(0,3," x22x245");	
						refx=2;																					//放大22倍				
						lcrx=3;																					//放大245倍		
						zhenfu=4;							
						break;
		case 12:hanzi(0,2,"校准完成");break;
		default:break;
	}
	tiaofangda();
	tiaozhenfu();																							//调振幅	
}

void moshi3anjian(void)
{
	switch(chufa)
	{
		case 1:	chufa=0;
						jiaozhunbuzhou--;																//调节校准位置
						if(jiaozhunbuzhou<0)
							jiaozhunbuzhou=12;
						moshi3();
						break;	
		case 2:	chufa=0;
						jiaozhunbuzhou++;
						if(jiaozhunbuzhou>12)
							jiaozhunbuzhou=0;
						moshi3();						
						break;
		case 3:	chufa=0;
						switch(jiaozhunbuzhou)													//确认系数	
						{
							case 0:	xishu.x11x1=xishux;						
											xiangcos.x11x1=dianzu;
											xiangsin.x11x1=diankang;
											break;
							case 1:	xishu.x22x1=xishux;						
											xiangcos.x22x1=dianzu;
											xiangsin.x22x1=diankang;
											break;
							case 2:	xishu.x245x1=xishux;						
											xiangcos.x245x1=dianzu;
											xiangsin.x245x1=diankang;
											break;
							case 3:	xishu.x1x11=xishux;						
											xiangcos.x1x11=dianzu;
											xiangsin.x1x11=diankang;
											break;
							case 4:	xishu.x22x11=xishux;						
											xiangcos.x22x11=dianzu;
											xiangsin.x22x11=diankang;
											break;
							case 5:	xishu.x245x11=xishux;						
											xiangcos.x245x11=dianzu;
											xiangsin.x245x11=diankang;
											break;
							case 6:	xishu.x1x22=xishux;						
											xiangcos.x1x22=dianzu;
											xiangsin.x1x22=diankang;
											break;
							case 7:	xishu.x11x22=xishux;						
											xiangcos.x11x22=dianzu;
											xiangsin.x11x22=diankang;
											break;
							case 8:	xishu.x245x22=xishux;						
											xiangcos.x245x22=dianzu;
											xiangsin.x245x22=diankang;
											break;
							case 9:	xishu.x1x245=xishux;						
											xiangcos.x1x245=dianzu;
											xiangsin.x1x245=diankang;
											break;
							case 10:xishu.x11x245=xishux;						
											xiangcos.x11x245=dianzu;
											xiangsin.x11x245=diankang;
											break;
							case 11:xishu.x22x245=xishux;						
											xiangcos.x22x245=dianzu;
											xiangsin.x22x245=diankang;
											break;
							case 12:baocunxishu();
											fanhuimoshi0();
											break;
						}		
						break;	
		case 4:	
		case 5: 
		case 6: 
		case 7:	chufa=0;
						break;																					//无效
		case 8:	chufa=0;																				
						fanhuimoshi0();
						break;	
		default:break;
	}
}

void moshi45(void)
{
	switch(jiaozhunbuzhou)
	{
		case 0:	zifu8x16(0,2,"        ");
						pinlv=0;
						tiaopinlv();
						break;
		case 1:	zifu8x16(0,2,"        ");
						pinlv=1;
						tiaopinlv();
						break;
		case 2:	hanzi(0,2,"校准完成");break;
		default:break;
	}
}

void moshi45anjian(void)
{
	switch(chufa)
	{
		case 1:	chufa=0;
						jiaozhunbuzhou--;
						if(jiaozhunbuzhou<0)
							jiaozhunbuzhou=2;
						moshi45();
						break;
		case 2:	chufa=0;
						jiaozhunbuzhou++;
						if(jiaozhunbuzhou>2)
							jiaozhunbuzhou=0;
						moshi45();
						break;		
		case 3:	chufa=0;
						if(jiaozhunbuzhou==2)
						{
							if(moshi==4)
								baocunduanlu();		
							else if(moshi==5)
								baocunkailu();
							fanhuimoshi0();
						}
						break;
		case 4:	
		case 5: 
		case 6: 
		case 7:	chufa=0;
						break;																					//无效
		case 8:	chufa=0;																				
						fanhuimoshi0();
						break;	
		default:break;
	}
}

void moshi1anjian(void)
{
	switch(chufa)
	{
		case 1:	chufa=0;
						shezhi--;
						if(shezhi<0)
							shezhi=4;
						shezhixianshi();
						break;
		case 2:	chufa=0;
						shezhi++;
						if(shezhi>4)																		//设置模式切换
							shezhi=0;
						shezhixianshi();
						break;
		case 3:	chufa=0;
						qingping();
						switch(shezhi)
						{
							case 0: jiaozhunbuzhou=0;											//校准步骤清零											
											pinlv=0;															//1Khz
											tiaopinlv();													//调频率
											refx=0;																//校准基准电阻的时候都不放大
											lcrx=0;																//不放大	
											tiaofangda();													//调节放大
											moshi2();
											moshi=2;															//基准电阻校准
											break;
							case 1: jiaozhunbuzhou=0;											
											dianzudang=0;
											tiaodianzu();
											pinlv=0;															//1Khz
											tiaopinlv();													//调频率											
											moshi3();
											moshi=3;															//系数校准
											break;
							case 2: jiaozhunbuzhou=0;											//校准步骤清零
											dianzudang=0;
											tiaodianzu();													//用1R档校准即可，因为并联阻抗并联在小电阻上毫无影响
											refx=2;																//短路校准只需要校准最低档即可，
											lcrx=3;																//大电阻，比如几十微欧对1M的影响忽略不计，
											zhenfu=6;															//								
											tiaozhenfu();													//最大振幅
											pinlv=0;															//1Khz
											tiaopinlv();	
											caiji=0;															//等待采集											
											zifu8x16(0,4,"        ");							//清一行
											hanzi(0,2,"短路校准");								//显示短路校准		
											moshi=4;
											moshi45();	
											break;
							case 3: jiaozhunbuzhou=0;											//校准步骤清零
											dianzudang=2;														
											tiaodianzu();													//用10k档校准即可，因为并联阻抗并联在小电阻上毫无影响
											refx=3;																//开路校准只校准最高档即可，和短路校准相反
											lcrx=0;																//1欧并联几千兆，影响微乎其微，懒得校准
											zhenfu=6;															//								
											tiaozhenfu();													//最大振幅
											pinlv=0;															//1Khz
											tiaopinlv();	
											caiji=0;															//等待采集											
											zifu8x16(0,4,"        ");							//清一行
											hanzi(0,2,"开路校准");								//显示开路校准		
											moshi=5;
											moshi45();												
											break;				
							case 4:	cachu(xishudizhi);										//擦除保存的系数校准数据，恢复出厂设置
											morenxishu();													//系数为默认值
											cachu(duanludizhi);										//擦除短路地址
											cachu(kailudizhi);										//擦除开路地址	
											cachu(jizhundizhi);
											morenjizhun();
											morenduanlu();												//默认短路
											morenkailu();													//默认开路参数
											fanhuimoshi0();												//返回模式0
											break;				
							default:break;
						}
						break;				
		case 4:	
		case 5: 
		case 6: 
		case 7:	chufa=0;
						break;																					//无效
		case 8:	chufa=0;																				
						fanhuimoshi0();
						break;	
		default:break;
	}
}

void main(void)
{	
	chushihuaanjian();																		//初始化按键
	chushihuaoled();                            					//初始化显示
	chushihuashuju();																			//初始化数据
	chushihuabijiaoqi();																	//初始化比较器
	chushihuadingshiqi0();																//初始化定时器0
	chushihuaadc();																				//初始化ADC	
	chushihuapwm();                                 			//初始化PWM
	while(1)
	{
		switch(moshi)
		{
			case 0:	if(caiji==2)
							{
								shujufenxi();
								caiji=0;
							}
							if(jisuanwancheng)
							{
								jisuanwancheng=0;
								jisuanzukang();													//计算阻抗和相位	
							}
							moshi0anjian();							
							break;			
			case 1:	moshi1anjian();break;											//设置选择模式
			case 2: if(caiji==2)
							{
								shujucaiji();
								caiji=0;
							}
							if(jisuanwancheng)
							{
								jisuanwancheng=0;	
								jizhunjiaozhun();												//基准电阻校准
							}
							moshi2anjian();
							break;
			case 3:	if(caiji==2)
							{
								shujucaiji();
								caiji=0;
							}
							if(jisuanwancheng)
							{
								jisuanwancheng=0;	
								xishujiaozhun();												//系数校准
							}
							moshi3anjian();
							break;
			case 4: if(caiji==2)
							{
								shujucaiji();
								caiji=0;
							}
							if(jisuanwancheng)
							{
								jisuanwancheng=0;	
								duanlujiaozhun();												//短路校准
							}
							moshi45anjian();
							break;
			case 5: if(caiji==2)
							{
								shujucaiji();
								caiji=0;
							}
							if(jisuanwancheng)
							{
								jisuanwancheng=0;	
								kailujiaozhun();												//开路校准
							}
							moshi45anjian();
							break;
			default:break;
		}

		if(!daojishi)																				//100毫秒时间
		{
			daojishi=20;																			//清除标志			
			saradc();																					//测量并显示电压	
			WDT_CONTR = ob(00110110);  												//2.52秒看门狗
		}		
	}
}

void TM0_Isr() interrupt 1
{
	anjian();																							//按键扫描	
#ifdef kaiguan
	kaiguanji();																					//一键开关机函数
#endif
	if(daojishi)
		daojishi--;
}

void PWMA_Isr() interrupt 26
{
	PWMA_SR1 = 0;																					//清除中断标志
	PWMA_CCR1L=spwm[dds];
	if(pinlv)																							//100HZ，每个点加一次
		dds++;
	else	
		dds+=10;
	if(dds>=ddsdianshu)																		//最大399
		dds=0;
}

void ADC_Isr() interrupt 5
{
  ADC_CONTR &= ~0x20;                         					//清中断标志
	if(caiji==1)
		adcshuzu[jishu]=(u16)ADC_RES<<8|ADC_RESL;						//获取ADC值
	jishu++;
	if(jishu>=shujuliang)			
	{
		jishu=0;	
		if(!caiji)																					//若是没开始采集
			caiji=1;																					//开始采集
		else if(caiji==1)																		//若已经在采样
			caiji=2;																					//采样完成，不能关ADC触发，否则下次的相位不能保证
	}	
}









