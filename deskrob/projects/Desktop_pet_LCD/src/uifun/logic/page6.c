#include "logic/page6.h"
#include "app_msg.h"
#include "ui_page.h"
#include "AI_Task.h"

static word_data_t word_ui_data;
static word_data_t word_temp;

void ui_page6_refresh(void) {
	app_msg_get_word(&word_ui_data);

	snprintf (word_temp.word, DICT_MAX_LEN, "%s", word_ui_data.word);
	snprintf (word_temp.noun, DICT_MAX_LEN, "n.%s", word_ui_data.noun);
	snprintf (word_temp.verb, DICT_MAX_LEN, "v.%s", word_ui_data.verb);
	snprintf (word_temp.adj, DICT_MAX_LEN, "adj.%s", word_ui_data.adj);
	snprintf (word_temp.adv, DICT_MAX_LEN, "adv.%s", word_ui_data.adv);

	label_set_static_text(UI_WIDGET_PAGE6_Label1, word_temp.word);
	
	//填充到第几个释义标签，从Label2开始
	int line_index = 0;

	//名词
	if(word_ui_data.noun[0] != '\0')
	{
		if(line_index == 0) label_set_static_text(UI_WIDGET_PAGE6_Label2, word_temp.noun);
		else if(line_index == 1) label_set_static_text(UI_WIDGET_PAGE6_Label3, word_temp.noun);
		else if(line_index == 2) label_set_static_text(UI_WIDGET_PAGE6_Label4, word_temp.noun);
		else if(line_index == 3) label_set_static_text(UI_WIDGET_PAGE6_Label5, word_temp.noun);
		line_index++;
	}
	//动词
	if(word_ui_data.verb[0] != '\0')
	{
		if(line_index == 0) label_set_static_text(UI_WIDGET_PAGE6_Label2, word_temp.verb);
		else if(line_index == 1) label_set_static_text(UI_WIDGET_PAGE6_Label3, word_temp.verb);
		else if(line_index == 2) label_set_static_text(UI_WIDGET_PAGE6_Label4, word_temp.verb);
		else if(line_index == 3) label_set_static_text(UI_WIDGET_PAGE6_Label5, word_temp.verb);
		line_index++;
	}
	//形容词
	if(word_ui_data.adj[0] != '\0')
	{
		if(line_index == 0) label_set_static_text(UI_WIDGET_PAGE6_Label2, word_temp.adj);
		else if(line_index == 1) label_set_static_text(UI_WIDGET_PAGE6_Label3, word_temp.adj);
		else if(line_index == 2) label_set_static_text(UI_WIDGET_PAGE6_Label4, word_temp.adj);
		else if(line_index == 3) label_set_static_text(UI_WIDGET_PAGE6_Label5, word_temp.adj);
		line_index++;
	}
	//副词
	if(word_ui_data.adv[0] != '\0')
	{
		if(line_index == 0) label_set_static_text(UI_WIDGET_PAGE6_Label2, word_temp.adv);
		else if(line_index == 1) label_set_static_text(UI_WIDGET_PAGE6_Label3, word_temp.adv);
		else if(line_index == 2) label_set_static_text(UI_WIDGET_PAGE6_Label4, word_temp.adv);
		else if(line_index == 3) label_set_static_text(UI_WIDGET_PAGE6_Label5, word_temp.adv);
		line_index++;
	}
}

void ui_page6_on_page_open(uint8_t page) {
	ui_page6_refresh();
}

/**
 * @brief ???????????
 * @param millisecond   ????????????Â¦Ã ms
 * @param count  ??????
 */
void ui_page6_on_timer(uint32_t millisecond, uint32_t count) {

	static uint32_t tick_start = 0;
	tick_start++;
	
	if(tick_start>1300)
	{
		tick_start = 0;
		gui_context_open_page(UI_PAGE_MAIN);
		word_flag = 0;
	}
	
}

/**
 * @brief ???????????????
 * @param button   ?????????
 * @param type     ???????????
 */
void ui_page6_on_button_touch_event(button_t *button, touch_type_e type) {

}

/**
 * @brief ????????????
 * @param progress  ????????????
 * @param val       ?????
 */
void ui_page6_on_progress_changed(progress_t *progress, uint16_t val) {

}

/**
 * @brief ?????????????????
 * @param animation  ??????????
 */
void ui_page6_on_animation_play_end(animation_t *animation) {

}
