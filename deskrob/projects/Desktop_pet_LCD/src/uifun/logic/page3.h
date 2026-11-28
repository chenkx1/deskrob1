#ifndef _LOGIC_PAGE3_H_
#define _LOGIC_PAGE3_H_

#include "context/guicontext.h"

#define UI_WIDGET_PAGE3_Animation1           ((animation_t*)gui_context_find_widget(2))
#define UI_WIDGET_PAGE3_Button1              ((button_t*)gui_context_find_widget(3))
#define UI_WIDGET_PAGE3_ArtText1             ((imagetext_t*)gui_context_find_widget(4))
#define UI_WIDGET_PAGE3_Button2              ((button_t*)gui_context_find_widget(5))

void ui_page3_on_page_open(uint8_t page);

/**
 * @brief 敲击木鱼钩子：单击事件统一入口，仅 UI 上下文调用
 */
void ui_page3_on_tap(void);

/**
 * @brief ��ʱ���ص��ӿ�
 * @param time   ��ʱ�����ڣ���λ ms
 * @param count  �ۼƴ���
 */
void ui_page3_on_timer(uint32_t millisecond, uint32_t count);

/**
 * @brief ��ť����¼��ص��ӿ�
 * @param button   ��ť�ؼ�ָ��
 * @param type     �����¼�����
 */
void ui_page3_on_button_touch_event(button_t *button, touch_type_e type);

/**
 * @brief �������ص��ӿ�
 * @param progress  �������ؼ�ָ��
 * @param val       ����ֵ
 */
void ui_page3_on_progress_changed(progress_t *progress, uint16_t val);

/**
 * @brief �������Ž����ص��ӿ�
 * @param animation  �����ؼ�ָ��
 */
void ui_page3_on_animation_play_end(animation_t *animation);

#endif /*_LOGIC_PAGE3_H_*/
