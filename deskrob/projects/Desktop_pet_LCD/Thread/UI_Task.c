#include "UI_Task.h"
#include "log.h"

#define UI_TASK_PRIORITY 5
#define UI_TASK_STACK_SIZE 4096

extern void user_loop(void);
k_task_handle_t ui_task_handle;


static void ui_task_fun(void *arg)
{	
	while(1)
	{
		user_loop();
		csi_kernel_delay_ms(1);
	}
}


void UI_Task_Create(void)
{
	
	csi_kernel_task_new((k_task_entry_t)ui_task_fun,
						"ui_task_fun",
                        NULL, 
						UI_TASK_PRIORITY, 
						0, 				//时间片长度，当前没有使用(直接0就可以)
						NULL, 			//可以指定一个存储空间作为栈空间，或者直接写栈大小()
						UI_TASK_STACK_SIZE, 
						&ui_task_handle);
}