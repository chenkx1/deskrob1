#include "logic/page5.h"
#include "ui_page.h"
#include "ui_res_image.h"
#include "motor_task.h"
#include "log.h"
#include "Motor_Control.h"
 static int16_t l_motor_speed = 0;
 static int16_t r_motor_speed = 0;

void ui_page5_on_page_open(uint8_t page) {
    l_motor_speed = 0;
    r_motor_speed = 0;
    motor_target_set_speed(MOTOR_LEFT, l_motor_speed);
    motor_target_set_speed(MOTOR_RIGHT, r_motor_speed);
}

/**
 * @brief 定时器回调接口
 * @param millisecond   定时器周期，单位 ms
 * @param count  累计次数
 */
void ui_page5_on_timer(uint32_t millisecond, uint32_t count) {
    // if (count % 100 == 0)
    // {
    //     float rpm_left = motor_task_get_rpm(MOTOR_LEFT);
    //     float rpm_right = motor_task_get_rpm(MOTOR_RIGHT);
    //     LOG_INFO("l_motor_speed: %d, r_motor_speed: %d, rpm_left: %.1f, rpm_right: %.1f", l_motor_speed, r_motor_speed, rpm_left, rpm_right);
    // }
}

/**
 * @brief 按钮点击事件回调接口
 * @param button   按钮控件指针
 * @param type     触摸事件类型
 */
void ui_page5_on_button_touch_event(button_t *button, touch_type_e type) {
	if(type == E_TOUCH_UP)
	{
        if(button == UI_WIDGET_PAGE5_Button1)
        {
            mc_forward(60);
            LOG_INFO("mc_forward(60)\n");

        }
        else if(button == UI_WIDGET_PAGE5_Button2)
        {
            mc_backward(60);
            LOG_INFO("mc_backward(60)\n");
        }
        else if(button == UI_WIDGET_PAGE5_Button3)
        {
            mc_stop();
            LOG_INFO("mc_stop()\n");
        }
        else if(button == UI_WIDGET_PAGE5_Button4)
        {
            mc_turn_left(60);
            LOG_INFO("mc_turn_left(60)\n");
        }
        else if(button == UI_WIDGET_PAGE5_Button5)
        {
            mc_turn_right(60);
            LOG_INFO("mc_turn_right(60)\n");
        }
			// {
            //     l_motor_speed += 100;    // 左电机正转 10%
            //     if (l_motor_speed > 1000) l_motor_speed = 1000;   // 限幅到 1000
            //     motor_target_set_speed(MOTOR_LEFT, l_motor_speed);
            //     LOG_INFO("l_motor_speed: %d\n", l_motor_speed);
			// }
			// else if(button == UI_WIDGET_PAGE5_Button2)
			// {
            //     l_motor_speed -= 100;    // 左电机反转 10%
            //     if (l_motor_speed < -1000) l_motor_speed = -1000; // 限幅到 -1000
			// 	motor_target_set_speed(MOTOR_LEFT, l_motor_speed);
            //     LOG_INFO("l_motor_speed: %d\n", l_motor_speed);
			// }
            // else if(button == UI_WIDGET_PAGE5_Button3)
            // {
            //     l_motor_speed = 0;
            //     r_motor_speed = 0;
            //     motor_target_set_speed(MOTOR_LEFT, l_motor_speed);
            //     motor_target_set_speed(MOTOR_RIGHT, r_motor_speed);
            //     LOG_INFO("l_motor_speed: %d, r_motor_speed: %d\n", l_motor_speed, r_motor_speed);
            // }
            // else if(button == UI_WIDGET_PAGE5_Button4)
			// {
            //     r_motor_speed += 100;    // 右电机正转 10%
            //     if (r_motor_speed > 1000) r_motor_speed = 1000;   // 限幅到 1000
            //     motor_target_set_speed(MOTOR_RIGHT, r_motor_speed);
            //     LOG_INFO("r_motor_speed: %d\n", r_motor_speed);
			// }
            // else if(button == UI_WIDGET_PAGE5_Button5)
            // {
            //     r_motor_speed -= 100;    // 右电机反转 10%
            //     if (r_motor_speed < -1000) r_motor_speed = -1000; // 限幅到 -1000
            //     motor_target_set_speed(MOTOR_RIGHT, r_motor_speed);
            //     LOG_INFO("r_motor_speed: %d\n", r_motor_speed);
            // }
		}
	}

/**
 * @brief 进度条回调接口
 * @param progress  进度条控件指针
 * @param val       进度值
 */
void ui_page5_on_progress_changed(progress_t *progress, uint16_t val) {

}

/**
 * @brief 动画播放结束回调接口
 * @param animation  动画控件指针
 */
void ui_page5_on_animation_play_end(animation_t *animation) {

}
