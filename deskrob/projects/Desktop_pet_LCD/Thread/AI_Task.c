#include "AI_Task.h"
#include "Gimbal_Task.h"
#include "app_msg.h"
#include "AI_module.h"
#include "log.h"
#include <drv/tick.h>
#define AI_TASK_PRIORITY 3
#define AI_TASK_STACK_SIZE (8 * 1024)

/* 语音命令去重冷却(ms)：模组会对同一命令短时重复上报
 * (TTS播报被麦克风回拾再识别/识别与应答各报一次)，冷却内只执行一次 */
#define ASR_CMD_COOLDOWN_MS  2000
static uint64_t last_cmd_ms;
static char last_cmd[32];

k_task_handle_t ai_task_handle;

static char AT_CMD[64];
static char command_rx[32];
static char switch_city[32];
static char city_pinyin[32] = "hangzhou\r\n";

static uint8_t audio_work_status = 1; 

//添加新的AT指令，获取更加丰富的信息

/* 串口行重组缓冲：AI模组数据按字节流到达，若按块直接解析，一行可能被拆到
 * 两次读取里，导致命令丢失或城市名被截断(切换定位偶发失败的根因)，
 * 须逐字节重组为完整行后再解析 */
#define AI_LINE_BUF_SIZE  192
#define AI_LINE_FLUSH_MS  100
static char     line_buf[AI_LINE_BUF_SIZE];
static uint16_t line_len = 0;
static uint64_t last_rx_ms = 0;

volatile uint16_t tick_count;
volatile uint8_t word_flag = 0;

/* 贝叶斯只分类意图，城市名需从命令文本中单独截取。
 * 以"切换定位到"为锚点取其后内容，兼容ASR漏识别"到"字的情况 */
static int asr_extract_city(const char *cmd, char *city_out, size_t out_size)
{
	const char *prefix = "切换定位到";
	const char *p = strstr(cmd, prefix);
	if(p == NULL) {
		prefix = "切换定位";
		p = strstr(cmd, prefix);
	}
	if(p == NULL) return 0;

	const char *city_start = p + strlen(prefix);
	size_t city_len = strlen(city_start);

	/* 兜底去尾部句号(parse_asr_command正常已在句号前截断) */
	if(city_len >= 3 && memcmp(city_start + city_len - 3, "\xE3\x80\x82", 3) == 0) {
		city_len -= 3;							// 去掉中文句号
	} else if(city_len > 0 && city_start[city_len - 1] == '.') {
		city_len--;								// 去掉英文句号
	}

	if(city_len == 0) return 0;
	if(city_len >= out_size) {
		city_len = out_size - 1;				// 限制长度，防止溢出
	}
	memcpy(city_out, city_start, city_len);
	city_out[city_len] = '\0';
	return 1;
}

/* 语音恢复延时(ms)：行为指令期间关闭语音对话，防止模组TTS播报/回拾干扰执行。
 * 云台40°走位最坏约2.2秒(快速档6°+慢速档34°@16°/s)，取3秒保证动作完成后
 * 再恢复；即使执行异常也能兜底恢复，不会永久关闭语音 */
#define AUDIO_REOPEN_DELAY_MS  4000
static uint64_t audio_close_ms;

//关闭语音对话功能
void close_audio(void)
{
	sprintf(AT_CMD,"AT+MUTE\r\n");  //关闭音量
	AI_send(AT_CMD, strlen(AT_CMD));
	audio_work_status = 0;
	audio_close_ms = csi_tick_get_ms();	//记录关闭时刻，任务循环中定时恢复
}

//开启语音对话功能
void open_audio(void)
{
	sprintf(AT_CMD,"AT+UNMUTE\r\n");
	AI_send(AT_CMD, strlen(AT_CMD));
	audio_work_status = 1;
}

/* 处理一条完整的AI模组数据行(已去掉\r\n) */
static void ai_process_line(char *line)
{
	uint8_t ret = 0;
		
	uint8_t voice_flag = recognize(line);
	if(voice_flag == 2 || voice_flag == 3)
	{
		app_msg_t msg = { .type = APP_MSG_VOICE_LOCK };
		msg.data.locked = 1;
		app_msg_send(&msg);
		LOG_INFO("锁定陀螺仪");
	}
	else if(voice_flag == 1)
	{
		app_msg_t msg = { .type = APP_MSG_VOICE_LOCK };
		msg.data.locked = 0;
		app_msg_send(&msg);
		LOG_INFO("陀螺仪解锁");
		open_audio();
	}
	
	//解析词典数据：AT+DICT查询回复，缓冲须与函数内strncpy的DICT_MAX_LEN一致，
	{
		app_msg_t msg_r;
		int dict_res = parse_dict_info(line, 
										msg_r.data.word_data.word,
										msg_r.data.word_data.noun,
										msg_r.data.word_data.verb,
										msg_r.data.word_data.adj,
										msg_r.data.word_data.adv);
		if(dict_res == 1)
		{	
			open_audio();
			LOG_INFO("得到单词的信息");
			app_msg_t msg;
			msg.type = APP_MSG_WORD;
			msg.data.word_data = msg_r.data.word_data;
			app_msg_send(&msg);
			word_flag = 1;
		}
		else if(dict_res == 0)
		{
			close_audio();
		}
	}

	//解析天气数据：成功则按值拷贝入队，UI 侧缓存后刷新显示
	{
		SeniverseData_t weather;
		ret = parse_seniverse(line, &weather);
		if(ret == 1)
		{
			weather.status = 1;
			app_msg_t msg = { .type = APP_MSG_WEATHER_UPDATE };
			msg.data.weather = weather;
			app_msg_send(&msg);
		}
	}

	//解析时间数据：成功则按值拷贝入队
	{
		time_data_t tm;
		ret = parse_time_line(line, &tm);
		if(ret == 1)
		{
			app_msg_t msg = { .type = APP_MSG_TIME_UPDATE };
			msg.data.time = tm;
			app_msg_send(&msg);
		}
	}

	if(word_flag == 0)
	{
	ret = parse_asr_command(line, command_rx);
	if(ret == 1)
	{
		/* 命令去重：冷却期内相同命令只执行一次，过滤重复上报 */
		uint64_t now_ms = csi_tick_get_ms();
		if ((now_ms - last_cmd_ms) < ASR_CMD_COOLDOWN_MS
			&& strcmp(command_rx, last_cmd) == 0) {
			ret = 0;
		} else {
			last_cmd_ms = now_ms;
			strncpy(last_cmd, command_rx, sizeof(last_cmd) - 1);
			last_cmd[sizeof(last_cmd) - 1] = '\0';
		}
	}
	if(ret == 1)
	{		
		/* 朴素贝叶斯意图分类：关键词命中+对数概率打分，
		 * 替代原cmd_table精确匹配，ASR措辞略有出入也能命中 */
		CmdIntent intent = nb_predict(command_rx);
		app_msg_t msg;

		/* 转向命令须先入队TURN再入队INTERACT：
		 * UI按序处理，INTERACT触发表情切换时才读得到最新的转向值，
		 * 否则读到旧值NO_TURN，转向表情永远慢一拍播不出来 */
		if(intent == CMD_TURN_LEFT || intent == CMD_TURN_RIGHT)
		{ 
			msg.type = APP_MSG_TURN;
			msg.data.turn_data = (intent == CMD_TURN_LEFT) ? TURN_LEFT_GIF : TURN_RIGHT_GIF;
			app_msg_send(&msg);
		}
		
		//这里添加情绪信息入队列（情绪信息，去看根据说话人语言数据进行分析）
		switch(intent)
		{
			case CMD_SMILE: //笑
				msg.type = APP_MSG_EXPRESSION_CHANGE;
				msg.data.expression_data = EXPRESSION_SMILE;
				app_msg_send(&msg);
			break;
			default:
			break;
		}

		/* 语音命中等同交互唤醒：无条件唤醒待机+表情切换 */
		msg.type = APP_MSG_INTERACT;
		app_msg_send(&msg);
		
		// 一些行为指令
		switch(intent)
		{
			//对应分类与关键词表在AI_module.c中
			case CMD_TURN_LEFT:
				close_audio();
				gimbal_target_add_angle(PWM_CH_PAN, -40);//左
				break;
			case CMD_TURN_RIGHT:
				close_audio();
				gimbal_target_add_angle(PWM_CH_PAN, 40);//右
				break;
			case CMD_LOOK_UP:
				close_audio();
				gimbal_target_add_angle(PWM_CH_TILT, -10);//上
				break;
			case CMD_LOOK_DOWN:
				close_audio();
				gimbal_target_add_angle(PWM_CH_TILT, 10);//下
				break;
			case CMD_HOME_PAGE:
				close_audio();
				LOG_INFO("已经切换到主页面");
				msg.type = APP_MSG_OPEN_PAGE;
				msg.data.page = 0;
				app_msg_send(&msg);
				break;
			case CMD_WEATHER_PAGE:
				close_audio();
				LOG_INFO("已经切换到天气页面");
				msg.type = APP_MSG_OPEN_PAGE;
				msg.data.page = 1;
				app_msg_send(&msg);
				break;
			case CMD_TIME_PAGE:
				close_audio();
				LOG_INFO("已经切换到时钟页面");
				msg.type = APP_MSG_OPEN_PAGE;
				msg.data.page = 2;
				app_msg_send(&msg);
				break;
			case CMD_GAME_PAGE:
				close_audio();
				LOG_INFO("已经切换到游戏页面");
				msg.type = APP_MSG_OPEN_PAGE;
				msg.data.page = 3;
				app_msg_send(&msg);
				break;
			case CMD_PTZ_PAGE:
				close_audio();
				LOG_INFO("已经切换到云台稳定页面");
				msg.type = APP_MSG_OPEN_PAGE;
				msg.data.page = 4;
				app_msg_send(&msg);
				break;
			case CMD_VOL_UP:
				sprintf(AT_CMD,"AT+VOLUP\r\n");
				AI_send(AT_CMD, strlen(AT_CMD));
				break;
			case CMD_VOL_DOWN:
				sprintf(AT_CMD,"AT+VOLDOWN\r\n");
				AI_send(AT_CMD, strlen(AT_CMD));
				break;
			case CMD_WORD:
				LOG_INFO("现在是查询单词命令");
				char word_r[WORD_BUF_SIZE];
				get_first_english_word(command_rx,word_r);
				sprintf(AT_CMD,"AT+DICT=%s\r\n",word_r);
				LOG_INFO("发送的指令：%s",AT_CMD);
				AI_send(AT_CMD, strlen(AT_CMD));
				break;
				
			case CMD_SWITCH_LOC:
				if(asr_extract_city(command_rx, switch_city, sizeof(switch_city))
				   && get_city_ID(switch_city, city_pinyin) != -1)
				{
					close_audio();
					LOG_INFO("City pingin : %s", city_pinyin);
					/* 切城成功：通知 UI 刷新天气页 */
					msg.type = APP_MSG_CITY_CHANGED;
					app_msg_send(&msg);
				}
				break;
			case CMD_UNKNOWN:
				LOG_DEBUG("解析数据,未知指令：%s", command_rx);
				break;
			default:
				LOG_WARN("未识别到命令，或命令不匹配");
				LOG_DEBUG("解析数据：%s", command_rx);
				break;
		}
	}
	}
	memset(command_rx, 0, sizeof(command_rx));
}


static void ai_task_fun(void *arg)
{	
	uint16_t len;
	open_audio();
	while(1)
	{		
		// 发送获取天气数据的AT指令
		static uint16_t count = 0;
		uint8_t cur_page = ui_get_current_page();
		if(cur_page == 1 )// 天气页面大概4秒获取一次天气数据
		{
			tick_count = 80;
		}
		else if(cur_page == 2)// 时间只在时间页面进行获取
		{
			tick_count = 20;
		}
		else //不在则10秒获取天气
		{
			tick_count = 200;
		}
		count ++;
		if(count >= tick_count)
		{
			if(cur_page == 4) {
				/* 云台稳定页面：不获取温度和时间 */
				count = 0;
			}
			else if(cur_page == 2)//只有在时间页面才通过AT指令更新时间
			{
				sprintf(AT_CMD,"AT+TIME?\r\n");
				AI_send(AT_CMD, strlen(AT_CMD));
			}
			else {
				sprintf(AT_CMD,"AT+SENIVERSE=%s" ,city_pinyin);
				AI_send(AT_CMD, strlen(AT_CMD));
			}
			count = 0;
			memset(AT_CMD,0,sizeof(AT_CMD));//清除命令，防止后面干扰
		}
		
		// 从环形缓冲区读取串口3数据：逐字节重组为完整行后再解析，
		// 避免一行被拆到两次读取造成命令丢失/城市名截断
		uint8_t rx_buf[128];
		len = AI_read(rx_buf, sizeof(rx_buf));
	
		if (len > 0) 
		{
			last_rx_ms = csi_tick_get_ms();
			for (uint16_t k = 0; k < len; k++) {
				char c = (char)rx_buf[k];
				if (c == '\r' || c == '\n') {
					if (line_len > 0) {
						line_buf[line_len] = '\0';
						ai_process_line(line_buf);
						line_len = 0;
					}
				} else if (line_len < sizeof(line_buf) - 1) {
					line_buf[line_len++] = c;
				} else {
					line_len = 0;   /* 行超长：丢弃本行重新组包 */
				}
			}
		} else if (line_len > 0
		           && (csi_tick_get_ms() - last_rx_ms) >= AI_LINE_FLUSH_MS) {
			/* 超时兜底：数据流无换行符结尾，静默超过阈值按完整行处理 */
			line_buf[line_len] = '\0';
			ai_process_line(line_buf);
			line_len = 0;
		}
		csi_kernel_delay_ms(50);
	}
}


void AI_Task_Create(void)
{
	AI_module_init();
	nb_init();	//初始化朴素贝叶斯分类器训练集
	
	csi_kernel_task_new((k_task_entry_t)ai_task_fun,
						"ai_task_fun",
                        NULL, 
						AI_TASK_PRIORITY, 
						0, 				//时间片长度，当前没有使用(直接0就可以)
						NULL, 			//可以指定一个存储空间作为栈空间，或者直接写栈大小()
						AI_TASK_STACK_SIZE, 
						&ai_task_handle);
}
