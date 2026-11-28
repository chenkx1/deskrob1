/*
 * SDL_event.c
 * 触摸事件轮询与消息分发
 */
#include <stdlib.h>
#include "event/event.h"
#include "context/message.h"
#include "UI_Task.h"
#include "other_app.h"

// 滑动手势缓存
uint8_t g_touch_move = 0;

// 外部触摸接口 (CST816T)
extern uint8_t tp_get_gesture(uint16_t *x, uint16_t *y);
extern void cst816t_init(void);

/**
 * @brief 事件模块初始化
 * @return 初始化结果
 */
bool event_init(void)
{
#if TP_DEBUG
    printf("init event:RTP\r\n");
#endif
    cst816t_init();
    return true;
}

/**
 * @brief 事件模块反初始化(预留接口)
 */
void event_deinit(void)
{

}

/**
 * @brief 触摸事件轮询，封装为统一消息队列
 * @return 有事件返回true，无事件返回false
 */
bool event_poll(void)
{
    uint16_t x[2] = {0}, y[2] = {0};
    uint8_t ret = 0;
    static uint32_t tick10ms = 0;

    // 10ms 轮询一次触摸状态
    if (HAL_GetTick() - tick10ms > 10)
    {
        tick10ms = HAL_GetTick();
        ret = tp_get_gesture(x, y);
    }

    // 无触摸事件直接返回
    if (ret == 0)
    {
        return false;
    }

    ui_standby_note_activity();

    msg_t m = {E_MSG_TYPE_TOUCHEVENT, E_TOUCH_DOWN, MAKEDWORD(x[0], y[0])};

    if (ret == 1)
    {
        // 手指按下
        m.param1 = E_TOUCH_DOWN;
#if TP_DEBUG
        printf("sdldown-->d:%d,%d\r\n", x[0], y[0]);
#endif
    }
    else if (ret > 7)
    {
        // 滑动事件
        m.param1 = E_TOUCH_MOVE;
#if TP_DEBUG
        printf("sdlmove-->m:%d,%d\r\n", x[0], y[0]);
#endif
    }
    else if (ret >= 2 && ret <= 6)
    {
        // 手指抬起 / 手势抬起
        m.param1 = E_TOUCH_UP;
        g_touch_move = ret;
#if TP_DEBUG
        printf("sdlup-->u:%d,%d\r\n", x[0], y[0]);
#endif
    }

    // 写入消息队列
    message_enqueue(&m);
    return true;
}