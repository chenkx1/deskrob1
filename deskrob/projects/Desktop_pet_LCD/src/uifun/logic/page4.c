
// 云台稳定页面
#include "logic/page4.h"
#include "ui_page.h"
#include "ui_res_image.h"
#include "attitude.h"
#include "Gimbal_Task.h"
#include "weak_up_task.h"
#include "app_msg.h"
#include <math.h>
#include <stdlib.h>
#include <drv/tick.h>
#include <log.h>
extern uint8_t g_touch_move;
#define PAGE_CURRENT 4
/* ===== 云台稳定 PID 参数（可按需调整） ===== */
/* 姿态角由卡尔曼滤波输出(见 attitude 模块)，本处不再做低通滤波 */
/* 补偿角度限幅(度)，防止舵机超出范围 */
#define GYRO_COMP_MAX          30
#define GYRO_COMP_MIN         -30
#define PAN_MAX                60
#define PAN_MIN                -60
/* ---- PID 参数（TILT / PAN 分轴可调） ---- */
/* 输入为姿态角偏差(deg)，原 g 域增益已除以 57.3(=RAD2DEG) */
/* TILT(俯仰) 轴 */
#define GYRO_KP_TILT             1.0f    /* 57.3/57.3，等同原 gain=1.0 的 P 效果 */
#define GYRO_KI_TILT             0.0052f /* 0.3/57.3，缓慢消除静差 */
#define GYRO_KD_TILT             0.26f   /* 15.0/57.3，抑制抖动和过冲 */
#define GYRO_INTEGRAL_LIMIT_TILT 5.0f    /* 积分限幅(度)，防积分饱和 */
#define GYRO_DEADBAND_TILT       1.5f    /* 小信号死区(度)，低于此值不补偿 */

/* PAN(横滚) 轴 —— 水平抖动时可增大 KD_PAN 或减小 KP_PAN */
#define GYRO_KP_PAN              1.0f
#define GYRO_KI_PAN              0.0052f
#define GYRO_KD_PAN              0.26f
#define GYRO_INTEGRAL_LIMIT_PAN  5.0f
#define GYRO_DEADBAND_PAN        1.5f
/* ===== 静态变量 ===== */
static float    g_ref_pitch  = 0.0f;        /* 参考俯仰角(页面打开时记录) */
static float    g_ref_roll   = 0.0f;        /* 参考横滚角(页面打开时记录) */
static uint8_t  g_captured   = 0;            /* 是否已捕获参考值 */
/* PID 状态变量 */
static float    g_pid_integral_x = 0.0f;
static float    g_pid_integral_y = 0.0f;
static float    g_pid_prev_err_x = 0.0f;
static float    g_pid_prev_err_y = 0.0f;
static int32_t  g_last_tilt_target = 90;
static int32_t  g_last_pan_target  = 90;
// /* 双击检测 */
// static uint64_t g_last_click_ms = 0;
// static uint8_t  g_click_count   = 0;
// #define DOUBLE_CLICK_MS  300

static uint32_t g_center_since = 0;

static void page4_reset(void) {
    /* 下次 timer 时重新捕获参考值 */
    g_captured = 0;
    g_ref_pitch = 0.0f;
    g_ref_roll  = 0.0f;
    g_pid_integral_x = 0.0f;
    g_pid_integral_y = 0.0f;
    g_pid_prev_err_x = 0.0f;
    g_pid_prev_err_y = 0.0f;
    g_last_tilt_target = 90;
    g_last_pan_target  = 90;
    // /* 重置双击计数 */
    // g_click_count = 0;
    // g_last_click_ms = 0;
    gimbal_target_set_angle(PWM_CH_PAN, 90);
    gimbal_target_set_angle(PWM_CH_TILT, 90);
    g_center_since = csi_kernel_get_ticks();
    imu_request_reset();
}

void ui_page4_on_page_close(void) {
    page4_reset();
}

void ui_page4_on_page_open(uint8_t page) {
    page4_reset();
    /* 禁止敲击切换 */
    ui_set_page_switch_blocked(1);
}

void ui_page4_on_timer(uint32_t millisecond, uint32_t count) {
    attitude_t att;
    uint32_t now = csi_kernel_get_ticks();
    if (!imu_is_ready()) {
        g_center_since = now;
        return;
    }
    /* 等待回中指令走完，并留出 300 ms 稳定时间后再捕获基准。
     * gimbal_get_angle 是已下发的 PWM 位置，不是舵机反馈。 */
    if (!g_captured) {
        if (gimbal_get_angle(PWM_CH_PAN) != 90 ||
            gimbal_get_angle(PWM_CH_TILT) != 90) {
            g_center_since = now;
            return;
        }
        if ((uint32_t)(now - g_center_since) < 300U) return;
    }
//     uint64_t current_ms = csi_tick_get_ms();//时间使用csi库获取当前时间戳，单位毫秒
    /* 从姿态 mailbox 取卡尔曼滤波后的姿态角(roll/pitch, 单位 deg)：
     * weak_up_task 为唯一解算方，本处仅取快照 */
    if (attitude_snapshot(&att) != 0)
        return;
    /* 首次或页面重开后捕获参考姿态作为"水平基准" */
    if (!g_captured) {
        if (!att.acc_valid) return;
        g_pid_integral_x = 0.0f;
        g_pid_integral_y = 0.0f;
        g_pid_prev_err_x = 0.0f;
        g_pid_prev_err_y = 0.0f;
        g_ref_pitch = att.pitch;
        g_ref_roll  = att.roll;
        g_captured = 1;
        return;
    }
    /* ---- 计算姿态角偏差(deg) ---- */
    /* IMU 反向安装，两路稳定补偿均反向：在 PID 入口取反姿态偏差，
     * 让 P/I/D 同时换向；参考姿态、死区、限幅和复位流程保持不变。 */
    float err_x = att.pitch - g_ref_pitch;
    float err_y = g_ref_roll - att.roll;
    /* ---- 死区处理(消除微小抖动) ---- */
    if (fabsf(err_x) < GYRO_DEADBAND_TILT) err_x = 0.0f;
    if (fabsf(err_y) < GYRO_DEADBAND_PAN)  err_y = 0.0f;
    /* ---- PID：将姿态角偏差(deg)转换为补偿角度(度) ---- */
    /*  误差 = 滤波后的姿态角偏差 -- 目标是 0 (水平) */
    float dt = (float)millisecond / 1000.0f;   /* 秒 */
    /* P - 比例项 */
    float p_x = err_x * GYRO_KP_TILT;
    float p_y = err_y * GYRO_KP_PAN;

    /* I - 积分项(带抗饱和限幅) */
    g_pid_integral_x += err_x * GYRO_KI_TILT * dt;
    g_pid_integral_y += err_y * GYRO_KI_PAN  * dt;
    if (g_pid_integral_x >  GYRO_INTEGRAL_LIMIT_TILT) g_pid_integral_x =  GYRO_INTEGRAL_LIMIT_TILT;
    if (g_pid_integral_x < -GYRO_INTEGRAL_LIMIT_TILT) g_pid_integral_x = -GYRO_INTEGRAL_LIMIT_TILT;
    if (g_pid_integral_y >  GYRO_INTEGRAL_LIMIT_PAN)  g_pid_integral_y =  GYRO_INTEGRAL_LIMIT_PAN;
    if (g_pid_integral_y < -GYRO_INTEGRAL_LIMIT_PAN)  g_pid_integral_y = -GYRO_INTEGRAL_LIMIT_PAN;

    /* D - 微分项(基于误差变化率，抑制抖动) */
    float d_x = (err_x - g_pid_prev_err_x) / dt * GYRO_KD_TILT;
    float d_y = (err_y - g_pid_prev_err_y) / dt * GYRO_KD_PAN;
    g_pid_prev_err_x = err_x;
    g_pid_prev_err_y = err_y;
    /* 总补偿角度 */
    float comp_x = p_x + g_pid_integral_x + d_x;
    float comp_y = p_y + g_pid_integral_y + d_y;
    /* ---- 限幅 ---- */
    if (comp_x > GYRO_COMP_MAX) comp_x = GYRO_COMP_MAX;
    if (comp_x < GYRO_COMP_MIN) comp_x = GYRO_COMP_MIN;
    if (comp_y > PAN_MAX) comp_y = PAN_MAX;
    if (comp_y < PAN_MIN) comp_y = PAN_MIN;
    /* ---- 反方向补偿: 机器人倾斜时，头部朝相反方向运动 ---- */
    /*  TILT: 机器人前倾 -> 头部上仰(TILT减小) */
    /*  PAN:  机器人右倾 -> 头部左转(PAN减小)     */
    int32_t tilt_target = (int32_t)(90.0f - comp_x);
    int32_t pan_target  = (int32_t)(90.0f + comp_y);
	
//	LOG_DEBUG("%d    %d\n",tilt_target,pan_target);

    /* ---- 范围保护(0~180) ---- */
    if (tilt_target < 0)   tilt_target = 0;
    if (tilt_target > 180) tilt_target = 180;
    if (pan_target < 0)    pan_target  = 0;
    if (pan_target > 180)  pan_target  = 180;
    /*
     * 角度死区：只有当新目标与上次下发的目标偏差 ≥ 2° 时，
     * 才更新到 Gimbal_Task，避免微小波动导致舵机反复调节
     */
    if (abs(tilt_target - g_last_tilt_target) >= 2) {
        gimbal_target_set_angle(PWM_CH_TILT, (uint32_t)tilt_target);
        g_last_tilt_target = tilt_target;
    }
    if (abs(pan_target - g_last_pan_target) >= 2) {
        gimbal_target_set_angle(PWM_CH_PAN,  (uint32_t)pan_target);
        g_last_pan_target = pan_target;
    }
}
/**
 * @brief ???????????????
 * @param button   ?????????
 * @param type     ???????????
 */
void ui_page4_on_button_touch_event(button_t *button, touch_type_e type) {
    if(type == E_TOUCH_UP)
    {
        if(button == UI_WIDGET_PAGE4_Button1)
        {
            /* 页面重置同时回中舵机、复位传感器和姿态算法。 */
            page4_reset();
        }
    }
    if (button == UI_WIDGET_PAGE4_Button2)
    {
            /* 滑动手势切换页面 */
        if (g_touch_move == 3) {         /* GESTURE_MOVE_LEFT → 左滑到 main */
            app_msg_t msg = { .type = APP_MSG_SWIPE_LEFT };
            app_msg_send(&msg);
            g_touch_move = 0;
            return;
        }
        else if (g_touch_move == 4) {     /* GESTURE_MOVE_RIGHT → 右滑到 page3 */
            app_msg_t msg = { .type = APP_MSG_SWIPE_RIGHT };
            app_msg_send(&msg);
            g_touch_move = 0;
            return;
        }
    }
}
/**
 * @brief 进度条回调接口
 * @param progress  进度条控件指针
 * @param val       进度值
 */
void ui_page4_on_progress_changed(progress_t *progress, uint16_t val) {
}
/**
 * @brief 动画播放结束回调接口
 * @param animation  动画控件指针
 */
void ui_page4_on_animation_play_end(animation_t *animation) {
}
