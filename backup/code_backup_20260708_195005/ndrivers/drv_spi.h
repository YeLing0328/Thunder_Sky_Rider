#ifndef drv_spi_h
#define drv_spi_h

/*
 * OLED ����㣺��ԭӲ�� SPI ��Ϊ��� I2C(PA16=SCL, PA17=SDA)��
 * Ϊ���Ķ� drv_oled.c / ssd1306.c�������� SPI_LCD_* �ӿ�����
 * �ڲ�ʵ�����滻Ϊ��� I2C ʱ�������� SysConfig �� OLED_I2C_* ���塣
 */

#define OLED_SCL_Set()  DL_GPIO_setPins(OLED_I2C_PORT,   OLED_I2C_SCL_PIN)
#define OLED_SCL_Clr()  DL_GPIO_clearPins(OLED_I2C_PORT, OLED_I2C_SCL_PIN)

#define OLED_SDA_Set()  DL_GPIO_setPins(OLED_I2C_PORT,   OLED_I2C_SDA_PIN)
#define OLED_SDA_Clr()  DL_GPIO_clearPins(OLED_I2C_PORT, OLED_I2C_SDA_PIN)

void SPI_LCD_WrCmd(unsigned char cmd);
void SPI_LCD_WrDat(unsigned char dat);
void SPI_LCD_WrDatN(const unsigned char *dat, unsigned int len);
void SPI_LCD_WrDatRepeat(unsigned char dat, unsigned int len);

#endif
