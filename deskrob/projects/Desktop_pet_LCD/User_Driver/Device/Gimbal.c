#include "Gimbal.h"
#include <stdio.h>

/* 记录两通道当前角度(0~180)，初始值在中位更新时设置 */
static uint32_t g_angle_ch0 = 90;
static uint32_t g_angle_ch1 = 90;



/**
 * @brief 将0~180角度映射为脉宽值(us)
 *        0°   →  500us
 *        90°  → 1500us
 *        180° → 2500us
 */
static uint32_t angle_to_pulse(uint32_t deg)
{
    if (deg >= 180) return GIMBAL_PWM_MAX;
    return GIMBAL_PWM_MIN + (deg * (GIMBAL_PWM_MAX - GIMBAL_PWM_MIN)) / 180;
}



int32_t gimbal_set_angle(uint32_t ch, uint32_t deg)
{
    if (ch >= 2) return -1;
    if (deg > 180) deg = 180;

    uint32_t pulse = angle_to_pulse(deg);

    if (set_pulse(ch, pulse) < 0)
        return -1;

    /* 更新角度记录 */
    if (ch == 0)
        g_angle_ch0 = deg;
    else
        g_angle_ch1 = deg;

    return 0;
}


uint32_t gimbal_get_angle(uint32_t ch)
{
    if (ch >= 2) return 0;
    return (ch == 0) ? g_angle_ch0 : g_angle_ch1;
}


/**
 * @brief 以0.1°为单位设置舵机角度，供执行层细粒度连续走位
 *        脉宽计算与整度接口保持一致(整度处取值相同)
 * @param ch      通道号(PWM_CH_PAN / PWM_CH_TILT)
 * @param deg_x10 角度×10(0~1800，对应0~180°)
 * @return 0-成功, -1-失败
 */
int32_t gimbal_set_angle_x10(uint32_t ch, uint32_t deg_x10)
{
    if (ch >= 2) return -1;
    if (deg_x10 > 1800) deg_x10 = 1800;

    uint32_t pulse = GIMBAL_PWM_MIN
                   + (deg_x10 * (GIMBAL_PWM_MAX - GIMBAL_PWM_MIN)) / 1800;

    if (set_pulse(ch, pulse) < 0)
        return -1;

    /* 角度记录仍按整度维护，与 gimbal_get_angle 兼容 */
    if (ch == 0)
        g_angle_ch0 = deg_x10 / 10;
    else
        g_angle_ch1 = deg_x10 / 10;

    return 0;
}


int32_t gimbal_add_angle(uint32_t ch, int32_t delta)
{
    if (ch >= 2) return -1;

    uint32_t cur = gimbal_get_angle(ch);
    int32_t  new_val = (int32_t)cur + delta;

    /* 限制在0~180范围内 */
    if (new_val < 0)   new_val = 0;
    if (new_val > 180) new_val = 180;

    gimbal_set_angle(ch, (uint32_t)new_val);
    return new_val;
}


void gimbal_init()
{
    pwm_init();
    gimbal_set_angle(PWM_CH_PAN,  g_angle_ch0);
    gimbal_set_angle(PWM_CH_TILT, g_angle_ch1);
}
