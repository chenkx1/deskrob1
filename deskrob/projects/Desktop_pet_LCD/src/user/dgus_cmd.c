
#include "string.h"
#include "common.h"
#include "devmodule.h"
#include "ring.h"
#include "other_app.h"

#define DEBUG_EN    1
#if DEBUG_EN
#define printf_r(...) my_print_r(__VA_ARGS__)
#else
#define printf(...)
#endif

extern RingQueue ring;
#define ONEFRAME	260


uint8_t dgus_cmdpro(uint8_t* data, uint8_t len)
{
	static uint8_t count = 0;
	if(data[0] != 0xFF) {
		printf("[1]data h0 error:%x\n",data[0]);
        // 遍历队列，找到下一个0xFF的位置
        int skip_len = 1;
        for(; skip_len < len; skip_len++){
            if(data[skip_len] == 0xFF){
                break;
            }
        }
        return skip_len; // 一次性出队所有错误字节
	}
	if(data[1] != 0xAA) {
		printf("[1]data h1 error:%x\n",data[1]);
		return 2;
	}
	if(len < 4){
		printf("[1]cmd len not enough\n");
		for(int i = 0; i < len;i++) {
			printf("%02x ",data[i]);
		}
		count++;	
		if(count > 20){
			count=0;
			return 1;
		}
		return 0;
	}
	count=0;
	
	
	printf("[1]cmd ");
	for(int i = 0; i < 4;i++) {
		printf("%02x ",data[i]);
	}
	printf("\n");
	switch(data[2])
	{
		case 0x01:
			break;
		default:
			break;
	}
	return 4;
}




void procUartDGUS(void){
	uint8_t readbuff[ONEFRAME] = {0};
    while(1){
		int bytes = QueueCount(&ring);
		if(bytes < 4){
			return;
		}
		if(bytes > ONEFRAME) {
			printf("**bytes:%d\n",bytes);
			bytes = ONEFRAME;
		}
		
		PeekQueue(&ring,readbuff,bytes,0);
		int ret = dgus_cmdpro(readbuff,bytes);

		if(ret > 0) {
//			NVIC_DisableIRQ(UART1_IRQn);
			ModifyQueueFront(&ring,ret);
//			NVIC_EnableIRQ(UART1_IRQn);
		} else {
			return;
		}
    }
}