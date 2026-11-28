
#include "string.h"
#include "common.h"
#include "devmodule.h"
#include "ring.h"
#include "other_app.h"
#include "SerialFlash.h"
#include <drv/uart.h>
#include <drv/pin.h>
#include <board_config.h>
#include <drv/wdt.h>

#define UPGRADE_UART_SELECT	0

#define BUFFSIZE 	530
#define ONEFRAME	512
static u8 rxbuff[BUFFSIZE] ;
RingQueue ring;
static u8 headtab[18] = {0};

#if UPGRADE_UART_SELECT == 0	//串口0 升级ui
extern void uart0_send_data(uint8_t *data , uint32_t size);
extern RingQueue mainring;
#define ui_ring mainring
#define I_UART_Transmit(a,b,c,d)	uart0_send_data(b,c)
#elif UPGRADE_UART_SELECT == 1		//串口1 升级ui
#define ui_ring ring
#define I_UART_Transmit(a,b,c,d)	uart1_send_data(b,c)
#endif

/* UART1 已由 User_Driver/HAL/u_uart.c 接管(PA19_RX/PA20_TX，供自定义外设使用)，
 * 原串口1升级通道的 UART1 初始化/回调/发送已移除，避免重复初始化与符号冲突。
 * UPGRADE_UART_SELECT=0 时升级走串口0(mainring)，本文件不再需要 UART1 */


void sys_reset(void)
{
    csi_wdt_t wdt_handle;
	uint32_t irq_flag = 0U;
	
	irq_flag = csi_irq_save();
	
	csi_wdt_init(&wdt_handle,0U);
	csi_wdt_set_timeout(&wdt_handle , 0);
	csi_wdt_start(&wdt_handle);
	
	while(1);
	
	csi_irq_restore(irq_flag);
}


//CRC16_CCITT校验
unsigned int Rx_CRC_CCITT(unsigned char *puchMsg, unsigned int usDataLen)
{
	unsigned char i = 0;
	unsigned short wCRCin = 0x0000;
	unsigned short wCPoly = 0x1021;
	unsigned char wChar = 0;
	while (usDataLen--)
	{
		wChar = *(puchMsg++);
		wCRCin ^= (wChar << 8);
		for(i = 0; i < 8; i++)
		{
			if (wCRCin & 0x8000)
				wCRCin = (wCRCin << 1) ^ wCPoly;
			else
				wCRCin = wCRCin << 1;
		}
	}return (wCRCin);
}

//判断文件是否超出Flash大小
uint8_t _is_OverFlashSize(uint32_t filesize) {
	//判断文件是否超出Flash大小
//	if(filesize > UFLASH_BIN_LEN) {
//		printf("file size over\n");
//		return 1;
//	}
	return 0;
}

static void processUpgrade(){
	u16 RxCRC16 = 0;
	u16 MyCRC16 = 0;
	u8 ErrorCount = 0;
	u16 datalen = 0;
	uint8_t readbuff[530];
	u8 flash_succ[3] = {0xa2, 0x00, 0x00};
	u8 flash_rese[3] = {0xe0, 0x00, 0x00};
	u8 flash_erro[3] = {0xe1, 0x00, 0x00};
	DeQueue(&ui_ring,readbuff,14);
	
	RxCRC16 = (readbuff[12]<<8)|readbuff[13];
	memcpy(&headtab[4],readbuff,12);
	//CRC校验
	MyCRC16 = Rx_CRC_CCITT(headtab,16);
	if(RxCRC16 != MyCRC16) {	//CRC校验失败
		I_UART_Transmit(DEBUG_UART, flash_erro, 3, 1);
		//printf("my crc:%x \n",MyCRC16);
		return;
	}
	uint32_t filesize = readbuff[8]<<24|readbuff[9]<<16|readbuff[10]<<8|readbuff[11];
	uint32_t startaddr = 0;
	uint32_t erasecnt = 0;
	uint32_t download_addr = 0; 
	uint16_t updatetimeout = 0;
	printf("start update file :%d!!!\n",filesize);

	//判断文件是否超出Flash大小
	if(_is_OverFlashSize(filesize) != 0){
        I_UART_Transmit(DEBUG_UART, flash_erro, 3, 1);
        return;
    }
	fy_flash_erase_block(0,filesize);

	startaddr = 0;
	filesize +=startaddr;
	erasecnt +=startaddr;

	int bytes = QueueCount(&ui_ring);
	DeQueue(&ui_ring,readbuff,bytes);
	memset(readbuff,0,530);
	I_UART_Transmit(DEBUG_UART, flash_succ, 3, 1);	//FLASH擦除成功开始传输文件
	
	while(1){
		int bytes = QueueCount(&ui_ring);
		updatetimeout++;
		if(updatetimeout > 3000){
			printf("update timeout:%d\n",bytes);
			break;
		}
		if(bytes > 0){
			if(((startaddr + bytes) < filesize+8)&& (bytes < 520)){
				HAL_Delay(1);
				continue;
			}
			updatetimeout = 0;
//			printf("[%d]",bytes);
			if(bytes > 520){
				DeQueue(&ui_ring,readbuff,520);
				datalen = (readbuff[4]<<8)|readbuff[5];
				RxCRC16 = (readbuff[datalen+6]<<8)|readbuff[datalen+7];
				MyCRC16 = Rx_CRC_CCITT(&readbuff[2],datalen+4);
				if(RxCRC16 != MyCRC16) {	//CRC校验失败
					ErrorCount++;
					if(ErrorCount > 3) {
						flash_erro[1] = readbuff[2];
						flash_erro[2] = readbuff[3];
						I_UART_Transmit(DEBUG_UART, flash_erro, 3, 1);	//传输错误
						break;
					} else {
						flash_rese[1] = readbuff[2];
						flash_rese[2] = readbuff[3];
						I_UART_Transmit(DEBUG_UART, flash_rese, 3, 1);	//传输重传
					}
				} else {
					ErrorCount = 0;
					fy_flash_page_write(startaddr, &readbuff[6], 256);
					fy_flash_page_write(startaddr+256, &readbuff[6+256], 256);
					startaddr+=512;
					flash_succ[1] = readbuff[2];
					flash_succ[2] = readbuff[3];
					I_UART_Transmit(DEBUG_UART, flash_succ, 3, 1);	//传输成功
				}
				//printf("-%d\n",startaddr);
			}else{
				DeQueue(&ui_ring,readbuff,bytes);
				datalen = (readbuff[4]<<8)|readbuff[5];
				RxCRC16 = (readbuff[datalen+6]<<8)|readbuff[datalen+7];
				MyCRC16 = Rx_CRC_CCITT(&readbuff[2],datalen+4);

				if(RxCRC16 != MyCRC16) {	//CRC校验失败
					ErrorCount++;
					if(ErrorCount > 3) {
						flash_erro[1] = readbuff[2];
						flash_erro[2] = readbuff[3];
						I_UART_Transmit(DEBUG_UART, flash_erro, 3, 1);	//传输错误
						break;
					} else {
						flash_rese[1] = readbuff[2];
						flash_rese[2] = readbuff[3];
						I_UART_Transmit(DEBUG_UART, flash_rese, 3, 1);	//传输重传
					}
				} else {
					ErrorCount = 0;
					if(datalen > 256) {
						fy_flash_page_write(startaddr, &readbuff[6], 256);
						fy_flash_page_write(startaddr+256, &readbuff[6+256], datalen-256);
					}else {
						fy_flash_page_write(startaddr, &readbuff[6], datalen);
					}
					startaddr+=datalen;
					flash_succ[1] = readbuff[2];
					flash_succ[2] = readbuff[3];
					I_UART_Transmit(DEBUG_UART, flash_succ, 3, 1);	//传输成功
				}
			}
			if(startaddr >= filesize){
				flash_succ[1] = 0xff;
				flash_succ[2] = 0xff;
				I_UART_Transmit(DEBUG_UART, flash_succ, 3, 1);	//´«Êä³É¹¦
				printf("update sucess!!!\n");
				sys_reset();
				break;
			}
		}else{
			HAL_Delay(1);
		}
	}
}

static void procUartUpdateReq(void){
    u8 checksum = 0;
	u8 readbuff[8];
    while(1){
		int bytes = QueueCount(&ui_ring);
		//printf("%d\n",bytes);
		if(bytes < 1){
			return ;
		}
		checksum = 0;
		DeQueue(&ui_ring,readbuff,1);
		if(readbuff[0] != 0xaa){
			printf("not head0:%x \n",readbuff[0]);
			continue;
		}
		checksum += 0xaa;
		DeQueue(&ui_ring,readbuff,1);
		if(readbuff[0] != 0x55){
			printf("not head1:%x \n",readbuff[0]);
			continue;
		}
		DeQueue(&ui_ring,readbuff,4);
		memcpy(headtab,readbuff,4);
		int cmd = (readbuff[0] << 8) | readbuff[1];
		int len = (readbuff[2] << 8) | readbuff[3];
	//	printf("#");
		//I_UART_Transmit(DEBUG_UART, readbuff, 4, 1);	//传输成功
		processUpgrade();
    }
}



static void initdev(){
    /* UART1 初始化已移至 u_uart.c(uart1_init)，由使用方按需调用 */
	InitQueue(&ring,rxbuff,BUFFSIZE);
}

static void procMsg(int msgtype,int p1,int p2){
    switch(msgtype){
        case DEVMSG_TIMER10ms:
			#if UPGRADE_UART_SELECT == 0
			procUartDGUS();
			procUartUpdateReq();
			#else
			procUartUpdateReq();
			#endif
			break;
		case DEVMSG_TIMER100ms:
			break;
		case DEVMSG_TIMER1s:
//			csi_uart_send_async(&g_uart1, tx_test_msg, sizeof(tx_test_msg));
			break;
    }
}

const S_DEV dev_uartupgrade={
    initdev,
    NULL,
    NULL,
    NULL,
    procMsg
};
