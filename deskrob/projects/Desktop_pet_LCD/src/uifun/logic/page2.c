// 时间页面
#include "logic/page2.h"
#include "ui_page.h"
#include <drv/tick.h>
#include "AI_module.h"
#include "app_msg.h"
#define PAGE_CURRENT 2
extern uint8_t g_touch_move;
volatile uint8_t csec = 0;              /* 倒计时剩余秒数，0 表示未在倒计时 */
static int16_t last_disp_min = -1;      /* 上次显示的"小时*60+分钟"，-1 表示未显示 */
/* 时间数据经消息队列值拷贝下发，无脏读风险，直接显示 */
static void update_clock_display(int h, int m) {
   char buf[16];
   snprintf(buf, sizeof(buf), "%02d:%02d", h, m);
   imagetext_set_text(UI_WIDGET_PAGE2_ArtText1, buf);
}

static uint8_t count_num = 0;  
/* 刷新计时次数显示：次数为 1 时不显示艺术字 */
static void update_count_display(void) {
    if (count_num > 1)
    {
        char buf[8];
        snprintf(buf, sizeof(buf), "%d", count_num-1);
        imagetext_set_text(UI_WIDGET_PAGE2_ArtText2, buf);
    }
    else
    {
        imagetext_set_text(UI_WIDGET_PAGE2_ArtText2, "");
    }
}

void ui_page2_on_page_open(uint8_t page) {
    time_data_t tm;
    last_disp_min = -1;              /* 强制进入页面时刷新一次 */
    app_msg_get_time(&tm);
    update_clock_display(tm.hour, tm.minute);
    UI_WIDGET_PAGE2_ProgressBar1->max_val = 60;
    progress_set_value(UI_WIDGET_PAGE2_ProgressBar1,csec);
    update_count_display();
}
/**
 * @brief ¶¨Ê±Æ÷»Øµ÷½Ó¿Ú
 * @param millisecond   ¶¨Ê±Æ÷ÖÜÆÚ£¬µ¥Î» ms
 * @param count  ÀÛ¼Æ´ÎÊý
 */
void ui_page2_on_timer(uint32_t millisecond, uint32_t count) {
    static uint64_t last_ms = 0;
    uint64_t current_ms = csi_tick_get_ms();
    if (current_ms >= last_ms + 1000)
    {
        last_ms = current_ms;
        /* 时钟显示：数据经消息队列值拷贝下发，无脏读，变化即显示 */
        time_data_t tm;
        app_msg_get_time(&tm);
        int16_t cur = (int16_t)(tm.hour * 60 + tm.minute);
        if (cur != last_disp_min)
        {
            last_disp_min = cur;
            update_clock_display(cur / 60, cur % 60);
        }
        /* 倒计时：csec 递减，一轮结束后次数减一继续下一轮 */
        if (csec > 0)
        {
            csec--;
            if (csec == 0)
            {
                /* 一次倒计时结束，消耗一次计数 */
                if (count_num > 0)
                {
                    count_num--;
                    update_count_display();
                }
                /* 还有剩余次数则进度条从 60 继续倒数 */
                if (count_num > 0)
                {
                    csec = 60;
                }
            }
            progress_set_value(UI_WIDGET_PAGE2_ProgressBar1, csec);
        }
        
    }
}
/**
 * @brief °´Å¥µã»÷ÊÂ¼þ»Øµ÷½Ó¿Ú
 * @param button   °´Å¥¿Ø¼þÖ¸Õë
 * @param type     ´¥ÃþÊÂ¼þÀàÐÍ
 */
void ui_page2_on_button_touch_event(button_t *button, touch_type_e type) {
    if (button == UI_WIDGET_PAGE2_Button1)
    {
            /* 滑动手势切换页面 */
        if (g_touch_move == 3) {         /* GESTURE_MOVE_LEFT → 左滑到 page3 */
            app_msg_t msg = { .type = APP_MSG_SWIPE_LEFT };
            app_msg_send(&msg);
            g_touch_move = 0;
            return;
        }
        else if (g_touch_move == 4) {     /* GESTURE_MOVE_RIGHT → 右滑到 page1 */
            app_msg_t msg = { .type = APP_MSG_SWIPE_RIGHT };
            app_msg_send(&msg);
            g_touch_move = 0;
            return;
        }
    }
   else if (button == UI_WIDGET_PAGE2_Button2 && type == E_TOUCH_UP)
   {
       /* 点击开始倒计时 */
       if (csec == 0&&count_num==0)
       {
           count_num++;
           csec = 60;
           progress_set_value(UI_WIDGET_PAGE2_ProgressBar1, csec);
       }
       else if(count_num>0)
       {
           count_num++;
       }
       update_count_display();
   }
}
/**
 * @brief ½ø¶ÈÌõ»Øµ÷½Ó¿Ú
 * @param progress  ½ø¶ÈÌõ¿Ø¼þÖ¸Õë
 * @param val       ½ø¶ÈÖµ
 */
void ui_page2_on_progress_changed(progress_t *progress, uint16_t val) {
}
/**
 * @brief ¶¯»­²¥·Å½áÊø»Øµ÷½Ó¿Ú
 * @param animation  ¶¯»­¿Ø¼þÖ¸Õë
 */
void ui_page2_on_animation_play_end(animation_t *animation) {
}
