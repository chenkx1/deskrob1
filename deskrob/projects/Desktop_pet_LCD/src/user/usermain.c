/*
 * usermain.c
 *
 *  Created on: Jun 12, 2020
 *      Author: ÖÓ
 */
#include "context/guicontext.h"
#include "event/event.h"
#include "timer/timer.h"
#include "board_config.h"
#include "board_init.h"
#include "devmodule.h"
#include "other_app.h"
#include "graphics/video.h"
#include "app_msg.h"
#include "log.h"


const S_DEV* uartdev;
const S_DEV* other_app_dev;
const S_DEV* other_func_dev;

static uint32_t tick10ms = 0;
static uint32_t tick20ms = 0;
static uint32_t tick50ms = 0;
static uint32_t tick100ms = 0;
static uint32_t tick500ms = 0;
static uint32_t tick1s = 0;

extern const flythings_flash	m_flash;

#define UI_MEM_SIZE		(8*1024)
uint32_t _s_mem_buf[UI_MEM_SIZE/4];
extern uint32_t _s_mem_buf_size = UI_MEM_SIZE;


void printf_null(const char *argv,...){}
const flythings_callback_t cbs={
	.init_event = event_init,
	.init_timer = timer_init,
	.init_video = video_init,
	.deinit_event = event_deinit,
	.deinit_timer = timer_deinit,
	.deinit_video = video_deinit,
	.cb_on_pageopen = on_page_open,
	.cb_on_animation_play_end = on_animation_play_end,
	.cb_on_button_touch_event = on_button_touch_event,
	.cb_on_progress_changed = on_progress_changed,
	.cb_on_timer = on_timer,
	.poll_timer = timer_check,
	.poll_event = event_poll,
	.flip_video = video_flip,
	.fly_debug = (void (*)(const char *, ...))printf//printf_null//printf_null//printf
};


uint32_t readDeviceId(void);


void user_init(void){
	LOG_INFO("user init .....");
	
	uartdev = loadDev(&dev_uartupgrade);
	other_app_dev = loadDev(&otherapp);
	other_func_dev = loadDev(&otherfunc);
	tick10ms = HAL_GetTick();
	tick20ms = HAL_GetTick();
	tick50ms = HAL_GetTick();
	tick100ms = HAL_GetTick();
	tick500ms = HAL_GetTick();
	tick1s = HAL_GetTick();
	
	
	uint8_t data[20] = {0};
	LOG_INFO("start flash init ....");
	m_flash.flash_init();
	
	LOG_DEBUG("device id:%x", readDeviceId());

	video_info_t vi = { 240, 240, 16, 0 };
	/* GUI 库 resource_init 会直读 Flash 映射地址(0x18020000)，
	 * 紧贴 init 前再做一次 DCache 失效+真实读取预热，将窗口压缩到零 */
	extern void fly_flash_warmup(void);
	fly_flash_warmup();
	LOG_INFO("flash warmup done");

	/* 诊断：对比闭源库首读区域的两种读取路径，
	 * 用于区分"数据真坏"与"DCache/映射读不一致" */
	{
		uint8_t magic[4];
		m_flash.flash_readdata(0, magic, 4);  /* 应用层 readData 路径 */
		LOG_INFO("magic via readData: %02x%02x%02x%02x (expect 5a4b..)",
			magic[0], magic[1], magic[2], magic[3]);

		volatile uint8_t *p = (volatile uint8_t *)0x18020000;  /* 直读映射地址，与闭源库同路径 */
		LOG_INFO("magic via mmap: %02x%02x%02x%02x",
			p[0], p[1], p[2], p[3]);

		/* 直读可能把当时状态缓存进 DCache，进 GUI 前再做一次全局失效兜底 */
		csi_dcache_clean_invalid();
	}
	if(gui_context_init(&vi,&cbs,&m_flash)){
		LOG_INFO("req open page");
		gui_context_open_page(0);
    	gui_context_run();
	}
	else{
		video_init();
	}
	
	LOG_INFO("sys tick %d", HAL_GetTick());
	
}


void user_loop(bool render){
	static uint32_t systick = 0;
	systick = HAL_GetTick();
	if (render) gui_context_run();
	/* 控件遍历完成后非阻塞排空消息队列，
	 * 此时调用 gui_context_open_page 等 UI API 才安全 */
	app_msg_pump();
	if((systick-tick10ms) > 10){
	  	tick10ms = systick;
 	  	uartdev->procMsg(DEVMSG_TIMER10ms,0,0);
		other_app_dev->procMsg(DEVMSG_TIMER10ms,0,0);
 	  	other_func_dev->procMsg(DEVMSG_TIMER10ms,0,0);
	}
	if((systick-tick50ms) > 50){
	   	tick50ms = systick;
	  	uartdev->procMsg(DEVMSG_TIMER50ms,0,0);
	}
	if((systick - tick100ms) >= 100){
		tick100ms = systick;
		uartdev->procMsg(DEVMSG_TIMER100ms,0,0);
		other_app_dev->procMsg(DEVMSG_TIMER100ms,0,0);
	}
	if((systick - tick500ms) >= 500){
		tick500ms = systick;
	}
	if((systick - tick1s) >= 1000){
		tick1s = systick;
 	  	uartdev->procMsg(DEVMSG_TIMER1s,0,0);
 	  	other_func_dev->procMsg(DEVMSG_TIMER1s,0,0);
	}
}
