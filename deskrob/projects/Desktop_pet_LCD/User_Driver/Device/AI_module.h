#ifndef __AI_MODULE_H
#define __AI_MODULE_H

#include <stdint.h>
#include "u_uart.h"

/*============================================================
 * 语音命令识别与AI模组通信统一头文件
 * 包含：朴素贝叶斯命令分类 + AI模组串口收发 + 数据行解析
 *============================================================*/

/* ---------------- 朴素贝叶斯命令分类 ---------------- */

// 命令枚举，和 cmd_table 一一对应
typedef enum
{
    CMD_TURN_LEFT,          // 0 左转
    CMD_TURN_RIGHT,         // 1 右转
    CMD_LOOK_UP,            // 2 抬头
    CMD_LOOK_DOWN,          // 3 低头
    CMD_HOME_PAGE,          // 4 切换到主页面
    CMD_WEATHER_PAGE,       // 5 切换到天气页面
    CMD_TIME_PAGE,           // 6 切换到时间页面
    CMD_GAME_PAGE,           // 7 切换到游戏页面
    CMD_PTZ_PAGE,            // 8 切换到云台页面
    CMD_VOL_UP,              // 9 提高音量
    CMD_VOL_DOWN,            //10 降低音量
    CMD_SMILE,               //11 笑一下
    CMD_DANCE,               //12 跳舞
    CMD_WORD,                //13 查单词
    CMD_SWITCH_LOC,          //14 切换定位到
    CMD_UNKNOWN
} CmdIntent;

#define CMD_CLASS_COUNT     15
#define MAX_KEYWORDS        48

// 关键词结构体
typedef struct
{
    const char *str;
}KeyWord;

// 贝叶斯分类结构体
typedef struct
{
    uint32_t hit_cnt[MAX_KEYWORDS];
    uint32_t total_key_num;
    uint32_t sample_count;
}BayesClass;

CmdIntent nb_predict(char *input);
void nb_init(void);

/* ---------------- AI模组数据结构 ---------------- */

typedef struct {
	uint8_t status;        // 0：未获取到数据  1：获取到天气数据
    char weather[16];      // 天气描述（如 "Sunny"）
    int temperature;       // 温度数值
    char temp_unit;        // 'C' 或 'F'
    int weather_code;      // 新增：天气码（整数）
} SeniverseData_t;

typedef struct {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    char weekday[16];   // 存放 "Tuesday" 等字符串
} time_data_t;

typedef enum {
	NO_TURN,
	TURN_LEFT_GIF,
	TURN_RIGHT_GIF,
} turn_data_t;

// 表情枚举
typedef enum {
	EXPRESSION_NONE,
	EXPRESSION_SMILE,
	TURN_RIGHT_SAD,
} expression_data_t;


#define WORD_BUF_SIZE 128
#define DICT_MAX_LEN 128
typedef struct{
	char word[DICT_MAX_LEN];
	char noun[DICT_MAX_LEN];
	char verb[DICT_MAX_LEN];
	char adj[DICT_MAX_LEN];
	char adv[DICT_MAX_LEN];
}word_data_t;



/* ---------------- AI模组接口 ---------------- */

void AI_module_init(void);
void AI_send(const void *data, uint32_t size);
uint16_t AI_read(void *data, uint16_t size);
int parse_seniverse(const char *src, SeniverseData_t *out);
int parse_asr_command(const char *input, char *out_buf);
int get_city_ID(const char *city,char *city_str);
int parse_time_line(const char *buf, time_data_t *data);
int recognize(const char *str);

int get_first_english_word(const char *input, char out[]);
int parse_dict_info(const char *data, char *word, char *noun, char *verb,char *adj, char *adv);

#endif
