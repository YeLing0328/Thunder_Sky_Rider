#ifndef __K210_H
#define __K210_H
#include "board.h"


//K210传输数据组

#define K210_HEAD 0xCC
#define K210_END  0xDD

#pragma pack(1) 
struct K210_Recvmsg{
	uint8_t Head;          //帧头
	uint16_t Cam_W; 
	uint16_t Cam_H; 
	uint16_t follow_x; 
	uint16_t follow_y; 
	uint8_t BCCcheck;     //BCC校验
	uint8_t End;          //帧尾
};
#pragma pack() //数据包定义结束,恢复默认


#pragma pack(1) 
struct Send_K210msg{
	uint8_t Head;          //帧头
	uint8_t select_color; 
	uint8_t BCCcheck;     //BCC校验
	uint8_t End;          //帧尾
};
#pragma pack() //数据包定义结束,恢复默认

void K210_data_callback(uint8_t recv);
extern struct K210_Recvmsg k210_recv; //定义接收数据的数据组
void update_sendmsg_and_Send(uint8_t keyvalue);


//定义跟踪结构体
typedef struct {
	float cam_centerX;
	float cam_centerY;
	float centerX;
	float centerY;
	uint8_t lost;
	uint8_t count_Outline;
}OBJECT_TRACK_t;

extern OBJECT_TRACK_t ObjectTrack;

extern uint8_t num_flag ,show_num ;

#endif /* __STP23L_H */