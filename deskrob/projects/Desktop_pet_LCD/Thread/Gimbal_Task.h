#ifndef _GIMBAL_TASK_H_
#define _GIMBAL_TASK_H_

#include <stdbool.h>
#include <stdint.h>
#include "csi_kernel.h"
#include "Gimbal.h"

void Gimbal_Task_Create(void);

/* Enable thermal tracking in task context. Disabling holds automatic motion;
 * manual set/add/hold commands take precedence until settled and for at least 750 ms. */
void gimbal_tracking_set_enabled(bool enabled);

/**
 * @brief 设置目标角度(任务会平滑移动到该角度)
 * @param ch  通道号(PWM_CH_PAN / PWM_CH_TILT)
 * @param deg 目标角度(0~180)
 */
void gimbal_target_set_angle(uint32_t ch, uint32_t deg);

/**
 * @brief 增量调整目标角度(任务会平滑移动到新角度)
 * @param ch    通道号(PWM_CH_PAN / PWM_CH_TILT)
 * @param delta 角度增量(可正可负)
 */
void gimbal_target_add_angle(uint32_t ch, int32_t delta);

/**
 * @brief 立即停在当前位置(目标钉在当前实际角度，丢弃在途行程)
 * @param ch 通道号(PWM_CH_PAN / PWM_CH_TILT)
 */
void gimbal_target_hold(uint32_t ch);

// /**
//  * @brief 查询舵机是否正在移动
//  * @return 1-正在移动, 0-已到达目标
//  */
// uint8_t gimbal_is_moving(void);

#endif
