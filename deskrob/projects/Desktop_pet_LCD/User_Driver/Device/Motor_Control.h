#ifndef __MOTOR_CONTROL_H__
#define __MOTOR_CONTROL_H__

#include <stdint.h>

/* 运动状态 */
typedef enum {
    MC_STOP = 0,    /* 停止 */
    MC_FORWARD,     /* 前进 */
    MC_BACKWARD,    /* 后退 */
    MC_LEFT,        /* 左转(原地) */
    MC_RIGHT        /* 右转(原地) */
} mc_state_t;

/**
 * @brief 初始化电机控制(复位PID与运动状态)
 * @note  需在 motor_init() 之后调用
 */
void mc_init(void);

/**
 * @brief 前进, 走直线(PID均衡两轮速度)
 * @param rpm 目标轮速(RPM), 正数, 如30~60
 */
void mc_forward(float rpm);

/**
 * @brief 后退, 走直线(PID均衡两轮速度)
 * @param rpm 目标轮速(RPM), 正数, 如30~60
 */
void mc_backward(float rpm);

/**
 * @brief 原地左转(左轮反转/右轮正转)
 * @param rpm 转向轮速(RPM), 正数
 */
void mc_turn_left(float rpm);

/**
 * @brief 原地右转(左轮正转/右轮反转)
 * @param rpm 转向轮速(RPM), 正数
 */
void mc_turn_right(float rpm);

/**
 * @brief 停止运动并复位PID
 */
void mc_stop(void);

/**
 * @brief 运动控制周期函数(必须周期性调用, 如每20ms)
 * @note  内部采样编码器速度→PID→输出PWM, 需由任务/定时器周期性调用
 */
void mc_update(void);

/**
 * @brief 获取当前运动状态
 * @return 状态(mc_state_t)
 */
mc_state_t mc_get_state(void);

/**
 * @brief 获取目标轮速(RPM)
 */
float mc_get_setpoint_rpm(void);

/**
 * @brief 获取当前实际转速(由mc_update刷新)
 * @param motor 电机编号(MOTOR_LEFT / MOTOR_RIGHT)
 * @return 转速RPM
 */
float mc_get_actual_rpm(uint32_t motor);

#endif /* __MOTOR_CONTROL_H__ */
