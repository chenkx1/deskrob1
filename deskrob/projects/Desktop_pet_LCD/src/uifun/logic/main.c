// 主页面
#include "logic/main.h"
#include "ui_page.h"
#include "ui_res_image.h"
#include <drv/tick.h>
#include "Gimbal.h"
#include "gimbal_task.h"
#include "app_msg.h"
#include <log.h>

#define PAGE_CURRENT 0

turn_data_t turn_data;

static uint32_t Temperature = 0;//待机检测
static volatile uint8_t in_touch = 0;
static animation_t *last_ani = NULL;
extern uint8_t g_touch_move;
static uint8_t ani_count = 0;
static uint8_t ani_index = 0;//待机切换动画索引
static uint8_t face_count = 0;

/* 待机相关 */
#define STANDBY_TIMEOUT_SEC  60          /* 无操作60秒进入待机 */
static uint16_t idle_seconds = 0;        /* 无操作累计秒数 */
static uint8_t standby = 0;              /* 待机标志：仅 UI_Task 读写 */

/* 红外中心跟踪(PID)相关：按键2启动/停止 */
#define TRACK_FRAME_CENTER_X  15.5f       /* 红外帧(32x24)水平中心 */
#define TRACK_FRAME_CENTER_Y  11.5f       /* 红外帧(32x24)垂直中心 */
#define PID_KP                0.7f        /* 比例系数：越小越平滑，越大越灵敏 */
#define PID_KI                0.05f       /* 积分系数：消除稳态偏差，过大易振荡 */
#define PID_KD                0.25f        /* 微分系数：作用于低通后误差，避免放大坐标噪声 */
#define PID_INTEGRAL_LIMIT    20.0f       /* 积分限幅，防积分饱和 */
#define PID_OUTPUT_LIMIT      2.0f        /* 单周期角度输出限幅(度)：误差大时匀速追赶 */
#define PID_ERR_ALPHA         0.6f        /* 误差低通系数：抑制红外坐标逐帧跳动 */
#define TRACK_DEADZONE        2.0f        /* 死区：误差小于该值不动作，防中心抖动 */

static uint8_t tracking_enable = 0;       /* 跟踪使能标志 */
static float   pid_pan_integral = 0.0f;
static float   pid_pan_last_err = 0.0f;
static float   pid_pan_err_filt = 0.0f;   /* PAN误差低通状态 */
static float   pid_pan_move_acc = 0.0f;   /* PAN小数度数累积器 */
static float   pid_tilt_integral = 0.0f;
static float   pid_tilt_last_err = 0.0f;
static float   pid_tilt_err_filt = 0.0f;  /* TILT误差低通状态 */
static float   pid_tilt_move_acc = 0.0f;  /* TILT小数度数累积器 */

void animation_init(void) {
    standby = 0;
    idle_seconds = 0;
    animation_stop(UI_WIDGET_MAIN_Animation1);
    animation_stop(UI_WIDGET_MAIN_Animation2);
    animation_stop(UI_WIDGET_MAIN_Animation3);
    animation_stop(UI_WIDGET_MAIN_Animation4);
    animation_stop(UI_WIDGET_MAIN_Animation5);
    animation_stop(UI_WIDGET_MAIN_Animation6);
    animation_stop(UI_WIDGET_MAIN_Animation7);
    animation_stop(UI_WIDGET_MAIN_Animation8);
    animation_stop(UI_WIDGET_MAIN_Animation9);

    animation_reset(UI_WIDGET_MAIN_Animation1);
    animation_start(UI_WIDGET_MAIN_Animation1);
    last_ani = UI_WIDGET_MAIN_Animation1;
}

void ui_main_on_page_open(uint8_t page) {
    animation_init();
    face_count = 0;
    ui_set_page_switch_blocked(0);
}

void animation_switch(animation_t *animation) {
    animation_stop(last_ani);
    animation_reset(animation);
    animation_start(animation);
    last_ani = animation;
}

/* 启动/停止红外中心跟踪，并复位PID状态 */
static void tracking_toggle(void) {
    tracking_enable = !tracking_enable;

    pid_pan_integral = 0.0f;
    pid_pan_last_err = 0.0f;
    pid_pan_err_filt = 0.0f;
    pid_pan_move_acc = 0.0f;
    pid_tilt_integral = 0.0f;
    pid_tilt_last_err = 0.0f;
    pid_tilt_err_filt = 0.0f;
    pid_tilt_move_acc = 0.0f;

    if (tracking_enable) {
        LOG_INFO("Tracking ON");
    } else {
        gimbal_target_set_angle(0, 90);
        gimbal_target_set_angle(1, 90);
        LOG_INFO("Tracking OFF");
    }
}

/* 表情切换：单击/语音交互触发，由 ui_dispatch 在 UI 上下文调用 */
void ui_main_on_face_tap(void) {
    idle_seconds = 0;
    standby = 0;
    face_count = (face_count + 1) % 4;
    app_msg_get_turn(&turn_data);

    if(turn_data == TURN_LEFT_GIF)
    {
        animation_switch(UI_WIDGET_MAIN_Animation8);
    }
    else if(turn_data == TURN_RIGHT_GIF)
    {
        animation_switch(UI_WIDGET_MAIN_Animation9);
    }
    else
    {
        switch (face_count)
        {
            case 1:
                animation_switch(UI_WIDGET_MAIN_Animation5);
                break;
            case 2:
                animation_switch(UI_WIDGET_MAIN_Animation6);
                break;
            case 3:
                animation_switch(UI_WIDGET_MAIN_Animation3);
                break;
            case 0:
                animation_switch(UI_WIDGET_MAIN_Animation4);
                face_count = 3;
                break;
        }
    }
}

/* 双击唤醒：待机中才响应(唤醒+表情切换)，非待机仅记录 */
void ui_main_on_wake_tap(void) {
    if (standby) {
        ui_main_on_face_tap();
    } else {
        LOG_INFO("Double Tap, not in standby");
    }
}

void ui_main_on_timer(uint32_t millisecond, uint32_t count) {
    static uint64_t last_ms = 0;
    uint64_t current_ms = csi_tick_get_ms();

    /* 红外中心PID跟踪：红外数据约125ms更新一次(8次/秒)，
     * 控制周期与数据周期对齐，避免在相同数据上重复计算 */
    static uint64_t last_track_ms = 0;
    if (tracking_enable && (current_ms >= last_track_ms + 125)) {
        last_track_ms = current_ms;

        coordinate_t coord;
        app_msg_get_coonrdinate(&coord);

        /* 误差 = 热源中心 - 画面中心 */
        float err_x = (float)coord.x - TRACK_FRAME_CENTER_X;
        float err_y = (float)coord.y - TRACK_FRAME_CENTER_Y;

        float out_pan  = 0.0f;
        float out_tilt = 0.0f;

        /* ---- 水平(PAN)：以x误差驱动 ---- */
        if (err_x > TRACK_DEADZONE || err_x < -TRACK_DEADZONE) {
            /* 误差低通：抑制红外坐标逐帧跳动，避免微分项放大噪声 */
            pid_pan_err_filt = PID_ERR_ALPHA * err_x
                             + (1.0f - PID_ERR_ALPHA) * pid_pan_err_filt;

            /* 条件积分：PD项未饱和或误差反向时才积分，防积分饱和导致乱动 */
            float pd_pan = PID_KP * pid_pan_err_filt
                         + PID_KD * (pid_pan_err_filt - pid_pan_last_err);
            if ((pd_pan < PID_OUTPUT_LIMIT && pd_pan > -PID_OUTPUT_LIMIT)
                || (pd_pan * pid_pan_err_filt < 0.0f)) {
                pid_pan_integral += pid_pan_err_filt;
                if (pid_pan_integral >  PID_INTEGRAL_LIMIT) pid_pan_integral =  PID_INTEGRAL_LIMIT;
                if (pid_pan_integral < -PID_INTEGRAL_LIMIT) pid_pan_integral = -PID_INTEGRAL_LIMIT;
            }
            pid_pan_last_err = pid_pan_err_filt;

            out_pan = pd_pan + PID_KI * pid_pan_integral;
            if (out_pan >  PID_OUTPUT_LIMIT) out_pan =  PID_OUTPUT_LIMIT;
            if (out_pan < -PID_OUTPUT_LIMIT) out_pan = -PID_OUTPUT_LIMIT;

            /* 小数累积：不足1度的输出不再被截断丢弃，平均转速与误差成正比 */
            pid_pan_move_acc += out_pan;
            int32_t step_pan = (int32_t)pid_pan_move_acc;
            pid_pan_move_acc -= (float)step_pan;
            if (step_pan != 0) {
                gimbal_target_add_angle(PWM_CH_PAN, step_pan);
            }
        } else {
            pid_pan_last_err = err_x;
            pid_pan_err_filt = err_x;
            pid_pan_move_acc = 0.0f;      /* 丢弃未下发余量，防残余推进 */
            /* 死区内缓慢泄放积分，避免残余积分推着云台继续动 */
            pid_pan_integral *= 0.8f;
            if (pid_pan_integral < 0.5f && pid_pan_integral > -0.5f)
                pid_pan_integral = 0.0f;
            /* 刹车：清掉执行层未走完的在途行程，防继续同向冲过头 */
            gimbal_target_hold(PWM_CH_PAN);
        }

        /* ---- 垂直(TILT)：以y误差驱动，若方向相反请反转符号 ---- */
        if (err_y > TRACK_DEADZONE || err_y < -TRACK_DEADZONE) {
            pid_tilt_err_filt = PID_ERR_ALPHA * err_y
                              + (1.0f - PID_ERR_ALPHA) * pid_tilt_err_filt;

            float pd_tilt = PID_KP * pid_tilt_err_filt
                          + PID_KD * (pid_tilt_err_filt - pid_tilt_last_err);
            if ((pd_tilt < PID_OUTPUT_LIMIT && pd_tilt > -PID_OUTPUT_LIMIT)
                || (pd_tilt * pid_tilt_err_filt < 0.0f)) {
                pid_tilt_integral += pid_tilt_err_filt;
                if (pid_tilt_integral >  PID_INTEGRAL_LIMIT) pid_tilt_integral =  PID_INTEGRAL_LIMIT;
                if (pid_tilt_integral < -PID_INTEGRAL_LIMIT) pid_tilt_integral = -PID_INTEGRAL_LIMIT;
            }
            pid_tilt_last_err = pid_tilt_err_filt;

            out_tilt = pd_tilt + PID_KI * pid_tilt_integral;
            if (out_tilt >  PID_OUTPUT_LIMIT) out_tilt =  PID_OUTPUT_LIMIT;
            if (out_tilt < -PID_OUTPUT_LIMIT) out_tilt = -PID_OUTPUT_LIMIT;

            pid_tilt_move_acc += out_tilt;
            int32_t step_tilt = (int32_t)pid_tilt_move_acc;
            pid_tilt_move_acc -= (float)step_tilt;
            if (step_tilt != 0) {
                gimbal_target_add_angle(PWM_CH_TILT, step_tilt);
            }
        } else {
            pid_tilt_last_err = err_y;
            pid_tilt_err_filt = err_y;
            pid_tilt_move_acc = 0.0f;
            pid_tilt_integral *= 0.8f;
            if (pid_tilt_integral < 0.5f && pid_tilt_integral > -0.5f)
                pid_tilt_integral = 0.0f;
            gimbal_target_hold(PWM_CH_TILT);
        }

//        /* 跟踪调试日志：打印坐标、误差、PID输出、当前角度
//         * 控制周期125ms(约8次/秒)，每周期打印一次便于调试 */
//        LOG_DEBUG("[TRACK] coord=(%d,%d) err=(%.1f,%.1f) "
//                 "out=(%.1f,%.1f) iPan=%.1f iTilt=%.1f "
//                 "angle=(%d,%d)",
//                 coord.x, coord.y, err_x, err_y,
//                 out_pan, out_tilt,
//                 pid_pan_integral, pid_tilt_integral,
//                 (int)gimbal_get_angle(PWM_CH_PAN),
//                 (int)gimbal_get_angle(PWM_CH_TILT));
    }

    if (current_ms >= last_ms + 1000) {
        last_ms = current_ms;
        
        if(last_ani == UI_WIDGET_MAIN_Animation1)
        {
            ani_count++;
            if (ani_count >= 15) {
                ani_count %= 15;
                if (Temperature == 0) {
                    ani_index = 1;
                }
            }
        }

        /* 待机超时检测 */
        if (!standby) {
            idle_seconds++;
            if (idle_seconds >= STANDBY_TIMEOUT_SEC) {
                LOG_INFO("Standby enter standby");
                standby = 1;
            }
        }
    }
}

static void adjust_time(bool is_hour, int8_t delta) {
}

void ui_main_on_button_touch_event(button_t *button, touch_type_e type) {
    // if (in_touch) return;
    in_touch = 1;

    /* 任何操作(触摸)都复位待机计时 */
    idle_seconds = 0;

    /* 如果在待机状态，触摸按钮即唤醒 */
    if (standby) {
        standby = 0;
        animation_init();
        in_touch = 0;
        g_touch_move = 0;
        return;
    }

    if (type != E_TOUCH_UP) {
        in_touch = 0;
        return;
    }
    /* 按键2：启动/停止红外中心PID跟踪 */
    if (button == UI_WIDGET_MAIN_Button2) {
        tracking_toggle();
        in_touch = 0;
        g_touch_move = 0;
        return;
    }
    if (button == UI_WIDGET_MAIN_Button3)
    {
        if(g_touch_move == 2)
        {
            /* 触摸手势单击：入队延迟到控件遍历结束后执行表情切换 */
            app_msg_t msg = { .type = APP_MSG_TAP_SINGLE };
            app_msg_send(&msg);
        }
            /* 滑动手势切换页面 */
        else if (g_touch_move == 3) {         /* GESTURE_MOVE_LEFT → 左滑到 page1 */
            app_msg_t msg = { .type = APP_MSG_SWIPE_LEFT };
            app_msg_send(&msg);
            in_touch = 0;
            g_touch_move = 0;
            return;
        }
        else if (g_touch_move == 4) {     /* GESTURE_MOVE_RIGHT → 右滑到 page4 */
            app_msg_t msg = { .type = APP_MSG_SWIPE_RIGHT };
            app_msg_send(&msg);
            in_touch = 0;
            g_touch_move = 0;
            return;
        }
    }
    

    // if (button == UI_WIDGET_MAIN_Button1) {
    //     Temperature = (Temperature + 1) % 2;
    //     switch (Temperature) {
    //     case 0:
    //         animation_switch(UI_WIDGET_MAIN_Animation3);
    //         break;
    //     case 1:
    //         animation_switch(UI_WIDGET_MAIN_Animation3);
    //         break;
    //     }
    // }

    // //水平
    // else if (button == UI_WIDGET_MAIN_Button2)
    // {
    //     gimbal_target_add_angle(PWM_CH_PAN, 30);//右
    // }
    // else if (button == UI_WIDGET_MAIN_Button3)
    // {
    //     gimbal_target_add_angle(PWM_CH_PAN, -30);//左
    // }
    // //垂直
    // else if (button == UI_WIDGET_MAIN_Button4)
    // {
    //     gimbal_target_add_angle(PWM_CH_TILT, -10);//上
    // }
    // else if (button == UI_WIDGET_MAIN_Button5)
    // {
    //     gimbal_target_add_angle(PWM_CH_TILT, 10);//下
    // }
    in_touch = 0;
    g_touch_move = 0;
}

void ui_main_on_progress_changed(progress_t *progress, uint16_t val) {
}

void ui_main_on_animation_play_end(animation_t *animation) {
    Temperature = 0;
    face_count = 0;

    if(!standby)
    {
        if(ani_index == 1){
            animation_switch(UI_WIDGET_MAIN_Animation2);
            ani_index = 0;
        }
        else 
        {
            animation_switch(UI_WIDGET_MAIN_Animation1);
        }
    }
    else
    {
        animation_switch(UI_WIDGET_MAIN_Animation7);
    }
    
}
