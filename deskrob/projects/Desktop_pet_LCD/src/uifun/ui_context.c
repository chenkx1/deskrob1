#include "context/guicontext.h"
#include "Gimbal_Task.h"

#include "logic/main.h"
#include "logic/page1.h"
#include "logic/page2.h"
#include "logic/page3.h"
#include "logic/page4.h"
#include "logic/page5.h"
#include "logic/page6.h"

/**
 * @brief 定时器回调接口
 * @param millisecond   定时器周期，单位 ms
 * @param count  累计次数
 */
void on_timer(uint32_t millisecond, uint32_t count) {
  typedef void (*Callback)(uint32_t millisecond, uint32_t count);
  const Callback callbacks[] = {
    ui_main_on_timer,
    ui_page1_on_timer,
    ui_page2_on_timer,
    ui_page3_on_timer,
    ui_page4_on_timer,
    ui_page5_on_timer,
    ui_page6_on_timer
  };
  if(gui_context_get_current_page() < sizeof(callbacks)/sizeof(Callback)) {
    (callbacks[gui_context_get_current_page()])(millisecond, count);
  }
}

/**
 * @brief 页面打开回调接口
 * @param page   页面ID
 */
void on_page_open(uint8_t page) {
  static uint8_t previous_page = 0xFF;
  typedef void (*Callback)(uint8_t page);
  const Callback callbacks[] = {
    ui_main_on_page_open,
    ui_page1_on_page_open,
    ui_page2_on_page_open,
    ui_page3_on_page_open,
    ui_page4_on_page_open,
    ui_page5_on_page_open,
    ui_page6_on_page_open
  };
  if(page < sizeof(callbacks)/sizeof(Callback)) {
    if (previous_page == 4 && page != 4) ui_page4_on_page_close();
    if (page != 0) gimbal_tracking_set_enabled(false);
    previous_page = page;
    (callbacks[page])(page);
  }
}

/**
 * @brief 按钮点击事件回调接口
 * @param button   按钮控件指针
 * @param type     触摸事件类型
 */
void on_button_touch_event(button_t *button, touch_type_e type) {
  typedef void (*Callback)(button_t *button, touch_type_e type);
  const Callback callbacks[] = {
    ui_main_on_button_touch_event,
    ui_page1_on_button_touch_event,
    ui_page2_on_button_touch_event,
    ui_page3_on_button_touch_event,
    ui_page4_on_button_touch_event,
    ui_page5_on_button_touch_event,
    ui_page6_on_button_touch_event
  };
  if(gui_context_get_current_page() < sizeof(callbacks)/sizeof(Callback)) {
    (callbacks[gui_context_get_current_page()])(button, type);
  }
}

/**
 * @brief 进度条回调接口
 * @param progress  进度条控件指针
 * @param val       进度值
 */
void on_progress_changed(progress_t *progress, uint16_t val) {
  typedef void (*Callback)(progress_t *progress, uint16_t val);
  const Callback callbacks[] = {
    ui_main_on_progress_changed,
    ui_page1_on_progress_changed,
    ui_page2_on_progress_changed,
    ui_page3_on_progress_changed,
    ui_page4_on_progress_changed,
    ui_page5_on_progress_changed,
    ui_page6_on_progress_changed
  };
  if(gui_context_get_current_page() < sizeof(callbacks)/sizeof(Callback)) {
    (callbacks[gui_context_get_current_page()])(progress, val);
  }
}

/**
 * @brief 动画播放结束回调接口
 * @param animation  动画控件指针
 */
void on_animation_play_end(animation_t *animation) {
  typedef void (*Callback)(animation_t *animation);
  const Callback callbacks[] = {
    ui_main_on_animation_play_end,
    ui_page1_on_animation_play_end,
    ui_page2_on_animation_play_end,
    ui_page3_on_animation_play_end,
    ui_page4_on_animation_play_end,
    ui_page5_on_animation_play_end,
    ui_page6_on_animation_play_end
  };
  if(gui_context_get_current_page() < sizeof(callbacks)/sizeof(Callback)) {
    (callbacks[gui_context_get_current_page()])(animation);
  }
}
