#include <stdio.h>
#include <stdint.h>
#include <drv/uart.h>
#include <drv/wdt.h>
#include <drv/tick.h>
#include "board_config.h"
#include "board_init.h"
#include "other_app.h"
#include <drv/timer.h>
#include "log.h"

#include "UI_Task.h"
#include "AI_Task.h"
#include "weak_up_task.h"
#include "Gimbal.h"
#include "gimbal_task.h"
#include "Motor_Task.h"
#include "Motor_Control.h"
#include "app_msg.h"
#include "u_motor.h"
#include "infrared_task.h"

int frame_count = 0;

/* FreeRTOS 堆分配失败钩子：默认静默 for(;;)，改为打印后死循环，便于定位 */
void vApplicationMallocFailedHook(void)
{
	printf("[DIAG] MALLOC FAILED !!!\r\n");
	for (;;) {}
}

/* FreeRTOS 栈溢出钩子：默认静默 for(;;)，改为打印任务名后死循环 */
void vApplicationStackOverflowHook(void *pxTask, char *pcTaskName)
{
	printf("[DIAG] STACK OVERFLOW task=%s !!!\r\n", pcTaskName);
	for (;;) {}
}

extern void user_init(void);

void HAL_Delay(uint32_t ms)
{
	while(ms--)
	{
		udelay(1000);
		#if WDT_EN
		wdt_feed();
		#endif
	}
}
uint32_t HAL_GetTick(void)
{
	return csi_tick_get();
}


int main(void)
{
	soc_set_sys_freq(CPU_204MHZ);
	board_init(); 
    csi_kernel_init();
	
	LOG_INFO("sys freq %d", soc_get_cur_cpu_freq());
	csi_tick_init();	//定时器0

	app_msg_init();	//应用消息队列，须在建任务前创建

	user_init();

	gimbal_init();
	// 1. 初始化（在 gimbal_init 之后）
	motor_init();
	mc_init();	// 电机运动控制初始化
		
	LOG_INFO("Desktop Pet Project");
	UI_Task_Create();
	
	AI_Task_Create();
	
	WEAK_UP_Task_Create();
	Gimbal_Task_Create();
	
	Infrared_Task_Create();
	Motor_Task_Create();
	
    csi_kernel_start();
    return 0;
}


