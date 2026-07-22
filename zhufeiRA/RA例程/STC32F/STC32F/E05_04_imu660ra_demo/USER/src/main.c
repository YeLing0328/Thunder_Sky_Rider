/*********************************************************************************************************************
 * COPYRIGHT NOTICE
 * Copyright (c) 2020,逐飞科技
 * All rights reserved.
 * 技术讨论QQ群：一群：179029047(已满)  二群：244861897(已满)  三群：824575535
 *
 * 以下所有内容版权均属逐飞科技所有，未经允许不得用于商业用途，
 * 欢迎各位使用并传播本程序，修改内容时必须保留逐飞科技的版权声明。
 *
 * @file       		main
 * @company		成都逐飞科技有限公司
 * @author     		逐飞科技(QQ790875685)
 * @version    		查看doc内version文件 版本说明
 * @Software 		MDK FOR C251 V5.60
 * @Target core		STC32F12K
 * @Taobao   		https://seekfree.taobao.com/
 * @date       		2023-11-18
 * 					接线定义：
 *                   ------------------------------------
 *                   模块管脚            单片机管脚
 *                   // 硬件 SPI 引脚
 *                   SCL/SPC           查看 SEEKFREE_IMU660RA.h 中 IMU660RA_SPC_PIN 宏定义
 *                   SDA/DSI           查看 SEEKFREE_IMU660RA.h 中 IMU660RA_SDI_PIN 宏定义
 *                   SA0/SDO           查看 SEEKFREE_IMU660RA.h 中 IMU660RA_SDO_PIN 宏定义
 *                   CS                查看 SEEKFREE_IMU660RA.h 中 IMU660RA_CS_PIN 宏定义
 *                   VCC               3.3V电源
 *                   GND               电源地
 *                   其余引脚悬空
 *
 *                   // 软件 IIC 引脚
 *                   SCL/SPC           查看 SEEKFREE_IMU660RA.h 中 IMU660RA_SCL_PIN 宏定义
 *                   SDA/DSI           查看 SEEKFREE_IMU660RA.h 中 IMU660RA_SDA_PIN 宏定义
 *                   VCC               3.3V电源
 *                   GND               电源地
 *                   其余引脚悬空
 *                   ------------------------------------
 ********************************************************************************************************************/
#include "headfile.h"



/*
 * 关于内核频率的设定，可以查看board.h文件
 * 在board_init中,已经将P54引脚设置为复位
 * 如果需要使用P54引脚,可以在board.c文件中的board_init()函数中删除SET_P54_RESRT即可
 */

#define HALL_PIN P44

void main()
{
	clock_init(SYSTEM_CLOCK_56M);	// 初始化系统频率,勿删除此句代码。
	board_init();			 		// 初始化寄存器,勿删除此句代码。
	
	// 此处编写用户代码(例如：外设初始化代码等)
	
//	lcd_init();							//1.8寸TFT初始化
//	ips114_init();						//初始化1.14寸IPS屏幕
//	oled_init_spi();					//OLED初始化
			
	while(imu660ra_init())				//六轴陀螺仪初始化
	{
		delay_ms(500);
		printf("imu660ra init try again.\r\n");
	}
	
	
	// 定时器周期中断，需要在最后初始化。
	// 打开定时器周期中断，5ms执行一次
	pit_timer_ms(TIM_4, 5);
	
	
    while(1)
	{

		
		//在TFT上显示，需要初始化1.8寸TFT屏幕，才能使用。
//		lcd_showstr(0, 0, "acc.x=");
//		lcd_showstr(0, 1, "acc.y=");
//		lcd_showstr(0, 2, "acc.z=");
//		lcd_showstr(0, 3, "gyro.x=");
//		lcd_showstr(0, 4, "gyro.y=");
//		lcd_showstr(0, 5, "gyro.z=");
//		lcd_showint16(6*10, 0, imu660ra_acc_x);
//		lcd_showint16(6*10, 1, imu660ra_acc_y);
//		lcd_showint16(6*10, 2, imu660ra_acc_z);
//		lcd_showint16(6*10, 3, imu660ra_gyro_x);
//		lcd_showint16(6*10, 4, imu660ra_gyro_y);
//		lcd_showint16(6*10, 5, imu660ra_gyro_z);

		printf("acc.z=%d\r\n",  imu660ra_acc_z);
		//在1.14IPS屏幕上显示，需要初始化1.14寸ips屏幕，才能使用。
//		ips114_showstr(0, 0, "acc.x=");
//		ips114_showstr(0, 1, "acc.y=");
//		ips114_showstr(0, 2, "acc.z=");
//		ips114_showstr(0, 3, "gyro.x=");
//		ips114_showstr(0, 4, "gyro.y=");
//		ips114_showstr(0, 5, "gyro.z=");
//		ips114_showint16(6*10, 0, imu660ra_acc_x);
//		ips114_showint16(6*10, 1, imu660ra_acc_y);
//		ips114_showint16(6*10, 2, imu660ra_acc_z);
//		ips114_showint16(6*10, 3, imu660ra_gyro_x);
//		ips114_showint16(6*10, 4, imu660ra_gyro_y);
//		ips114_showint16(6*10, 5, imu660ra_gyro_z);
		
		//在OLED屏幕上显示，需要初始化OLED屏幕，才能使用。
//		oled_p6x8str_spi(0, 0, "acc.x=");
//		oled_p6x8str_spi(0, 1, "acc.y=");
//		oled_p6x8str_spi(0, 2, "acc.z=");
//		oled_p6x8str_spi(0, 3, "gyro.x=");
//		oled_p6x8str_spi(0, 4, "gyro.y=");
//		oled_p6x8str_spi(0, 5, "gyro.z=");
//		oled_int16_spi(6*10, 0, imu660ra_acc_x);
//		oled_int16_spi(6*10, 1, imu660ra_acc_y);
//		oled_int16_spi(6*10, 2, imu660ra_acc_z);
//		oled_int16_spi(6*10, 3, imu660ra_gyro_x);
//		oled_int16_spi(6*10, 4, imu660ra_gyro_y);
//		oled_int16_spi(6*10, 5, imu660ra_gyro_z);
		
		delay_ms(100);
	}
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     PIT 的中断处理函数 这个函数将在 PIT 对应的定时器中断调用 详见 isr.c
// 参数说明     void
// 返回参数     void
// 使用示例     pit_hanlder();
//-------------------------------------------------------------------------------------------------------------------
void pit_callback(void)
{
	imu660ra_get_acc(); 		//获取加速度数据
	imu660ra_get_gyro();    	//获取陀螺仪数据
}
