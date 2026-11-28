#ifndef _MOTOR_TASK_H_
#define _MOTOR_TASK_H_

#include <stdint.h>
#include "csi_kernel.h"
#include "u_motor.h"
/**
 * @brief 创建电机任务
 * @note  需在 motor_init() 之后调用
 */
void Motor_Task_Create(void);

/**
 * @brief 设置电机目标速度(任务会持续将电机维持在该速度)
 * @param motor 电机编号(MOTOR_LEFT / MOTOR_RIGHT)
 * @param speed  目标速度, 范围 -1000~+1000(正=正转, 负=反转, 0=停止)
 */
void motor_target_set_speed(uint32_t motor, int32_t speed);

/**
 * @brief 读取电机当前转速(由任务周期性采样, 返回缓存值)
 * @param motor 电机编号(MOTOR_LEFT / MOTOR_RIGHT)
 * @return 转速RPM(正转为正, 反转为负)
 */
float motor_task_get_rpm(uint32_t motor);

/**
 * @brief 紧急停止(立即刹车两个电机并清零目标速度)
 */
void motor_emergency_stop(void);

#endif
