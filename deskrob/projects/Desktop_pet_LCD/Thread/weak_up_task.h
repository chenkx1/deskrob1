#ifndef _WEAK_UP_TASK_H_
#define _WEAK_UP_TASK_H_

#include <csi_kernel.h>

void WEAK_UP_Task_Create(void);

/* 异步复位：调用方不访问 I2C；就绪前禁止使用旧姿态控制云台。 */
void imu_request_reset(void);
uint8_t imu_is_ready(void);

#endif