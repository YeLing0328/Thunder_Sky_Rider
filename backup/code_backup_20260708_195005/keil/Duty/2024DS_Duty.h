#ifndef  _2024DS_DUTY__H
#define  _2024DS_DUTY__H

/*****    参数宏定义     *******/
#define MODE3_GYRO_DISPLAY_SCALE 1.0f   /* OLED/physical yaw ratio. Gyro is ~1:1 now, so 1.0 (target=physical 45). If turn overshoots, raise; if undershoots, lower. */


/*****    函数声明    *******/

void Params_Init(void);
void DS2024_duty1(void);
void DS2024_duty2(void);
void DS2024_duty3(void);
void DS2024_duty4(void);
void auto_track(float *a,float *b);
float pos_auto_track(float L);
extern float L,target_theta;
extern float yaw_track_kp ,yaw_track_ki, yaw_track_kd;
extern float pos_out_limH ;
extern float pos_out_limL ;
extern float pos_boudary;
extern float yaw_theta ;
extern char num_of_turn;
extern char mode4_lap_count;

extern float mode3_ac_yaw;
extern float mode4_ac_yaw;
void auto_track_hold(float *a,float *b,float hold_yaw);

#endif
