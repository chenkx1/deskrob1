#include "infrared_task.h"
#include "infrared.h"
#include "app_msg.h"
#include "log.h"

#define INFRARED_TASK_PRIORITY 4
#define INFRARED_TASK_STACK_SIZE 8192


k_task_handle_t infrared_task_handle;

// 红外成像数据接收缓冲区（通过串口2，一帧最多1544字节）
uint8_t infrared_rx_buf[1544];
volatile uint16_t infrared_rx_len = 0;

int x_direct = 0;
int y_direct = 0;

coordinate_t coordinate_data;

float x_head;
float y_head;

static void infrared_task_fun(void *arg)
{	
	while(1)
	{
		// 从串口2环形缓冲区读取红外成像模块数据
		infrared_rx_len = uart2_read_ring_buf(infrared_rx_buf, sizeof(infrared_rx_buf));
		if(infrared_rx_len>0)
		{
			if(check_infrared_frame(infrared_rx_buf) == 0)//检查数据准确性
			{
				find_max_temp_point(infrared_rx_buf,&x_direct,&y_direct);								
				coordinate_data.x = x_direct;
				coordinate_data.y = y_direct;
				app_msg_t msg = { .type = APP_MSG_INFRARED_UPDATE };
				msg.data.coordinate = coordinate_data;
				app_msg_send(&msg);
				
			}
		}
		csi_kernel_delay_ms(125);
	}
}


void Infrared_Task_Create(void)
{
	uart2_init();
	
	csi_kernel_task_new((k_task_entry_t)infrared_task_fun,
						"infrared_task_fun",
                        NULL, 
						INFRARED_TASK_PRIORITY, 
						0, 				//时间片长度，当前没有使用(直接0就可以)
						NULL, 			//可以指定一个存储空间作为栈空间，或者直接写栈大小()
						INFRARED_TASK_STACK_SIZE, 
						&infrared_task_handle);
}