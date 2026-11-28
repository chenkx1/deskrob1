#ifndef __U_MOTOR_H__
#define __U_MOTOR_H__

#include <stdint.h>
#include <drv/pin.h>

/* ==========================================================================
 *  N20带编码器减速电机驱动 (DRV8833 双路PWM控制)
 * --------------------------------------------------------------------------
 *  引脚分配:
 *    左电机 IN1 -> PA6 / PWM_CH6   左电机 IN2 -> PA7 / PWM_CH7   (共用PWM23计数器)
 *    右电机 IN1 -> PA4 / PWM_CH4   右电机 IN2 -> PA5 / PWM_CH5   (共用PWM23计数器)
 *    左电机 ENC_A -> PA10          左电机 ENC_B -> PA11
 *    右电机 ENC_A -> PA12          右电机 ENC_B -> PA2
 *
 *  说明:
 *    - PWM: 与云台舵机共用唯一PWM外设。
 *      物理通道与计数器映射: 参考驱动 channel = 物理通道/2,
 *      计数器(LOAD)寄存器由 write_load_ch 的 channel>>1 选定。
 *      云台(物理CH0/1)用计数器PWM01; 两个电机(物理CH4/5和CH6/7)共用
 *      计数器PWM23, 可独立于云台使用10kHz电机PWM。
 *      电机驱动不调用csi_pwm_init(会重置全部寄存器), 直接操作LL寄存器。
 *    - 编码器: 4路GPIO输入, 上升沿中断, 2倍频解码。均在PORTA。
 *      PA13/PA14未引出, PA19/PA20为JTAG。右编码器B用PA2(由PA6挪出给左电机)。
 *    - DRV8833控制: 正转IN1出PWM/IN2设0%; 反转反之; 刹车两路100%; 停车两路0%。
 * ======================================================================== */

/* ========== 左电机 PWM引脚 (物理CH6/CH7, 共用计数器PWM23) ========== */
#define MOTOR_L_IN1_PORT    PORTA
#define MOTOR_L_IN1_PIN     PIN6
#define MOTOR_L_IN1_FUNC    PA6_PWM_CH6
#define MOTOR_L_IN1_CH      6u

#define MOTOR_L_IN2_PORT    PORTA
#define MOTOR_L_IN2_PIN     PIN7
#define MOTOR_L_IN2_FUNC    PA7_PWM_CH7
#define MOTOR_L_IN2_CH      7u

/* 左电机对应的CMP寄存器索引 = 物理偶数通道/2 = 6/2 = 3 (PWM3CMP) */
#define MOTOR_L_CMP_IDX     3u

/* ========== 右电机 PWM引脚 (物理CH4/CH5, 共用计数器PWM23) ========== */
#define MOTOR_R_IN1_PORT    PORTA
#define MOTOR_R_IN1_PIN     PIN4
#define MOTOR_R_IN1_FUNC    PA4_PWM_CH4
#define MOTOR_R_IN1_CH      4u

#define MOTOR_R_IN2_PORT    PORTA
#define MOTOR_R_IN2_PIN     PIN5
#define MOTOR_R_IN2_FUNC    PA5_PWM_CH5
#define MOTOR_R_IN2_CH      5u

/* 右电机对应的CMP寄存器索引 = 物理偶数通道/2 = 4/2 = 2 (PWM2CMP) */
#define MOTOR_R_CMP_IDX     2u

/* 两电机共用计数器PWM23, LOAD由通道2/3(channel>>1=1)写入 */
#define MOTOR_LOAD_CH_BASE  2u

/* ========== 编码器引脚 (GPIO输入 + 上升沿中断) ========== */
#define MOTOR_L_ENC_A_PORT  PORTA
#define MOTOR_L_ENC_A_PIN   PIN10

#define MOTOR_L_ENC_B_PORT  PORTA
#define MOTOR_L_ENC_B_PIN   PIN11

#define MOTOR_R_ENC_A_PORT  PORTA
#define MOTOR_R_ENC_A_PIN   PIN12

#define MOTOR_R_ENC_B_PORT  PORTA
#define MOTOR_R_ENC_B_PIN   PIN2      /* 由PA6挪出(PA6给左电机IN1) */

/* ========== 参数 ========== */
#define MOTOR_PWM_PERIOD_US   100u    /* PWM周期100us = 10kHz (可调) */
#define MOTOR_SPEED_MAX       1000    /* 速度范围: -1000 ~ +1000 (千分比) */

/* N20减速电机参数 */
#define MOTOR_ENCODER_PPR     7       /* 编码器基础脉冲数(Pulses Per Revolution) */
#define MOTOR_GEAR_RATIO      100     /* 减速比 */

#define MOTOR_LEFT            0u
#define MOTOR_RIGHT           1u


/**
 * @brief  电机驱动初始化 (PWM + 编码器GPIO)
 * @note   必须在 pwm_init() / gimbal_init() 之后调用, 因为电机与云台共用
 *         PWM外设, 电机驱动读取云台已设置的全局分频器来计算电机周期。
 * @return 0-成功, -1-失败
 */
int32_t motor_init(void);

/**
 * @brief 设置电机速度
 * @param motor 电机编号 (MOTOR_LEFT / MOTOR_RIGHT)
 * @param speed 速度值, 范围 -1000~+1000
 *              (正=正转, 负=反转, 0=自由停车)
 */
void motor_set_speed(uint32_t motor, int32_t speed);

/**
 * @brief 电机制动 (DRV8833两路同时100%占空比, 短路刹车)
 * @param motor 电机编号 (MOTOR_LEFT / MOTOR_RIGHT)
 */
void motor_brake(uint32_t motor);

/**
 * @brief 电机自由停车 (DRV8833两路同时0%占空比, 断电滑行)
 * @param motor 电机编号 (MOTOR_LEFT / MOTOR_RIGHT)
 */
void motor_coast(uint32_t motor);

/**
 * @brief 读取编码器累计计数值
 * @param motor 电机编号 (MOTOR_LEFT / MOTOR_RIGHT)
 * @return 编码器计数值(带方向, 正转增加/反转减少)
 * @note   若计数方向与实际转向相反, 交换编码器A/B接线即可
 */
int32_t motor_get_encoder(uint32_t motor);

/**
 * @brief 清零编码器计数值
 * @param motor 电机编号 (MOTOR_LEFT / MOTOR_RIGHT)
 */
void motor_reset_encoder(uint32_t motor);

/**
 * @brief 读取电机转速(RPM)
 *
 * 每次调用时自动计算距上次调用的时间差和编码器脉冲增量, 换算为输出轴RPM。
 * 计算公式: RPM = (脉冲增量 / (PPR × 2 × 减速比)) × (60s / 时间差)
 *
 * @param motor 电机编号 (MOTOR_LEFT / MOTOR_RIGHT)
 * @return 转速值(RPM), 正转为正, 反转为负
 * @note   首次调用返回0(无时间基准); 建议以固定周期(10~50ms)调用以获得稳定读数
 */
float motor_get_rpm(uint32_t motor);

/**
 * @brief 电机驱动去初始化
 */
void motor_uninit(void);


#endif /* __U_MOTOR_H__ */
