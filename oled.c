#include "oled.h"
#include "ziku.h"  	 
#include "intrins.h"  

void Delay1us(void)	//@32MHz
{
	unsigned char data i;

	_nop_();
	_nop_();
	i = 8;
	while (--i);
}

void Delay3us(void)	//@32MHz
{
	unsigned char data i;

	i = 30;
	while (--i);
}

//起始信号
void I2C_Start(void)
{
	sda=1;
	clk=1;
	Delay3us();					//起始信号需要延时2.5微秒
	sda=0;
	Delay1us();
	clk=0;	 
	Delay1us();
}

//结束信号
void I2C_Stop(void)
{
  clk=0;
	sda=0;
	Delay1us();
	clk=1;
	Delay1us();						//结束信号需要延时0.6us
	sda=1;
}

//等待信号响应
void I2C_WaitAck(void) 									//测数据信号的电平
{
	sda=1;
	Delay3us();		
	clk=1;
	Delay1us();		
	clk=0;
	Delay1us();	
}

//写入一个字节
void xiezijie(u8 dat)
{
	u8 i;
	for(i=0;i<8;i++)
	{
		Delay1us();	
		if(dat&0x80)										//将dat的8位从最高位依次写入
			sda=1;
		else
			sda=0;
		Delay1us();
		clk=1;
		Delay1us();
		clk=0;
		dat<<=1;
  }
}

void xiedizhi(u8 dat)   							//写地址命令
{
	I2C_Start();
	xiezijie(0x78);
	I2C_WaitAck();
	xiezijie(0x00);
	I2C_WaitAck();
	xiezijie(dat);
	I2C_WaitAck();
	I2C_Stop();
}

//写数据;
void xieshuju(u8 dat)
{
	I2C_Start();
	xiezijie(0x78);
	I2C_WaitAck();
	xiezijie(0x40);
	I2C_WaitAck();
	xiezijie(dat);
	I2C_WaitAck();
	I2C_Stop();
}

//坐标设置
void zuobiao(u8 x, u8 y) 
{
	xiedizhi(0xb0+y);
	x+=32;
	xiedizhi(((x&0xf0)>>4)|0x10);
	xiedizhi(x&0x0f);
}   
	  
//开启OLED显示    
//void kaixianshi(void)
//{
//	xiedizhi(0X8D);     								//SET DCDC命令
//	xiedizhi(0X14);     								//DCDC ON
//	xiedizhi(0XAF);     								//DISPLAY ON
//	qingping();
//}

//关闭OLED显示     
//void guanxianshi(void)
//{
//	xiedizhi(0X8D);  										//SET DCDC命令
//	xiedizhi(0X10);  										//DCDC OFF
//	xiedizhi(0XAE);  										//DISPLAY OFF
//}	
	   			 
//清屏函数,清完屏,整个屏幕是黑色的!和没点亮一样!!!	  
void qingping(void)  
{  
	u8 i,n;		    
	for(i=0;i<7;i++)  
	{  
		zuobiao(0,i);
		for(n=0;n<64;n++)
        xieshuju(0); 
	} //更新显示
}
				    
void chushihuaoled(void)    					//初始化
{
		P2M0|=3<<6;
		P2M1&=~(3<<6);				  					//推挽输出

		yanshi(50);
	
		xiedizhi(0xae);	//--turn off oled panel

		xiedizhi(0x00);	//--set low column address
		xiedizhi(0x10);	//--set high column address

		xiedizhi(0x40);	//--set start line address

		xiedizhi(0x20);	//--Set Memory Addressing Mode
		xiedizhi(0x02);

		xiedizhi(0xb0);	//--set page address

		xiedizhi(0x81);	//--set contrast control register
		xiedizhi(0xff);

		xiedizhi(0xa1);	//--set segment re-map 127 to 0   a0:0 to seg127
		xiedizhi(0xc8);	//--set com(N-1)to com0  c0:com0 to com(N-1)

		xiedizhi(0xa4);	//--Resume to RAM content display

		xiedizhi(0xa6);	//--set normal display

		xiedizhi(0xa8);	//--set multiples ratio(1to64)
		xiedizhi(0x30);	//--1/64 duty

		xiedizhi(0xd3);	//--set display offset
		xiedizhi(0x00);	//--not offset

		xiedizhi(0xd5);	//--set display clock divide ratio/oscillator frequency
		xiedizhi(0x80);	//--set divide ratio

		xiedizhi(0xd9);	//--set pre-charge period
		xiedizhi(0xf1);

		xiedizhi(0xda);	//--set com pins hardware configuration
		xiedizhi(0x12);

		xiedizhi(0xdb);	//--set vcomh
		xiedizhi(0x40);

		xiedizhi(0x8d);	//--set chare pump enable/disable
		xiedizhi(0x14);	//--set(0x10) disable

		xiedizhi(0xaf);	//--turn on oled panel

		qingping();
		hanzi(0,0,"欢迎使用");
		hanzi(0,2,"吴大爷牌");
		hanzi(16,4,"电桥");
		yanshi(200);
		yanshi(200);
		yanshi(200);
		yanshi(200);
		yanshi(200);
		qingping();
}

void xianshizifu8x16(u8 x,u8 y,u8 z)
{
    u8 b,c;
    u8 *a=zifu;
    a+=(z-32)*16;           
    c=y;
    for(b=0;b<8;b++)
    {
        zuobiao(x+b,c);
        xieshuju(*a++);
    }
    c++;
    for(b=0;b<8;b++)
    {
        zuobiao(x+b,c);
        xieshuju(*a++);
    }
}

void xianshizifu8x8(u8 x,u8 y,u8 z)
{
    u8 b;
    u8 *a=zifu8X8;
    a+=(z-32)*8;           
    for(b=0;b<8;b++)
    {
        zuobiao(x+b,y);
        xieshuju(*a++);
    }
}

void xianshizifu4x8(u8 x,u8 y,u8 z)
{
    u8 b;
    u8 *a=zifu58;
    a+=z*4;           
    for(b=0;b<4;b++)
    {
        zuobiao(x+b,y);
        xieshuju(*a++);
    }
}

void xianshihanzi(u8 x,u8 y,const u8 z[2])
{
    u8 a,b,c;
    for(a=0;a<zishu;a++)
    {
        if((z[0]==zi[a].hanzi[0])&&(z[1]==zi[a].hanzi[1]))
        break;
    }
    c=y;
    for(b=0;b<16;b++)
    {
        zuobiao(x+b,c);
        xieshuju(zi[a].hanzifu[b]);
    }
    c++;
    for(b=16;b<32;b++)
    {
        zuobiao(x+b-16,c);
        xieshuju(zi[a].hanzifu[b]);
    }
}

//void zifu4x8(u8 x,u8 y,const u8 *z)
//{
//  while(*z)
//	{	
//		xianshizifu4x8(x,y,*z);
//		z++;
//		x+=4;
//		if(x>63)
//		break;
//	}
//}

void zifu8x8(u8 x,u8 y,const u8 *z)
{
	while(*z)
	{	
		xianshizifu8x8(x,y,*z);
		z++;
		x+=8;
		if(x>63)
		break;
	}
}

void zifu8x16(u8 x,u8 y,const u8 *z)
{
	while(*z)
	{	
		xianshizifu8x16(x,y,*z);
		z++;
		x+=8;
		if(x>63)
		break;
	}
}


void hanzi(u8 x,u8 y,const u8 *z)
{
	while(*z)
	{	
		xianshihanzi(x,y,z);
		z+=2;
		x+=16;
		if(x>63)
		break;
	}
}




