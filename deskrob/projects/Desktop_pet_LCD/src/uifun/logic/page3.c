// 木鱼页面
#include "logic/page3.h"
#include "ui_page.h"
#include "app_msg.h"

extern uint8_t g_touch_move;
#define PAGE_CURRENT 3
static uint16_t muyu_count = 0;

void knock_wooden_fish(void);

void ui_page3_on_page_open(uint8_t page) {
	char tem[10];
	muyu_count = 0;
	snprintf(tem,sizeof(tem), "+%d",muyu_count);//注意写进去的地址
	imagetext_set_text(UI_WIDGET_PAGE3_ArtText1, tem);
}

/* 敲击木鱼：单击事件(敲击检测/触摸按钮)统一入口，仅 UI 上下文调用 */
void ui_page3_on_tap(void) {
	char tem[10];
	muyu_count ++;
	knock_wooden_fish();
	snprintf(tem,sizeof(tem), "+%d",muyu_count);//注意写进去的地址
	imagetext_set_text(UI_WIDGET_PAGE3_ArtText1, tem);
}

/**
 * @brief ¶¨Ê±Æ÷»Øµ÷½Ó¿Ú
 * @param millisecond   ¶¨Ê±Æ÷ÖÜÆÚ£¬µ¥Î» ms
 * @param count  ÀÛ¼Æ´ÎÊý
 */
void ui_page3_on_timer(uint32_t millisecond, uint32_t count) {
	/* 页面切换与敲击事件已由 app_msg 队列统一分发，此处无需轮询 */
}

/**
 * @brief °´Å¥µã»÷ÊÂ¼þ»Øµ÷½Ó¿Ú
 * @param button   °´Å¥¿Ø¼þÖ¸Õë
 * @param type     ´¥ÃþÊÂ¼þÀàÐÍ
 */
void ui_page3_on_button_touch_event(button_t *button, touch_type_e type) {
	if(type == E_TOUCH_UP)
	{
		if(button == UI_WIDGET_PAGE3_Button1)
		{
			ui_page3_on_tap();
		}
		else if (button == UI_WIDGET_PAGE3_Button2)
    {
            /* 滑动手势切换页面 */
        if (g_touch_move == 3) {         /* GESTURE_MOVE_LEFT → 左滑到主页 */
            app_msg_t msg = { .type = APP_MSG_SWIPE_LEFT };
            app_msg_send(&msg);
            g_touch_move = 0;
            return;
        }
        else if (g_touch_move == 4) {     /* GESTURE_MOVE_RIGHT → 右滑到 page2 */
            app_msg_t msg = { .type = APP_MSG_SWIPE_RIGHT };
            app_msg_send(&msg);
            g_touch_move = 0;
            return;
        }
    }
	}
}

/**
 * @brief ½ø¶ÈÌõ»Øµ÷½Ó¿Ú
 * @param progress  ½ø¶ÈÌõ¿Ø¼þÖ¸Õë
 * @param val       ½ø¶ÈÖµ
 */
void ui_page3_on_progress_changed(progress_t *progress, uint16_t val) {

}

/**
 * @brief ¶¯»­²¥·Å½áÊø»Øµ÷½Ó¿Ú
 * @param animation  ¶¯»­¿Ø¼þÖ¸Õë
 */
void ui_page3_on_animation_play_end(animation_t *animation) {

}


void knock_wooden_fish(void)
{
	animation_reset(UI_WIDGET_PAGE3_Animation1);
    animation_start(UI_WIDGET_PAGE3_Animation1);
}
