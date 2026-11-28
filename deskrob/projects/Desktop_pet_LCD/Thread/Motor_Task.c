#include "Motor_Task.h"
#include "Motor_Control.h"
#include "log.h"

#define MOTOR_TASK_PRIORITY      5
#define MOTOR_TASK_STACK_SIZE    1024
#define MOTOR_TASK_PERIOD_MS     20      /* 任务循环周期ms, PID控制周期 */

k_task_handle_t motor_task_handle;

/* 目标速度(由外部接口写入, 任务内读取) */
static volatile int32_t g_target_speed_left  = 0;
static volatile int32_t g_target_speed_right = 0;

/* RPM缓存(任务内周期采样, 外部通过接口读取) */
static volatile float g_rpm_left  = 0.0f;
static volatile float g_rpm_right = 0.0f;


static void motor_task_fun(void *arg)
{
    while (1)
    {

        //debug
        // motor_set_speed(MOTOR_LEFT,  g_target_speed_left);
        // motor_set_speed(MOTOR_RIGHT, g_target_speed_right);
        /* 运动控制: 前进/后退走直线PID + 转向, 内部输出PWM */
        mc_update();

        /* 周期采样RPM(固定20ms间隔, 读数稳定) */
        g_rpm_left  = mc_get_actual_rpm(MOTOR_LEFT);
        g_rpm_right = mc_get_actual_rpm(MOTOR_RIGHT);

        csi_kernel_delay_ms(MOTOR_TASK_PERIOD_MS);
    }
}


void Motor_Task_Create(void)
{
    csi_kernel_task_new((k_task_entry_t)motor_task_fun,
                        "motor_task_fun",
                        NULL,
                        MOTOR_TASK_PRIORITY,
                        0,
                        NULL,
                        MOTOR_TASK_STACK_SIZE,
                        &motor_task_handle);

    LOG_INFO("MotorTask created, priority=%d, stack=%d",
             MOTOR_TASK_PRIORITY, MOTOR_TASK_STACK_SIZE);
}


void motor_target_set_speed(uint32_t motor, int32_t speed)
{
    if (speed > MOTOR_SPEED_MAX)  speed = MOTOR_SPEED_MAX;
    if (speed < -MOTOR_SPEED_MAX) speed = -MOTOR_SPEED_MAX;

    if (motor == MOTOR_LEFT)
        g_target_speed_left = speed;
    else
        g_target_speed_right = speed;
}


float motor_task_get_rpm(uint32_t motor)
{
    return (motor == MOTOR_LEFT) ? g_rpm_left : g_rpm_right;
}


void motor_emergency_stop(void)
{
    g_target_speed_left  = 0;
    g_target_speed_right = 0;
    motor_brake(MOTOR_LEFT);
    motor_brake(MOTOR_RIGHT);
}
