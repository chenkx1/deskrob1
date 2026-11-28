#include "Gimbal_Task.h"
#include "log.h"

#define GIMBAL_TASK_PRIORITY      6
#define GIMBAL_TASK_STACK_SIZE    1024

/* 内部位置以0.1°(x10)为单位，每周期(10ms)按定点步长累积前进，
 * 舵机脉宽每拍最多变约1us，物理上近似连续爬行，消除整度跳变的卡顿感。
 * 速度以"x10单位/周期 ×5"的定点数表示(避免浮点)：
 * 慢速档 16°/s -> 0.16°/周期 -> 1.6个x10单位 -> 8
 * 快速档 66°/s -> 0.66°/周期 -> 6.6个x10单位 -> 33 */
#define GIMBAL_SLOW_STEP_U5     8
#define GIMBAL_FAST_STEP_U5     33

/* 距目标角度超过6°(=60个x10单位)时用快速档，否则用慢速档 */
#define GIMBAL_FAST_DIST_X10    60

/* 任务循环周期(ms)，作为计时累积粒度 */
#define GIMBAL_LOOP_DELAY_MS    10

k_task_handle_t gimbal_task_handle;

/* 目标角度(由外部接口写入，任务内读取) */
static volatile int32_t g_target_pan  = 90;
static volatile int32_t g_target_tilt = 90;

/* 当前实际位置(任务内部维护，0.1°单位) */
static int32_t g_pos_pan_x10  = 900;
static int32_t g_pos_tilt_x10 = 900;


/* 单通道匀速走位：定点累积步长，每周期向目标爬行不足0.2°，
 * 避免整度跳变+间歇停顿产生的"一卡一卡"感 */
static uint32_t gimbal_slew_step(int32_t *p_pos_x10, int32_t target_x10,
                                 uint32_t acc_u5, uint32_t ch)
{
    int32_t dist = target_x10 - *p_pos_x10;

    if (dist == 0)
        return 0;   /* 已到位，余量清零，下次新目标从头起步 */

    int32_t abs_dist = (dist > 0) ? dist : -dist;
    uint32_t step_u5 = (abs_dist > GIMBAL_FAST_DIST_X10)
                       ? GIMBAL_FAST_STEP_U5
                       : GIMBAL_SLOW_STEP_U5;

    acc_u5 += step_u5;
    int32_t move_x10 = (int32_t)(acc_u5 / 5);   /* 定点数折算为x10单位 */
    acc_u5 %= 5;

    if (move_x10 > 0) {
        if (move_x10 > abs_dist) move_x10 = abs_dist;   /* 不越过目标 */
        if (dist < 0) move_x10 = -move_x10;
        *p_pos_x10 += move_x10;
        gimbal_set_angle_x10(ch, (uint32_t)*p_pos_x10);
    }
    return acc_u5;
}


static void gimbal_task_fun(void *arg)
{
    uint32_t pan_acc_u5  = 0;
    uint32_t tilt_acc_u5 = 0;

    while (1)
    {
        csi_kernel_delay_ms(GIMBAL_LOOP_DELAY_MS);

        /* volatile目标值先读入局部变量并折算为x10单位，
         * 避免一周期内多次读取不一致 */
        int32_t target_pan_x10  = g_target_pan  * 10;
        int32_t target_tilt_x10 = g_target_tilt * 10;

        pan_acc_u5  = gimbal_slew_step(&g_pos_pan_x10,  target_pan_x10,
                                       pan_acc_u5,  PWM_CH_PAN);
        tilt_acc_u5 = gimbal_slew_step(&g_pos_tilt_x10, target_tilt_x10,
                                       tilt_acc_u5, PWM_CH_TILT);

        // set_page_switch_blocked((g_pos_pan_x10 != target_pan_x10) ||
        //                         (g_pos_tilt_x10 != target_tilt_x10));
    }
}


void Gimbal_Task_Create(void)
{
    /* 同步当前位置记录(整度折算为x10单位) */
    g_pos_pan_x10  = (int32_t)gimbal_get_angle(PWM_CH_PAN)  * 10;
    g_pos_tilt_x10 = (int32_t)gimbal_get_angle(PWM_CH_TILT) * 10;
    g_target_pan   = g_pos_pan_x10  / 10;
    g_target_tilt  = g_pos_tilt_x10 / 10;

    csi_kernel_task_new((k_task_entry_t)gimbal_task_fun,
                        "gimbal_task_fun",
                        NULL,
                        GIMBAL_TASK_PRIORITY,
                        0,
                        NULL,
                        GIMBAL_TASK_STACK_SIZE,
                        &gimbal_task_handle);

    LOG_INFO("GimbalTask created, priority=%d, stack=%d",
             GIMBAL_TASK_PRIORITY, GIMBAL_TASK_STACK_SIZE);
}


void gimbal_target_set_angle(uint32_t ch, uint32_t deg)
{
    if (ch >= 2) return;
    if (deg > 180) deg = 180;

    if (ch == PWM_CH_PAN)
        g_target_pan = (int32_t)deg;
    else
        g_target_tilt = (int32_t)deg;
}


void gimbal_target_add_angle(uint32_t ch, int32_t delta)
{
    if (ch >= 2) return;

    volatile int32_t *p_target;
    int32_t old_val;
    int32_t new_val;

    if (ch == PWM_CH_PAN)
        p_target = &g_target_pan;
    else
        p_target = &g_target_tilt;

    /* 读-改-写非原子：多生产者(AI_Task/触摸)并发调用会丢增量，
     * 挂起调度器构造临界区保护 */
    csi_kernel_sched_suspend();
    old_val = *p_target;
    new_val = old_val + delta;
    if (new_val < 0)   new_val = 0;
    if (new_val > 180) new_val = 180;
    *p_target = new_val;
    csi_kernel_sched_resume(0);

    /* 诊断日志：观察目标角实际变化，CLAMPED表示被0~180限幅吃掉行程 */
    LOG_INFO("Gimbal ch%d target %d -> %d (delta %d%s)",
             (int)ch, (int)old_val, (int)new_val, (int)delta,
             (new_val - old_val != delta) ? ", CLAMPED" : "");
}


void gimbal_target_hold(uint32_t ch)
{
    if (ch >= 2) return;

    /* 刹车：目标钉在当前实际位置，丢弃尚未走完的在途行程，
     * 用于追踪收敛(误差进死区)时防止继续同向冲过头。
     * 挂起调度器保证与走位任务不并发读写 */
    csi_kernel_sched_suspend();
    if (ch == PWM_CH_PAN)
        g_target_pan = g_pos_pan_x10 / 10;
    else
        g_target_tilt = g_pos_tilt_x10 / 10;
    csi_kernel_sched_resume(0);
}
