#include "infrared_task.h"
#include "infrared.h"
#include "app_msg.h"
#include "log.h"
#include <string.h>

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

/* A read can end anywhere in a frame. At most 1543 bytes remain after
 * processing, so another read of at most 1544 bytes fits in this buffer. */
static uint8_t infrared_stream[sizeof(infrared_rx_buf) * 2];
static uint16_t infrared_stream_len;


static void infrared_process_rx(const uint8_t *data, uint16_t len)
{
	uint16_t offset = 0;
	uint16_t discarded = 0;
	memcpy(infrared_stream + infrared_stream_len, data, len);
	infrared_stream_len += len;
	while (infrared_stream_len - offset >= 4) {
		uint8_t *frame = infrared_stream + offset;
		/* Exactly 768 temperature points + ambient temperature (1538 bytes). */
		if (frame[0] != 0x5A || frame[1] != 0x5A || frame[2] != 0x02 || frame[3] != 0x06) {
			offset++;
			discarded++;
			continue;
		}
		if (infrared_stream_len - offset < sizeof(infrared_rx_buf)) break;
		if (check_infrared_frame(frame) == 0) {
			float max_temp = find_max_temp_point(frame, &x_direct, &y_direct);
			coordinate_data.x = x_direct;
			coordinate_data.y = y_direct;
			app_msg_t msg = { .type = APP_MSG_INFRARED_UPDATE };
			msg.data.coordinate = coordinate_data;
			k_status_t send_result = app_msg_send(&msg);
			(void)max_temp;
			(void)send_result;
			offset += sizeof(infrared_rx_buf);
		} else {
			/* Search inside the damaged candidate for the next frame header. */
			offset++;
			discarded++;
		}
	}
	if (offset) {
		infrared_stream_len -= offset;
		memmove(infrared_stream, infrared_stream + offset, infrared_stream_len);
	}
}

static void infrared_task_fun(void *arg)
{
	while (1) {
		infrared_rx_len = uart2_read_ring_buf(infrared_rx_buf, sizeof(infrared_rx_buf));
		if (infrared_rx_len > 0) infrared_process_rx(infrared_rx_buf, infrared_rx_len);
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