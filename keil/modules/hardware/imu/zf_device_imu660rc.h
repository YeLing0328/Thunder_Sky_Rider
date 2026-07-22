#ifndef _zf_device_imu660rc_h_
#define _zf_device_imu660rc_h_

#include "zf_common_typedef.h"

typedef enum
{
    IMU660RC_STATE_NO_ERROR = 0,
    IMU660RC_STATE_INTERFACE_INIT_ERROR,
    IMU660RC_STATE_ID_CHECK_ERROR,
    IMU660RC_STATE_RESET_ERROR,
}imu660rc_state_enum;

typedef struct
{
    int16 x;
    int16 y;
    int16 z;
}imu660rc_raw_data_struct;

typedef struct
{
    imu660rc_raw_data_struct acc;
    imu660rc_raw_data_struct gyro;
}imu660rc_data_struct;

#define IMU660RC_WHO_AM_I_VALUE        (0x70)

uint8 imu660rc_read_id(void);
imu660rc_state_enum imu660rc_init(void);
void imu660rc_get_acc(imu660rc_raw_data_struct *acc);
void imu660rc_get_gyro(imu660rc_raw_data_struct *gyro);
void imu660rc_get_data(imu660rc_data_struct *data);

int32 imu660rc_acc_to_mg(int16 raw);
int32 imu660rc_gyro_to_mdps(int16 raw);

extern imu660rc_data_struct imu660rc_data;

#endif
