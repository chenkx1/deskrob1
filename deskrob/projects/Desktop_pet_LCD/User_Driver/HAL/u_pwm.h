#ifndef __U_PWM_H__
#define __U_PWM_H__

#include <drv/pwm.h>
#include <drv/pin.h>


#define PWM_PORT PORTA
#define PWM0_PIN  PIN0
#define PWM0_PIN_FUNC  PA0_PWM_CH0

#define PWM1_PIN  PIN1
#define PWM1_PIN_FUNC  PA1_PWM_CH1
#define EXAMPLE_PWM_CH 0

/* ========== 参数 ========== */
#define PWM_IDX     0               /* PWM外设索引 */
#define PWM_PERIOD  20000           /* 周期20ms = 50Hz(标准舵机频率) */

/* 通道映射 */
#define PWM_CH_PAN      0               /* 水平(PAN) → PWM_CH0(PA0) */
#define PWM_CH_TILT     1               /* 垂直(TILT) → PWM_CH1(PA1) */


void  pwm_output_pinmux_init(void);

/**
 * @brief 底层PWM初始化(引脚复用 + PWM外设初始化)
 * @return 0-成功, -1-失败
 */
int32_t pwm_init(void);

/**
 * @brief 设置PWM脉宽
 * @param ch    通道号(PWM_CH_PAN / PWM_CH_TILT)
 * @param pulse 脉宽值(us)
 * @return 0-成功, -1-失败
 */
int32_t set_pulse(uint32_t ch, uint32_t pulse);

/**
 * @brief 停止指定通道PWM输出
 * @param ch 通道号(PWM_CH_PAN / PWM_CH_TILT)
 */
void pwm_stop(uint32_t ch);

/**
 * @brief PWM去初始化
 */
void pwm_uninit(void);


#endif