#ifndef _LOG_H_
#define _LOG_H_

#include <stdio.h>

/*
 * 日志级别定义（数值越大越详细）
 * LOG_LEVEL 可以在编译时通过 -DLOG_LEVEL=N 覆盖
 *
 *   0 = LOG_ERROR   — 仅错误
 *   1 = LOG_WARN    — 错误 + 警告
 *   2 = LOG_INFO    — 错误 + 警告 + 信息
 *   3 = LOG_DEBUG   — 全部（含调试）
 */
#ifndef LOG_LEVEL
    #define LOG_LEVEL 3
#endif

/* ---- 级别判断 ---- */
#if LOG_LEVEL >= 0
    #define LOG_ERROR(fmt, ...)  printf("[ERR] " fmt "\r\n", ##__VA_ARGS__)
#else
    #define LOG_ERROR(fmt, ...)  ((void)0)
#endif

#if LOG_LEVEL >= 1
    #define LOG_WARN(fmt, ...)   printf("[WARN] " fmt "\r\n", ##__VA_ARGS__)
#else
    #define LOG_WARN(fmt, ...)   ((void)0)
#endif

#if LOG_LEVEL >= 2
    #define LOG_INFO(fmt, ...)   printf("[INFO] " fmt "\r\n", ##__VA_ARGS__)
#else
    #define LOG_INFO(fmt, ...)   ((void)0)
#endif

#if LOG_LEVEL >= 3
    #define LOG_DEBUG(fmt, ...)  printf("[DBG] " fmt "\r\n", ##__VA_ARGS__)
#else
    #define LOG_DEBUG(fmt, ...)  ((void)0)
#endif

#endif /* _LOG_H_ */
