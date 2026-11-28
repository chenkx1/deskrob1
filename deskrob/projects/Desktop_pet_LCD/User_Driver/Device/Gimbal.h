#ifndef __GIMBAL_H__
#define __GIMBAL_H__

#include <stdint.h>
#include <drv/pwm.h>
#include "u_pwm.h"

#define GIMBAL_PWM_MIN     500             /* 最小脉宽500us(0度) */
#define GIMBAL_PWM_MAX     2500            /* 最大脉宽2500us(180度) */

/**
 * @brief 设置云台舵机脉宽
 * @param ch    通道号(PWM_CH_PAN / PWM_CH_TILT)
 * @param pulse 脉宽值(us)，范围 500~2500
 * @return 0-成功, -1-失败
 */
int32_t gimbal_set_pulse(uint32_t ch, uint32_t pulse);

/**
 * @brief 设置云台通用舵机角度
 * @param ch  通道号(PWM_CH_PAN / PWM_CH_TILT)
 * @param deg 角度值(0~180)
 * @return 0-成功, -1-失败
 */
int32_t gimbal_set_angle(uint32_t ch, uint32_t deg);

/**
 * @brief 以0.1°为单位设置舵机角度(细粒度走位用)
 * @param ch      通道号(PWM_CH_PAN / PWM_CH_TILT)
 * @param deg_x10 角度×10(0~1800，对应0~180°)
 * @return 0-成功, -1-失败
 */
int32_t gimbal_set_angle_x10(uint32_t ch, uint32_t deg_x10);

/**
 * @brief 获取当前角度
 * @param ch 通道号(PWM_CH_PAN / PWM_CH_TILT)
 * @return 当前角度值(0~180)
 */
uint32_t gimbal_get_angle(uint32_t ch);

/**
 * @brief 增量调整舵机角度(正数增加/负数减少)
 * @param ch    通道号(PWM_CH_PAN / PWM_CH_TILT)
 * @param delta 角度增量值(可正可负)，最终角度会自动限制在0~180范围
 * @return 调整后的实际角度
 */
int32_t gimbal_add_angle(uint32_t ch, int32_t delta);

/**
 * @brief 初始化云台通用舵机
 * @return 无
 */
void gimbal_init();


#endif /* __GIMBAL_H__ */
