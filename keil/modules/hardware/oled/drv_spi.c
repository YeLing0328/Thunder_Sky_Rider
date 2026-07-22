#include "ti_msp_dl_config.h"
#include "drv_spi.h"

/*
 * ��� I2C OLED �����(�滻ԭӲ�� SPI)��
 * SCL = PA16, SDA = PA17(SysConfig ������Ϊ�������, �ϵ��ø�)��
 * SSD1306 д��ַ 0x78; �����ֽ�: 0x00=���� 0x40=���ݡ�
 * ֻд����: ��9��ʱ��ֻ����ʱ�ӡ����� ACK��
 */

#define OLED_I2C_ADDR   0x78
#define OLED_CTRL_CMD   0x00
#define OLED_CTRL_DATA  0x40

static void i2c_delay(void)
{
    delay_cycles(40);
}

static void IIC_Start(void)
{
    OLED_SDA_Set();
    OLED_SCL_Set();
    i2c_delay();
    OLED_SDA_Clr();
    i2c_delay();
    OLED_SCL_Clr();
    i2c_delay();
}

static void IIC_Stop(void)
{
    OLED_SCL_Clr();
    OLED_SDA_Clr();
    i2c_delay();
    OLED_SCL_Set();
    i2c_delay();
    OLED_SDA_Set();
    i2c_delay();
}

static void IIC_WaitAck(void)
{
    OLED_SDA_Clr();
    i2c_delay();
    OLED_SCL_Set();
    i2c_delay();
    OLED_SCL_Clr();
    i2c_delay();
}

static void IIC_SendByte(unsigned char dat)
{
    unsigned char i;
    for (i = 0; i < 8; i++) {
        if (dat & 0x80) { OLED_SDA_Set(); }
        else            { OLED_SDA_Clr(); }
        i2c_delay();
        OLED_SCL_Set();
        i2c_delay();
        OLED_SCL_Clr();
        i2c_delay();
        dat <<= 1;
    }
}

static void OLED_I2C_Write(unsigned char control, unsigned char value)
{
    IIC_Start();
    IIC_SendByte(OLED_I2C_ADDR);
    IIC_WaitAck();
    IIC_SendByte(control);
    IIC_WaitAck();
    IIC_SendByte(value);
    IIC_WaitAck();
    IIC_Stop();
}

static void OLED_I2C_WriteBuffer(unsigned char control, const unsigned char *data, unsigned int len)
{
    unsigned int i;

    if ((data == 0) || (len == 0)) {
        return;
    }

    IIC_Start();
    IIC_SendByte(OLED_I2C_ADDR);
    IIC_WaitAck();
    IIC_SendByte(control);
    IIC_WaitAck();
    for (i = 0; i < len; i++) {
        IIC_SendByte(data[i]);
        IIC_WaitAck();
    }
    IIC_Stop();
}

/* ===== ����ӿ�(����ԭ SPI_LCD_* ����, �ڲ������ I2C) ===== */
void SPI_LCD_WrCmd(unsigned char cmd)
{
    OLED_I2C_Write(OLED_CTRL_CMD, cmd);
}

void SPI_LCD_WrDat(unsigned char dat)
{
    OLED_I2C_Write(OLED_CTRL_DATA, dat);
}

void SPI_LCD_WrDatN(const unsigned char *dat, unsigned int len)
{
    OLED_I2C_WriteBuffer(OLED_CTRL_DATA, dat, len);
}

/* ͬһ�� I2C ��ͣ������д len ����ͬ�ֽ�(����/�����) */
void SPI_LCD_WrDatRepeat(unsigned char dat, unsigned int len)
{
    unsigned int i;

    if (len == 0) {
        return;
    }

    IIC_Start();
    IIC_SendByte(OLED_I2C_ADDR);
    IIC_WaitAck();
    IIC_SendByte(OLED_CTRL_DATA);
    IIC_WaitAck();
    for (i = 0; i < len; i++) {
        IIC_SendByte(dat);
        IIC_WaitAck();
    }
    IIC_Stop();
}
