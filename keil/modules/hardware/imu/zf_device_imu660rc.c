#include "zf_device_imu_interface.h"
#include "zf_device_imu660rc.h"

#define IMU660RC_SPI_R                 (0x80)

#define IMU660RC_WHO_AM_I              (0x0F)
#define IMU660RC_CTRL1                 (0x10)
#define IMU660RC_CTRL2                 (0x11)
#define IMU660RC_CTRL3                 (0x12)
#define IMU660RC_CTRL6                 (0x15)
#define IMU660RC_CTRL8                 (0x17)
#define IMU660RC_OUTX_L_G              (0x22)
#define IMU660RC_OUTX_L_A              (0x28)

#define IMU660RC_ODR_120HZ             (0x06)
#define IMU660RC_GYRO_2000DPS          (0x04)
#define IMU660RC_ACC_8G                (0x02)
#define IMU660RC_CTRL3_BDU_IF_INC      (0x44)
#define IMU660RC_CTRL3_SW_RESET        (0x01)

imu660rc_data_struct imu660rc_data;

static void imu660rc_write_register(uint8 reg, uint8 data)
{
    imu_interface_default_obj.write_8bit_register(0, reg, data);
}

static uint8 imu660rc_read_register(uint8 reg)
{
    return imu_interface_default_obj.read_8bit_register(0, reg | IMU660RC_SPI_R);
}

static void imu660rc_read_registers(uint8 reg, uint8 *data, uint32 len)
{
    imu_interface_default_obj.read_8bit_registers(0, reg | IMU660RC_SPI_R, data, len);
}

static int16 imu660rc_make_int16(uint8 low, uint8 high)
{
    return (int16)((uint16)high << 8 | low);
}

uint8 imu660rc_read_id(void)
{
    return imu660rc_read_register(IMU660RC_WHO_AM_I);
}

imu660rc_state_enum imu660rc_init(void)
{
    uint8 ctrl3;
    uint8 retry;

    if(imu_interface_init())
    {
        return IMU660RC_STATE_INTERFACE_INIT_ERROR;
    }

    if(IMU660RC_WHO_AM_I_VALUE != imu660rc_read_id())
    {
        return IMU660RC_STATE_ID_CHECK_ERROR;
    }

    imu660rc_write_register(IMU660RC_CTRL1, 0x00);
    imu660rc_write_register(IMU660RC_CTRL2, 0x00);
    imu660rc_write_register(IMU660RC_CTRL3, IMU660RC_CTRL3_SW_RESET);

    for(retry = 0; retry < 10; retry ++)
    {
        imu_interface_default_obj.delay_ms(1);
        ctrl3 = imu660rc_read_register(IMU660RC_CTRL3);
        if(0 == (ctrl3 & IMU660RC_CTRL3_SW_RESET))
        {
            break;
        }
    }

    if(10 <= retry)
    {
        return IMU660RC_STATE_RESET_ERROR;
    }

    imu660rc_write_register(IMU660RC_CTRL3, IMU660RC_CTRL3_BDU_IF_INC);
    imu660rc_write_register(IMU660RC_CTRL8, IMU660RC_ACC_8G);
    imu660rc_write_register(IMU660RC_CTRL6, IMU660RC_GYRO_2000DPS);
    imu660rc_write_register(IMU660RC_CTRL1, IMU660RC_ODR_120HZ);
    imu660rc_write_register(IMU660RC_CTRL2, IMU660RC_ODR_120HZ);
    imu_interface_default_obj.delay_ms(20);

    return IMU660RC_STATE_NO_ERROR;
}

void imu660rc_get_acc(imu660rc_raw_data_struct *acc)
{
    uint8 data[6];

    if(NULL == acc)
    {
        return;
    }

    imu660rc_read_registers(IMU660RC_OUTX_L_A, data, 6);
    acc->x = imu660rc_make_int16(data[0], data[1]);
    acc->y = imu660rc_make_int16(data[2], data[3]);
    acc->z = imu660rc_make_int16(data[4], data[5]);
}

void imu660rc_get_gyro(imu660rc_raw_data_struct *gyro)
{
    uint8 data[6];

    if(NULL == gyro)
    {
        return;
    }

    imu660rc_read_registers(IMU660RC_OUTX_L_G, data, 6);
    gyro->x = imu660rc_make_int16(data[0], data[1]);
    gyro->y = imu660rc_make_int16(data[2], data[3]);
    gyro->z = imu660rc_make_int16(data[4], data[5]);
}

void imu660rc_get_data(imu660rc_data_struct *data)
{
    uint8 buffer[12];

    if(NULL == data)
    {
        return;
    }

    imu660rc_read_registers(IMU660RC_OUTX_L_G, buffer, 12);
    data->gyro.x = imu660rc_make_int16(buffer[0], buffer[1]);
    data->gyro.y = imu660rc_make_int16(buffer[2], buffer[3]);
    data->gyro.z = imu660rc_make_int16(buffer[4], buffer[5]);
    data->acc.x = imu660rc_make_int16(buffer[6], buffer[7]);
    data->acc.y = imu660rc_make_int16(buffer[8], buffer[9]);
    data->acc.z = imu660rc_make_int16(buffer[10], buffer[11]);
}

int32 imu660rc_acc_to_mg(int16 raw)
{
    return ((int32)raw * 244) / 1000;
}

int32 imu660rc_gyro_to_mdps(int16 raw)
{
    return (int32)raw * 70;
}
