#include "AI_module.h"
#include <string.h>
#include <math.h>
#include <stdio.h>
#include <ctype.h>

/*============================================================
 * 语音命令识别与AI模组通信统一实现
 * 第一部分：朴素贝叶斯命令分类
 * 第二部分：AI模组串口收发与数据行解析(原AI_module.c)
 *============================================================*/

/* ==================== 朴素贝叶斯命令分类 ==================== */

// 原始命令表
const char *cmd_table[] = {
    "左转",
    "右转",
    "抬头",
    "低头",
    "切换到主页面",
    "切换到天气页面",
    "切换到时间页面",
    "切换到游戏页面",
    "切换到云台页面",
    "提高音量",
    "降低音量",
    "笑一下",
    "跳个舞",
    "查询单词",
    "切换定位到",
};

// 拆分所有独立关键词
const KeyWord keyword_list[MAX_KEYWORDS] =
    {
        //左转
        {"左转"},

        //右转
        {"右转"},

        //抬头
        {"抬头"},

        //低头
        {"低头"},

        //切换到主页面
        {"主页面"},

        //切换到天气页面
        {"天气页面"},
        {"看天气"},
        {"看看天气"},
        {"天气"},

        //切换到时间
        {"时间页面"},
        {"时间"},

        //切换到游戏页面
        {"游戏页面"},
		{"玩游戏"},

        //切换到云台页面
        {"云台页面"},

        //音量控制
        {"音量"},
        {"声音"},

        //切换定位到
        {"切换定位"},

        {"页面"},
        {"音量"},
        {"定位"},

        //疑问词
        {"什么"},

        //趣味交互
        {"笑一下"},
        {"很开心"},
        {"很高兴"},

        {"跳个舞"},

        //控制词
        {"提高"},
        {"增加"},
        {"降低"},
        {"减小"},

        //查单词
        {"单词"},
        {"意思"},
        {"含义"}
};
// 总关键词数量
static const int kw_total = 32;

/**
 * 泛用词下标集合：这些词不参与贝叶斯打分，只做辅助，防止单泛用词乱识别
 * 对照 keyword_list 数下标，从0开始
 */
static const int stop_word_idx[] = {
    14, //音量
    15, //声音
    17, //页面
    18, //音量(重复词)
    19, //定位
    20, //什么
};
#define STOP_WORD_CNT (int)(sizeof(stop_word_idx) / sizeof(int))

static BayesClass bayes[CMD_CLASS_COUNT];

// 判断某个关键词id是否是泛用词
static int is_stop_word(int kid)
{
    for (int i = 0; i < STOP_WORD_CNT; i++)
    {
        if (stop_word_idx[i] == kid)
            return 1;
    }
    return 0;
}

// 获取关键词下标，找不到返回 -1
static int keyword_index(char *in)
{
    for (int i = 0; i < kw_total; i++)
    {
        if (strstr(in, keyword_list[i].str) != NULL)
        {
            return i;
        }
    }
    return -1;
}

// 初始化训练集
void nb_init(void)
{
    memset(bayes, 0, sizeof(bayes));

    /* 0‑左转 */
    bayes[CMD_TURN_LEFT].hit_cnt[keyword_index("左转")]++;
    bayes[CMD_TURN_LEFT].total_key_num = 1;
    bayes[CMD_TURN_LEFT].sample_count = 3;

    /* 1‑右转 */
    bayes[CMD_TURN_RIGHT].hit_cnt[keyword_index("右转")]++;
    bayes[CMD_TURN_RIGHT].total_key_num = 1;
    bayes[CMD_TURN_RIGHT].sample_count = 3;

    /* 2‑抬头 */
    bayes[CMD_LOOK_UP].hit_cnt[keyword_index("抬头")]++;
    bayes[CMD_LOOK_UP].total_key_num = 1;
    bayes[CMD_LOOK_UP].sample_count = 3;

    /*3‑低头*/
    bayes[CMD_LOOK_DOWN].hit_cnt[keyword_index("低头")]++;
    bayes[CMD_LOOK_DOWN].total_key_num = 1;
    bayes[CMD_LOOK_DOWN].sample_count = 3;

    /*4‑主页面*/
    bayes[CMD_HOME_PAGE].hit_cnt[keyword_index("主页面")]++;
    bayes[CMD_HOME_PAGE].total_key_num = 1;
    bayes[CMD_HOME_PAGE].sample_count = 3;

    /*5‑天气页面*/
    bayes[CMD_WEATHER_PAGE].hit_cnt[keyword_index("什么")]++;
    bayes[CMD_WEATHER_PAGE].hit_cnt[keyword_index("天气")]++;
    bayes[CMD_WEATHER_PAGE].hit_cnt[keyword_index("天气页面")]++;
    bayes[CMD_WEATHER_PAGE].hit_cnt[keyword_index("看天气")]++;
    bayes[CMD_WEATHER_PAGE].hit_cnt[keyword_index("看看天气")]++;
    bayes[CMD_WEATHER_PAGE].total_key_num = 5;
    bayes[CMD_WEATHER_PAGE].sample_count = 3;

    /*6‑时间页面*/
    bayes[CMD_TIME_PAGE].hit_cnt[keyword_index("什么")]++;
    bayes[CMD_TIME_PAGE].hit_cnt[keyword_index("时间")]++;
    bayes[CMD_TIME_PAGE].hit_cnt[keyword_index("时间页面")]++;
    bayes[CMD_TIME_PAGE].total_key_num = 3;
    bayes[CMD_TIME_PAGE].sample_count = 3;

    /*7‑游戏页面*/
	bayes[CMD_GAME_PAGE].hit_cnt[keyword_index("玩游戏")]++;
    bayes[CMD_GAME_PAGE].hit_cnt[keyword_index("游戏页面")]++;
    bayes[CMD_GAME_PAGE].total_key_num = 2;
    bayes[CMD_GAME_PAGE].sample_count = 3;

    /*8‑云台页面*/
    bayes[CMD_PTZ_PAGE].hit_cnt[keyword_index("云台页面")]++;
    bayes[CMD_PTZ_PAGE].total_key_num = 1;
    bayes[CMD_PTZ_PAGE].sample_count = 3;

    /*9‑提高音量*/
    bayes[CMD_VOL_UP].hit_cnt[keyword_index("提高")]++;
    bayes[CMD_VOL_UP].hit_cnt[keyword_index("增加")]++;
    bayes[CMD_VOL_UP].hit_cnt[keyword_index("音量")]++;
    bayes[CMD_VOL_UP].hit_cnt[keyword_index("声音")]++;
    bayes[CMD_VOL_UP].total_key_num = 4;
    bayes[CMD_VOL_UP].sample_count = 3;

    /*10‑降低音量*/
    bayes[CMD_VOL_DOWN].hit_cnt[keyword_index("降低")]++;
    bayes[CMD_VOL_DOWN].hit_cnt[keyword_index("减小")]++;
    bayes[CMD_VOL_DOWN].hit_cnt[keyword_index("音量")]++;
    bayes[CMD_VOL_DOWN].hit_cnt[keyword_index("声音")]++;
    bayes[CMD_VOL_DOWN].total_key_num = 4;
    bayes[CMD_VOL_DOWN].sample_count = 3;

    /*11‑笑一下*/
    bayes[CMD_SMILE].hit_cnt[keyword_index("笑一下")]++;
    bayes[CMD_SMILE].hit_cnt[keyword_index("很开心")]++;
    bayes[CMD_SMILE].hit_cnt[keyword_index("很高兴")]++;
    bayes[CMD_SMILE].total_key_num = 3;
    bayes[CMD_SMILE].sample_count = 3;

    /*12‑跳个舞*/
    bayes[CMD_DANCE].hit_cnt[keyword_index("跳个舞")]++;
    bayes[CMD_DANCE].total_key_num = 1;
    bayes[CMD_DANCE].sample_count = 3;

    /*13-查单词*/
    bayes[CMD_WORD].hit_cnt[keyword_index("单词")]++;
    bayes[CMD_WORD].hit_cnt[keyword_index("什么")]++;
    bayes[CMD_WORD].hit_cnt[keyword_index("意思")]++;
    bayes[CMD_WORD].hit_cnt[keyword_index("含义")]++;
    bayes[CMD_WORD].total_key_num = 4;
    bayes[CMD_WORD].sample_count = 3;

    /*14‑切换定位到*/
    bayes[CMD_SWITCH_LOC].hit_cnt[keyword_index("切换定位")]++;
    bayes[CMD_SWITCH_LOC].total_key_num = 1;
    bayes[CMD_SWITCH_LOC].sample_count = 3;
}

CmdIntent nb_predict(char *input)
{
    int hit_buf[MAX_KEYWORDS];
    int hit_num = 0;

    // 只收集【非泛用词】，送入贝叶斯打分；泛用词直接跳过
    for (int i = 0; i < kw_total; i++)
    {
        if (strstr(input, keyword_list[i].str))
        {
            if (!is_stop_word(i))
            {
                hit_buf[hit_num++] = i;
            }
        }
    }

    // 没有有效独有关键词，直接未知
    if (hit_num == 0)
        return CMD_UNKNOWN;

    // 对数概率得分
    double score[CMD_CLASS_COUNT] = {0.0};
    int total_samples = 0;
    for (int c = 0; c < CMD_CLASS_COUNT; c++)
        total_samples += bayes[c].sample_count;

    for (int cls = 0; cls < CMD_CLASS_COUNT; cls++)
    {
        //先验概率 log(P(c))
        double prior = log((double)bayes[cls].sample_count / total_samples);
        score[cls] = prior;

        //遍历命中关键词，拉普拉斯平滑 +1
        for (int h = 0; h < hit_num; h++)
        {
            int kid = hit_buf[h];
            double p = (bayes[cls].hit_cnt[kid] + 1.0) / (bayes[cls].total_key_num + kw_total);
            score[cls] += log(p);
        }
    }

    //取最大概率类别
    double max_prob = -1e18;
    CmdIntent res = CMD_UNKNOWN;
    for (int c = 0; c < CMD_CLASS_COUNT; c++)
    {
        if (score[c] > max_prob)
        {
            max_prob = score[c];
            res = (CmdIntent)c;
        }
    }
    return res;
}


/* ==================== AI模组通信与数据解析(原AI_module.c) ==================== */

#define MAX_HANZI_BYTES  (15 * 3)
#define MAX_TEXT_LEN     (MAX_HANZI_BYTES + 1)

void AI_module_init(void)
{
	//初始化AI通信串口
	uart3_init();
}

/**
 * @brief 发送数据
 * @param data:数据  size:大小
 * */
void AI_send(const void *data, uint32_t size)
{
    csi_uart_send_async(&ai_uart3, data, size);
}

/**
 * @brief 接收数据
 * @param data:数据  size:大小
 * @retval 读取到的实际数据长度
 * */
uint16_t AI_read(void *data, uint16_t size)
{
	return uart3_read_ring_buf(data, size);
}

static const char ASR_PREFIX[] = "+ASRTEXT:";

/**
 * @brief 解析 +SENIVERSE 天气数据
 * @param src 原始字符串
 * @param out 输出结构体指针
 * @return 1=解析成功, 0=解析失败
 */
int parse_seniverse(const char *src, SeniverseData_t *out) {
    const char *p = src;

    // 检查前缀 "+SENIVERSE:"（11个字符）
    const char *prefix = "+SENIVERSE:";
    int idx = 0;
    while (idx < 11) {
        if (p[idx] != prefix[idx]) return 0;
        idx++;
    }
    p += 11;

    // 1. 跳过城市字段（不保存）
    while (*p && *p != ',') p++;
    if (*p != ',') return 0;
    p++; // 跳过逗号

    // 2. 解析天气描述（如 "Sunny"）
    int i = 0;
    while (*p && *p != ',' && i < (int)(sizeof(out->weather) - 1)) {
        out->weather[i++] = *p++;
    }
    out->weather[i] = '\0';
    if (*p != ',') return 0;
    p++; // 跳过逗号

    // 3. 解析温度（整数部分，如 "25"）
    int temp_val = 0;
    while (*p >= '0' && *p <= '9') {
        temp_val = temp_val * 10 + (*p - '0');
        p++;
    }
    if (*p == 'C' || *p == 'F') {
        out->temp_unit = *p;   // 保存单位 'C' 或 'F'
        p++;
    } else {
        return 0;  // 缺少温度单位
    }
    out->temperature = temp_val;

    // 4. 跳过温度字段后的多余字符（如小数点，若有），直到逗号
    while (*p && *p != ',') p++;
    if (*p != ',') return 0;
    p++; // 跳过逗号

    // 5. 解析天气码（数字）
    int code = 0;
    while (*p >= '0' && *p <= '9') {
        code = code * 10 + (*p - '0');
        p++;
    }
    out->weather_code = code;

    // 解析完成，忽略后续时间戳等信息，直接返回成功
    return 1;
}


/**
 * @brief 从 "+ASRTEXT:向左转。" 中提取出 "向左转"（不含句号）
 * @param input   原始字符串（例如 "+ASRTEXT:向左转。"）
 * @param out_buf 输出缓冲区，至少 MAX_TEXT_LEN 大小
 * @return true  成功提取
 * @return false 格式不匹配或超长
 */
int parse_asr_command(const char *input, char *out_buf) 
{
    const char *prefix = ASR_PREFIX;
    size_t prefix_len = strlen(prefix);
    if (strncmp(input, prefix, prefix_len) != 0) {
        return 0;  // 前缀不匹配
    }

    const char *src = input + prefix_len;
    // 优先查找中文句号，再找英文句号
    const char *end = strstr(src, "。");
    if (end == NULL) {
        end = strchr(src, '.');   // 英文句号
    }

    size_t content_len;
    if (end != NULL) {
        content_len = end - src;      // 截取到句号前
    } else {
        content_len = strlen(src);    // 无句号则取全部
    }

    // 限制最大长度（防止溢出）
    if (content_len > MAX_HANZI_BYTES) {
        content_len = MAX_HANZI_BYTES;
    }

    memcpy(out_buf, src, content_len);
    out_buf[content_len] = '\0';

    // 可选：如果提取内容为空，视为无效命令
    if (content_len == 0) {
        return 0;
    }
    return 1;
}


// 所有城市名称的 UTF-8 中文（顺序与 city_names_pinyin 完全一致）
static const char *city_names_utf8[] = {
    // 直辖市 (4个)
    "北京", "天津", "上海", "重庆",

    // 河北省 (11个)
    "石家庄", "唐山", "秦皇岛", "邯郸", "邢台",
    "保定", "张家口", "承德", "沧州", "廊坊", "衡水",

    // 山西省 (11个)
    "太原", "大同", "阳泉", "长治", "晋城",
    "朔州", "晋中", "运城", "忻州", "临汾", "吕梁",

    // 内蒙古自治区 (9个)
    "呼和浩特", "包头", "乌海", "赤峰", "通辽",
    "鄂尔多斯", "呼伦贝尔", "巴彦淖尔", "乌兰察布",

    // 辽宁省 (14个)
    "沈阳", "大连", "鞍山", "抚顺", "本溪", "丹东",
    "锦州", "营口", "阜新", "辽阳", "盘锦",
    "铁岭", "朝阳", "葫芦岛",

    // 吉林省 (8个)
    "长春", "吉林", "四平", "辽源", "通化",
    "白山", "松原", "白城",

    // 黑龙江省 (12个)
    "哈尔滨", "齐齐哈尔", "鸡西", "鹤岗", "双鸭山",
    "大庆", "伊春", "佳木斯", "七台河", "牡丹江",
    "黑河", "绥化",

    // 江苏省 (13个)
    "南京", "无锡", "徐州", "常州", "苏州", "南通",
    "连云港", "淮安", "盐城", "扬州", "镇江",
    "泰州", "宿迁",

    // 浙江省 (11个)
    "杭州", "宁波", "温州", "嘉兴", "湖州",
    "绍兴", "金华", "衢州", "舟山", "台州", "丽水",

    // 安徽省 (16个)
    "合肥", "芜湖", "蚌埠", "淮南", "马鞍山", "淮北",
    "铜陵", "安庆", "黄山", "滁州", "阜阳",
    "宿州", "六安", "亳州", "池州", "宣城",

    // 福建省 (9个)
    "福州", "厦门", "莆田", "三明", "泉州",
    "漳州", "南平", "龙岩", "宁德",

    // 江西省 (11个)
    "南昌", "景德镇", "萍乡", "九江", "新余",
    "鹰潭", "赣州", "吉安", "宜春", "抚州", "上饶",

    // 山东省 (16个)
    "济南", "青岛", "淄博", "枣庄", "东营", "烟台",
    "潍坊", "济宁", "泰安", "威海", "日照", "临沂",
    "德州", "聊城", "滨州", "菏泽",

    // 河南省 (17个)
    "郑州", "开封", "洛阳", "平顶山", "安阳",
    "鹤壁", "新乡", "焦作", "濮阳", "许昌",
    "漯河", "三门峡", "南阳", "商丘", "信阳",
    "周口", "驻马店",

    // 湖北省 (12个)
    "武汉", "黄石", "十堰", "宜昌", "襄阳",
    "鄂州", "荆门", "孝感", "荆州", "黄冈",
    "咸宁", "随州",

    // 湖南省 (13个)
    "长沙", "株洲", "湘潭", "衡阳", "邵阳",
    "岳阳", "常德", "张家界", "益阳", "郴州",
    "永州", "怀化", "娄底",

    // 广东省 (21个)
    "广州", "韶关", "深圳", "珠海", "汕头",
    "佛山", "江门", "湛江", "茂名", "肇庆",
    "惠州", "梅州", "汕尾", "河源", "阳江",
    "清远", "东莞", "中山", "潮州", "揭阳",
    "云浮",

    // 广西壮族自治区 (14个)
    "南宁", "柳州", "桂林", "梧州", "北海",
    "防城港", "钦州", "贵港", "玉林", "百色",
    "贺州", "河池", "来宾", "崇左",

    // 海南省 (4个)
    "海口", "三亚", "三沙", "儋州",

    // 四川省 (18个)
    "成都", "自贡", "攀枝花", "泸州", "德阳",
    "绵阳", "广元", "遂宁", "内江", "乐山",
    "南充", "眉山", "宜宾", "广安", "达州",
    "雅安", "巴中", "资阳",

    // 贵州省 (6个)
    "贵阳", "六盘水", "遵义", "安顺", "毕节", "铜仁",

    // 云南省 (8个)
    "昆明", "曲靖", "玉溪", "保山", "昭通",
    "丽江", "普洱", "临沧",

    // 西藏自治区 (6个)
    "拉萨", "日喀则", "昌都", "林芝", "山南", "那曲",  // 注：对应拼音 "xigaze" 映射为 "那曲"

    // 陕西省 (10个)
    "西安", "铜川", "宝鸡", "咸阳", "渭南",
    "延安", "汉中", "榆林", "安康", "商洛",

    // 甘肃省 (12个)
    "兰州", "嘉峪关", "金昌", "白银", "天水",
    "武威", "张掖", "平凉", "酒泉", "庆阳",
    "定西", "陇南",

    // 青海省 (2个)
    "西宁", "海东",

    // 宁夏回族自治区 (5个)
    "银川", "石嘴山", "吴忠", "固原", "中卫",

    // 新疆维吾尔自治区 (4个)
    "乌鲁木齐", "克拉玛依", "吐鲁番", "哈密"
};

static const char *city_names_pinyin[] = {
    // 直辖市 (4个)
    "beijing\r\n", "tianjin\r\n", "shanghai\r\n", "chongqing\r\n",

    // 河北省 (11个)
    "shijiazhuang\r\n", "tangshan\r\n", "qinhuangdao\r\n", "handan\r\n", "xingtai\r\n",
    "baoding\r\n", "zhangjiakou\r\n", "chengde\r\n", "cangzhou\r\n", "langfang\r\n", "hengshui\r\n",

    // 山西省 (11个)
    "taiyuan\r\n", "datong\r\n", "yangquan\r\n", "changzhi\r\n", "jincheng\r\n",
    "shuozhou\r\n", "jinzhong\r\n", "yuncheng\r\n", "xinzhou\r\n", "linfen\r\n", "lvliang\r\n",

    // 内蒙古自治区 (9个)
    "huhehaote\r\n", "baotou\r\n", "wuhai\r\n", "chifeng\r\n", "tongliao\r\n",
    "eerduosi\r\n", "hulunbeier\r\n", "bayannaoer\r\n", "wulanchabu\r\n",

    // 辽宁省 (14个)
    "shenyang\r\n", "dalian\r\n", "anshan\r\n", "fushun\r\n", "benxi\r\n", "dandong\r\n",
    "jinzhou\r\n", "yingkou\r\n", "fuxin\r\n", "liaoyang\r\n", "panjin\r\n",
    "tieling\r\n", "chaoyang\r\n", "huludao\r\n",

    // 吉林省 (8个)
    "changchun\r\n", "jilin\r\n", "siping\r\n", "liaoyuan\r\n", "tonghua\r\n",
    "baishan\r\n", "songyuan\r\n", "baicheng\r\n",

    // 黑龙江省 (12个)
    "haerbin\r\n", "qiqihaer\r\n", "jixi\r\n", "hegang\r\n", "shuangyashan\r\n",
    "daqing\r\n", "yichun\r\n", "jiamusi\r\n", "qitaihe\r\n", "mudanjiang\r\n",
    "heihe\r\n", "suihua\r\n",

    // 江苏省 (13个)
    "nanjing\r\n", "wuxi\r\n", "xuzhou\r\n", "changzhou\r\n", "suzhou\r\n", "nantong\r\n",
    "lianyungang\r\n", "huaian\r\n", "yancheng\r\n", "yangzhou\r\n", "zhenjiang\r\n",
    "taizhou\r\n", "suqian\r\n",

    // 浙江省 (11个)
    "hangzhou\r\n", "ningbo\r\n", "wenzhou\r\n", "jiaxing\r\n", "huzhou\r\n",
    "shaoxing\r\n", "jinhua\r\n", "quzhou\r\n", "zhoushan\r\n", "taizhou\r\n", "lishui\r\n",

    // 安徽省 (16个)
    "hefei\r\n", "wuhu\r\n", "bengbu\r\n", "huainan\r\n", "maanshan\r\n", "huaibei\r\n",
    "tongling\r\n", "anqing\r\n", "huangshan\r\n", "chuzhou\r\n", "fuyang\r\n",
    "suzhou\r\n", "luan\r\n", "bozhou\r\n", "chizhou\r\n", "xuancheng\r\n",

    // 福建省 (9个)
    "fuzhou\r\n", "xiamen\r\n", "putian\r\n", "sanming\r\n", "quanzhou\r\n",
    "zhangzhou\r\n", "nanping\r\n", "longyan\r\n", "ningde\r\n",

    // 江西省 (11个)
    "nanchang\r\n", "jingdezhen\r\n", "pingxiang\r\n", "jiujiang\r\n", "xinyu\r\n",
    "yingtan\r\n", "ganzhou\r\n", "jian\r\n", "yichun\r\n", "fuzhou\r\n", "shangrao\r\n",

    // 山东省 (16个)
    "jinan\r\n", "qingdao\r\n", "zibo\r\n", "zaozhuang\r\n", "dongying\r\n", "yantai\r\n",
    "weifang\r\n", "jining\r\n", "taian\r\n", "weihai\r\n", "rizhao\r\n", "linyi\r\n",
    "dezhou\r\n", "liaocheng\r\n", "binzhou\r\n", "heze\r\n",

    // 河南省 (17个)
    "zhengzhou\r\n", "kaifeng\r\n", "luoyang\r\n", "pingdingshan\r\n", "anyang\r\n",
    "hebi\r\n", "xinxiang\r\n", "jiaozuo\r\n", "puyang\r\n", "xuchang\r\n",
    "luohe\r\n", "sanmenxia\r\n", "nanyang\r\n", "shangqiu\r\n", "xinyang\r\n",
    "zhoukou\r\n", "zhumadian\r\n",

    // 湖北省 (12个)
    "wuhan\r\n", "huangshi\r\n", "shiyan\r\n", "yichang\r\n", "xiangyang\r\n",
    "ezhou\r\n", "jingmen\r\n", "xiaogan\r\n", "jingzhou\r\n", "huanggang\r\n",
    "xianning\r\n", "suizhou\r\n",

    // 湖南省 (13个)
    "changsha\r\n", "zhuzhou\r\n", "xiangtan\r\n", "hengyang\r\n", "shaoyang\r\n",
    "yueyang\r\n", "changde\r\n", "zhangjiajie\r\n", "yiyang\r\n", "chenzhou\r\n",
    "yongzhou\r\n", "huaihua\r\n", "loudi\r\n",

    // 广东省 (21个)
    "guangzhou\r\n", "shaoguan\r\n", "shenzhen\r\n", "zhuhai\r\n", "shantou\r\n",
    "foshan\r\n", "jiangmen\r\n", "zhanjiang\r\n", "maoming\r\n", "zhaoqing\r\n",
    "huizhou\r\n", "meizhou\r\n", "shanwei\r\n", "heyuan\r\n", "yangjiang\r\n",
    "qingyuan\r\n", "dongguan\r\n", "zhongshan\r\n", "chaozhou\r\n", "jieyang\r\n",
    "yunfu\r\n",

    // 广西壮族自治区 (14个)
    "nanning\r\n", "liuzhou\r\n", "guilin\r\n", "wuzhou\r\n", "beihai\r\n",
    "fangchenggang\r\n", "qinzhou\r\n", "guigang\r\n", "yulin\r\n", "baise\r\n",
    "hezhou\r\n", "hechi\r\n", "laibin\r\n", "chongzuo\r\n",

    // 海南省 (4个)
    "haikou\r\n", "sanya\r\n", "sansha\r\n", "danzhou\r\n",

    // 四川省 (18个)
    "chengdu\r\n", "zigong\r\n", "panzhihua\r\n", "luzhou\r\n", "deyang\r\n",
    "mianyang\r\n", "guangyuan\r\n", "suining\r\n", "neijiang\r\n", "leshan\r\n",
    "nanchong\r\n", "meishan\r\n", "yibin\r\n", "guangan\r\n", "dazhou\r\n",
    "yaan\r\n", "bazhong\r\n", "ziyang\r\n",

    // 贵州省 (6个)
    "guiyang\r\n", "liupanshui\r\n", "zunyi\r\n", "anshun\r\n", "bijie\r\n", "tongren\r\n",

    // 云南省 (8个)
    "kunming\r\n", "qujing\r\n", "yuxi\r\n", "baoshan\r\n", "zhaotong\r\n",
    "lijiang\r\n", "puer\r\n", "lincang\r\n",

    // 西藏自治区 (6个)
    "lasa\r\n", "rikaze\r\n", "changdu\r\n", "linzhi\r\n", "shannan\r\n", "naqu\r\n",

    // 陕西省 (10个)
    "xian\r\n", "tongchuan\r\n", "baoji\r\n", "xianyang\r\n", "weinan\r\n",
    "yanan\r\n", "hanzhong\r\n", "yulin\r\n", "ankang\r\n", "shangluo\r\n",

    // 甘肃省 (12个)
    "lanzhou\r\n", "jiayuguan\r\n", "jinchang\r\n", "baiyin\r\n", "tianshui\r\n",
    "wuwei\r\n", "zhangye\r\n", "pingliang\r\n", "jiuquan\r\n", "qingyang\r\n",
    "dingxi\r\n", "longnan\r\n",

    // 青海省 (2个)
    "xining\r\n", "haidong\r\n",

    // 宁夏回族自治区 (5个)
    "yinchuan\r\n", "shizuishan\r\n", "wuzhong\r\n", "guyuan\r\n", "zhongwei\r\n",

    // 新疆维吾尔自治区 (4个)
    "wulumuqi\r\n", "kelamayi\r\n", "tulufan\r\n", "hami\r\n"
};

/**
 * @brief 获取城市个字符串在数组中的序号
 * */
int get_city_ID(const char *city,char *city_str)
{
	
	if (city == NULL) return -1;
	for(int i = 0;i<297;i++)
	{
		if(strncmp(city, city_names_utf8[i], strlen(city)) == 0)
		{
			int len =  strlen(city_names_pinyin[i]);
			memcpy(city_str,city_names_pinyin[i],len);
			city_str[len] = '\0';
			return i;
		}
	}
	return -1;
}


/**
 * @brief 手动解析 "+TIME:2026-07-28 10:11:59,Tuesday,Asia/Shanghai" 格式
 * @param buf  输入字符串（可包含前导字符）
 * @param data 输出结构体指针
 * @return 1=成功, 0=失败
 */
int parse_time_line(const char *buf, time_data_t *data) {
    const char *p = buf;
    int i;

    // 1. 查找 "+TIME:" 前缀（手工实现，不使用 strstr）
    while (*p != '\0') {
        // 比较当前指针是否匹配 "+TIME:"
        if (p[0] == '+' && p[1] == 'T' && p[2] == 'I' && p[3] == 'M' && p[4] == 'E' && p[5] == ':') {
            p += 6;   // 跳过 "+TIME:"
            break;
        }
        p++;
    }
    if (*p == '\0') {
        return 0;   // 未找到 "+TIME:"
    }

    // 辅助宏：读取固定位数的数字（2位或4位）
    #define READ_DIGITS(count, dest) do { \
        dest = 0; \
        for (i = 0; i < count; i++) { \
            if (*p < '0' || *p > '9') return 0; \
            dest = dest * 10 + (*p - '0'); \
            p++; \
        } \
    } while(0)

    // 读取日期：年(4位) - 月(2位) - 日(2位)
    READ_DIGITS(4, data->year);
    if (*p != '-') return 0;
    p++;
    READ_DIGITS(2, data->month);
    if (*p != '-') return 0;
    p++;
    READ_DIGITS(2, data->day);

    // 读取空格
    if (*p != ' ') return 0;
    p++;

    // 读取时间：时(2位) : 分(2位) : 秒(2位)
    READ_DIGITS(2, data->hour);
    if (*p != ':') return 0;
    p++;
    READ_DIGITS(2, data->minute);
    if (*p != ':') return 0;
    p++;
    READ_DIGITS(2, data->second);

    // 读取逗号
    if (*p != ',') return 0;
    p++;

    // 读取星期（直到遇到逗号或字符串结束）
    i = 0;
    while (*p != '\0' && *p != ',' && i < (int)(sizeof(data->weekday) - 1)) {
        data->weekday[i++] = *p++;
    }
    if (i == 0) return 0;   // 星期为空
    data->weekday[i] = '\0'; // 结尾符

    // 可选：忽略剩余的时区部分（不做检查，直接返回成功）
    return 1;

    #undef READ_DIGITS
}


//用来识别AI模组语音聊天状态
int recognize(const char *str) {
    if (str == NULL) {
        return 0;
    }

    // 比较是否等于 "+TTS_DONE"
    const char *target1 = "+TTS_DONE";
    const char *p = str;
    const char *q = target1;
    while (*p && *q && *p == *q) {
        p++;
        q++;
    }
    if (*p == '\0' && *q == '\0') {
        return 1;
    }

    // 比较是否等于 "+KWS_WAKEUP"
    const char *target2 = "+KWS_WAKEUP";
    p = str;
    q = target2;
    while (*p && *q && *p == *q) {
        p++;
        q++;
    }
    if (*p == '\0' && *q == '\0') {
        return 2;
    }
	
	// 比较是否等于 "+TTS_LISTENING"
    const char *target3 = "+TTS_LISTENING";
    p = str;
    q = target3;
    while (*p && *q && *p == *q) {
        p++;
        q++;
    }
    if (*p == '\0' && *q == '\0') {
        return 3;
    }

    return 0;
}

/*
 * 提取首个英文单词，存入一维数组 out
 * 成功返回1，没有找到英文单词返回0
 */
int get_first_english_word(const char *input, char out[])
{
    int idx = 0;

    out[0] = '\0';

    while (*input != '\0')
    {
        if (isalpha((unsigned char)*input))
        {
            if(idx < WORD_BUF_SIZE - 1)
            {
                out[idx++] = *input;
            }
        }
        else
        {
            if (idx > 0)
            {
                out[idx] = '\0';
                return 1;
            }
        }
        input++;
    }

    // 字符串末尾刚好是单词
    if (idx > 0)
    {
        out[idx] = '\0';
        return 1;
    }

    return 0;
}
#include <string.h>

/**
 * 解析新字典协议: OK\r\n+DICT:1,+WORD:test,+NOUN:xxx,+VERB:xxx,+ADJ:xxx,+ADV:xxx
 * @param data 输入原始缓冲区,必须'\0'结尾
 * @param word 单词输出缓存
 * @param noun 名词释义
 * @param verb 动词释义
 * @param adj  形容词释义
 * @param adv  副词释义
 * @return
 *    1 : 查询成功，解析完成
 *    0 : +DICT:0 查询失败(单词查不到)
 *   -1 : 参数空指针
 *   -2 : 报文找不到+DICT标签
 */
int parse_dict_info(const char *data, char *word, char *noun, char *verb, char *adj, char *adv)
{
    if (!data || !word || !noun || !verb || !adj || !adv)
    {
        return -1;
    }

    // 全部置空
    word[0] = '\0';
    noun[0] = '\0';
    verb[0] = '\0';
    adj[0] = '\0';
    adv[0] = '\0';

    const char *p_dict = strstr(data, "+DICT:");
    if (p_dict == NULL)
    {
        return -2;
    }

    // 读取DICT状态值
    int dict_state = *(p_dict + 6) - '0';
    if (dict_state == 0)
    {
        return 0; // 查询失败
    }

    // 解析 +WORD:
    const char *p = strstr(data, "+WORD:");
    if (p != NULL)
    {
        p += 6;
        //拷贝直到遇到逗号或结束符
        int i = 0;
        while (*p != '\0' && *p != ',' && i < DICT_MAX_LEN - 1)
        {
            word[i++] = *p++;
        }
        word[i] = '\0';
    }

    //解析 +NOUN:
    p = strstr(data, "+NOUN:");
    if (p != NULL)
    {
        p += 6;
        int i = 0;
        while (*p != '\0' && *p != ',' && i < DICT_MAX_LEN - 1)
        {
            noun[i++] = *p++;
        }
        noun[i] = '\0';
    }

    //解析 +VERB:
    p = strstr(data, "+VERB:");
    if (p != NULL)
    {
        p += 6;
        int i = 0;
        while (*p != '\0' && *p != ',' && i < DICT_MAX_LEN - 1)
        {
            verb[i++] = *p++;
        }
        verb[i] = '\0';
    }

    //解析 +ADJ:
    p = strstr(data, "+ADJ:");
    if (p != NULL)
    {
        p += 5;
        int i = 0;
        while (*p != '\0' && *p != ',' && i < DICT_MAX_LEN - 1)
        {
            adj[i++] = *p++;
        }
        adj[i] = '\0';
    }

    //解析 +ADV:
    p = strstr(data, "+ADV:");
    if (p != NULL)
    {
        p += 5;
        int i = 0;
        while (*p != '\0' && *p != ',' && i < DICT_MAX_LEN - 1)
        {
            adv[i++] = *p++;
        }
        adv[i] = '\0';
    }

    return 1; //解析成功
}
