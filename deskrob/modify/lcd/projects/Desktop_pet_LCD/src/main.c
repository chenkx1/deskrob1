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
    csi_tick_init();
    app_msg_init();
    LOG_INFO("[CLASS_LCD_V1] boot");

    /* 本副本只启动本次实验需要的模块。 */
    user_init();
    UI_Task_Create();
    csi_kernel_start();
    return 0;
}
