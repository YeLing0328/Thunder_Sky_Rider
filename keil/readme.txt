*************************初学测试**************
（1）RGB灯
#define RGB_GPIO			GPIOB
#define RGB_Red_Pin		DL_GPIO_PIN_26
#define RGB_Blue_Pin	DL_GPIO_PIN_22
#define RGB_Green_Pin	DL_GPIO_PIN_27
#define RGB_ALL_Pin   RGB_Blue_Pin|RGB_Red_Pin|RGB_Green_Pin

（2）五向按键
上   下   左   右   中
PB13 PB19 PB23 PB18 PB24

（3）OLED
cs DC    RES  D1  D0  VCC  GND
-  B17   B16  B15 A17
用的例程 实现成功 可以显示内容

（4）蜂鸣器
可以鸣叫和静音

（5）定时器中断
用G0定时器实现每1s翻转led电平

（6）PWM
有七个计时器，支持多达 22 个 PWM 通道
使用TIMA0，四个通道，输出四路PWM成功

（7）编码器
配套使用几个外部中断获取编码器的值
操作成功

（8）外部中断 
作编码器使用

（9）串口
串口1 PA8 PA9测试成功 收发字符串

（10）移植时间片轮询系统
移植成功

（11）移植菜单
移植成功

*************************比赛资源分配**************************************
定时器：定时中断、任务调度、电机PWM、舵机PWM
Systick —— 任务调度
TIMG0 —— 定时中断
TIMG6 —— 定时中断
TIMG7 —— 定时中断
TIMA0 —— 产生四路PWM

串口：摄像头 zigbee jy62 超声波
三个串口测试成功
串口0 PA8 PA9 ——摄像头
串口1 PA10 PA11 
串口2 PB2 PB3 ——jy62 移植成功 需要主板先上电再给jy62上电才能读取数据

主频已经提高至80Mhz，若不提高至80Mhz，默认为40Mhz，则串口进行pid调试或者串口读取都会出现问题

六路灰度传感器
PB4 PB5 PB6 PB7 PB8 PB9
灰度循迹添加成功

12路灰度传感器
PB4 PB5 PB6 PB7 PB8 PB9 

3.5寸显示屏
LED CS  RS  RST SCLK MISO MOSI
A12 A28 B21 A31 B25  A13  A14


at24c02 eeprom
他的延时是用的滴答定时器延时，我们的滴答定时器做了任务调度，所以用的粗略延时，若读写异常，则换成定时器7做延时
主要是在程序运行过程中，存入数据会不会影响程序正常执行。


