/*
 * app_msg.c
 *
 * 应用层消息队列：离散事件值拷贝通信
 * - 生产者：weak_up_task(敲击)、触摸回调(滑动)、AI_Task(语音/天气/时间)
 * - 消费者：UI_Task，在 gui_context_run() 之后非阻塞排空，
 *   确保控件遍历完成后再执行 gui_context_open_page 等 UI 操作
 */
#include "app_msg.h"
#include "context/guicontext.h"
#include "logic/main.h"
#include "logic/page3.h"
#include "logic/page6.h"
#include "log.h"
#include <string.h>

#define APP_MSGQ_DEPTH  10   /* 队列深度，满则丢弃最新事件 */
#define APP_PAGE_NUM    5    /* 页面总数：main + page1~page4 */

static k_msgq_handle_t s_app_msgq = NULL;

/* 天气/时间数据缓存：仅 UI_Task 写入，读取方经出参拷贝 */
static SeniverseData_t s_weather;
static time_data_t     s_time;
static coordinate_t    s_coordinate;
static turn_data_t     s_tern;
static word_data_t     s_word;

/* 页面切换锁状态：仅 UI_Task 写入，其他任务只读 */
static volatile uint8_t s_page_switch_blocked = 0;

/* 滑动切页映射表，保持与原手势行为一致 */


void app_msg_init(void)
{
    memset(&s_weather, 0, sizeof(s_weather));
    memset(&s_time, 0, sizeof(s_time));

    s_app_msgq = csi_kernel_msgq_new(APP_MSGQ_DEPTH, sizeof(app_msg_t));
    if (s_app_msgq == NULL) {
        LOG_ERROR("app_msgq create failed");
    }
}


k_status_t app_msg_send(const app_msg_t *msg)
{
    k_status_t ret = -1;

    if (s_app_msgq != NULL && msg != NULL) {
        /* 非阻塞投递：timeout=0，队列满则丢弃离散事件 */
        ret = csi_kernel_msgq_put(s_app_msgq, msg, 0, 0);
        if (ret != 0) {
            LOG_WARN("app_msgq full, drop msg type=%d", (int)msg->type);
        }
    }
    return ret;
}


/* 仅用于无屏幕实验：保存页号和数据，把事件输出到电脑。 */
static uint8_t test_page = 0;
static unsigned ir_frames = 0;
static void ui_dispatch(const app_msg_t *msg)
{
    switch (msg->type) {
    case APP_MSG_TAP_SINGLE:
        LOG_INFO("[MSG] TAP_SINGLE");
        break;
    case APP_MSG_TAP_DOUBLE:
        LOG_INFO("[MSG] TAP_DOUBLE");
        break;
    case APP_MSG_INFRARED_UPDATE:
        s_coordinate = msg->data.coordinate;
        LOG_INFO("[IR] sample=%u valid=%u x=%d y=%d", ++ir_frames,
                 (unsigned)s_coordinate.head_flag,
                 (int)s_coordinate.x, (int)s_coordinate.y);
        break;
    case APP_MSG_OPEN_PAGE:
        test_page = msg->data.page;
        LOG_INFO("[MSG] OPEN_PAGE=%u", test_page);
        break;
    case APP_MSG_WEATHER_UPDATE:
        s_weather = msg->data.weather;
        LOG_INFO("[MSG] WEATHER");
        break;
    case APP_MSG_TIME_UPDATE:
        s_time = msg->data.time;
        LOG_INFO("[MSG] TIME");
        break;
    case APP_MSG_VOICE_LOCK:
        s_page_switch_blocked = msg->data.locked ? 1 : 0;
        LOG_INFO("[MSG] VOICE_LOCK=%u", s_page_switch_blocked);
        break;
    case APP_MSG_INTERACT:
        LOG_INFO("[MSG] INTERACT");
        break;
    case APP_MSG_WORD:
        s_word = msg->data.word_data;
        LOG_INFO("[MSG] WORD");
        break;
    default:
        LOG_INFO("[MSG] type=%d", (int)msg->type);
        break;
    }
}

void app_msg_pump(void)
{
    app_msg_t msg;

    if (s_app_msgq == NULL) {
        return;
    }
    while (csi_kernel_msgq_get(s_app_msgq, &msg, 0) == 0) {
        ui_dispatch(&msg);
    }
}


void app_msg_get_weather(SeniverseData_t *out)
{
    if (out != NULL) {
        *out = s_weather;
    }
}


void app_msg_get_time(time_data_t *out)
{
    if (out != NULL) {
        *out = s_time;
    }
}

void app_msg_get_coonrdinate(coordinate_t *out)
{
	 if (out != NULL) {
        *out = s_coordinate;
    }
}

void app_msg_get_turn(turn_data_t *out)
{
	 if (out != NULL) {
        /* 读后即清：避免残留转向值让后续点按误播转向动画 */
        *out = s_tern;
        s_tern = NO_TURN;
    }
}

void app_msg_get_word(word_data_t *out)
{
	 if (out != NULL) {
        *out = s_word;
		memset(&s_word,0,sizeof(s_word));
    }
}


uint8_t ui_get_current_page(void)
{
    return test_page;  /* 无屏幕实验不调用 GUI */
}


uint8_t ui_is_page_switch_blocked(void)
{
    return s_page_switch_blocked;
}


void ui_set_page_switch_blocked(uint8_t blocked)
{
    s_page_switch_blocked = blocked ? 1 : 0;
    LOG_DEBUG("page_switch_blocked: %d", s_page_switch_blocked);
}
