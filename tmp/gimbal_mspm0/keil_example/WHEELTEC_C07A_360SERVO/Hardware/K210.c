#include "K210.h"

/////////// 定义向k210传输数据的数组 ///////////////////
struct Send_K210msg send_k210msg;
uint8_t send_len = sizeof( send_k210msg );

uint8_t Send_K210msgBCC(const struct Send_K210msg* msg) //针对性的BCC校验函数
{
    uint8_t bcc = 0;
    const uint8_t* data = (const uint8_t*)msg;
    for (size_t i = 0; i < sizeof(struct Send_K210msg) - 2; i++) {
        bcc ^= data[i];
    }
    return bcc;
}

void update_sendmsg_and_Send(uint8_t keyvalue)//更新数据并发送
{
	send_k210msg.Head = 0xAF;
	send_k210msg.End = 0xFA;
	send_k210msg.select_color = keyvalue;
	send_k210msg.BCCcheck = Send_K210msgBCC(&send_k210msg);
	
	uint8_t* sendptr = (uint8_t*)&send_k210msg;
	for(uint8_t i =0;i<send_len;i++)
	{
		//当串口0忙的时候等待，不忙的时候再发送传进来的字符
		while( DL_UART_isBusy(UART_1_INST) == true );
		//发送单个字符
		DL_UART_Main_transmitData(UART_1_INST, *sendptr);
		sendptr++;
	}
}

/////////// 定义向k210传输数据的数组 END ///////////////////



// 通用 BCC校验和的函数
unsigned char calculateBCC(const unsigned char *data, uint16_t length) {
    unsigned char bcc = 0;
	uint16_t i =0;
    for (i = 0; i < length; i++) {
        bcc ^= data[i];
    }
    return bcc;
}

struct K210_Recvmsg k210_recv; //定义接收数据的数据组

OBJECT_TRACK_t ObjectTrack;

uint8_t num_flag = 0,show_num = 0;

void K210_data_callback(uint8_t recv)
{
	static uint8_t recvlen = sizeof(k210_recv);//计算要接收的数据大小
	static uint8_t recv_data[sizeof(k210_recv)];//用于存放接收数据的数组
	static uint8_t recv_counts=0;//接收到的数据计数值
	
	recv_data[recv_counts] = recv;
	
    if( recv==K210_HEAD || recv_counts>0) //检查帧头是否正确
        recv_counts++;
    else
        recv_counts=0;
	
    if( recv_counts==recvlen )//接收到满足数据长度的数据
    {	
        recv_counts=0;//清空计数值,以便下次使用
        if( recv_data[recvlen-1]== K210_END ) //检查帧尾是否正确
        {		
            //检查BCC校验值是否正确
            if( recv_data[recvlen-2]==calculateBCC(recv_data,recvlen-2) )
            {
                //数据被正确接收后,开始自动解包
                uint8_t *recvptr = (uint8_t*)&k210_recv;
                for(uint8_t i=0;i<recvlen;i++)
                {
                    *recvptr = recv_data[i];
                    recvptr++;
                }
				
				/////数据解包完成,下面可以开始使用接受到的数据/////////
				
				if( k210_recv.Cam_W==0xEF &&  k210_recv.Cam_H == 0xFE) //数值识别demo
				{
					num_flag = 1;
					show_num = k210_recv.follow_x;//识别到的数字
				}
				else //常规跟随功能
				{
					ObjectTrack.cam_centerX = (float)k210_recv.Cam_W/2.0f;
					ObjectTrack.cam_centerY = (float)k210_recv.Cam_H/2.0f;
						
					ObjectTrack.centerX = (float)k210_recv.follow_x;
					ObjectTrack.centerY = (float)k210_recv.follow_y;
					
					ObjectTrack.count_Outline = 0;
					ObjectTrack.lost=0;
				}

				
            }
        }

    }
	
	
}


//串口的中断服务函数
void UART_1_INST_IRQHandler(void)
{
	uint8_t  UART1_Data = 0;
	//如果产生了串口中断
	switch( DL_UART_getPendingInterrupt(UART_1_INST) )
	{
		case DL_UART_IIDX_RX://如果是接收中断
			
			// 接收发送过来的数据保存
			UART1_Data = DL_UART_Main_receiveData(UART_1_INST);
			K210_data_callback(UART1_Data);
			break;
		
		default://其他的串口中断
			break;
	}
}








