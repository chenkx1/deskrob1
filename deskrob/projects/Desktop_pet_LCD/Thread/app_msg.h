#ifndef _APP_MSG_H_
#define _APP_MSG_H_

#include <stdint.h>
#include "csi_kernel.h"
#include "AI_module.h"
#include "infrared.h"

/*
 * 应用层消息协议：
 * - 离散事件(敲击/滑动/语音切页)按值拷贝进 app_msgq，消费者为 UI_Task
 * - 消息体禁止携带指针，确保生命周期安全
 */
typedef enum {
    APP_MSG_TAP_SINGLE,      /* 单击(敲击) */
    APP_MSG_TAP_DOUBLE,      /* 双击(仅待机中响应) */
    APP_MSG_INTERACT,        /* 语音交互命中：无条件唤醒+表情切换 */
    APP_MSG_SWIPE_LEFT,      /* 左滑：循环下一页 */
    APP_MSG_SWIPE_RIGHT,     /* 右滑：循环上一页 */
    APP_MSG_OPEN_PAGE,       /* 指定跳页，data.page */
    APP_MSG_WEATHER_UPDATE,  /* 天气数据按值拷贝，data.weather */
    APP_MSG_TIME_UPDATE,     /* 时间数据按值拷贝，data.time */
    APP_MSG_CITY_CHANGED,    /* 切城成功，请求刷新天气页 */
    APP_MSG_VOICE_LOCK,      /* 语音锁定/解锁敲击切页，data.locked */
	APP_MSG_INFRARED_UPDATE, /* 红外数据按值拷贝 */
	APP_MSG_TURN,            /* 转向表情数据，data.turn_data */
	APP_MSG_EXPRESSION_CHANGE,/* 情绪表情切换 */
	APP_MSG_WORD,             /* 查询单词 */
} app_msg_type_e;

typedef struct {
    app_msg_type_e type;
    union {
        uint8_t         	page;
        uint8_t         	locked;
        SeniverseData_t 	weather;
        time_data_t     	time;
		coordinate_t    	coordinate;
		turn_data_t         turn_data;
		expression_data_t   expression_data;
		word_data_t         word_data;
    } data;
} app_msg_t;

/* 创建消息队列，须在 csi_kernel_init() 之后、任务创建前调用 */
void app_msg_init(void);

/* 生产者发送封装：非阻塞，队列满则丢弃并告警 */
k_status_t app_msg_send(const app_msg_t *msg);

/* 消费者：UI_Task 在 gui_context_run() 之后非阻塞排空并分发 */
void app_msg_pump(void);

/* 数据缓存只读访问器(出参拷贝)，供页面逻辑读取 */
void app_msg_get_weather(SeniverseData_t *out);
void app_msg_get_time(time_data_t *out);
void app_msg_get_coonrdinate(coordinate_t *out);
void app_msg_get_word(word_data_t *out);
/* 转向值读后即清为NO_TURN，避免残留让后续点按误播转向动画 */
void app_msg_get_turn(turn_data_t *out);

/* UI 状态只读访问器，供其他任务读取 */
uint8_t ui_get_current_page(void);
uint8_t ui_is_page_switch_blocked(void);

/* 页面切换锁写接口，仅允许 UI_Task 上下文调用 */
void ui_set_page_switch_blocked(uint8_t blocked);

#endif /* _APP_MSG_H_ */
