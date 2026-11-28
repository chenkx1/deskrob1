// 主页面
#include "logic/main.h"
#include "ui_page.h"
#include "ui_res_image.h"
#include <drv/tick.h>
#include "Gimbal.h"
#include "Gimbal_Task.h"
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
static uint8_t tracking_enable = 0;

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
    gimbal_tracking_set_enabled(tracking_enable);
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

/* 启动或停止红外跟踪 */
static void tracking_toggle(void) {
    tracking_enable = !tracking_enable;
    gimbal_tracking_set_enabled(tracking_enable);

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
